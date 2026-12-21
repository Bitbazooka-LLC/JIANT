#!/bin/sh
# test/run.sh LOADER OLD_PRO.fwsc NEW_PRO.fwsc NEW_PRO_MIDI.fwsc NEW_ELITE.fwsc OLD_ELITE.fwsc [FM1.fwsc]
set -e
D="$(cd "$(dirname "$0")/.." && pwd)"; O="${TMPDIR:-/tmp}/smk-rescue-test"; J="$D/app/src/main/java/fm/jiant/smkrescue"
rm -rf "$O"; mkdir -p "$O"
javac -encoding UTF-8 -d "$O" "$J/JlUboot.java" "$J/Smk.java" "$D/test/SmkRescueTest.java"
java -cp "$O" fm.jiant.smkrescue.SmkRescueTest "$@"
