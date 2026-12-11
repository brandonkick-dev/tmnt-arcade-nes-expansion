#!/usr/bin/env python3
"""Plays the console's custom stage headless (tmnt_console_headless) and checks what a player would see.

    check_stage.py HEADLESS ASSETS SOURCE_DIR WORK_DIR

0b. The Dojo's three waves hold and release the camera, which stops at 960 (WIDE 0 and 3).

0. HIGH-TECH DOJO from the menu (the last item) starts custom stage 102 in area 8; after a quit the level select has its
   own area back (Bolt 03 Task 3.10).

1. SNOWY CENTRAL PARK from the menu (UP twice: the Dojo is the last): the game says "custom stage 101", and its map is drawn in the snow palette
   (colour 752's first pen, (82, 90, 115), covers much of the screen: the street's own map has none of it).
2. After that stage and a quit, area 2 started from the level select is the street as it is in a game that never
   played the stage: the building's wall, as pictures, is the same pixels (the art and the map are put back).

3. The whole stage, as the committed tests/console/snow_park.txt and snow_park_play.txt play it: a turtle that walks
   right and attacks clears the three waves, Tora comes in, is beaten, the area ends and the game ends on the menu with
   the stage off (the menu at frame 9750, a fight at 9400). Run twice: the state and picture hashes are identical.

4. Tora's attacks: a turtle that stops attacking as Tora comes in is hurt by his leap and by his breath (the dump's
   "hurt by leap N breath M"), each at least once.

5. Two players: the same stage with a second turtle (it comes in at the turtle choice with its attack button) is as
   playable: Tora comes in and takes hits from both, and the game ends on the menu. The camera is slower with two
   (Tora is in from about frame 13100).

Skipped (exit 77) when the assets are not extracted: the headless game needs the player's own.
"""
import os
import re
import subprocess
import sys

from PIL import Image
import numpy as np

SKIP = 77
SNOW_PEN = (82, 90, 115)    # snow_art_palette[1], RGB555 14698


def run(headless, assets, source, work, name, actions, frames, dumps, script=None, hashes=False, wide=None):
    out = os.path.join(work, name)
    os.makedirs(out, exist_ok=True)
    cmd = [headless, "--assets", assets, "--actions", os.path.join(source, "tests", actions),
           "--script", script or os.path.join(source, "tests", "console", "skip_intro.txt"), "--frames", str(frames),
           "--video-dump"] + [str(n) for n in dumps] + ["--video-dir", out]
    if wide is not None:    # (WIDE 0..3: the picture's width)
        cmd += ["--wide", str(wide)]
    if hashes:    # (the state and the picture of every frame, to compare two runs)
        cmd += ["--hashes", os.path.join(out, "state.hashes"), "--video-hashes", os.path.join(out, "video.hashes")]
    done = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
    if done.returncode != 0:
        print(f"{name}: the headless game exited {done.returncode}\n{done.stderr[-2000:]}")
        sys.exit(1)
    described = {}
    for line in done.stdout.splitlines() + done.stderr.splitlines():
        if line.startswith("frame ") and ":" in line:
            number, text = line[6:].split(":", 1)
            described[int(number)] = text
    pictures = {n: np.array(Image.open(os.path.join(out, f"frame_{n}.bmp")).convert("RGB")).astype(int) for n in dumps}
    return described, pictures


