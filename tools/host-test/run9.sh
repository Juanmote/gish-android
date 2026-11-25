#!/bin/bash
export GISH_TEST_ASSETS=/tmp/gbhost/assets GISH_VPAD=1 GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
P=/tmp/gbhost/pad.cmd; : > $P
b(){ echo "$1 1" >> $P; sleep ${2:-0.2}; echo "$1 0" >> $P; sleep 0.5; }
shot(){ import -display :77 -window root -resize 640x360 /tmp/gbhost/o_$1.png; }
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log9.txt 2>&1 & GP=$!
sleep 8
b a; sleep 1; shot 1; b a; sleep 1; b a; sleep 1; b a; sleep 2; shot 2   # start, player, new game, difficulty -> story
for i in 1 2 3 4 5 6 7 8; do b a; sleep 0.6; done; sleep 1; shot 3        # story pages -> pregame
b a; sleep 5; shot 4                                                       # start level
b dpright 2.5; b a 0.3; sleep 0.3; shot 5
b start; sleep 1; shot 6
ps -p $GP >/dev/null && echo ALIVE
kill $GP; sleep 1; kill $XP
