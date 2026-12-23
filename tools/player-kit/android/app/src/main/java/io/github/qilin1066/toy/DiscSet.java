package io.github.qilin1066.toy;

import android.content.ContentResolver;
import android.net.Uri;
import android.provider.DocumentsContract;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.InterruptedIOException;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

// A disc image the player chose: one CHD file, or a folder holding one GDI or CUE sheet with its
// track files, which are copied and nothing else in the folder.
final class DiscSet {
    private DiscSet() {}

    static final String[] SHEETS = { ".gdi", ".cue", ".chd" };

    static boolean isImage(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        for (String extension : SHEETS) if (lower.endsWith(extension)) return true;
        return false;
    }

    // The disc in an imported folder: its one .gdi, .cue or .chd.
    static File image(File folder) {
        File[] files = folder.listFiles();
        if (files == null) return new File(folder, "missing");
        for (String extension : SHEETS)
            for (File file : files)
                if (file.isFile() && file.getName().toLowerCase(Locale.ROOT).endsWith(extension)) return file;
        return new File(folder, "missing");
    }

    // The track files a GDI or CUE sheet names (DiscSheets).
    static List<String> tracks(InputStream sheet, boolean gdi) throws IOException { return DiscSheets.tracks(sheet, gdi); }

    interface Progress {
        void accept(long copied, long total);
    }

    // Copies the folder's disc into target (a new directory) and returns the bytes copied.
    static long copyFolder(ContentResolver resolver, Uri tree, File target, Progress progress) throws IOException {
        String root = DocumentsContract.getTreeDocumentId(tree);
        Map<String, DocumentTree.Entry> files = new HashMap<>();
        Map<String, DocumentTree.Entry> lower = new HashMap<>();
        java.util.Set<String> twice = new java.util.HashSet<>();
        for (DocumentTree.Entry entry : DocumentTree.children(resolver, tree, root, true, true))
            if (!entry.folder) {
                if (files.put(entry.name, entry) != null) twice.add(entry.name);
                lower.put(entry.name.toLowerCase(Locale.ROOT), entry);
            }
        List<DocumentTree.Entry> sheets = new ArrayList<>();
        for (DocumentTree.Entry entry : files.values()) if (isImage(entry.name)) sheets.add(entry);
        if (sheets.isEmpty())
            throw new IOException("The folder has no .gdi, .cue or .chd disc image.");
        for (DocumentTree.Entry entry : sheets)
            if (twice.contains(entry.name))
                throw new IOException("The folder has two files named " + entry.name + ". Choose a folder with only this game's files.");
        if (sheets.size() > 1)
            throw new IOException("The folder has more than one disc image. Choose a folder with only this game's files.");
        DocumentTree.Entry sheet = sheets.get(0);
        List<DocumentTree.Entry> copy = new ArrayList<>();
        copy.add(sheet);
        String name = sheet.name.toLowerCase(Locale.ROOT);
        if (!name.endsWith(".chd")) {
            try (InputStream in = open(resolver, tree, sheet)) {
                for (String track : tracks(in, name.endsWith(".gdi"))) {
                    DocumentTree.Entry file = files.containsKey(track) ? files.get(track) : lower.get(track.toLowerCase(Locale.ROOT));
                    if (file == null) throw new IOException(sheet.name + " needs " + track + ", which isn't in the folder.");
                    if (twice.contains(file.name))
                        throw new IOException("The folder has two files named " + file.name + ". Choose a folder with only this game's files.");
                    copy.add(file);
                }
            }
        }
        long total = 0;
        for (DocumentTree.Entry entry : copy) total = entry.size < 0 || total < 0 ? -1 : total + entry.size;
        // Too little space said before the copy, not as "No space left on device" gigabytes into it.
        File parent = target.getAbsoluteFile().getParentFile();
        String shortfall = parent != null ? DiscSheets.spaceShortfall(total, parent.getUsableSpace()) : null;
        if (shortfall != null) throw new IOException(shortfall);
        Files.createDirectory(target.toPath());
        byte[] buffer = new byte[1024 * 1024];
        long copied = 0;
        for (DocumentTree.Entry entry : copy) {
            try (InputStream in = open(resolver, tree, entry);
                 OutputStream out = Files.newOutputStream(new File(target, entry.name).toPath(),
                     StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE)) {
                for (int n; (n = in.read(buffer)) != -1;) {
                    if (Thread.interrupted()) throw new InterruptedIOException("Stopped.");
                    out.write(buffer, 0, n);
                    long before = copied / (8 << 20);
                    copied += n;
                    if (copied / (8 << 20) != before) progress.accept(copied, total);
                }
            }
        }
        return copied;
    }

    private static InputStream open(ContentResolver resolver, Uri tree, DocumentTree.Entry entry) throws IOException {
        InputStream in = resolver.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, entry.id));
        if (in == null) throw new IOException("Cannot open " + entry.name + ".");
        return in;
    }
}
