package com.juanmote.freegish;

import android.content.ContentResolver;
import android.content.Context;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * Launcher build: copies the player's own Gish files (PC version: Steam, GOG...)
 * into the app's private storage, as the "original" datapack the engine expects.
 * Accepts the game folder (Storage Access Framework) or a .zip of it.
 * Ported by Juanmote. GPLv2.
 */
final class GameImport {
    /** Folders of the PC version that the engine reads. */
    static final Set<String> NEEDED = new HashSet<>(Arrays.asList(
            "animation", "data", "level", "music", "player", "sound", "texture",
            "tile01", "tile02", "tile03", "tile04", "tile05", "tile06", "tile07"));
    /** Folders that must be there for the copy to count as the full game. */
    static final String[] REQUIRED = { "animation", "level", "music", "sound", "texture",
            "tile01", "tile07" };
    static final long NEEDED_SPACE = 260L * 1024 * 1024;

    interface Progress {
        void update(int files, String name);
    }

    static File datapacks(Context c) {
        return new File(c.getFilesDir(), "datapacks");
    }

    static File target(Context c) {
        return new File(datapacks(c), "original");
    }

    static File marker(Context c) {
        return new File(target(c), ".imported");
    }

    /** True when this APK already carries the game data (the full, personal build). */
    static boolean bundled(Context c) {
        try {
            String[] l = c.getAssets().list("datapacks/original");
            return l != null && l.length > 0;
        } catch (IOException e) {
            return false;
        }
    }

    static boolean imported(Context c) {
        return marker(c).exists() && new File(target(c), "level").isDirectory();
    }

    // ------------------------------------------------------------------ folder (SAF tree)

    static void fromTree(Context c, Uri tree, Progress p) throws IOException {
        ContentResolver cr = c.getContentResolver();
        String rootId = DocumentsContract.getTreeDocumentId(tree);
        String gameId = findGameRoot(cr, tree, rootId, 0);
        if (gameId == null) throw new IOException("notfound");
        File tmp = beginTarget(c);
        int[] count = { 0 };
        for (String[] child : list(cr, tree, gameId)) {
            String name = child[1].toLowerCase(Locale.ROOT);
            if (isDir(child[2]) && NEEDED.contains(name)) {
                copyTree(cr, tree, child[0], new File(tmp, name), p, count);
            }
        }
        finishTarget(c, tmp);
    }

    /** The folder that holds texture/ and level/ (the picked one or one up to 3 levels below). */
    private static String findGameRoot(ContentResolver cr, Uri tree, String id, int depth) {
        List<String[]> kids = list(cr, tree, id);
        boolean tex = false, lvl = false;
        for (String[] k : kids) {
            if (!isDir(k[2])) continue;
            String n = k[1].toLowerCase(Locale.ROOT);
            if (n.equals("texture")) tex = true;
            if (n.equals("level")) lvl = true;
        }
        if (tex && lvl) return id;
        if (depth >= 3) return null;
        for (String[] k : kids) {
            if (!isDir(k[2])) continue;
            String r = findGameRoot(cr, tree, k[0], depth + 1);
            if (r != null) return r;
        }
        return null;
    }

    private static void copyTree(ContentResolver cr, Uri tree, String id, File dst,
                                 Progress p, int[] count) throws IOException {
        if (!dst.isDirectory() && !dst.mkdirs()) throw new IOException("mkdir " + dst);
        for (String[] k : list(cr, tree, id)) {
            if (isDir(k[2])) {
                copyTree(cr, tree, k[0], new File(dst, k[1]), p, count);
            } else {
                Uri doc = DocumentsContract.buildDocumentUriUsingTree(tree, k[0]);
                InputStream in = cr.openInputStream(doc);
                if (in == null) throw new IOException("open " + k[1]);
                try {
                    copy(in, new File(dst, k[1]));
                } finally {
                    in.close();
                }
                p.update(++count[0], k[1]);
            }
        }
    }

    private static boolean isDir(String mime) {
        return DocumentsContract.Document.MIME_TYPE_DIR.equals(mime);
    }

    /** Children of a document: { id, name, mime }. */
    private static List<String[]> list(ContentResolver cr, Uri tree, String id) {
        List<String[]> out = new ArrayList<>();
        Uri kids = DocumentsContract.buildChildDocumentsUriUsingTree(tree, id);
        Cursor q = null;
        try {
            q = cr.query(kids, new String[] {
                    DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                    DocumentsContract.Document.COLUMN_DISPLAY_NAME,
                    DocumentsContract.Document.COLUMN_MIME_TYPE }, null, null, null);
            while (q != null && q.moveToNext()) {
                out.add(new String[] { q.getString(0), q.getString(1), q.getString(2) });
            }
        } catch (Exception e) {
            // unreadable folder: skip it
        } finally {
            if (q != null) q.close();
        }
        return out;
    }

