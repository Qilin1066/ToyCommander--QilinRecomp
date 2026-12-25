package io.github.qilin1066.toy;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.math.BigInteger;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;
import java.util.function.Function;

// What the app decides without Android: the track files a disc sheet names, whether a file is a
// CHD, how many compilers a build runs at once and whether a copy fits. Plain Java, so its test
// (tools/player-kit/android/test) runs on a desktop JVM.
final class DiscSheets {
    private DiscSheets() {}

    // A sheet is a few kilobytes; anything far larger is another file named .cue or .gdi (the
    // desktop launcher refuses an oversized sheet as well).
    static final int MAX_SHEET_BYTES = 1 << 20;

    // ---- The track sheet, read as the launcher and the recompiler read it ----
    // Rule for rule the shared reading (tools/player-kit/launcher/disc_sheet.hpp, whose comment
    // states the rules), on the sheet's bytes: names are kept a byte a char (ISO-8859-1) until a
    // copy needs them as file names. Both are held to disc_sheet_vectors.txt (DiscSheetsTest).

    static final class Track {
        int number, line, sectorBytes = 2352;
        String file, fileType = "", mode;
        boolean audio, sharesFile, highDensity;
        long start, offset;           // a .gdi's start sector and byte offset
        Long pregap, postgap;         // a .cue's PREGAP and POSTGAP, in sectors
        final List<long[]> indexes = new ArrayList<>();  // a .cue's INDEX number and position
    }

    static final class Sheet {
        final List<Track> tracks = new ArrayList<>();
        final List<String> files = new ArrayList<>();  // each once, in order (a byte a char)
        boolean areaMarked;
    }

    static final int MAX_TRACKS = 99;
    static final long MAX_GAP_SECTORS = 600000;
    static final String NOT_UTF8 = "the disc's sheet names a track file in a text that isn't UTF-8: open the .cue or .gdi in a "
        + "text editor and save it as UTF-8 (or rename the track files and the names in it to plain letters)";
    private static final String[][] CUE_MODES = {
        { "AUDIO", "2352", "audio" }, { "CDG", "2448", "audio" }, { "MODE1/2048", "2048", "" }, { "MODE1/2352", "2352", "" },
        { "MODE2/2048", "2048", "" }, { "MODE2/2324", "2324", "" }, { "MODE2/2336", "2336", "" }, { "MODE2/2352", "2352", "" },
        { "CDI/2336", "2336", "" }, { "CDI/2352", "2352", "" },
    };
    private static final List<String> CUE_FILE_TYPES = List.of("BINARY", "MOTOROLA", "WAVE", "AIFF", "MP3");
    private static final List<String> CUE_DESCRIPTIVE = List.of("CATALOG", "CDTEXTFILE", "FLAGS", "ISRC", "PERFORMER", "SONGWRITER", "TITLE");
    private static final BigInteger UINT32 = BigInteger.valueOf(0xFFFFFFFFL), UINT64 = BigInteger.ONE.shiftLeft(64).subtract(BigInteger.ONE);

    private static final class SheetException extends IOException {
        private static final long serialVersionUID = 1L;
        SheetException(int line, String message) { super("line " + line + ": " + message); }
        SheetException(String message) { super(message); }
    }

    private static boolean blank(char c) { return c == ' ' || c == '\t'; }

    private static String trim(String s) {
        int a = 0, b = s.length();
        while (a < b && blank(s.charAt(a))) ++a;
        while (b > a && blank(s.charAt(b - 1))) --b;
        return s.substring(a, b);
    }

    private static int firstBlank(String s, int from) {
        for (int i = from; i < s.length(); ++i) if (blank(s.charAt(i))) return i;
        return -1;
    }

    private static String upper(String s) {
        StringBuilder out = new StringBuilder(s.length());
        for (int i = 0; i < s.length(); ++i) {
            char c = s.charAt(i);
            out.append(c >= 'a' && c <= 'z' ? (char) (c - 'a' + 'A') : c);
        }
        return out.toString();
    }

    private static String collapse(String s) {
        StringBuilder out = new StringBuilder();
        for (String word : trim(s).split("[ \t]+")) {
            if (word.isEmpty()) continue;
            if (out.length() > 0) out.append(' ');
            out.append(word);
        }
        return out.toString();
    }

    private static boolean hasControl(String name) {
        for (int i = 0; i < name.length(); ++i) if (name.charAt(i) < 0x20 || name.charAt(i) == 0x7F) return true;
        return false;
    }

