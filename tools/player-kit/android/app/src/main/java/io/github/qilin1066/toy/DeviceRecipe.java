package io.github.qilin1066.toy;

import android.content.Context;
import java.io.File;
import java.io.IOException;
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

    // qilin lifts the boot file straight from the disc image, as the desktop launcher's step does
    // (tools/game.conf): `qilin extract` has no --file, so extracting it first stopped every build
    // here ("unknown option --file").
    static void generate(Context context, File disc, Path kit, Path stage, Path output)
            throws IOException, InterruptedException {
        String qilin = DeviceBuild.tool(context, "qilin_lift").getPath();
        DeviceBuild.run(context, stage, "Game recompiler", List.of(qilin,
            "lift", disc.getPath(), "--out", output.toString(), "--files", "24"));
    }
}
