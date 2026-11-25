package com.juanmote.freegish;

import android.content.Context;
import android.os.Build;
import android.os.Bundle;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.os.VibratorManager;
import android.view.InputDevice;

import org.libsdl.app.SDLControllerManager;

import org.libsdl.app.SDLActivity;

/**
 * Free Gish / Gish for Android. Ported by Juanmote.
 * Game data is unpacked beforehand by UnpackActivity; this just runs the SDL2 engine.
 */
public class GishActivity extends SDLActivity {
    private static Vibrator vibrator;

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "openal", "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        CrashLog.install(this);
        super.onCreate(savedInstanceState);
        try {
            if (Build.VERSION.SDK_INT >= 31) {
                VibratorManager vm = (VibratorManager) getSystemService(Context.VIBRATOR_MANAGER_SERVICE);
                if (vm != null) vibrator = vm.getDefaultVibrator();
            } else {
                vibrator = (Vibrator) getSystemService(Context.VIBRATOR_SERVICE);
            }
        } catch (Throwable t) {
            vibrator = null;
        }
    }

    /** Called from the native code (android_extras.c): the device's own vibration motor. */
    @SuppressWarnings("deprecation")
    public static void vibrateDevice(int ms, int amplitude) {
        try {
            Vibrator v = vibrator;
            if (v == null || !v.hasVibrator() || ms <= 0) return;
            if (Build.VERSION.SDK_INT >= 26) {
                int a = Math.max(1, Math.min(255, amplitude));
                v.vibrate(VibrationEffect.createOneShot(ms, v.hasAmplitudeControl() ? a : VibrationEffect.DEFAULT_AMPLITUDE));
            } else {
                v.vibrate(ms);
            }
        } catch (Throwable t) {
            // no vibration available: ignore
        }
    }

    /**
     * Rumble of a gamepad (SDL2 cannot do it on Android). index = position of the pad
     * in SDL's list (the order of InputDevice ids), -1 = every gamepad.
     */
    @SuppressWarnings("deprecation")
    public static void vibrateGamepad(int index, int ms, int amplitude) {
        try {
            int n = 0;
            int a = Math.max(1, Math.min(255, amplitude));
            for (int id : InputDevice.getDeviceIds()) {
                if (!SDLControllerManager.isDeviceSDLJoystick(id)) continue;
                int mine = n++;
                if (index >= 0 && mine != index) continue;
                InputDevice dev = InputDevice.getDevice(id);
                if (dev == null) continue;
                if (Build.VERSION.SDK_INT >= 31) {
                    VibratorManager vm = dev.getVibratorManager();
                    int[] ids = vm.getVibratorIds();
                    for (int vid : ids) {
                        Vibrator v = vm.getVibrator(vid);
                        if (v != null && v.hasVibrator())
                            v.vibrate(VibrationEffect.createOneShot(ms, v.hasAmplitudeControl() ? a : VibrationEffect.DEFAULT_AMPLITUDE));
                    }
                } else {
                    Vibrator v = dev.getVibrator();
                    if (v != null && v.hasVibrator()) {
                        if (Build.VERSION.SDK_INT >= 26)
                            v.vibrate(VibrationEffect.createOneShot(ms, v.hasAmplitudeControl() ? a : VibrationEffect.DEFAULT_AMPLITUDE));
                        else
                            v.vibrate(ms);
                    }
                }
            }
        } catch (Throwable t) {
            // ignore
        }
    }
}