    // A whole decimal number no larger than `max`, or null.
    private static Long number(String s, BigInteger max) {
        if (s.isEmpty()) return null;
        for (int i = 0; i < s.length(); ++i) if (s.charAt(i) < '0' || s.charAt(i) > '9') return null;
        BigInteger value = new BigInteger(s);
        return value.compareTo(max) > 0 ? null : value.longValue();
    }

    private static Long number(String s) { return number(s, UINT32); }

    // A FILE line's name and type.
    private static String[] cueFile(String fields) throws IOException {
        fields = trim(fields);
        if (fields.isEmpty()) throw new SheetException("a FILE line needs a track name and type");
        String name, type;
        if (fields.charAt(0) == '"') {
            int close = fields.indexOf('"', 1);
            if (close < 0) throw new SheetException("a FILE track name has no closing quote");
            if (close + 1 == fields.length() || !blank(fields.charAt(close + 1)))
                throw new SheetException("separate the quoted FILE track name and type with whitespace");
            name = fields.substring(1, close);
            type = trim(fields.substring(close + 1));
        } else {
            int separator = Math.max(fields.lastIndexOf(' '), fields.lastIndexOf('\t'));
            if (separator < 0) throw new SheetException("a FILE line needs a track name and type");
            name = trim(fields.substring(0, separator));
            type = fields.substring(separator + 1);
        }
        if (type.length() >= 2 && type.charAt(0) == '"' && type.charAt(type.length() - 1) == '"') type = type.substring(1, type.length() - 1);
        if (name.isEmpty() || name.indexOf('"') >= 0 || type.isEmpty() || type.indexOf(' ') >= 0 || type.indexOf('\t') >= 0 || type.indexOf('"') >= 0)
            throw new SheetException("a FILE line needs a track name and type");
        return new String[] { name, type };
    }

    // mm:ss:ff as sectors, or null.
    private static Long cueTime(String fields) {
        int a = 0;
        while (a < fields.length() && blank(fields.charAt(a))) ++a;
        fields = fields.substring(a);
        int end = firstBlank(fields, 0);
        if (end >= 0 && !trim(fields.substring(end)).isEmpty()) return null;
        if (end >= 0) fields = fields.substring(0, end);
        long[] parts = new long[3];
        for (int i = 0; i < 3; ++i) {
            int separator = i == 2 ? fields.length() : fields.indexOf(':');
            if (separator < 0) return null;
            Long part = number(fields.substring(0, separator));
            if (part == null) return null;
            parts[i] = part;
            fields = fields.substring(Math.min(separator + 1, fields.length()));
        }
        long sector = (parts[0] * 60 + parts[1]) * 75 + parts[2];
        if (parts[1] >= 60 || parts[2] >= 75 || sector > 0xFFFFFFFFL) return null;
        return sector;
    }

    private static long[] cueIndex(String fields) throws IOException {
        int a = 0;
        while (a < fields.length() && blank(fields.charAt(a))) ++a;
        fields = fields.substring(a);
        int split = firstBlank(fields, 0);
        Long n = split < 0 ? null : number(fields.substring(0, split));
        if (n == null || n > 99) throw new SheetException("invalid CUE INDEX number");
        Long sector = cueTime(fields.substring(split));
        if (sector == null) throw new SheetException("invalid CUE INDEX time (expected MM:SS:FF)");
        return new long[] { n, sector };
    }

    private interface LineReader {
        void accept(int number, String words) throws IOException;
    }

    // Each line (ended by LF, CRLF or a CR alone), trimmed, numbered from 1; the last line's number.
    private static int eachLine(String text, LineReader reader) throws IOException {
        int number = 0;
        for (int at = 0; at < text.length();) {
            int end = at;
            while (end < text.length() && text.charAt(end) != '\r' && text.charAt(end) != '\n') ++end;
            ++number;
            reader.accept(number, trim(text.substring(at, end)));
            if (end == text.length()) break;
            at = end + (text.charAt(end) == '\r' && end + 1 < text.length() && text.charAt(end + 1) == '\n' ? 2 : 1);
        }
        return number;
    }

    // The sheet's tracks and files, or an IOException saying what is wrong ("line 4: ...").
    static Sheet parse(byte[] bytes, boolean gdi) throws IOException {
        if (bytes.length > MAX_SHEET_BYTES) throw new SheetException("too large for a track sheet");
        for (byte b : bytes) if (b == 0) throw new SheetException("not a text track sheet (a NUL in it)");
        String text = new String(bytes, StandardCharsets.ISO_8859_1);
        if (text.startsWith("\u00EF\u00BB\u00BF")) text = text.substring(3);
        return gdi ? parseGdi(text) : parseCue(text);
    }

