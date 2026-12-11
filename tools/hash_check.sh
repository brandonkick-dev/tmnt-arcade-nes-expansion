#!/usr/bin/env bash
# State and picture hashes of the headless games, to show that a change left them as they were.
#
#   tools/hash_check.sh record    write the baseline
#   tools/hash_check.sh check     compare with the baseline; non-zero on any difference
#
# arcade:  tmnt_game_headless over every tests/controls/*.txt, to each script's "end"
# console: tmnt_console_headless over the menu runs of tests/console/ (custom stages off)
#
# Needs the binaries built, and assets extracted from your own tmnt.zip:
#   python3 tools/extract_assets.py rom --out build/assets
# TMNT_ASSETS (default build/assets), TMNT_BASELINE (default ../tmnt-aidlc-ops/baseline), JOBS (default nproc).
set -euo pipefail
cd "$(dirname "$0")/.."

mode=${1:-}
[[ $mode == record || $mode == check ]] || { echo "usage: $0 record|check" >&2; exit 2; }

export ASSETS=${TMNT_ASSETS:-build/assets}
export OUT=build/hashes
BASELINE=${TMNT_BASELINE:-../tmnt-aidlc-ops/baseline}
JOBS=${JOBS:-$(nproc)}

[[ -f $ASSETS/data/layout.txt || -f $ASSETS ]] || { echo "error: no assets at $ASSETS" >&2; exit 2; }
for bin in build/bin/tmnt_game_headless build/bin/tmnt_console_headless; do
	[[ -x $bin ]] || { echo "error: $bin is not built" >&2; exit 2; }
done
if [[ $mode == check ]]; then
	for set in arcade console; do
		[[ -s $BASELINE/$set.sha256 ]] || { echo "error: no baseline $BASELINE/$set.sha256" >&2; exit 2; }
	done
fi

rm -rf "$OUT"
mkdir -p "$OUT/arcade" "$OUT/console"

# set name binary [arguments...]
run_one() {
	local set=$1 name=$2 bin=$3
	shift 3
	local base=$OUT/$set/$name
	if ! "$bin" --assets "$ASSETS" "$@" --hashes "$base.state" --video-hashes "$base.video" >"$base.log" 2>&1 \
		|| [[ ! -s $base.state || ! -s $base.video ]]; then
		echo "error: run $set/$name failed, see $base.log" >&2
		return 1
	fi
}
export -f run_one

jobs_list() {
	local script
	for script in tests/controls/*.txt; do
		echo "arcade $(basename "$script" .txt) build/bin/tmnt_game_headless --script $script"
	done
	# name:frames, as each actions file's header says (2400 is skip_intro.txt's end)
	local entry name frames
	for entry in arcade_donatello:2400 boss_rush:2400 boss_rush_no_continues:9500 boss_rush_raphael:2400 \
		konami_code:2400 options:2400 ronin:2400 splinter_way:34000 two_players:2400; do
		name=${entry%:*}
		frames=${entry#*:}
		echo "console $name build/bin/tmnt_console_headless --actions tests/console/$name.txt" \
			"--script tests/console/skip_intro.txt --frames $frames"
	done
}

jobs_list | xargs -P "$JOBS" -I{} bash -c 'run_one {}'

status=0
for set in arcade console; do
	(cd "$OUT/$set" && LC_ALL=C sha256sum -- *.state *.video) >"$OUT/$set.sha256"
	if [[ $mode == record ]]; then
		mkdir -p "$BASELINE"
		cp "$OUT/$set.sha256" "$BASELINE/$set.sha256"
		echo "$set: recorded $(wc -l <"$BASELINE/$set.sha256") hashes in $BASELINE/$set.sha256"
	elif diff "$BASELINE/$set.sha256" "$OUT/$set.sha256" >"$OUT/$set.diff"; then
		echo "$set: all $(wc -l <"$OUT/$set.sha256") hashes identical"
	else
		echo "$set: DIFFERENT" >&2
		cat "$OUT/$set.diff" >&2
		status=1
	fi
done
exit $status
