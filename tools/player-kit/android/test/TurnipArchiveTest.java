package io.github.qilin1066.toy;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

public final class TurnipArchiveTest {
    private static final String LIBRARY = "libvulkan_freedreno.so";

    private static byte[] zip(String name, int architecture, int metadataBytes) throws IOException {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (ZipOutputStream zip = new ZipOutputStream(bytes)) {
            zip.putNextEntry(new ZipEntry("meta.json"));
            zip.write(new byte[metadataBytes]);
            zip.closeEntry();
            zip.putNextEntry(new ZipEntry(name));
            // Just an ELF header, never loaded, sufficient to check the archive's ABI filter.
            byte[] header = {0x7f, 'E', 'L', 'F', 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, (byte) architecture, 0};
            zip.write(header);
            zip.closeEntry();
        }
        return bytes.toByteArray();
    }

    private static void checkPack(Path parent, byte[] pack, boolean accept)
        throws IOException {
        Path target = Files.createTempDirectory(parent, "pack-");
        try {
            try {
                TurnipArchive.unpack(new ByteArrayInputStream(pack), target);
            } catch (IOException e) {
                if (accept) throw e;
                return;
            }
            if (!accept || !Files.isRegularFile(target.resolve(LIBRARY)))
                throw new AssertionError("Unexpected result for the Turnip ZIP");
        } finally {
            try (var children = Files.newDirectoryStream(target)) {
                for (Path child : children) {
                    if (Files.isRegularFile(child)) child.toFile().setWritable(true);
                    Files.delete(child);
                }
            }
            Files.delete(target);
        }
    }

    private static byte[] corruptChecksum(byte[] source) {
        byte[] pack = source.clone();
        for (int i = 0; i + 20 < pack.length; ++i) {
            if (pack[i] != 0x50 || pack[i + 1] != 0x4b || pack[i + 2] != 1 || pack[i + 3] != 2) continue;
            pack[i + 16] ^= 1;  // the central directory's CRC32 for the first entry
            return pack;
        }
        throw new AssertionError("Missing ZIP central directory");
    }

    public static void main(String[] args) throws IOException {
        Path parent = Files.createTempDirectory("toy-turnip-test-");
        try {
            byte[] valid = zip(LIBRARY, 183, 2);
            checkPack(parent, valid, true);
            checkPack(parent, zip(LIBRARY, 62, 2), false);
            checkPack(parent, zip("../" + LIBRARY, 183, 2), false);
            checkPack(parent, zip(LIBRARY, 183, 17 * 1024), false);
            checkPack(parent, Arrays.copyOf(valid, valid.length - 10), false);
            checkPack(parent, corruptChecksum(valid), false);
            if (Files.exists(parent.resolve(LIBRARY))) throw new AssertionError("Archive escaped its import directory");
            System.out.println("TurnipArchiveTest: all passed");
        } finally {
            Files.delete(parent);
        }
    }
}
