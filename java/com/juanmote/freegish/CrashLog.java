package com.juanmote.freegish;

import android.content.Context;
import android.os.Build;
import android.util.Log;

import java.io.File;
import java.io.FileOutputStream;

/** Keeps the last run's log and a crash marker so problems can be shared from the device. */
final class CrashLog {
    private CrashLog() {}

    static File crashFile(Context c) { return new File(c.getFilesDir(), "crash.txt"); }
    static File runLog(Context c) { return new File(c.getFilesDir(), "last_run.log"); }

    static void install(final Context ctx) {
        final Context app = ctx.getApplicationContext();
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((t, e) -> {
            write(app, "Excepción Java en " + t.getName() + ":\n" + Log.getStackTraceString(e));
            if (prev != null) prev.uncaughtException(t, e);
        });
    }

    static void write(Context c, String text) {
        try {
            FileOutputStream o = new FileOutputStream(crashFile(c), true);
            o.write((text + "\n").getBytes("UTF-8"));
            o.close();
        } catch (Exception ignored) {
        }
    }

    static String header(Context c) {
        return "Gish " + c.getPackageName() + " | " + Build.MANUFACTURER + ' ' + Build.MODEL
                + " | Android " + Build.VERSION.RELEASE + " (API " + Build.VERSION.SDK_INT + ")\n\n";
    }

    /** Returns crash report text (crash info + tail of last run log) and clears it, or null. */
    static String takePending(Context c) {
        File cf = crashFile(c);
        if (!cf.exists()) return null;
        StringBuilder sb = new StringBuilder(header(c));
        sb.append(UnpackActivity.readSmall(cf)).append('\n');
        String log = UnpackActivity.readSmall(runLog(c));
        if (log.length() > 12000) log = log.substring(log.length() - 12000);
        sb.append("--- Registro ---\n").append(log);
        cf.delete();
        return sb.toString();
    }
}
