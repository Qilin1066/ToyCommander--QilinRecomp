package io.github.qilin1066.toy;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

// What the app decides without Android: the track files a disc sheet names, whether a file is a
// CHD, how many compilers a build runs at once and whether a copy fits. Plain Java, so its test
// (tools/player-kit/android/test) runs on a desktop JVM.
final class DiscSheets {
    private DiscSheets() {}

    // A sheet is a few kilobytes; anything far larger is another file named .cue or .gdi (the
    // desktop launcher refuses an oversized sheet as well).
    static final int MAX_SHEET_BYTES = 1 << 20;

    private static final Pattern CUE = Pattern.compile("^\\s*FILE\\s+(?:\"([^\"]+)\"|(\\S+))", Pattern.CASE_INSENSITIVE);
    private static final Pattern GDI = Pattern.compile("^\\s*\\d+\\s+\\d+\\s+\\d+\\s+\\d+\\s+(?:\"([^\"]+)\"|(\\S+))");

    static String text(InputStream sheet) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        for (int n; (n = sheet.read(buffer)) != -1;) {
            bytes.write(buffer, 0, n);
            if (bytes.size() > MAX_SHEET_BYTES) throw new IOException("The disc sheet is too large to be a GDI or CUE sheet.");
        }
        String text = new String(bytes.toByteArray(), StandardCharsets.UTF_8);
        // A sheet saved by Windows' Notepad starts with a byte-order mark, which hid its first FILE line.
        return text.startsWith("﻿") ? text.substring(1) : text;
    }

    // The track files a GDI or CUE sheet names, each once, in order.
    static List<String> tracks(InputStream sheet, boolean gdi) throws IOException {
        Set<String> names = new LinkedHashSet<>();
        boolean first = true;
        for (String line : text(sheet).split("\r\n|\r|\n")) {
            if (gdi && first) {  // the track count
                if (!line.isBlank()) first = false;
                continue;
            }
            Matcher m = (gdi ? GDI : CUE).matcher(line);
            if (!m.find()) continue;
            String name = m.group(1) != null ? m.group(1) : m.group(2);
            if (name.contains("/") || name.contains("\\") || name.equals("..") || name.equals("."))
                throw new IOException("The disc sheet names a track outside its folder: " + name);
            names.add(name);
        }
        if (names.isEmpty()) throw new IOException("The disc sheet names no track files.");
        return new ArrayList<>(names);
    }

    // A CHD starts with "MComprHD".
    static boolean isChd(byte[] head, int length) {
        if (length < 8) return false;
        return new String(head, 0, 8, StandardCharsets.US_ASCII).equals("MComprHD");
    }

    static boolean isSheet(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        return lower.endsWith(".gdi") || lower.endsWith(".cue");
    }

    // Compilers run at once: one per two cores (a phone's little cores add little), as many as
    // the memory holds at about 1.5 GB each (the largest lifted files at -O2), at most four.
    static int compileJobs(int cores, long memoryBytes) {
        long byMemory = memoryBytes / (1536L << 20);
        int jobs = (int) Math.min(Math.min(cores / 2, byMemory), 4);
        return Math.max(1, jobs);
    }

    // Null when `needed` bytes fit in `usable` with room to spare (64 MB for the build's own
    // files beside it); otherwise what to tell the player.
    static String spaceShortfall(long needed, long usable) {
        final long margin = 64L << 20;
        if (needed < 0 || usable < 0 || needed + margin <= usable) return null;
        return "The disc needs " + megabytes(needed + margin) + " MB free on this device; " + megabytes(usable)
            + " MB is free. Free some space and choose the disc again.";
    }

    static long megabytes(long bytes) { return (bytes + (1 << 20) - 1) >> 20; }

    // "123 MB copied", or "123 of 1,024 MB copied" where the size is known.
    static String copied(long bytes, long total) {
        return total > 0 ? String.format(Locale.ROOT, "%d of %d MB copied", bytes >> 20, megabytes(total))
                         : (bytes >> 20) + " MB copied";
    }

    // An exception as the player is told it: its message, or its kind where it has none.
    static String describe(Throwable e) {
        String text = e.getMessage();
        return text != null && !text.isBlank() ? text : e.toString();
    }
}
