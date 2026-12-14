#!/usr/bin/env python3
"""Plays the console's custom stage headless (tmnt_console_headless) and checks what a player would see.

    check_stage.py HEADLESS ASSETS SOURCE_DIR WORK_DIR

0c. Shogun: stances, arena, drawn, his charge and slash hurt an idle turtle; he is beaten (one and two players) and the
   game ends on the menu (Tasks 3.13-3.14).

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

The headless games run side by side, one a core (each writes only into its own folder under WORK_DIR), and the checks
read them afterwards: the test takes about as long as the longest run, not their sum.

Skipped (exit 77) when the assets are not extracted: the headless game needs the player's own.
"""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image
import numpy as np

SKIP = 77
SNOW_PEN = (82, 90, 115)    # snow_art_palette[1], RGB555 14698
DOJO_PEN = 7365             # dojo_art_palette[1], the wall's light grey (BGR555: red in the low bits)
SHOGUN_PEN = 26623          # shogun_art_palette[8], his eyes' light yellow (RGB 255, 255, 206)
PANEL_BRIGHT_RGB = (255, 99, 0)    # console/custom_stages.c PANEL_BRIGHT 0x019F
PANEL_DIM_RGB = (74, 0, 0)         # PANEL_DIM 0x0009

# the frames dumped, where both a run and its check need them
PANEL_DUMPS = list(range(2200, 2330, 8))
WAVE_DUMPS = list(range(1500, 9001, 500))
SHOGUN_DUMPS = list(range(8500, 10501, 40))
PAIR_DEFEAT = list(range(10100, 10451, 50))
PAIR_LAST = list(range(10480, 10581, 10))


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


def write_scripts(work):
    """The controls the test makes up, written before any run reads them; their paths by name"""
    def every_30(first, end, players):
        return [f"{frame + 15 * player} press attack{player + 1} 2\n" for frame in range(first, end, 30)
                for player in range(players)]

    alone = ["900 press jump1 2\n", "1300 hold right1\n"]
    pair = ["650 press attack2 2\n", "700 press attack2 2\n", "750 press attack2 2\n", "900 press jump1 2\n",
            "1300 hold right1\n", "1300 hold right2\n"]
    scripts = {
        "idle_dojo": alone + every_30(1400, 8450, 1),    # (attacks only until the Dojo's waves are beaten)
        "idle": alone + every_30(1400, 8880, 1),         # (the same, until Tora is in)
        "pair_dojo": pair + every_30(1400, 10440, 2),
        "two": pair + every_30(1400, 14000, 2),
    }
    os.makedirs(work, exist_ok=True)
    paths = {}
    for name, lines in scripts.items():
        paths[name] = os.path.join(work, name + ".script")
        with open(paths[name], "w") as out:
            out.writelines(lines)
    return paths


def start_runs(pool, headless, assets, source, work):
    """Every headless game the checks read, started on the pool: a future of run()'s result, by the run's name"""
    made = write_scripts(work)
    snow_play = os.path.join(source, "tests", "console", "snow_park_play.txt")
    dojo_play = os.path.join(source, "tests", "console", "dojo_play.txt")
    runs = {}

    def play(name, actions, frames, dumps, script=None, hashes=False, wide=None):
        runs[name] = pool.submit(run, headless, assets, source, work, name, actions, frames, dumps, script, hashes, wide)

    # (the longest first, so that with few cores they do not end up alone at the end)
    play("two", "custom/stage.actions", 14100, [13500, 14050], made["two"])
    play("fight", "console/snow_park.txt", 9800, [9400, 9750], snow_play, True)
    play("fight2", "console/snow_park.txt", 9800, [9400], snow_play, True)
    play("dojo_fight", "console/dojo.txt", 9800, [9000, 9750], dojo_play, True)
    play("dojo_fight2", "console/dojo.txt", 9800, [9000], dojo_play, True)
    play("pair_dojo", "custom/dojo.actions", 10590, [10000] + PAIR_DEFEAT + PAIR_LAST, made["pair_dojo"])
    play("shogun", "custom/dojo.actions", 10510, SHOGUN_DUMPS, made["idle_dojo"])
    play("idle", "custom/stage.actions", 9450, [9400], made["idle"])
    for wide in (0, 3):
        play(f"dojo_waves{wide}", "custom/dojo.actions", 9010, WAVE_DUMPS, snow_play, wide=wide)
    play("after", "custom/after_stage.actions", 3350, [3300])
    play("fresh", "custom/fresh.actions", 3350, [3300])
    play("host_after", "custom/dojo_after_host.actions", 3350, [3300])
    play("host_fresh", "custom/fresh_host.actions", 3350, [3300])
    play("dojo_after", "custom/dojo_after.actions", 3350, [3300])
    play("dojo_panels", "custom/dojo.actions", 2340, [1500] + PANEL_DUMPS, snow_play)
    play("stage", "custom/stage.actions", 1100, [1000])
    play("dojo", "custom/dojo.actions", 1100, [1000])
    return runs


