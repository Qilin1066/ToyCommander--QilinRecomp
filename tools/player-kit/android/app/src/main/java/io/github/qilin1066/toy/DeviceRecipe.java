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

    // The games this one app builds, in the desktop launcher's order (tools/game.conf's GAMES): each
    // name is the game's data folder (files/qilin/<name>, its saves) and its archive in the kit
    // (games/<name>.a, package-android.py).
    static final List<String> GAMES = List.of("toycommander", "toyracer");

    static String title(String game) { return game.equals("toycommander") ? "Toy Commander" : "Toy Racer"; }

    // identify's name for the game's checked build (game.conf's BUILD_TITLE).
    private static String build(String game) {
        return game.equals("toycommander") ? "Toy Commander (USA)" : "Toy Racer (Europe)";
    }

    static File input(Context context, String game) { return LauncherActivity.discFile(context, game); }
    static File identityFile(Context context, String game) { return input(context, game); }
    static List<String> compilerFlags() { return List.of(); }

    private static final class Answer {
        final int code;
        final String message;
        Answer(int code, String message) { this.code = code; this.message = message; }
    }

    // qilin identify answers in JSON whatever happens, with a message for the player (the disc the
    // build needs, for another release); that message is the error shown, where it said only
    // "Disc check failed (3)". build: a game's build, or null for any this recompiler knows.
    private static Answer identify(Context context, Path work, File disc, String build) throws IOException, InterruptedException {
        List<String> args = new java.util.ArrayList<>(List.of(DeviceBuild.tool(context, "qilin_lift").getPath(),
            "identify", disc.getPath(), "--json"));
        if (build != null) args.addAll(List.of("--build", build));
        ProcessBuilder process = new ProcessBuilder(args);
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
        Files.write(DeviceBuild.log(context).toPath(), ("\nDisc check" + (build != null ? " (" + build + ")" : "") + "\n"
            + answer + "\n").getBytes(StandardCharsets.UTF_8), StandardOpenOption.CREATE, StandardOpenOption.APPEND);
        String message = "";
        try {
            message = new JSONObject(answer).optString("message", "");
        } catch (JSONException e) {
            // not JSON: the generic message below
        }
        return new Answer(code, message.isEmpty() ? "Disc check failed (" + code + "). See the build log." : message);
    }

    static void checkDisc(Context context, String game, Path work, File disc) throws IOException, InterruptedException {
        Answer answer = identify(context, work, disc, build(game));
        if (answer.code != 0) throw new IOException(answer.message);
    }

    // Which game the disc is, as the desktop launcher tells (launcher/input.cpp, identify_input): each
    // game's check in turn, the first that takes it (another release of a game too, built unchecked).
    // None: identify's own answer for any build, which names the discs this app builds.
    static String gameOf(Context context, Path work, File disc) throws IOException, InterruptedException {
        for (String game : GAMES)
            if (identify(context, work, disc, build(game)).code == 0) return game;
        Answer any = identify(context, work, disc, null);
        throw new IOException(any.code != 0 ? any.message : "This disc is neither Toy Commander nor Toy Racer. See the build log.");
    }

    // qilin lifts the boot file straight from the disc image, as the desktop launcher's step does
    // (tools/game.conf): `qilin extract` has no --file, so extracting it first stopped every build
    // here ("unknown option --file"). --unchecked as there: another release, which the disc check
    // takes as unchecked; a known build ignores it.
    static void generate(Context context, String game, File disc, Path kit, Path stage, Path output)
            throws IOException, InterruptedException {
        String qilin = DeviceBuild.tool(context, "qilin_lift").getPath();
        DeviceBuild.runAgain(context, stage, "Game recompiler", List.of(qilin,
            "lift", disc.getPath(), "--out", output.toString(), "--files", "24", "--unchecked"), output);
    }
}
