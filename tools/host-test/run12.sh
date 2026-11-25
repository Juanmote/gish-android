#!/bin/bash
export GISH_TEST_ASSETS=/tmp/gbhost/assets GISH_VPAD=1 GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
P=/tmp/gbhost/pad.cmd; : > $P
b(){ echo "$1 1" >> $P; sleep ${2:-0.2}; echo "$1 0" >> $P; sleep 0.45; }
shot(){ import -display :77 -window root -resize 640x360 /tmp/gbhost/z_$1.png; }
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log12.txt 2>&1 & GP=$!
sleep 8
b a; sleep 1; b a; sleep 1.5
for i in 1 2 3 4; do b dpdown; done
b a; sleep 1; b dpdown; b a; sleep 1; shot 1   # Load Level list
b dpdown; b a; sleep 5; shot 2                 # second entry (Escape?)
ps -p $GP >/dev/null && echo ALIVE
kill $GP; sleep 1; kill $XP
