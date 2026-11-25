#!/bin/bash
# Uso: NPADS=2 tools/host-test/run_steps.sh tools/host-test/steps/versus.steps  (capturas en /tmp/gbhost/s_*.png)
# Binario: cmake -S tools/host-test -B /tmp/gbhost/b && cmake --build /tmp/gbhost/b --target gish
# Assets: /tmp/gbhost/assets/datapacks/<pack> y freegish.bmp
export GISH_TEST_ASSETS=/tmp/gbhost/assets GISH_VPAD=${NPADS:-1} GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
P=/tmp/gbhost/pad.cmd; : > $P
b(){ echo "$1 1" >> $P; sleep ${2:-0.2}; echo "$1 0" >> $P; sleep 0.45; }
N=0; shot(){ N=$((N+1)); import -display :77 -window root -resize 640x360 /tmp/gbhost/s_$(printf %02d $N)_$1.png; }
rm -f /tmp/gbhost/s_*.png
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/logt2.txt 2>&1 & GP=$!
sleep 8
source "$1"
ps -p $GP >/dev/null && echo ALIVE
kill $GP; sleep 1; kill $XP
