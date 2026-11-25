#!/bin/bash
export GISH_TEST_ASSETS=/tmp/gbhost/assets GISH_VPAD=1 GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
P=/tmp/gbhost/pad.cmd; : > $P
b(){ echo "$1 1" >> $P; sleep ${2:-0.2}; echo "$1 0" >> $P; sleep 0.45; }
shot(){ import -display :77 -window root -resize 640x360 /tmp/gbhost/x_$1.png; }
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log10.txt 2>&1 & GP=$!
sleep 8
b a; sleep 1; b a; sleep 1.5                 # Start -> player GISH -> story menu
for i in 1 2 3 4; do b dpdown; done; shot 1  # move to Custom Levels
b a; sleep 1; shot 2                         # custom menu (Play Campaign highlighted)
b a; sleep 1; shot 3                         # pack list
b a; sleep 1; shot 4                         # first pack -> campaign menu
b a; sleep 1.5; shot 5                       # new game -> difficulty?
b a; sleep 2; b a; sleep 5; shot 6           # into level
ps -p $GP >/dev/null && echo ALIVE
kill $GP; sleep 1; kill $XP