def main():
    headless, assets, source, work = sys.argv[1:5]
    if not os.path.isdir(assets):
        print("assets not extracted: skipped")
        sys.exit(SKIP)
    # the cores this process may use, which can be fewer than the machine's (Linux says; elsewhere the machine's)
    cores = len(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else os.cpu_count() or 1
    with ThreadPoolExecutor(cores) as pool:
        check(start_runs(pool, headless, assets, source, work), work)


def check(runs, work):
    failures = []

    described, pictures = runs["stage"].result()
    if "custom stage 101" not in described.get(1000, ""):
        failures.append("the menu's SNOWY CENTRAL PARK did not start custom stage 101: " + described.get(1000, "?"))
    snow = int((pictures[1000] == np.array(SNOW_PEN)).all(axis=2).sum())
    if snow < 3000:
        failures.append(f"the stage's map is not drawn in the snow palette ({snow} pixels of {SNOW_PEN})")

    after, shown = runs["after"].result()
    fresh, normal = runs["fresh"].result()
    for name, text in (("after the stage", after.get(3300, "")), ("fresh", fresh.get(3300, ""))):
        if "area 2" not in text or "custom stage" in text:
            failures.append(f"{name}: not the street, or the custom stage is still on: {text}")
    wall = (slice(40, 110), slice(0, 300))
    if np.abs(shown[3300][wall] - normal[3300][wall]).max() != 0:
        failures.append("area 2 after the stage is not the street's picture: the stage's art or map was left behind")

    # the Dojo's own map and palette (the wall's light grey, packed pen 1, covers much of the screen), its panels flashing
    # (the lit colour bright at some frames of the 120 frame cycle and dim at others: dumps every 8 frames while the camera
    # is held at 160, the strip on screen) and the turtle hurt by a live panel; the host's own picture after the stage
    wall_pen = tuple(int(((DOJO_PEN >> shift) & 31) << 3 | ((DOJO_PEN >> shift) & 31) >> 2) for shift in (0, 5, 10))
    dumps = PANEL_DUMPS
    panels, seen = runs["dojo_panels"].result()
    own = int((seen[1500] == np.array(wall_pen)).all(axis=2).sum())
    if own < 3000:
        failures.append(f"the Dojo's map is not drawn in its own palette ({own} pixels of {wall_pen})")
    lit = {"bright": 0, "dim": 0}
    for frame in dumps:
        for name, pen in (("bright", PANEL_BRIGHT_RGB), ("dim", PANEL_DIM_RGB)):
            if int((seen[frame] == np.array(pen)).all(axis=2).sum()) >= 100:
                lit[name] += 1
    if lit["bright"] < 3 or lit["dim"] < 3:
        failures.append(f"the Dojo's panels do not flash: bright in {lit['bright']} of {len(dumps)} dumps, dim in {lit['dim']}")
    hurt = re.search(r"hazard hits (\d+)", panels.get(dumps[-1], ""))
    if not hurt or int(hurt.group(1)) < 1:
        failures.append("no turtle was hurt by a live panel: " + panels.get(dumps[-1], "?"))
    upper = (slice(40, 88), slice(0, 300))
    host_after, host_shown = runs["host_after"].result()
    host_fresh, host_normal = runs["host_fresh"].result()
    for name, text in (("after the Dojo", host_after.get(3300, "")), ("fresh", host_fresh.get(3300, ""))):
        if "area 8" not in text or "custom stage" in text:
            failures.append(f"{name}: not area 8, or the custom stage is still on: {text}")
    if np.abs(host_shown[3300][upper] - host_normal[3300][upper]).max() != 0:    # (the wall above the enemies, who differ with the difficulty)
        failures.append("area 8 after the Dojo is not the stock picture: its art or map was left behind")

    # HIGH-TECH DOJO from the menu (the last line): custom stage 102 on the Technodrome's area 8; after a quit, the level
    # select's area is given back (two RIGHTs from the first area: area 2, the street, as fresh) and no stage is on
    dojo, _ = runs["dojo"].result()
    if "custom stage 102" not in dojo.get(1000, "") or "area 8" not in dojo.get(1000, ""):
        failures.append("the menu's HIGH-TECH DOJO did not start custom stage 102 in area 8: " + dojo.get(1000, "?"))
    gone, shown_dojo = runs["dojo_after"].result()
    if "area 2" not in gone.get(3300, "") or "custom stage" in gone.get(3300, ""):
        failures.append("after the Dojo and a quit: not area 2 with no stage on: " + gone.get(3300, "?"))
    if np.abs(shown_dojo[3300][wall] - normal[3300][wall]).max() != 0:
        failures.append("area 2 after the Dojo is not the street's picture")

    # the Dojo's waves and scroll lock, a turtle that walks right and attacks (the Snow Park's script), in WIDE 0 and 3:
    # wave 1 (4 Foot soldiers) holds the camera at 160, wave 3 at 800, and after it the camera stops at 960 (the Technodrome's
    # lift, from 1024, never runs); the camera never passes 960
    trigger = {1: 160, 2: 480, 3: 800}
    for wide in (0, 3):
        every = WAVE_DUMPS
        waves, _ = runs[f"dojo_waves{wide}"].result()
        for frame in every:
            found = re.search(r"dojo wave (\d) alive (\d+) camera (\d+) clock", waves.get(frame, ""))
            if not found:
                failures.append(f"Dojo waves in WIDE {wide}, frame {frame}: no dojo text: " + waves.get(frame, "?"))
                continue
            wave, alive, camera = (int(n) for n in found.groups())
            if camera > 960:
                failures.append(f"Dojo in WIDE {wide}, frame {frame}: the camera passed 960: {camera}")
            if alive > 0 and camera != trigger[wave]:
                failures.append(f"Dojo in WIDE {wide}, frame {frame}: wave {wave} alive but the camera not held at {trigger[wave]}: {camera}")
        if wide == 0 and not any(re.search(r"dojo wave 3 alive 0 camera 960 clock", waves.get(frame, "")) for frame in every):
            failures.append("Dojo in WIDE 0: never seen with all waves beaten and the camera at 960 by frame 9000")
        if wide == 3 and not any(re.search(r"dojo wave [23] ", waves.get(frame, "")) for frame in every):
            failures.append("Dojo in WIDE 3: fewer than two waves started by frame 9000")
        if not any(re.search(r"dojo wave 1 alive [1-4] camera 160", waves.get(frame, "")) for frame in every):
            failures.append(f"Dojo in WIDE {wide}: wave 1 never seen holding the camera at 160")

    # Shogun against an idle turtle (attacks only until his waves are beaten, about frame 8450, then none): once the waves are
    # beaten he comes in, with his hit points, his stances go round idle, walk, charge, slash (the text's stance 0-3), always
    # inside the arena (turtle screen x 128 to 384) and drawn (his art's pen 8, the eyes' light yellow, is on the screen), and
    # his charge and his slash each hurt the turtle at least once
    seen_stances, drawn, outside = set(), 0, []
    frames = SHOGUN_DUMPS
    boss, pics = runs["shogun"].result()
    mask = tuple(((SHOGUN_PEN >> shift) & 31) << 3 | ((SHOGUN_PEN >> shift) & 31) >> 2 for shift in (0, 5, 10))
    for frame in frames:
        found = re.search(r"shogun hit points (\d+) stance (\d) x (-?\d+)", boss.get(frame, ""))
        if not found:
            continue
        seen_stances.add(int(found.group(2)))
        if not 128 <= int(found.group(3)) <= 384:
            outside.append((frame, found.group(3)))
        if int((pics[frame] == np.array(mask)).all(axis=2).sum()) >= 20:
            drawn += 1
    if not {0, 1, 2, 3} <= seen_stances:
        failures.append(f"Shogun's stances seen by frame 10500: {sorted(seen_stances)}, expected idle, walk, charge, slash")
    if outside:
        failures.append(f"Shogun left the arena: {outside[:3]}")
    if drawn < 10:
        failures.append(f"Shogun is drawn in only {drawn} of {len(frames)} dumps")
    found = re.search(r"shogun hit points (\d+) stance \d x -?\d+, hurt by charge (\d+) slash (\d+)", boss.get(10500, ""))
    if not found or int(found.group(1)) > 56 or int(found.group(2)) < 1 or int(found.group(3)) < 1:
        failures.append("Shogun against an idle turtle by frame 10500: a charge and a slash that hurt: "
                        + boss.get(10500, "?"))

    # the Dojo as committed (tests/console/dojo.txt and dojo_play.txt: the menu to Shogun's defeat), run twice: the same
    # hashes; the turtle's attacks take his hit points down (frame 9000), the game ends on the menu with the stage off
    one, _ = runs["dojo_fight"].result()
    runs["dojo_fight2"].result()
    for kind in ("state", "video"):
        with open(os.path.join(work, "dojo_fight", kind + ".hashes"), "rb") as first, \
                open(os.path.join(work, "dojo_fight2", kind + ".hashes"), "rb") as second:
            if first.read() != second.read():
                failures.append(f"the Dojo fight: two runs of the same script have different {kind} hashes")
    found = re.search(r"shogun hit points (\d+)", one.get(9000, ""))
    if "custom stage 102" not in one.get(9000, "") or not found or int(found.group(1)) >= 56:
        failures.append("the Dojo fight: Shogun not in, or not hurt, at frame 9000: " + one.get(9000, "?"))
    if "page menu" not in one.get(9750, "") or "custom stage" in one.get(9750, ""):
        failures.append("the Dojo fight: Shogun's defeat did not end the game on the menu with the stage off: " + one.get(9750, "?"))

    # two players (the second joins in the turtle choice): both walk right and attack, Shogun comes in, is beaten by about
    # frame 10450 and the game ends on the menu (the menu about 10500)
    last = PAIR_LAST
    defeat = PAIR_DEFEAT
    duo, _ = runs["pair_dojo"].result()
    found = re.search(r"shogun hit points (\d+)", duo.get(10000, ""))
    if "slots 0 1" not in duo.get(10000, "").replace("slots 1 0", "slots 0 1") or not found or int(found.group(1)) >= 56:
        failures.append("two players: not both in the Dojo, or Shogun not hurt, at frame 10000: " + duo.get(10000, "?"))
    if not any("stance 5" in duo.get(frame, "") or "page menu" in duo.get(frame, "") for frame in defeat + last):
        failures.append("two players: Shogun not defeated between frames 10100 and 10580")
    if not any("page menu" in duo.get(frame, "") and "custom stage" not in duo.get(frame, "") for frame in last):
        failures.append("two players: the game did not end on the menu with the stage off after Shogun")

    # the fight, as committed (tests/console/snow_park*.txt: the menu to Tora's defeat), run twice: the same hashes
    fight, _ = runs["fight"].result()
    runs["fight2"].result()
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
    attacked, _ = runs["idle"].result()
    text = attacked.get(9400, "")
    found = re.search(r"hurt by leap (\d+) breath (\d+)", text)
    leap, breath = (int(found.group(1)), int(found.group(2))) if found else (0, 0)
    if leap < 1 or breath < 1:
        failures.append(f"Tora's attacks on an idle turtle by frame 9400: leap {leap}, breath {breath}: " + text)

    # two players: player 2 joins in the turtle choice (attack), both walk right and attack
    pair, _ = runs["two"].result()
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
