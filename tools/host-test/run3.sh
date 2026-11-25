#!/bin/bash
export GISH_TEST_HOME=/tmp/gbhost/home DISPLAY=:77 SDL_VIDEO_X11_FORCE_EGL=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy LIBGL_GLES=libGLESv2.so.2 LIBGL_EGL=libEGL.so.1
k(){ xdotool keydown $1; sleep ${2:-0.15}; xdotool keyup $1; sleep 0.4; }
Xvfb :77 -screen 0 1280x720x24 >/dev/null 2>&1 & XP=$!
sleep 1
/tmp/gbhost/b/gish > /tmp/gbhost/log3.txt 2>&1 & GP=$!
sleep 7; k Return; sleep 1.5; k Return; sleep 1.5; k Return; sleep 1.5
k Down; k Return; sleep 8
import -display :77 -window root /tmp/gbhost/h1.png
k space; k space; k space; k space; k space; sleep 3
import -display :77 -window root /tmp/gbhost/h2.png
k Right 2.5; k space 0.3
import -display :77 -window root /tmp/gbhost/h3.png
k Escape; sleep 1
import -display :77 -window root /tmp/gbhost/h4.png
ps -p $GP >/dev/null && echo ALIVE
kill $GP; sleep 1; kill $XP
