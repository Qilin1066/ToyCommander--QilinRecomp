package io.github.qilin1066.toy;

import android.content.Context;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardOpenOption;
import java.nio.file.Path;
import java.util.List;
import org.json.JSONException;
import org.json.JSONObject;

final class DeviceRecipe {
    private DeviceRecipe() {}

    private static boolean commander(Context context) {
        return context.getString(R.string.qilin_game).equals("toycommander");
    }

    static File input(Context context) { return LauncherActivity.discFile(context); }
    static File identityFile(Context context) { return input(context); }
    static List<String> compilerFlags() { return List.of(); }

    // qilin identify answers in JSON whatever happens, with a message for the player (the disc the
    // build needs, for another release); that message is the error shown, where it said only
    // "Disc check failed (3)".
    static void checkDisc(Context context, Path work, File disc) throws IOException, InterruptedException {
        ProcessBuilder process = new ProcessBuilder(List.of(DeviceBuild.tool(context, "qilin_lift").getPath(),
            "identify", disc.getPath(), "--json", "--build", commander(context) ? "Toy Commander (USA)" : "Toy Racer (Europe)"));
        process.directory(work.toFile());
        process.environment().put("TMPDIR", work.toString());
        process.redirectError(ProcessBuilder.Redirect.appendTo(DeviceBuild.log(context)));
        Process child;
        try {
            child = process.start();
        } catch (IOException e) {
            throw new IOException("Disc check could not start: " + e.getMessage(), e);
        }
        String answer;
        int code;
        try (InputStream out = child.getInputStream()) {
            answer = new String(out.readAllBytes(), StandardCharsets.UTF_8);
            code = child.waitFor();
        } catch (InterruptedException e) {
            child.destroyForcibly();
            child.waitFor();
            throw e;
        }
        Files.write(DeviceBuild.log(context).toPath(), ("\nDisc check\n" + answer + "\n").getBytes(StandardCharsets.UTF_8),
            StandardOpenOption.CREATE, StandardOpenOption.APPEND);
        if (code == 0) return;
        String message = "";
        try {
            message = new JSONObject(answer).optString("message", "");
        } catch (JSONException e) {
            // not JSON: the generic message below
        }
        throw new IOException(message.isEmpty() ? "Disc check failed (" + code + "). See the build log." : message);
    }

    // qilin lifts the boot file straight from the disc image, as the desktop launcher's step does
    // (tools/game.conf): `qilin extract` has no --file, so extracting it first stopped every build
    // here ("unknown option --file"). --unchecked as there: another release, which the disc check
    // takes as unchecked; a known build ignores it.
    static void generate(Context context, File disc, Path kit, Path stage, Path output)
            throws IOException, InterruptedException {
        String qilin = DeviceBuild.tool(context, "qilin_lift").getPath();
        DeviceBuild.run(context, stage, "Game recompiler", List.of(qilin,
            "lift", disc.getPath(), "--out", output.toString(), "--files", "24", "--unchecked"));
    }
}
