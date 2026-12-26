package org.dukemp.port;

import android.content.ContentResolver;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.text.TextUtils;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Copies the files of the game from the folder of the user's own installation. Only data: programs and libraries of Windows stay there. */
final class GameFiles {
    /** Without these the game cannot run. db_p101.zipfs is not among them: only a game with patch 1.0.1 has it. */
    private static final String[] NEEDED = {
        "prism3d.ini", "sys/sys.ini", "duke/init.cfg", "duke/sys/sys.ini", "duke/base/config.cfg", "duke/base/db_cor.zipfs",
        "duke/base/db_e01.zipfs", "duke/base/db_e02.zipfs", "duke/base/db_e03.zipfs", "duke/base/db_e04.zipfs",
        "duke/base/db_e05.zipfs", "duke/base/db_e06.zipfs", "duke/base/db_e07.zipfs", "duke/base/db_e08.zipfs",
    };

    interface Progress {
        void at(long done, long total);
    }

    private static final class Item {
        Uri uri;
        String path;
        long size;
    }

    private final ContentResolver resolver;
    private final Uri tree;
    private final List<Item> items = new ArrayList<>();

    GameFiles(ContentResolver resolver, Uri tree) {
        this.resolver = resolver;
        this.tree = tree;
    }

    static List<String> missing(File folder) {
        List<String> names = new ArrayList<>();
        for (String name : NEEDED)
            if (new File(folder, name).length() == 0)
                names.add(name);
        return names;
    }

    private static boolean wanted(String path) {
        return path.equals("prism3d.ini") || path.equals("sys/sys.ini")
            || path.startsWith("duke/") && !path.endsWith(".dll") && !path.endsWith(".exe");
    }

    private void list(String folder, String path) throws IOException {
        String[] columns = { Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME, Document.COLUMN_MIME_TYPE, Document.COLUMN_SIZE };
        try (Cursor c = resolver.query(DocumentsContract.buildChildDocumentsUriUsingTree(tree, folder), columns, null, null, null)) {
            if (c == null)
                throw new IOException("The folder cannot be read.");
            while (c.moveToNext()) {
                // Lower case, because installations differ in it.
                String name = path + c.getString(1).toLowerCase(Locale.ROOT);
                if (c.getString(1).contains("/") || name.endsWith(".."))
                    continue;
                if (Document.MIME_TYPE_DIR.equals(c.getString(2))) {
                    if (name.equals("sys") || name.equals("duke") || name.startsWith("duke/"))
                        list(c.getString(0), name + "/");
                } else if (wanted(name)) {
                    Item i = new Item();
                    i.uri = DocumentsContract.buildDocumentUriUsingTree(tree, c.getString(0));
                    i.path = name;
                    i.size = c.getLong(3);
                    items.add(i);
                }
            }
        }
    }

    /** Copies everything beside target first, so that target is either complete or not there. The message of an exception is for the user. */
    void copyTo(File target, Progress progress) throws IOException {
        list(DocumentsContract.getTreeDocumentId(tree), "");
        List<String> names = new ArrayList<>();
        long total = 0, done = 0;
        for (Item i : items) {
            names.add(i.path);
            total += i.size;
        }
        List<String> absent = new ArrayList<>();
        for (String name : NEEDED)
            if (!names.contains(name))
                absent.add(name);
        if (absent.size() == NEEDED.length)
            throw new IOException("This is not the folder of the game. It is the one with the file prism3d.ini and the folder duke in it.");
        if (!absent.isEmpty())
            throw new IOException("Files of the game are missing in this folder: " + TextUtils.join(", ", absent));

        File part = new File(target.getPath() + ".part");
        delete(part);
        try {
            if (target.getParentFile().getUsableSpace() < total + (16 << 20))
                throw new IOException("Not enough free space: the game needs " + (total >> 20) + " MB.");
            byte[] buffer = new byte[1 << 18];
            for (Item i : items) {
                File file = new File(part, i.path);
                file.getParentFile().mkdirs();
                long size = 0;
                try (InputStream in = resolver.openInputStream(i.uri); OutputStream out = new FileOutputStream(file)) {
                    if (in == null)
                        throw new IOException("Cannot read " + i.path);
                    for (int n; (n = in.read(buffer)) > 0; size += n) {
                        out.write(buffer, 0, n);
                        progress.at(done + size, total);
                    }
                }
                if (size != i.size)
                    throw new IOException("Only a part of " + i.path + " could be read.");
                done += size;
            }
            delete(target);
            if (!part.renameTo(target))
                throw new IOException("Cannot make the folder " + target);
        } finally {
            delete(part);
        }
    }

    private static void delete(File f) {
        File[] children = f.listFiles();
        if (children != null)
            for (File c : children)
                delete(c);
        f.delete();
    }
}
