#!/bin/sh
# test/open.sh APP.apk: installed and opened on the running emulator, still up after 8 s, its screen
set -e
adb install -r "$1"
adb logcat -c
adb shell am start -W -n fm.jiant.smkrescue/.MainActivity
sleep 8
adb exec-out screencap -p > /tmp/open.png
adb logcat -d "*:E" > /tmp/open.log
if grep -A15 "FATAL EXCEPTION" /tmp/open.log; then exit 1; fi
adb shell pidof fm.jiant.smkrescue
