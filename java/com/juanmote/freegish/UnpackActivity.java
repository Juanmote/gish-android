package com.juanmote.freegish;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.net.Uri;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileInputStream;
import java.util.List;
import java.util.Locale;

/**
 * Launcher screen. In the full build the game data is read straight from the APK.
 * In the launcher build (no game data inside) it first asks for the player's own
 * Gish files (PC version) and copies them once (GameImport).
 * It also shows what happened if the game closed unexpectedly last time.
 * Ported by Juanmote.
 */
public class UnpackActivity extends Activity {
    private final Handler ui = new Handler(Looper.getMainLooper());
    private TextView label;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        CrashLog.install(this);

        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER);
        box.setBackgroundColor(Color.BLACK);
        label = new TextView(this);
        label.setTextColor(Color.WHITE);
        label.setTextSize(18);
        label.setGravity(Gravity.CENTER);
        label.setText("Gish");
        box.addView(label);
        setContentView(box);

        String report = CrashLog.takePending(this);
        String exit = lastAbnormalExit();
        if (exit != null) {
            report = (report == null ? CrashLog.header(this) : report + "\n") + exit;
        }
        if (report != null) {
            showReport(report);
        } else {
            cleanupThenLaunch();
        }
    }

    /** Reason Android recorded for the previous process death, if it was abnormal (API 30+). */
    private String lastAbnormalExit() {
        if (Build.VERSION.SDK_INT < 30) return null;
        try {
            ActivityManager am = (ActivityManager) getSystemService(ACTIVITY_SERVICE);
            List<ApplicationExitInfo> list = am.getHistoricalProcessExitReasons(null, 0, 1);
            if (list == null || list.isEmpty()) return null;
            ApplicationExitInfo e = list.get(0);
            SharedPreferences prefs = getSharedPreferences("launcher", MODE_PRIVATE);
            if (prefs.getLong("lastExitSeen", 0) >= e.getTimestamp()) return null;
            prefs.edit().putLong("lastExitSeen", e.getTimestamp()).apply();
            int r = e.getReason();
            boolean bad = r == ApplicationExitInfo.REASON_CRASH
                    || r == ApplicationExitInfo.REASON_CRASH_NATIVE
                    || r == ApplicationExitInfo.REASON_ANR
                    || r == ApplicationExitInfo.REASON_LOW_MEMORY
                    || r == ApplicationExitInfo.REASON_SIGNALED
                    || r == ApplicationExitInfo.REASON_INITIALIZATION_FAILURE
                    || r == ApplicationExitInfo.REASON_EXCESSIVE_RESOURCE_USAGE;
            if (!bad) return null;
            return "--- Motivo del cierre (Android) ---\n"
                    + "razón=" + r + " estado=" + e.getStatus()
                    + " importancia=" + e.getImportance()
                    + " memoria(PSS kB)=" + e.getPss() + " RSS kB=" + e.getRss() + "\n"
                    + "descripción: " + e.getDescription() + "\n";
        } catch (Throwable t) {
            return null;
        }
    }

    private void showReport(final String text) {
        new AlertDialog.Builder(this)
                .setTitle("Gish se cerró la última vez")
                .setMessage("Puedes enviar el registro para que lo revisen.")
                .setPositiveButton("Compartir registro", (d, w) -> {
                    Intent send = new Intent(Intent.ACTION_SEND);
                    send.setType("text/plain");
                    send.putExtra(Intent.EXTRA_SUBJECT, "Registro de Gish");
                    send.putExtra(Intent.EXTRA_TEXT, text);
                    startActivity(Intent.createChooser(send, "Compartir registro"));
                    cleanupThenLaunch();
                })
                .setNegativeButton("Continuar", (d, w) -> cleanupThenLaunch())
                .setCancelable(false)
                .show();
    }

    private void cleanupThenLaunch() {
        final File old = new File(getFilesDir(), "game");
        if (!old.exists()) {
            launchOrImport();
            return;
        }
        label.setText("Liberando espacio de la versión anterior…");
        new Thread(() -> {
            deleteTree(old);
            ui.post(this::launchOrImport);
        }, "cleanup").start();
    }

    private static void deleteTree(File f) {
        File[] kids = f.listFiles();
        if (kids != null) for (File k : kids) deleteTree(k);
        f.delete();
    }

    // ------------------------------------------------------------------ launcher build

    private static final int PICK_FOLDER = 1, PICK_ZIP = 2;
    private TextView status;
    private ProgressBar bar;
    private Button bFolder, bZip;
    private boolean busy;

    private static String tr(String en, String es, String pt, String it) {
        String l = Locale.getDefault().getLanguage();
        if (l.equals("es") || l.equals("ca") || l.equals("gl") || l.equals("eu")) return es;
        if (l.equals("pt")) return pt;
        if (l.equals("it")) return it;
        return en;
    }

    private void launchOrImport() {
        if (GameImport.bundled(this) || GameImport.imported(this)) {
            launchGame();
        } else {
            showImport();
        }
    }

    private Button button(String text) {
        Button b = new Button(this);
        b.setText(text);
        b.setAllCaps(false);
        b.setTextSize(17);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.topMargin = 18;
        b.setLayoutParams(lp);
        b.setMinWidth(560);
        return b;
    }

    private void showImport() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER_HORIZONTAL);
        box.setPadding(48, 36, 48, 36);
        box.setBackgroundColor(Color.BLACK);

        TextView title = new TextView(this);
        title.setText("Gish");
        title.setTextColor(Color.rgb(250, 210, 40));
        title.setTextSize(30);
        title.setGravity(Gravity.CENTER);
        box.addView(title);

        TextView info = new TextView(this);
        info.setTextColor(Color.WHITE);
        info.setTextSize(16);
        info.setGravity(Gravity.CENTER);
        info.setPadding(0, 16, 0, 8);
        info.setText(tr(
                "This app does not include the game. You need your own copy of Gish for PC (Steam, GOG...).\n"
                        + "Copy the game folder (the one with animation, level, music, sound, texture...) to this device, "
                        + "or a .zip of it, and choose it below. It is copied only once (about 200 MB).",
                "Esta app no incluye el juego. Necesitas tu propia copia de Gish para PC (Steam, GOG...).\n"
                        + "Copia la carpeta del juego (la que tiene animation, level, music, sound, texture...) a este dispositivo, "
                        + "o un .zip de ella, y elígela abajo. Solo se copia una vez (unos 200 MB).",
                "Este app não inclui o jogo. Precisas da tua própria cópia de Gish para PC (Steam, GOG...).\n"
                        + "Copia a pasta do jogo (a que tem animation, level, music, sound, texture...) para este dispositivo, "
                        + "ou um .zip dela, e escolhe-a abaixo. Só é copiada uma vez (cerca de 200 MB).",
                "Questa app non include il gioco. Ti serve la tua copia di Gish per PC (Steam, GOG...).\n"
                        + "Copia la cartella del gioco (quella con animation, level, music, sound, texture...) su questo dispositivo, "
                        + "o un .zip, e sceglila qui sotto. Viene copiata una sola volta (circa 200 MB)."));
        box.addView(info);

        bFolder = button(tr("Choose the game folder", "Elegir la carpeta del juego",
                "Escolher a pasta do jogo", "Scegli la cartella del gioco"));
        bFolder.setOnClickListener(v -> {
            if (busy) return;
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
            try {
                startActivityForResult(i, PICK_FOLDER);
            } catch (Exception e) {
                status.setText(e.toString());
            }
        });
        box.addView(bFolder);

        bZip = button(tr("Choose a .zip file", "Elegir un archivo .zip",
                "Escolher um ficheiro .zip", "Scegli un file .zip"));
        bZip.setOnClickListener(v -> {
            if (busy) return;
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("*/*");
            i.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {
                    "application/zip", "application/x-zip-compressed", "application/octet-stream" });
            try {
                startActivityForResult(i, PICK_ZIP);
            } catch (Exception e) {
                status.setText(e.toString());
            }
        });
        box.addView(bZip);

        bar = new ProgressBar(this);
        bar.setIndeterminate(true);
        bar.setVisibility(View.GONE);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.topMargin = 20;
        bar.setLayoutParams(lp);
        box.addView(bar);

        status = new TextView(this);
        status.setTextColor(Color.rgb(200, 200, 200));
        status.setTextSize(15);
        status.setGravity(Gravity.CENTER);
        status.setPadding(0, 16, 0, 0);
        box.addView(status);

        TextView credit = new TextView(this);
        credit.setText("Ported by Juanmote");
        credit.setTextColor(Color.rgb(120, 120, 120));
        credit.setTextSize(13);
        credit.setGravity(Gravity.CENTER);
        credit.setPadding(0, 24, 0, 0);
        box.addView(credit);

        ScrollView sv = new ScrollView(this);
        sv.setBackgroundColor(Color.BLACK);
        sv.setFillViewport(true);
        sv.addView(box);
        setContentView(sv);
        bFolder.requestFocus();
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null || data.getData() == null || status == null) return;
        final Uri uri = data.getData();
        final boolean folder = request == PICK_FOLDER;
        busy = true;
        bFolder.setEnabled(false);
        bZip.setEnabled(false);
        bar.setVisibility(View.VISIBLE);
        status.setText(tr("Copying the game files…", "Copiando los archivos del juego…",
                "A copiar os ficheiros do jogo…", "Copia dei file del gioco…"));
        new Thread(() -> {
            String error = null;
            try {
                GameImport.Progress p = (n, name) -> {
                    if (n % 25 == 0) ui.post(() -> status.setText(
                            tr("Copying… ", "Copiando… ", "A copiar… ", "Copia… ") + n + "  " + name));
                };
                if (folder) GameImport.fromTree(this, uri, p);
                else GameImport.fromZip(this, uri, p);
            } catch (Throwable t) {
                error = describe(t);
            }
            final String err = error;
            ui.post(() -> {
                busy = false;
                bar.setVisibility(View.GONE);
                bFolder.setEnabled(true);
                bZip.setEnabled(true);
                if (err == null && GameImport.imported(this)) {
                    status.setText(tr("Done!", "¡Listo!", "Pronto!", "Fatto!"));
                    ui.postDelayed(this::launchGame, 400);
                } else {
                    status.setText(err);
                    bFolder.requestFocus();
                }
            });
        }, "import").start();
    }

    private static String describe(Throwable t) {
        String m = String.valueOf(t.getMessage());
        if (m.equals("notfound"))
            return tr("No Gish files there. Choose the folder that has animation, level, music, sound and texture inside.",
                    "Ahí no están los archivos de Gish. Elige la carpeta que tiene dentro animation, level, music, sound y texture.",
                    "Os ficheiros de Gish não estão aí. Escolhe a pasta que tem animation, level, music, sound e texture.",
                    "Lì non ci sono i file di Gish. Scegli la cartella che contiene animation, level, music, sound e texture.");
        if (m.startsWith("missing:"))
            return tr("Incomplete copy of the game: the folder \"", "Copia del juego incompleta: falta la carpeta \"",
                    "Cópia do jogo incompleta: falta a pasta \"", "Copia del gioco incompleta: manca la cartella \"")
                    + m.substring(8) + "\".";
        if (m.equals("space"))
            return tr("Not enough free space (about 260 MB are needed).",
                    "No hay espacio libre suficiente (hacen falta unos 260 MB).",
                    "Não há espaço livre suficiente (são precisos cerca de 260 MB).",
                    "Spazio libero insufficiente (servono circa 260 MB).");
        return tr("Could not copy the files: ", "No se pudieron copiar los archivos: ",
                "Não foi possível copiar os ficheiros: ", "Impossibile copiare i file: ") + t;
    }

    private void launchGame() {
        Intent i = new Intent(this, GishActivity.class);
        i.addFlags(Intent.FLAG_ACTIVITY_NO_ANIMATION);
        startActivity(i);
        finish();
        overridePendingTransition(0, 0);
    }

    static String readSmall(File f) {
        try {
            byte[] b = new byte[(int) f.length()];
            FileInputStream in = new FileInputStream(f);
            int r = in.read(b);
            in.close();
            return new String(b, 0, Math.max(r, 0), "UTF-8");
        } catch (Exception e) {
            return "";
        }
    }
}
