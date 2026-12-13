package io.github.qilin1066.toy;

import android.content.Context;
import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

final class DeviceRecipe {
    private DeviceRecipe() {}

    private static boolean commander(Context context) {
        return context.getString(R.string.qilin_game).equals("toycommander");
    }

    static File input(Context context) { return LauncherActivity.discFile(context); }
    static File identityFile(Context context) { return input(context); }
    static List<String> compilerFlags() { return List.of(); }

    static void checkDisc(Context context, Path work, File disc) throws IOException, InterruptedException {
        DeviceBuild.run(context, work, "Disc check", List.of(DeviceBuild.tool(context, "qilin_lift").getPath(),
            "identify", disc.getPath(), "--json", "--build", commander(context) ? "Toy Commander (USA)" : "Toy Racer (Europe)"));
    }

    static void generate(Context context, File disc, Path kit, Path stage, Path output)
            throws IOException, InterruptedException {
        Path extract = Files.createDirectory(stage.resolve("disc"));
        String qilin = DeviceBuild.tool(context, "qilin_lift").getPath();
        String boot = commander(context) ? "1GUTH.BIN" : "1TOYRACE.BIN";
        DeviceBuild.run(context, stage, "Disc extraction", List.of(qilin,
            "extract", disc.getPath(), "--file", boot, "--out", extract.toString()));
        DeviceBuild.run(context, stage, "Game recompiler", List.of(qilin,
            "lift", extract.resolve(boot).toString(), "--out", output.toString(), "--files", "24"));
    }
}