def main():
    headless, assets, source, work = sys.argv[1:5]
    if not os.path.isdir(assets):
        print("assets not extracted: skipped")
        sys.exit(SKIP)
    failures = []

    described, pictures = run(headless, assets, source, work, "stage", "custom/stage.actions", 1100, [1000])
    if "custom stage 101" not in described.get(1000, ""):
        failures.append("the menu's SNOWY CENTRAL PARK did not start custom stage 101: " + described.get(1000, "?"))
    snow = int((pictures[1000] == np.array(SNOW_PEN)).all(axis=2).sum())
    if snow < 3000:
        failures.append(f"the stage's map is not drawn in the snow palette ({snow} pixels of {SNOW_PEN})")

    after, shown = run(headless, assets, source, work, "after", "custom/after_stage.actions", 3350, [3300])
    fresh, normal = run(headless, assets, source, work, "fresh", "custom/fresh.actions", 3350, [3300])
    for name, text in (("after the stage", after.get(3300, "")), ("fresh", fresh.get(3300, ""))):
        if "area 2" not in text or "custom stage" in text:
            failures.append(f"{name}: not the street, or the custom stage is still on: {text}")
    wall = (slice(40, 110), slice(0, 300))
    if np.abs(shown[3300][wall] - normal[3300][wall]).max() != 0:
        failures.append("area 2 after the stage is not the street's picture: the stage's art or map was left behind")

    # HIGH-TECH DOJO from the menu (the last line): custom stage 102 on the Technodrome's area 8; after a quit, the level
    # select's area is given back (two RIGHTs from the first area: area 2, the street, as fresh) and no stage is on
    dojo, _ = run(headless, assets, source, work, "dojo", "custom/dojo.actions", 1100, [1000])
    if "custom stage 102" not in dojo.get(1000, "") or "area 8" not in dojo.get(1000, ""):
        failures.append("the menu's HIGH-TECH DOJO did not start custom stage 102 in area 8: " + dojo.get(1000, "?"))
    gone, shown_dojo = run(headless, assets, source, work, "dojo_after", "custom/dojo_after.actions", 3350, [3300])
    if "area 2" not in gone.get(3300, "") or "custom stage" in gone.get(3300, ""):
        failures.append("after the Dojo and a quit: not area 2 with no stage on: " + gone.get(3300, "?"))
    if np.abs(shown_dojo[3300][wall] - normal[3300][wall]).max() != 0:
        failures.append("area 2 after the Dojo is not the street's picture")

    # the Dojo's waves and scroll lock, a turtle that walks right and attacks (the Snow Park's script), in WIDE 0 and 3:
    # wave 1 (4 Foot soldiers) holds the camera at 160, wave 3 at 800, and after it the camera stops at 960 (the Technodrome's
    # lift, from 1024, never runs); the camera never passes 960
    for wide in (0, 3):
        waves, _ = run(headless, assets, source, work, f"dojo_waves{wide}", "custom/dojo.actions", 9000,
                       [2500, 6000, 9000], os.path.join(source, "tests", "console", "snow_park_play.txt"), wide=wide)
        for frame, want in ((2500, r"dojo wave 1 alive [1-4] camera 160$"), (6000, r"dojo wave 3 alive [1-6] camera 800$"),
                            (9000, r"dojo wave 3 alive 0 camera 960$")):
            if not re.search(want, waves.get(frame, "").strip()):
                failures.append(f"Dojo waves in WIDE {wide}, frame {frame}: expected /{want}/: " + waves.get(frame, "?"))

    # the fight, as committed (tests/console/snow_park*.txt: the menu to Tora's defeat), run twice: the same hashes
    fight_script = os.path.join(source, "tests", "console", "snow_park_play.txt")
    fight, _ = run(headless, assets, source, work, "fight", "console/snow_park.txt", 9800, [9400, 9750], fight_script, True)
    again, _ = run(headless, assets, source, work, "fight2", "console/snow_park.txt", 9800, [9400], fight_script, True)
    for kind in ("state", "video"):
        with open(os.path.join(work, "fight", kind + ".hashes"), "rb") as one, \
                open(os.path.join(work, "fight2", kind + ".hashes"), "rb") as two:
            if one.read() != two.read():
                failures.append(f"the fight: two runs of the same script have different {kind} hashes")
    if "custom stage 101" not in fight.get(9400, "") or "page game" not in fight.get(9400, ""):
        failures.append("the fight: not in the stage's play at frame 9400: " + fight.get(9400, "?"))
    if "page menu" not in fight.get(9750, "") or "custom stage" in fight.get(9750, ""):
        failures.append("the fight: Tora's defeat did not end the game on the menu with the stage off: " + fight.get(9750, "?"))

    # Tora against an idle turtle: attacks only until he is in (about frame 8870), then none
    idle = os.path.join(work, "idle.script")
    with open(idle, "w") as out:
        out.write("900 press jump1 2\n1300 hold right1\n")
        out.writelines(f"{frame} press attack1 2\n" for frame in range(1400, 8880, 30))
    attacked, _ = run(headless, assets, source, work, "idle", "custom/stage.actions", 9450, [9400], idle)
    text = attacked.get(9400, "")
    found = re.search(r"hurt by leap (\d+) breath (\d+)", text)
    leap, breath = (int(found.group(1)), int(found.group(2))) if found else (0, 0)
    if leap < 1 or breath < 1:
        failures.append(f"Tora's attacks on an idle turtle by frame 9400: leap {leap}, breath {breath}: " + text)

    # two players: player 2 joins in the turtle choice (attack), both walk right and attack
    two = os.path.join(work, "two.script")
    with open(two, "w") as out:
        out.write("650 press attack2 2\n700 press attack2 2\n750 press attack2 2\n900 press jump1 2\n")
        out.write("1300 hold right1\n1300 hold right2\n")
        for frame in range(1400, 14000, 30):
            out.write(f"{frame} press attack1 2\n{frame + 15} press attack2 2\n")
    pair, _ = run(headless, assets, source, work, "two", "custom/stage.actions", 14100, [13500, 14050], two)
    if "slots 1 0 -1 -1" not in pair.get(13500, "") or "tora health" not in pair.get(13500, ""):
        failures.append("two players: not both in the stage, or no Tora, at frame 13500: " + pair.get(13500, "?"))
    if "page menu" not in pair.get(14050, "") or "custom stage" in pair.get(14050, ""):
        failures.append("two players: the game did not end on the menu with the stage off: " + pair.get(14050, "?"))

    for failure in failures:
        print("FAIL:", failure)
    if not failures:
        print("custom stage play OK")
    sys.exit(1 if failures else 0)


main()
