#!/usr/bin/env bash
# Stick steering survives a recording: the left stick's axes round-trip.
#
# With pad_steer on, the hero's heading comes from the left stick's raw axes
# (SOURCES/STICKSTEER.CPP), not only from the four direction scancodes the stick also
# emits. The scancodes ride the key table like every other key; the axes have no
# scancode, so a recording carries them in a record of their own (REC_LSTICK, format 18).
# Before it did, a replay steered by whatever the replaying machine's stick said --
# centred, with no pad -- and the hero stood still where the session had walked him off.
#
# Three properties, because each catches what the others cannot:
#
#   The file carries the axes, from the poll the stick moved on. Read back offline.
#
#   A replay reproduces the session. With the axes missing, the replay's hero does not
#   walk and the per-tick digest disagrees within a few ticks, so this is the arm that
#   fails on the old format rather than one that merely runs.
#
#   The file beats a live stick. A replay run whose own left stick points elsewhere has
#   to reproduce the recording, not the room. It lets go early, so the polls after it
#   are the ones where the pad's presence can come from nowhere but the file.
#
# A diagonal push, so the heading is one no single direction scancode could name.
# Tier: medium
TESTNAME="record_stick_steer"
. "$(dirname "$0")/lib.sh"
precheck

# An exterior, where the heading is relative to the camera: island 6 cube 97.
SAVE="$REPO/tests/savegame/corpus/saves/steam_classic_2023/Wannies fragment.LBA"
[ -f "$SAVE" ] || skip "fixture missing: $SAVE"
case "$(ctl_headless --exec 'help stick' --tick 2 --exit 2>/dev/null)" in
*"stick [left]"*) ;;
*) skip "binary predates stick steering's \`stick left\`" ;;
esac
command -v python3 >/dev/null 2>&1 || skip "no python3 (needed to read a recording back)"

rec="$(user_dir)/steer.rec"

# Switched on by a run of its own, not by the recording's --exec: pad_steer is a cvar and
# is written back, so a recording run that switched it on would boot with it off and its
# replay with it on, and the two would disagree from tick 0.
ctl --fixed-dt 16 --load "$SAVE" --exec "pad_steer 1" --tick 2 --exit >/dev/null 2>&1 ||
    fail "could not switch stick steering on ($?)"

rm -f "$rec" "$rec".lba "$rec".end.lba
ctl --fixed-dt 16 --load "$SAVE" --record "$rec" \
    --exec "skipmodals 1" --exec-at 40 "stick left 17000 -17000 80" --tick 200 --exit \
    >/dev/null 2>&1 || fail "recording run exited non-zero ($?): hang or crash"
[ -s "$rec" ] || fail "no recording written to $rec"

# The push and the release, in that order: a pair that went in and never came out would
# hold the stick down for the rest of a replay.
moves="$(python3 "$REPO/scripts/dev/dump_recording.py" "$rec" lstick | grep '^lstick ')" ||
    fail "the recording carries no left-stick records at all"
case "$(printf '%s\n' "$moves" | head -1)" in
*"lsx 17000 lsy -17000") ;;
*) fail "first left-stick record is '$(printf '%s\n' "$moves" | head -1)'; want lsx 17000 lsy -17000" ;;
esac
case "$(printf '%s\n' "$moves" | tail -1)" in
*"lsx 0 lsy 0") ;;
*) fail "last left-stick record is '$(printf '%s\n' "$moves" | tail -1)'; want the stick centred" ;;
esac

# Reports through CHECKED rather than stdout, and is called directly rather than in a
# command substitution: `fail` ends the shell it runs in, which inside $( ) is only the
# subshell.
CHECKED=""
replay() { # replay <label> [extra replay args...]
    local label="$1" out summary
    shift
    out="$(ctl --fixed-dt 16 --load "$SAVE" --replay "$rec" --tick 300 "$@" --exit 2>&1)" ||
        fail "$label: replay run exited non-zero ($?): hang or crash"
    case "$out" in
    *"consistency failure"*)
        fail "$label: $(printf '%s\n' "$out" | grep -m1 'consistency failure')" ;;
    esac
    summary="$(printf '%s\n' "$out" | grep -m1 'replay ended')" ||
        fail "$label: replay printed no summary; it cannot be said to have matched"
    case "$summary" in
    *"first hash mismatch -1"*) ;;
    *) fail "$label: $summary" ;;
    esac
    CHECKED="$(printf '%s\n' "$summary" | sed -n 's/.*: \([0-9]*\) ticks checked.*/\1/p')"
    [ -n "$CHECKED" ] && [ "$CHECKED" -gt 100 ] ||
        fail "$label: only ${CHECKED:-0} ticks checked, so the oracle barely ran"
}

replay "steer"
replay "steer contested" --exec-at 40 "stick left -30000 12000 20"

pass "$(printf '%s\n' "$moves" | grep -c .) left-stick records, $CHECKED ticks matched each, and the file beat a live stick"
