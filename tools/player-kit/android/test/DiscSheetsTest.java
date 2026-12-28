package io.github.qilin1066.toy;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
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

    // A case's field as bytes: \\n \\r \\t \\\\ and \\xHH (disc_sheet_vectors.txt).
    private static byte[] unescape(String text) {
        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
        for (int i = 0; i < text.length(); ++i) {
            char c = text.charAt(i);
            if (c != '\\' || i + 1 == text.length()) {
                out.write(c);
                continue;
            }
            char e = text.charAt(++i);
            if (e == 'n') out.write('\n');
            else if (e == 'r') out.write('\r');
            else if (e == 't') out.write('\t');
            else if (e == 'x' && i + 2 < text.length()) {
                out.write(Integer.parseInt(text.substring(i + 1, i + 3), 16));
                i += 2;
            } else out.write(e);
        }
        return out.toByteArray();
    }

    private static boolean refused(String sheet) {
        try {
            DiscSheets.tracks(new ByteArrayInputStream(sheet.getBytes(StandardCharsets.UTF_8)), "disc.cue");
            return false;
        } catch (IOException e) {
            return true;
        }
    }

    private static String latin1(byte[] bytes) { return new String(bytes, StandardCharsets.ISO_8859_1); }

    private static String expectedFiles(String field, boolean utf8) {
        List<String> files = new ArrayList<>();
        for (String f : field.split("\\|", -1)) {
            byte[] bytes = unescape(f);
            files.add(utf8 ? new String(bytes, StandardCharsets.UTF_8) : latin1(bytes));
        }
        return String.join("|", files);
    }

    // The shared track sheet cases, as the launcher's test reads them (launcher_test sheet).
    private static void vectors(Path file) throws IOException {
        int cases = 0;
        for (String line : Files.readAllLines(file, StandardCharsets.ISO_8859_1)) {
            if (line.endsWith("\r")) line = line.substring(0, line.length() - 1);
            if (line.isEmpty() || line.startsWith("#")) continue;
            String[] fields = line.split("\t", -1);
            if (fields.length != 5 || !(fields[0].equals("cue") || fields[0].equals("gdi"))) {
                check(false, "a malformed case: " + line);
                continue;
            }
            ++cases;
            boolean gdi = fields[0].equals("gdi");
            byte[] sheet = unescape(fields[3]);
            String gotParse, parseError = "";
            DiscSheets.Sheet parsed = null;
            try {
                parsed = DiscSheets.parse(sheet, gdi);
                gotParse = parsed.tracks.size() + ":" + String.join("|", parsed.files);
            } catch (IOException e) {
                gotParse = "!";
                parseError = ", " + e.getMessage();
            }
            String wantParse = fields[1];
            if (!wantParse.equals("!")) {
                int colon = wantParse.indexOf(':');
                wantParse = wantParse.substring(0, colon + 1) + expectedFiles(wantParse.substring(colon + 1), false);
            }
            check(gotParse.equals(wantParse), fields[4] + " (" + fields[0] + "): read as " + gotParse + parseError);
            String gotCopy, copyError = "";
            try {
                gotCopy = String.join("|", DiscSheets.tracks(new ByteArrayInputStream(sheet), gdi ? "disc.gdi" : "disc.cue"));
            } catch (IOException e) {
                gotCopy = "!";
                copyError = ", " + e.getMessage();
            }
            String wantCopy;
            if (fields[2].equals("!")) wantCopy = "!";
            else if (fields[2].equals("=") && parsed != null) {
                List<String> names = new ArrayList<>();
                for (String f : parsed.files) names.add(DiscSheets.utf8(f));
                wantCopy = String.join("|", names);
            } else wantCopy = expectedFiles(fields[2], true);
            check(gotCopy.equals(wantCopy), fields[4] + " (" + fields[0] + "): copied as " + gotCopy + copyError);
        }
        check(cases >= 50, "the shared cases: " + cases + " read");
    }

    private static boolean refusedMatch(List<String> names, String wanted) {
        try {
            DiscSheets.match(names, n -> n, wanted, wanted);
            return false;
        } catch (IOException e) {
            return true;
        }
    }

    private static void vulkan() {
        check(VulkanSupport.enough(0x00403000) && VulkanSupport.enough(0x00404000), "Vulkan 1.3 and 1.4 are enough");
        check(!VulkanSupport.enough(0x00402000) && !VulkanSupport.enough(0x00401000) && !VulkanSupport.enough(0), "below 1.3 is not");
        check(VulkanSupport.name(0x00401080).equals("Vulkan 1.1") && VulkanSupport.name(0).equals("no Vulkan"), "the version's name");
        String requirement = "This device has Vulkan 1.1. The game needs Vulkan 1.3.";
        check(VulkanSupport.status(0x00401000, false).equals(requirement), "the status line without Turnip support");
        check(VulkanSupport.status(0x00401000, true).equals(requirement
            + "\nIf your GPU supports Turnip, install a Turnip ZIP under GPU driver."), "the status line with Turnip support");
    }

    public static void main(String[] args) throws Exception {
        vulkan();
        if (args.length != 1) throw new IllegalArgumentException("usage: DiscSheetsTest <disc_sheet_vectors.txt>");
        vectors(Path.of(args[0]));
        // An oversized sheet, as the launcher refuses one.
        check(refused("FILE a.bin BINARY\n" + "x".repeat(DiscSheets.MAX_SHEET_BYTES)), "an oversized sheet");
        // A track's file found as the launcher and the recompiler find it: by its name, else the one
        // name equal in ASCII case; two such, or two of the name itself, refused.
        check("a.bin".equals(DiscSheets.match(List.of("A.BIN", "a.bin"), n -> n, "a.bin", "a.bin")), "the exact name first");
        check("Track01.BIN".equals(DiscSheets.match(List.of("x.bin", "Track01.BIN"), n -> n, "TRACK01.bin", "TRACK01.bin")), "a case match");
        check(refusedMatch(List.of("A.bin", "a.BIN"), "a.bin"), "two case matches");
        check(refusedMatch(List.of("a.bin", "a.bin"), "a.bin"), "two files of the name");
        check(DiscSheets.match(List.of("\u00c9.bin"), n -> n, "\u00e9.bin", "\u00e9.bin") == null, "no case match outside ASCII (as the recompiler)");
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
        check(DiscSheets.killed(137) && !DiscSheets.killed(1) && !DiscSheets.killed(0), "a compiler ended by a signal is told from one that failed");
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
