package io.github.qilin1066.toy;

import android.content.ContentResolver;
import android.content.Context;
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

    // The track files a GDI or CUE sheet named `sheetName` names (DiscSheets): '/' between folders.
    static List<String> tracks(InputStream sheet, String sheetName) throws IOException { return DiscSheets.tracks(sheet, sheetName); }

    interface Progress {
        void accept(long copied, long total);
    }

    // Copies the folder's disc into target (a new directory) and returns the bytes copied.
    static long copyFolder(Context context, Uri tree, File target, Progress progress) throws IOException {
        ContentResolver resolver = context.getContentResolver();
        String root = DocumentsContract.getTreeDocumentId(tree);
        List<DocumentTree.Entry> top = DocumentTree.children(resolver, tree, root, true, true);
        List<DocumentTree.Entry> sheets = new ArrayList<>();
        for (DocumentTree.Entry entry : top) if (!entry.folder && isImage(entry.name)) sheets.add(entry);
        if (sheets.isEmpty())
            throw new IOException("The folder has no .gdi, .cue or .chd disc image.");
        java.util.Set<String> names = new java.util.HashSet<>();
        for (DocumentTree.Entry entry : sheets)
            if (!names.add(entry.name)) throw new IOException(DiscSheets.twice(entry.name));
        if (sheets.size() > 1)
            throw new IOException("The folder has more than one disc image. Choose a folder with only this game's files.");
        DocumentTree.Entry sheet = sheets.get(0);
        // Each entry copied, and where to: the sheet beside its tracks, a track in a subfolder in that subfolder.
        List<DocumentTree.Entry> copy = new ArrayList<>();
        List<String> destinations = new ArrayList<>();
        copy.add(sheet);
        destinations.add(sheet.name);
        String name = sheet.name.toLowerCase(Locale.ROOT);
        if (!name.endsWith(".chd")) {
            Map<String, List<DocumentTree.Entry>> folders = new HashMap<>();
            folders.put(root, top);
            try (InputStream in = open(resolver, tree, sheet)) {
                for (String track : tracks(in, sheet.name)) {
                    List<DocumentTree.Entry> entries = top;
                    StringBuilder destination = new StringBuilder();
                    String[] parts = track.split("/");
                    DocumentTree.Entry file = null;
                    for (int i = 0; i < parts.length; ++i) {
                        if (parts[i].isEmpty() || parts[i].equals(".")) continue;
                        boolean last = i == parts.length - 1;
                        List<DocumentTree.Entry> kind = new ArrayList<>();
                        for (DocumentTree.Entry entry : entries) if (entry.folder != last) kind.add(entry);
                        DocumentTree.Entry found = DiscSheets.match(kind, entry -> entry.name, parts[i], track);
                        if (found == null) throw new IOException(sheet.name + " needs " + track + ", which isn't in the folder.");
                        if (destination.length() > 0) destination.append('/');
                        destination.append(found.name);
                        if (last) {
                            file = found;
                        } else {
                            List<DocumentTree.Entry> inside = folders.get(found.id);
                            if (inside == null) {
                                inside = DocumentTree.children(resolver, tree, found.id, true, true);
                                folders.put(found.id, inside);
                            }
                            entries = inside;
                        }
                    }
                    if (file == null) throw new IOException(sheet.name + " needs " + track + ", which isn't in the folder.");
                    if (destinations.contains(destination.toString())) continue;
                    copy.add(file);
                    destinations.add(destination.toString());
                }
            }
        }
        long total = 0;
        for (DocumentTree.Entry entry : copy) total = entry.size < 0 || total < 0 ? -1 : total + entry.size;
        // Too little space said before the copy, not as "No space left on device" gigabytes into it.
        File parent = target.getAbsoluteFile().getParentFile();
        String shortfall = parent != null ? DiscSheets.spaceShortfall(total, DeviceBuild.freeSpace(context, parent)) : null;
        if (shortfall != null) throw new IOException(shortfall);
        if (parent != null && total > 0) DeviceBuild.makeRoom(context, parent, total);
        Files.createDirectory(target.toPath());
        byte[] buffer = new byte[1024 * 1024];
        long copied = 0;
        for (int i = 0; i < copy.size(); ++i) {
            DocumentTree.Entry entry = copy.get(i);
            File output = new File(target, destinations.get(i));
            File folder = output.getParentFile();
            if (folder != null) Files.createDirectories(folder.toPath());
            try (InputStream in = open(resolver, tree, entry);
                 OutputStream out = Files.newOutputStream(output.toPath(), StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE)) {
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