    private static Sheet parseCue(String text) throws IOException {
        Sheet sheet = new Sheet();
        // file, fileType; then whether a FILE was read, its file has a track yet, the high-density area, INDEX 01 seen
        String[] file = { "", "" };
        boolean[] state = { false, true, false, false };
        int last = eachLine(text, (line, words) -> {
            if (words.isEmpty()) return;
            int split = firstBlank(words, 0);
            if (split < 0) split = words.length();
            String key = upper(words.substring(0, split)), rest = words.substring(split);
            Track track = sheet.tracks.isEmpty() ? null : sheet.tracks.get(sheet.tracks.size() - 1);
            try {
                if (key.equals("REM")) {
                    String remark = upper(collapse(rest));
                    if (remark.equals("HIGH-DENSITY AREA")) {
                        state[2] = sheet.areaMarked = true;
                    } else if (remark.equals("SINGLE-DENSITY AREA")) {
                        sheet.areaMarked = true;
                        if (state[2] && track != null && track.highDensity)
                            throw new SheetException("single-density track area follows the high-density area");
                        state[2] = false;
                    }
                } else if (CUE_DESCRIPTIVE.contains(key)) {
                    // Descriptive: no part of the disc's layout.
                } else if (key.equals("FILE")) {
                    String[] fields = cueFile(rest);
                    String type = upper(fields[1]);
                    if (!CUE_FILE_TYPES.contains(type)) throw new SheetException("unknown CUE file type '" + fields[1] + "'");
                    if (hasControl(fields[0])) throw new SheetException("a control character in a track file name");
                    if (!state[1]) throw new SheetException("a FILE with no TRACK");
                    if (state[0] && fields[0].equals(file[0])) {
                        if (!type.equals(file[1])) throw new SheetException(fields[0] + " is named again as another type of file");
                        return;
                    }
                    if (sheet.files.contains(fields[0])) throw new SheetException(fields[0] + " is named again after another file");
                    sheet.files.add(fields[0]);
                    file[0] = fields[0];
                    file[1] = type;
                    state[0] = true;
                    state[1] = false;
                } else if (key.equals("TRACK")) {
                    String fields = trim(rest);
                    int gap = firstBlank(fields, 0);
                    String numberText = gap < 0 ? fields : fields.substring(0, gap), modeText = gap < 0 ? "" : trim(fields.substring(gap));
                    Long n = number(numberText);
                    if (modeText.isEmpty() || firstBlank(modeText, 0) >= 0 || n == null) throw new SheetException("a malformed TRACK line");
                    if (track != null && !state[3])
                        throw new SheetException("track " + track.number + " has no INDEX 01");
                    if (!state[0]) throw new SheetException("TRACK before FILE");
                    if (n != sheet.tracks.size() + 1 || n > MAX_TRACKS) throw new SheetException("tracks are not numbered in order");
                    String mode = upper(modeText);
                    String[] known = null;
                    for (String[] m : CUE_MODES) if (m[0].equals(mode)) known = m;
                    if (known == null) throw new SheetException("unknown track mode '" + modeText + "'");
                    Track t = new Track();
                    t.number = n.intValue();
                    t.line = line;
                    t.file = file[0];
                    t.fileType = file[1];
                    t.mode = mode;
                    t.audio = !known[2].isEmpty();
                    t.sectorBytes = Integer.parseInt(known[1]);
                    t.sharesFile = state[1];
                    t.highDensity = state[2];
                    sheet.tracks.add(t);
                    state[1] = true;
                    state[3] = false;
                } else if (key.equals("PREGAP")) {
                    if (track == null || !state[1] || !track.indexes.isEmpty() || track.pregap != null)
                        throw new SheetException("PREGAP must appear once per track before INDEX");
                    Long time = cueTime(rest);
                    if (time == null || time > MAX_GAP_SECTORS) throw new SheetException("invalid CUE PREGAP time (expected MM:SS:FF)");
                    track.pregap = time;
                } else if (key.equals("POSTGAP")) {
                    if (track == null || !state[1] || !state[3] || track.postgap != null)
                        throw new SheetException("POSTGAP must appear once per track after INDEX");
                    Long time = cueTime(rest);
                    if (time == null || time > MAX_GAP_SECTORS) throw new SheetException("invalid CUE POSTGAP time (expected MM:SS:FF)");
                    track.postgap = time;
                } else if (key.equals("INDEX")) {
                    if (track == null || !state[1]) throw new SheetException("INDEX before its TRACK");
                    if (track.postgap != null) throw new SheetException("INDEX after POSTGAP");
                    long[] entry = cueIndex(rest);
                    long[] previous = track.indexes.isEmpty() ? null : track.indexes.get(track.indexes.size() - 1);
                    if ((previous == null && entry[0] > 1) || (previous != null && entry[0] != previous[0] + 1))
                        throw new SheetException("INDEX numbers are out of order");
                    if (previous != null && entry[1] < previous[1]) throw new SheetException("INDEX positions go backwards");
                    track.indexes.add(entry);
                    if (entry[0] == 1) state[3] = true;
                } else {
                    throw new SheetException("'" + words.substring(0, split) + "' is not supported");
                }
            } catch (SheetException e) {
                throw e.getMessage().startsWith("line ") ? e : new SheetException(line, e.getMessage());
            }
        });
        if (!sheet.tracks.isEmpty() && !state[3])
            throw new SheetException(last, "track " + sheet.tracks.get(sheet.tracks.size() - 1).number + " has no INDEX 01");
        if (!state[1]) throw new SheetException("a FILE with no TRACK");
        if (sheet.tracks.isEmpty()) throw new SheetException("the .cue names no track files");
        return sheet;
    }

