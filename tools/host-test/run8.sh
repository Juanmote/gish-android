#!/bin/bash
export GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
Xvfb :77 -screen 0 1920x1080x24 >/dev/null 2>&1 & XP=$!
sleep 1; /tmp/gbhost/b/gish >/dev/null 2>&1 & GP=$!
sleep 7; import -display :77 -window root /tmp/gbhost/final_menu.png
kill $GP; sleep 1; kill $XP
