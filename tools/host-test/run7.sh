#!/bin/bash
export GISH_VPAD=1 GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
P=/tmp/gbhost/pad.cmd; : > $P
b(){ echo "$1 1" >> $P; sleep ${2:-0.2}; echo "$1 0" >> $P; sleep 0.5; }
shot(){ import -display :77 -window root -resize 640x360 /tmp/gbhost/p_$1.png; }
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log7.txt 2>&1 & GP=$!
sleep 7
b a; sleep 1; b a; sleep 1; b a; sleep 1; shot 1   # Start -> player GISH -> New Game -> difficulty
b a; sleep 1.5; shot 2                             # pick difficulty -> pregame
b a; sleep 4                                       # Start level
b dpright 2.5; b a 0.3; sleep 0.5; shot 3          # move + jump
b start; sleep 1; shot 4                           # in-game menu
b b; sleep 1; b dpleft 1.5; shot 5                 # back to game, move left
ps -p $GP >/dev/null && echo ALIVE
kill $GP; sleep 1; kill $XP
