#!/usr/bin/env python3
"""Plays the console's custom stage headless (tmnt_console_headless) and checks what a player would see.

    check_stage.py HEADLESS ASSETS SOURCE_DIR WORK_DIR

0. HIGH-TECH DOJO from the menu (the last item) is custom stage 102 over areas 0 and 1 (Bolt 04 Task 4.11): as the Snow
   stage below, with its own waves at 160, 480 and 800 (4, 5 and 6 enemies) and no drill in the apartment. After a quit
   the level select has its own area back.

0b. Shogun walks in from the right of the apartment, takes no hits until he is in, and then: stances, arena, drawn, his
   strike and charge hurt an idle turtle; he is beaten (the committed tests/console/dojo.txt and dojo_play.txt, run twice
   with identical hashes, and two players) and the game ends on the menu.

1. SNOWY CENTRAL PARK from the menu (UP twice: the Dojo is the last) is custom stage 101 over areas 0 and 1 (Bolt 04
   Task 4.9): no intro or title card, no fire, no April, no cries, no missiles, nothing from the areas' spawn lists; its
   three waves hold the camera at 256, 576 and 896 (WIDE 0 and 3), which never passes the corridor's 1056, and after the
   last the game's own walk leads into the apartment (area 1). There the drill lands and lets out Tora, not Rocksteady
   (Task 4.10): the area is held, the boss music plays.
   Each stage's two areas are drawn with its own blocks and map (Task 4.12), and after the Snow stage's drill the room
   is drawn again over the landed pod.

2. After that stage and a quit, area 2 started from the level select is the street as it is in a game that never
   played the stage: the building's wall, as pictures, is the same pixels (the art and the map are put back). And area 0,
   after a quit from the stage's second part, is as in a fresh boot: its walls the same pixels, its fire and cry back.

3. The stage's scripted run, as the committed tests/console/snow_park.txt and snow_park_play.txt play it: Tora comes in,
   is beaten, and the game ends on the menu with the stage off. Run twice: the state and picture hashes are identical.

4. Tora's attacks: a turtle that stops attacking before Tora comes in is hurt by his swipe and by his ball of ice, and
   Tora and the ball falling on him are drawn.

5. Two players: the same stage with a second turtle (it comes in at the turtle choice with its attack button) is as
   playable: Tora comes in and takes hits, and the game ends on the menu. The camera is slower with two.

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
def our_pixels(picture, palette):
    """The fraction of a picture's pixels in one of the palette's colours, as the game shows them (5 bits a channel)"""
    shown = {tuple((v >> 3) << 3 | v >> 5 for v in colour) for colour in palette.values()}
    found = np.zeros(picture.shape[:2], dtype=bool)
    for colour in shown:
        found |= (picture == np.array(colour)).all(axis=2)
    return float(found.mean())


BALLOON_RGB = (123, 123, 214)    # a speech balloon's fill (the game's)
PARK_TRIGGERS = {1: 256, 2: 576, 3: 896}    # the Snow stage's waves' cameras
SHOGUN_PEN = 26623          # shogun_art_palette[8], his eyes' light yellow (RGB 255, 255, 206)
PARK_TRIGGERS = {1: 256, 2: 576, 3: 896}    # the Snow stage's waves' cameras
DOJO_TRIGGERS = {1: 160, 2: 480, 3: 800}

# the frames dumped, where both a run and its check need them
DOJO_LATER = [7250, 7400, 7550, 7700]    # (the Dojo's waves are bigger: in WIDE its apartment comes later)
SHOGUN_DUMPS = list(range(6820, 6900, 10)) + list(range(6900, 9301, 50))    # (64 dumps a run at most)
IDLE_DUMPS = sorted(set(range(7900, 9413, 36)) | {9400})    # (an idle turtle against Tora)
# a stage's two parts: its start (the turtles' cry), its walk, and the apartment's start (April's cry)
CORRIDOR_DUMPS = sorted({860, 880, 900, 920, 950, 1000} | set(range(1050, 7101, 150)) | set(range(6780, 7000, 30)))
FRESH_FRAME = 3900     # area 0 in play with its cry and fire, in fresh_first.actions' run
QUIT_FRAME = 9400      # the same moment after the stage and a quit, in corridor.actions' run
WIDE_BOSS_FRAME = 8500     # Tora is in, the turtle idle since 7000
BOSS_MUSIC = 100           # 0x64, the game's own for a boss


def run(headless, assets, source, work, name, actions, frames, dumps, script=None, hashes=False, wide=None,
        playtest=False):
    out = os.path.join(work, name)
    os.makedirs(out, exist_ok=True)
    cmd = [headless, "--assets", assets, "--actions", os.path.join(source, "tests", actions),
           "--script", script or os.path.join(source, "tests", "console", "skip_intro.txt"), "--frames", str(frames),
           "--video-dump"] + [str(n) for n in dumps] + ["--video-dir", out]
    if wide is not None:    # (WIDE 0..3: the picture's width)
        cmd += ["--wide", str(wide)]
    if hashes:    # (the state and the picture of every frame, to compare two runs)
        cmd += ["--hashes", os.path.join(out, "state.hashes"), "--video-hashes", os.path.join(out, "video.hashes")]
    env = {key: value for key, value in os.environ.items() if key != "TMNT_PLAYTEST"}    # (not the caller's own)
    if playtest:
        env["TMNT_PLAYTEST"] = "1"
    done = subprocess.run(cmd, capture_output=True, text=True, timeout=300, env=env)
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
    corridor = alone + every_30(1400, 7000, 1) + ["7000 release right1\n"]    # (into the apartment, then still)
    scripts = {
        "corridor": corridor,
        "idle": alone + every_30(1400, 7500, 1),    # (attacks only until the drill is landing)
        "corridor_dojo": alone + every_30(1400, 7600, 1) + ["7600 release right1\n"],
        "idle_dojo": alone + every_30(1400, 6750, 1),    # (attacks only until Shogun is about to come in)
        "pair_dojo": pair + every_30(1400, 14001, 2),    # (to just before the menu)
        "two": pair + every_30(1400, 10681, 2),    # (to just before the menu)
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
    play("corridor", "custom/corridor.actions", QUIT_FRAME + 10, CORRIDOR_DUMPS + [QUIT_FRAME], made["corridor"])
    play("corridor_wide", "custom/stage.actions", WIDE_BOSS_FRAME + 10, CORRIDOR_DUMPS + [WIDE_BOSS_FRAME],
         made["corridor"], wide=3)
    play("fresh_first", "custom/fresh_first.actions", FRESH_FRAME + 10, [FRESH_FRAME])
    play("two", "custom/stage.actions", 10910, [9000, 10900], made["two"])
    play("fight", "console/snow_park.txt", 10500, [8000, 10150, 10400], snow_play, True)
    play("fight2", "console/snow_park.txt", 10500, [8000], snow_play, True)
    play("idle", "custom/stage.actions", IDLE_DUMPS[-1] + 10, IDLE_DUMPS, made["idle"])
    play("dojo_fight", "console/dojo.txt", 11500, [8500, 11200, 11450], dojo_play, True)
    play("dojo_fight2", "console/dojo.txt", 11500, [8500], dojo_play, True)
    play("pair_dojo", "custom/dojo.actions", 14110, [8600, 14100], made["pair_dojo"])
    play("shogun", "custom/dojo.actions", SHOGUN_DUMPS[-1] + 10, SHOGUN_DUMPS, made["idle_dojo"])
    for wide, name in ((None, "dojo_corridor"), (3, "dojo_corridor_wide")):
        play(name, "custom/dojo.actions", 7710, CORRIDOR_DUMPS + DOJO_LATER, made["corridor_dojo"], wide=wide)
    runs["playtest"] = pool.submit(run, headless, assets, source, work, "playtest", "custom/stage.actions", 7110,
                                   CORRIDOR_DUMPS, made["corridor"], playtest=True)
    play("after", "custom/after_stage.actions", 3350, [3300])
    play("fresh", "custom/fresh.actions", 3350, [3300])
    play("dojo_after", "custom/dojo_after.actions", 3350, [3300])
    return runs


def main():
    headless, assets, source, work = sys.argv[1:5]
    if not os.path.isdir(assets):
        print("assets not extracted: skipped")
        sys.exit(SKIP)
    # the cores this process may use, which can be fewer than the machine's (Linux says; elsewhere the machine's)
    cores = len(os.sched_getaffinity(0)) if hasattr(os, "sched_getaffinity") else os.cpu_count() or 1
    with ThreadPoolExecutor(cores) as pool:
        check(start_runs(pool, headless, assets, source, work), work, source)


def check(runs, work, source):
    failures = []
    sys.path.insert(0, os.path.join(source, "tools"))
    sys.dont_write_bytecode = True    # (nothing written into the source's tools)
    from make_placeholder_art import DOJO, SNOW    # (the colours of the stages' blocks)

    def flames(picture):    # the fire's pixels along the bottom of the screen
        red, green, blue = (picture[190:224, :, n] for n in range(3))
        return int(((red >= 240) & (green >= 130) & (blue <= 200)).sum())

    def balloon(picture):
        return int((picture == np.array(BALLOON_RGB)).all(axis=2).sum())

    # each stage's two parts, in WIDE 0 and 3
    park = re.compile(r"area (\d+), .*(?:park|dojo) wave (\d) alive (\d+) camera (\d+) scene (\d+) strays (\d+) cried (\d+) idle (\d+) drill (-?\d+) screen (\d+)")
    for run_name, wide, name, custom_id, triggers in (("corridor", 0, "Snow stage", 101, PARK_TRIGGERS),
                                                      ("corridor_wide", 3, "Snow stage", 101, PARK_TRIGGERS),
                                                      ("dojo_corridor", 0, "Dojo", 102, DOJO_TRIGGERS),
                                                      ("dojo_corridor_wide", 3, "Dojo", 102, DOJO_TRIGGERS)):
        seen, pictures = runs[run_name].result()
        where = f"the {name} in WIDE {wide}"
        if f"custom stage {custom_id}" not in seen.get(1000, "") or "area 0" not in seen.get(1000, ""):
            failures.append(f"{where}: the menu did not start custom stage {custom_id} in area 0: " + seen.get(1000, "?"))
        held, apartment, problems = set(), 0, []
        for frame in CORRIDOR_DUMPS + (DOJO_LATER if custom_id == 102 else []):
            found = park.search(seen.get(frame, ""))
            if not found:
                problems.append(f"frame {frame}: no stage text: " + seen.get(frame, "?"))
                continue
            area, wave, alive, camera, scene, strays, cried, idle, drill, screen = (int(n) for n in found.groups())
            if scene == 3 or (frame == 1000 and scene != 4):
                problems.append(f"frame {frame}: scene {scene}: an intro or title card, not the play")
            if camera > 1056:
                problems.append(f"frame {frame}: the camera passed 1056: {camera}")
            # (the game's own scroll, layer B's x: the corridor ends at 1088, the apartment at 160, where it stops)
            if scene == 4 and screen > (1088 if area == 0 else 160):    # (scene 5 is the walk between them)
                problems.append(f"frame {frame}, area {area}: the screen scrolled past the area's end: {screen}")
            if custom_id == 102 and scene == 4 and drill != 0:
                problems.append(f"frame {frame}: a drill in the Dojo: {drill}")
            if scene == 4 and area == 1 and drill != 0 and screen != 160:
                problems.append(f"frame {frame}: the drill began with the screen at {screen}, not the apartment's end")
            if alive > 0:
                held.add(wave)
                if camera != triggers[wave]:
                    problems.append(f"frame {frame}: wave {wave} alive but the camera not held at {triggers[wave]}: {camera}")
            # (no April and nothing from the lists: seen before the first wave and in the apartment before the drill, when
            # no beaten enemy's pieces and none of the drill's are about)
            if ((area == 0 and wave == 0) or (area == 1 and drill == 0)) and strays != 0:
                problems.append(f"frame {frame}, area {area}: {strays} objects of the area's own are alive")
            if scene == 4 and cried != 1 and drill == 0:    # (scene 5, the walk into the apartment, resets it)
                problems.append(f"frame {frame}: the cries are not marked as said: {cried}")
            if idle > 1:
                problems.append(f"frame {frame}: the missiles' clock runs: {idle}")
            if wide == 0 and flames(pictures[frame]) > 500:    # (an attack's flash has a few such pixels)
                problems.append(f"frame {frame}: the fire is drawn ({flames(pictures[frame])} pixels)")
            if wide == 0 and balloon(pictures[frame]) > 500:    # (the cry's own picture: the game's count of them ends at 1 either way)
                problems.append(f"frame {frame}: someone's cry is on the screen")
            # (the background under the players' boxes is our blocks'; all black only between the two areas)
            drawn = our_pixels(pictures[frame][64:224], DOJO if custom_id == 102 else SNOW)
            if scene == 4 and drill == 0 and pictures[frame].any() and drawn < 0.7:
                problems.append(f"frame {frame}, area {area}: only {drawn:.0%} of the background is the stage's own")
            if area == 1:
                apartment += 1
                if camera != 1056:
                    problems.append(f"frame {frame}: in the apartment, but the corridor was left at camera {camera}")
        if held != {1, 2, 3}:
            problems.append(f"waves seen holding the camera: {sorted(held)}, expected 1, 2 and 3")
        if apartment == 0:
            problems.append("the apartment (area 1) was never reached")
        failures.extend(f"{where}, {problem}" for problem in problems[:6])

    # TMNT_PLAYTEST=1: each wave one enemy, the three still holding the camera, and the apartment reached
    short, _ = runs["playtest"].result()
    waves = [(int(f.group(1)), int(f.group(2)), int(f.group(3))) for f in
             (re.search(r"area (\d+), .*park wave (\d) alive (\d+) ", short.get(n, "")) for n in CORRIDOR_DUMPS) if f]
    if any(alive > 1 for _, _, alive in waves) or not any(area == 1 and wave == 3 for area, wave, _ in waves):
        failures.append(f"with TMNT_PLAYTEST=1: not one enemy a wave into the apartment: {waves[:12]}")

    quit_seen, quit_shown = runs["corridor"].result()
    first, first_shown = runs["fresh_first"].result()
    text = quit_seen.get(QUIT_FRAME, "")
    if "area 0" not in text or "custom stage" in text:
        failures.append("after a quit from the apartment: not area 0 with no stage on: " + text)
    walls = slice(48, 140)    # (the walls and doors: under the players' boxes, over everyone's heads)
    if np.abs(quit_shown[QUIT_FRAME][walls] - first_shown[FRESH_FRAME][walls]).max() != 0:
        failures.append("area 0 after the stage is not a fresh boot's picture: " + first.get(FRESH_FRAME, "?"))
    for name, picture in (("after the stage", quit_shown[QUIT_FRAME]), ("fresh", first_shown[FRESH_FRAME])):
        if flames(picture) < 3000 or balloon(picture) < 1000:
            failures.append(f"area 0 {name}: fire {flames(picture)} pixels and cry {balloon(picture)}, both expected back")

    after, shown = runs["after"].result()
    fresh, normal = runs["fresh"].result()
    for name, text in (("after the stage", after.get(3300, "")), ("fresh", fresh.get(3300, ""))):
        if "area 2" not in text or "custom stage" in text:
            failures.append(f"{name}: not the street, or the custom stage is still on: {text}")
    wall = (slice(40, 110), slice(0, 300))
    if np.abs(shown[3300][wall] - normal[3300][wall]).max() != 0:
        failures.append("area 2 after the stage is not the street's picture: the stage's art or map was left behind")

    # after a quit from HIGH-TECH DOJO, the level select's area is given back (two RIGHTs from the first area: area 2, the street, as fresh) and no stage is on
    gone, shown_dojo = runs["dojo_after"].result()
    if "area 2" not in gone.get(3300, "") or "custom stage" in gone.get(3300, ""):
        failures.append("after the Dojo and a quit: not area 2 with no stage on: " + gone.get(3300, "?"))
    if np.abs(shown_dojo[3300][wall] - normal[3300][wall]).max() != 0:
        failures.append("area 2 after the Dojo is not the street's picture")

    # Tora, out of the drill: in the apartment, the area held (the drill said to be arriving still), his music on and none
    # of the game's objects there (Rocksteady taken out, the drill's pod gone)
    def boss_in(where, text, hurt):
        found = park.search(text)
        health = re.search(r"tora health (\d+)", text)
        if "custom stage 101" not in text or not found or not health:
            failures.append(f"{where}: no Tora in the Snow stage: {text or '?'}")
            return
        area, scene, strays, drill = (int(found.group(n)) for n in (1, 5, 6, 9))
        if area != 1 or scene != 4 or drill != 1 or strays != 0 or f"music {BOSS_MUSIC}" not in text:
            failures.append(f"{where}: not Tora alone in the held apartment with the boss music: {text}")
        if hurt and int(health.group(1)) >= 48:
            failures.append(f"{where}: Tora takes no hits: {text}")

    # a swipe or a strike that lands takes a bar off the idle turtle (or its last, and it comes back with all ten)
    def takes_bars(who, seen, count):
        taken = []
        frames = sorted(seen)
        for before, after in zip(frames, frames[1:]):
            hits = [re.search(count + r" (\d+)", seen[n]) for n in (before, after)]
            bars = [re.search(r"bars (\d+)", seen[n]) for n in (before, after)]
            if all(hits) and all(bars) and int(hits[1].group(1)) > int(hits[0].group(1)):
                was, now = (int(b.group(1)) for b in bars)
                taken.append(now < was or (was <= 1 and now == 10))
        if not taken or not all(taken):
            failures.append(f"{who}'s {count.split()[-1]} takes no health: {taken.count(False)} of {len(taken)} hits seen")

    def on_menu(where, text):
        if "page menu" not in text or "custom stage" in text:
            failures.append(f"{where}: the boss's defeat did not end the game on the menu with the stage off: {text or '?'}")

    # Shogun, walking in from the right of the apartment (no drill): first seen past the screen's right edge (turtle screen
    # x 384 and up), coming left, unhurt until he is in; then against an idle turtle his modes go round idle, walk, strike,
    # charge (0-3), always inside the arena (128 to 384) and drawn (his art's pen 8, the eyes' light yellow), and his strike
    # and his charge each hurt the turtle at least once
    shogun = re.compile(r"shogun hit points (\d+) mode (\d) x (-?\d+), hurt by strike (\d+) charge (\d+)")
    boss, pics = runs["shogun"].result()
    mask = tuple(((SHOGUN_PEN >> shift) & 31) << 3 | ((SHOGUN_PEN >> shift) & 31) >> 2 for shift in (0, 5, 10))
    seen_modes, drawn, path, outside, last = set(), 0, [], [], None
    for frame in SHOGUN_DUMPS:
        found = shogun.search(boss.get(frame, ""))
        if not found:
            continue
        health, mode, x = (int(found.group(n)) for n in (1, 2, 3))
        last = found
        path.append(x)
        if x > 384 and health != 56:
            failures.append(f"Shogun was hurt before he was in, frame {frame}: {health} at {x}")
        if x <= 384:
            seen_modes.add(mode)
            if x < 128:
                outside.append((frame, x))
        if int((pics[frame] == np.array(mask)).all(axis=2).sum()) >= 20:
            drawn += 1
    in_at = next((n for n, x in enumerate(path) if x <= 384), len(path))
    if in_at == 0 or in_at == len(path) or path[:in_at] != sorted(path[:in_at], reverse=True) or max(path[in_at:]) > 384:
        failures.append(f"Shogun did not walk in from the right and stay in: x {path[:10]}")
    text = boss.get(SHOGUN_DUMPS[-1], "")
    if "custom stage 102" not in text or "area 1" not in text or "strays 0" not in text or "drill 0 " not in text \
            or f"music {BOSS_MUSIC}" not in text:
        failures.append("the Dojo's apartment with Shogun in: not Shogun alone, no drill, the boss music: " + text)
    if not {0, 1, 2, 3} <= seen_modes:
        failures.append(f"Shogun's modes seen: {sorted(seen_modes)}, expected idle, walk, strike, charge")
    if outside:
        failures.append(f"Shogun left the arena: {outside[:3]}")
    if drawn < 10:
        failures.append(f"Shogun is drawn in only {drawn} of {len(SHOGUN_DUMPS)} dumps")
    if not last or int(last.group(4)) < 1 or int(last.group(5)) < 1:
        failures.append("Shogun against an idle turtle: a strike and a charge that hurt: " + text)
    takes_bars("Shogun", boss, "hurt by strike")

    # the Dojo as committed (tests/console/dojo.txt and dojo_play.txt), twice: the same hashes; Shogun is in and hurt, and
    # his defeat ends the game on the menu
    def shogun_hurt(where, text):
        found = shogun.search(text)
        if "custom stage 102" not in text or "area 1" not in text or not found or int(found.group(1)) >= 56 \
                or int(found.group(3)) > 384:
            failures.append(f"{where}: Shogun not in, or not hurt: {text or '?'}")

    one, _ = runs["dojo_fight"].result()
    runs["dojo_fight2"].result()
    for kind in ("state", "video"):
        with open(os.path.join(work, "dojo_fight", kind + ".hashes"), "rb") as first, \
                open(os.path.join(work, "dojo_fight2", kind + ".hashes"), "rb") as second:
            if first.read() != second.read():
                failures.append(f"the Dojo fight: two runs of the same script have different {kind} hashes")
    shogun_hurt("the Dojo fight, frame 8500", one.get(8500, ""))
    on_menu("the Dojo fight, frame 11200", one.get(11200, ""))
    on_menu("the Dojo fight, frame 11450", one.get(11450, ""))    # (left alone, the menu goes on to the attract demo)
    duo, _ = runs["pair_dojo"].result()
    if "slots 1 0 -1 -1" not in duo.get(8600, ""):
        failures.append("two players: not both in the Dojo at frame 8600: " + duo.get(8600, "?"))
    shogun_hurt("two players, frame 8600", duo.get(8600, ""))
    on_menu("two players, frame 14100", duo.get(14100, ""))

    # the Snow stage's scripted run (tests/console/snow_park*.txt), twice: the same hashes
    fight, _ = runs["fight"].result()
    runs["fight2"].result()
    for kind in ("state", "video"):
        with open(os.path.join(work, "fight", kind + ".hashes"), "rb") as one, \
                open(os.path.join(work, "fight2", kind + ".hashes"), "rb") as two:
            if one.read() != two.read():
                failures.append(f"the Snow stage's run: two runs of the same script have different {kind} hashes")
    boss_in("the Snow stage's run, frame 8000", fight.get(8000, ""), True)
    on_menu("the Snow stage's run, frame 10150", fight.get(10150, ""))
    on_menu("the Snow stage's run, frame 10400", fight.get(10400, ""))
    wide_seen, _ = runs["corridor_wide"].result()
    boss_in(f"WIDE 3, frame {WIDE_BOSS_FRAME}", wide_seen.get(WIDE_BOSS_FRAME, ""), False)

    # Tora against an idle turtle, and drawn: his white, on the floor, where nothing else is white
    idle, idle_shown = runs["idle"].result()
    text = idle.get(9400, "")
    boss_in("an idle turtle, frame 9400", text, False)
    found = re.search(r"hurt by swipe (\d+) ball (\d+)", text)
    swipe, ball = (int(found.group(1)), int(found.group(2))) if found else (0, 0)
    if swipe < 1 or ball < 1:
        failures.append(f"Tora's attacks on an idle turtle by frame 9400: swipe {swipe}, ball {ball}: " + text)
    takes_bars("Tora", idle, "hurt by swipe")
    # the ball falling on him, well above his head (white where only the sky and the far skyline are)
    falls = [int((idle_shown[n][40:100] == 255).all(axis=2).sum()) for n in IDLE_DUMPS
             if (at := re.search(r"ice 1 at (\d+)", idle.get(n, ""))) and 80 <= int(at.group(1)) <= 140]
    if not falls or max(falls) < 200:
        failures.append(f"the falling ball of ice is not drawn ({max(falls, default=0)} white pixels in {len(falls)} dumps)")
    white = int((idle_shown[9400][120:224] == 255).all(axis=2).sum())
    if white < 300:
        failures.append(f"Tora is not drawn (frame 9400: {white} white pixels)")

    # the drill's end draws the landed pod and the apartment about it into our room; our map is drawn over them again
    wall = our_pixels(idle_shown[9400][70:135, 180:250], SNOW)
    if wall < 0.9:
        failures.append(f"after the drill, only {wall:.0%} of the pod's place is our room again")

    # two players: player 2 joins in the turtle choice (attack), both walk right and attack
    pair, _ = runs["two"].result()
    if "slots 1 0 -1 -1" not in pair.get(9000, ""):
        failures.append("two players: not both in the stage at frame 9000: " + pair.get(9000, "?"))
    boss_in("two players, frame 9000", pair.get(9000, ""), True)
    on_menu("two players, frame 10900", pair.get(10900, ""))

    for failure in failures:
        print("FAIL:", failure)
    if not failures:
        print("custom stage play OK")
    sys.exit(1 if failures else 0)


main()
