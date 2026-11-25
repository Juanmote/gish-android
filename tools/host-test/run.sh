#!/bin/bash
export GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy
export ASAN_OPTIONS=detect_leaks=0 LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 &
XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log.txt 2>&1 &
GP=$!
sleep 8
import -display :77 -window root /tmp/gbhost/shot1.png
# press Enter on the menu (start)
xdotool key Return; sleep 3
import -display :77 -window root /tmp/gbhost/shot2.png
xdotool key Return; sleep 3
import -display :77 -window root /tmp/gbhost/shot3.png
kill $GP 2>/dev/null; sleep 1; kill $XP
