package io.github.qilin1066.toy;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.List;

// The app's plain-Java decisions (DiscSheets), on a desktop JVM: run.cmake compiles and runs it.
public final class DiscSheetsTest {
    private static int failures;

    private static void check(boolean ok, String what) {
        if (!ok) {
            ++failures;
            System.err.println("FAILED: " + what);
        }
    }

    private static List<String> tracks(String sheet, boolean gdi) throws IOException {
        return DiscSheets.tracks(new ByteArrayInputStream(sheet.getBytes(StandardCharsets.UTF_8)), gdi);
    }

    private static boolean refused(String sheet, boolean gdi) {
        try {
            tracks(sheet, gdi);
            return false;
        } catch (IOException e) {
            return true;
        }
    }

    public static void main(String[] args) throws Exception {
        // CUE: quoted and bare names, each once, any case of FILE, CR, LF and CRLF line ends.
        check(tracks("FILE \"Game (Track 01).bin\" BINARY\r\n  TRACK 01 MODE1/2352\r\nfile track02.bin BINARY\rFILE \"Game (Track 01).bin\" BINARY\n", false)
            .equals(List.of("Game (Track 01).bin", "track02.bin")), "CUE names");
        // A byte-order mark before the first FILE (Notepad's UTF-8) no longer hides that track.
        check(tracks("\uFEFFFILE \"a.bin\" BINARY\nFILE \"b.bin\" BINARY\n", false).equals(List.of("a.bin", "b.bin")), "CUE with a BOM");
        // GDI: the count line skipped, quoted names with spaces.
        check(tracks("3\n1 0 4 2352 track01.bin 0\n2 600 0 2352 \"track 02.raw\" 0\n3 45000 4 2352 track03.bin 0\n", true)
            .equals(List.of("track01.bin", "track 02.raw", "track03.bin")), "GDI names");
        check(tracks("\uFEFF2\r\n1 0 4 2352 t1.bin 0\r\n2 45000 4 2352 t2.bin 0\r\n", true).equals(List.of("t1.bin", "t2.bin")), "GDI with a BOM");
        check(tracks("\n2\n1 0 4 2352 t1.bin 0\n", true).equals(List.of("t1.bin")), "GDI with a blank line before its count");
        // Refused: no tracks, a track outside the folder, a file far too large to be a sheet.
        check(refused("REM nothing\n", false), "a sheet without tracks");
        check(refused("FILE \"../x.bin\" BINARY\n", false), "a track in another folder");
        check(refused("FILE \"sub\\\\x.bin\" BINARY\n", false), "a track in a subfolder");
        check(refused("1\n1 0 4 2352 .. 0\n", true), "a GDI track named ..");
        check(refused("FILE a.bin BINARY\n" + "x".repeat(DiscSheets.MAX_SHEET_BYTES), false), "an oversized sheet");
        // CHD's magic.
        byte[] chd = "MComprHD\0\0\0\u007c".getBytes(StandardCharsets.US_ASCII);
        check(DiscSheets.isChd(chd, chd.length), "a CHD's header");
        check(!DiscSheets.isChd(chd, 7), "a file shorter than the magic");
        check(!DiscSheets.isChd("FILE \"a\"".getBytes(StandardCharsets.US_ASCII), 8), "a sheet isn't a CHD");
        check(DiscSheets.isSheet("Game.GDI") && DiscSheets.isSheet("x.cue") && !DiscSheets.isSheet("x.chd"), "sheet names");
        // Compile jobs: by cores and memory, one at least, four at most.
        check(DiscSheets.compileJobs(8, 8L << 30) == 4, "8 cores, 8 GB");
        check(DiscSheets.compileJobs(8, 3L << 30) == 2, "8 cores, 3 GB");
        check(DiscSheets.compileJobs(1, 1L << 30) == 1, "1 core, 1 GB");
        check(DiscSheets.compileJobs(4, 16L << 30) == 2, "4 cores");
        check(DiscSheets.compileJobs(16, 64L << 30) == 4, "at most four");
        // Space: fits with the margin, or a message naming both sizes; an unknown size isn't refused.
        check(DiscSheets.spaceShortfall(1L << 30, 2L << 30) == null, "fits");
        String short_ = DiscSheets.spaceShortfall(1L << 30, 512L << 20);
        check(short_ != null && short_.contains("1088 MB") && short_.contains("512 MB"), "too little space: " + short_);
        check(DiscSheets.spaceShortfall(-1, 0) == null, "an unknown size");
        check(DiscSheets.copied(10L << 20, 1L << 30).equals("10 of 1024 MB copied"), "progress with a total");
        check(DiscSheets.copied(10L << 20, -1).equals("10 MB copied"), "progress without");
        check(DiscSheets.describe(new NullPointerException()).equals("java.lang.NullPointerException"), "an exception without a message");
        check(DiscSheets.describe(new IOException("Disk full")).equals("Disk full"), "an exception's message");
        if (failures != 0) {
            System.err.println(failures + " failed");
            System.exit(1);
        }
        System.out.println("DiscSheetsTest: all passed");
    }
}