    private static final String GDI_BLANK = " \t\r\n\f\u000B";

    private static String gdiTrim(String s) {
        int a = 0, b = s.length();
        while (a < b && GDI_BLANK.indexOf(s.charAt(a)) >= 0) ++a;
        while (b > a && GDI_BLANK.indexOf(s.charAt(b - 1)) >= 0) --b;
        return s.substring(a, b);
    }

    private static Sheet parseGdi(String text) throws IOException {
        Sheet sheet = new Sheet();
        long[] count = { -1 };
        eachLine(text, (line, words) -> {
            if (words.isEmpty()) return;
            if (count[0] < 0) {
                Long n = number(words);
                if (n == null || n == 0 || n > MAX_TRACKS) throw new SheetException(line, "the first line must be the number of tracks (1 to 99)");
                count[0] = n;
                return;
            }
            if (sheet.tracks.size() == count[0]) throw new SheetException(line, "more track lines than the first line's count");
            // number, start sector, type, sector size: words; then the name up to the last word, the offset.
            String[] fields = new String[4];
            String rest = words;
            for (int i = 0; i < 4; ++i) {
                int a = 0;
                while (a < rest.length() && GDI_BLANK.indexOf(rest.charAt(a)) >= 0) ++a;
                rest = rest.substring(a);
                int end = 0;
                while (end < rest.length() && GDI_BLANK.indexOf(rest.charAt(end)) < 0) ++end;
                if (rest.isEmpty() || end == rest.length())
                    throw new SheetException(line, "a track line needs a number, sector, type, sector size, file and offset");
                fields[i] = rest.substring(0, end);
                rest = rest.substring(end);
            }
            rest = gdiTrim(rest);
            if (rest.isEmpty()) throw new SheetException(line, "a track line needs a file name and offset");
            int separator = Math.max(rest.lastIndexOf(' '), rest.lastIndexOf('\t'));
            if (separator < 0) throw new SheetException(line, "a track line needs a file name and offset");
            String offsetText = rest.substring(separator + 1), name = gdiTrim(rest.substring(0, separator));
            if (name.isEmpty()) throw new SheetException(line, "malformed track file name");
            if (name.length() >= 2 && name.charAt(0) == '"' && name.charAt(name.length() - 1) == '"') name = name.substring(1, name.length() - 1);
            if (name.isEmpty() || name.indexOf('"') >= 0) throw new SheetException(line, "malformed track file name");
            Long n = number(fields[0]), start = number(fields[1]), type = number(fields[2]), size = number(fields[3]);
            Long offset = number(offsetText, UINT64);
            if (n == null || start == null || type == null || size == null || offset == null)
                throw new SheetException(line, "a field that should be a number isn't");
            if (n != sheet.tracks.size() + 1) throw new SheetException(line, "tracks are not numbered in order");
            if (type != 0 && type != 4) throw new SheetException(line, "track type " + fields[2] + " is not supported (0 is audio, 4 data)");
            if (size != 2352 && !(type == 4 && size == 2048))
                throw new SheetException(line, "sectors of " + fields[3] + " bytes are not supported (2352, or 2048 for data)");
            if (hasControl(name)) throw new SheetException(line, "a control character in a track file name");
            Track t = new Track();
            t.number = n.intValue();
            t.line = line;
            t.file = name;
            t.audio = type == 0;
            t.mode = t.audio ? "AUDIO" : size == 2048 ? "MODE1/2048" : "MODE1/2352";
            t.sectorBytes = size.intValue();
            t.start = start;
            t.offset = offset;
            if (!sheet.files.contains(name)) sheet.files.add(name);
            sheet.tracks.add(t);
        });
        if (count[0] < 0) throw new SheetException("the .gdi is empty");
        if (sheet.tracks.size() != count[0])
            throw new SheetException("the .gdi says " + count[0] + " tracks and lists " + sheet.tracks.size());
        return sheet;
    }