    // ------------------------------------------------------------------ .zip

    static void fromZip(Context c, Uri zip, Progress p) throws IOException {
        InputStream raw = c.getContentResolver().openInputStream(zip);
        if (raw == null) throw new IOException("open zip");
        File tmp = beginTarget(c);
        int count = 0;
        ZipInputStream z = new ZipInputStream(raw);
        try {
            ZipEntry e;
            while ((e = z.getNextEntry()) != null) {
                if (e.isDirectory()) continue;
                String[] parts = e.getName().replace('\\', '/').split("/");
                int i;
                for (i = 0; i < parts.length - 1; i++) {
                    if (NEEDED.contains(parts[i].toLowerCase(Locale.ROOT))) break;
                }
                if (i >= parts.length - 1) continue; // not part of the game data
                File f = new File(tmp, parts[i].toLowerCase(Locale.ROOT));
                boolean bad = false;
                for (int j = i + 1; j < parts.length; j++) {
                    if (parts[j].isEmpty() || parts[j].equals(".") || parts[j].equals("..")) bad = true;
                    f = new File(f, parts[j]);
                }
                if (bad) continue;
                File dir = f.getParentFile();
                if (dir != null && !dir.isDirectory() && !dir.mkdirs()) throw new IOException("mkdir " + dir);
                copy(z, f);
                p.update(++count, parts[parts.length - 1]);
            }
        } finally {
            z.close();
        }
        finishTarget(c, tmp);
    }

    // ------------------------------------------------------------------ common

    private static File beginTarget(Context c) throws IOException {
        File dp = datapacks(c);
        if (!dp.isDirectory() && !dp.mkdirs()) throw new IOException("mkdir " + dp);
        if (dp.getUsableSpace() < NEEDED_SPACE) throw new IOException("space");
        File tmp = new File(dp, "original.tmp");
        deleteTree(tmp);
        if (!tmp.mkdirs()) throw new IOException("mkdir " + tmp);
        return tmp;
    }

    private static void finishTarget(Context c, File tmp) throws IOException {
        for (String r : REQUIRED) {
            File d = new File(tmp, r);
            String[] l = d.list();
            if (l == null || l.length == 0) {
                deleteTree(tmp);
                throw new IOException("missing:" + r);
            }
        }
        renameLevels(new File(tmp, "level"));
        File dst = target(c);
        deleteTree(dst);
        if (!tmp.renameTo(dst)) throw new IOException("rename");
        new FileOutputStream(marker(c)).close();
    }

    /** Same as tools/rename-levels.sh: the versus levels get the names the engine expects. */
    static void renameLevels(File dir) {
        mv(dir, "racing.lvl", "2racing1.lvl");
        String[][] two = { { "bathhouse", "sumo" }, { "field", "football" }, { "amber", "greed" },
                { "fight", "duel" }, { "colvs", "collection" }, { "dragster", "dragster" } };
        for (String[] x : two)
            for (String n : new String[] { "", "2", "3", "4" })
                mv(dir, x[0] + n + ".lvl", "2" + x[1] + (n.isEmpty() ? "1" : n) + ".lvl");
        String[][] four = { { "bath", "sumo" }, { "field", "football" } };
        for (String[] x : four)
            for (String n : new String[] { "", "2" })
                mv(dir, "4" + x[0] + n + ".lvl", "4" + x[1] + (n.isEmpty() ? "1" : n) + ".lvl");
    }

    /** Case-insensitive rename inside one folder (only when the source exists). */
    private static void mv(File dir, String from, String to) {
        String[] l = dir.list();
        if (l == null) return;
        for (String n : l) {
            if (n.equalsIgnoreCase(from)) {
                File dst = new File(dir, to);
                if (!dst.exists()) new File(dir, n).renameTo(dst);
                return;
            }
        }
    }

    private static void copy(InputStream in, File dst) throws IOException {
        byte[] buf = new byte[1 << 16];
        OutputStream out = new FileOutputStream(dst);
        try {
            int n;
            while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
        } finally {
            out.close();
        }
    }

    static void deleteTree(File f) {
        File[] kids = f.listFiles();
        if (kids != null) for (File k : kids) deleteTree(k);
        f.delete();
    }

    private GameImport() {}
}
