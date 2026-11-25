#!/bin/bash
export GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log2.txt 2>&1 & GP=$!
sleep 7; xdotool key Return; sleep 2; xdotool key Return; sleep 2; xdotool key Return; sleep 6
import -display :77 -window root /tmp/gbhost/g1.png
for i in 1 2 3 4 5 6; do xdotool key space; sleep 0.4; done; sleep 2
xdotool keydown Right; sleep 2.5; xdotool keyup Right
import -display :77 -window root /tmp/gbhost/g2.png
xdotool key Escape; sleep 1.5
import -display :77 -window root /tmp/gbhost/g3.png
kill $GP; sleep 1; kill $XP