    // A name kept a byte a char, as UTF-8 text; null where its bytes aren't UTF-8.
    static String utf8(String bytes) {
        try {
            return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
                .onUnmappableCharacter(CodingErrorAction.REPORT)
                .decode(ByteBuffer.wrap(bytes.getBytes(StandardCharsets.ISO_8859_1))).toString();
        } catch (CharacterCodingException e) {
            return null;
        }
    }

    static byte[] bytes(InputStream sheet) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        for (int n; (n = sheet.read(buffer)) != -1;) {
            bytes.write(buffer, 0, n);
            if (bytes.size() > MAX_SHEET_BYTES) throw new IOException("The disc sheet is too large to be a GDI or CUE sheet.");
        }
        return bytes.toByteArray();
    }

    // The track files a sheet named `sheetName` (a .gdi, else a .cue) names, each once, in order, as
    // a copy to the app takes them: the launcher's portable names (disc_files.hpp), folders
    // separated by '/', never outside the sheet's folder.
    static List<String> tracks(InputStream sheet, String sheetName) throws IOException {
        return tracks(bytes(sheet), sheetName);
    }

    static List<String> tracks(byte[] sheet, String sheetName) throws IOException {
        String own = sheetName.substring(Math.max(sheetName.lastIndexOf('/'), sheetName.lastIndexOf('\\')) + 1);
        Sheet parsed = parse(sheet, own.toLowerCase(Locale.ROOT).endsWith(".gdi"));
        Set<String> names = new LinkedHashSet<>();
        for (String raw : parsed.files) {
            if (hasControl(raw)) throw new IOException("invalid character in track file name");
            String name = utf8(raw);
            if (name == null) throw new IOException(NOT_UTF8);
            name = name.replace('\\', '/');
            if (name.indexOf(':') >= 0) throw new IOException("invalid character in track file name");
            if (name.startsWith("/") || name.equals("..") || name.startsWith("../") || name.contains("/../") || name.endsWith("/.."))
                throw new IOException("a track outside the disc image's folder (" + name + ")");
            while (name.startsWith("./")) name = name.substring(2);
            if (name.isEmpty() || name.equals(".") || name.endsWith("/") || name.endsWith("/.") || name.equals(own))
                throw new IOException("a track must name a separate regular file");
            names.add(name);
        }
        return new ArrayList<>(names);
    }

    // ASCII capitals: the case match a sheet's name and a file's name are compared by.
    static String fold(String name) { return upper(name); }

    static String twice(String name) {
        return "The folder has two files named " + name + ". Choose a folder with only this game's files.";
    }

    // The entry a sheet's name means among `entries`: the one of that name, or, missing that, the
    // only one whose name matches it in ASCII case (a sheet made on a case-insensitive file system),
    // as the launcher and the recompiler find a track (disc_sheet.hpp). Null when there is none.
    static <E> E match(List<E> entries, Function<E, String> name, String wanted, String track) throws IOException {
        E exact = null, folded = null;
        int exacts = 0, folds = 0;
        for (E entry : entries) {
            String n = name.apply(entry);
            if (n.equals(wanted)) {
                exact = entry;
                ++exacts;
            } else if (fold(n).equals(fold(wanted))) {
                folded = entry;
                ++folds;
            }
        }
        if (exacts > 1) throw new IOException(twice(wanted));
        if (exact != null) return exact;
        if (folds > 1) throw new IOException("The folder has more than one file that could be " + track + " (their names differ only in case).");
        return folded;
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

    // Whether a program's exit code says a signal ended it (128 + its number, as Process reports it): with several
    // compilers running, most likely Android, short of memory. Its file is compiled again on its own.
    static boolean killed(int code) { return code > 128 && code < 160; }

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
        if (LostSource.is(e)) return LostSource.TEXT;
        String text = e.getMessage();
        return text != null && !text.isBlank() ? text : e.toString();
    }
}
