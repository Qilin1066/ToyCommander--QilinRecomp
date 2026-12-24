package io.github.qilin1066.toy;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.pm.FeatureInfo;
import android.content.pm.PackageManager;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

public final class LauncherActivity extends Activity {
    private static final int IMPORT = 1, EXPORT_LOG = 2, IMPORT_FOLDER = 3;
    private Button choose, chooseFolder, log, stop;
    // Each game's Build or Play button (DeviceRecipe.GAMES), shown once its disc is imported.
    private final java.util.List<Button> games = new java.util.ArrayList<>();
    private TextView status;
    // A game's imported disc: a folder holding a CHD, or a GDI or CUE sheet with its tracks.
    static File discFile(Context c, String game) {
        return DiscSet.image(DeviceBuild.importedImage(c, game, importDestination(c, game)));
    }
    private static File discs(Context c) {
        File dir = c.getExternalFilesDir(null);
        return dir != null ? dir : c.getFilesDir();
    }
    private static File importDestination(Context c, String game) { return new File(discs(c), game + "/disc"); }
    // A chosen disc's copy, until it is told which game it is (DeviceBuild.importDisc).
    private static File incoming(Context c) { return new File(discs(c), "disc.incoming"); }
    // The Vulkan version the device declares, 0 for none (VulkanSupport).
    private int vulkanVersion() {
        int version = 0;
        for (FeatureInfo f : getPackageManager().getSystemAvailableFeatures())
            if (PackageManager.FEATURE_VULKAN_HARDWARE_VERSION.equals(f.name)) version = Math.max(version, f.version);
        return version;
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        current = this;
        // The Toy Commander app before this one held both games: its disc becomes Toy Commander's.
        DeviceBuild.adoptSingleGameInstall(this, new File(discs(this), "disc"), importDestination(this, DeviceRecipe.GAMES.get(0)));
        LinearLayout view = new LinearLayout(this);
        view.setOrientation(LinearLayout.VERTICAL);
        int pad = Math.round(20 * getResources().getDisplayMetrics().density);
        view.setPadding(pad, pad, pad, pad);
        TextView title = new TextView(this);
        title.setText(getString(R.string.app_name)); title.setTextSize(28);
        title.setTypeface(null, android.graphics.Typeface.BOLD); view.addView(title);
        TextView notice = new TextView(this);
        notice.setText("Experimental Android build\nAndroid 13+ · ARM64 · Vulkan 1.3");
        notice.setTextSize(14); notice.setPadding(0, 8, 0, pad); view.addView(notice);
        status = new TextView(this); status.setTextSize(18);
        status.setTypeface(null, android.graphics.Typeface.BOLD); view.addView(status);
        TextView instruction = new TextView(this);
        instruction.setText("Choose your own disc of Toy Commander or Toy Racer: a CHD file, or a folder holding "
            + "its GDI or CUE file and the track files. The app tells which game it is; then build that game on this "
            + "device. With both discs, add each: every game keeps its own build and saves. Toy Commander's "
            + "USA disc and Toy Racer's European one are checked: another release is built unchecked and may "
            + "stop early. Connect a game controller to play.");
        instruction.setPadding(0, 8, 0, 12); view.addView(instruction);
        choose = new Button(this); choose.setAllCaps(false); view.addView(choose);
        choose.setOnClickListener(v -> {
            Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*").addCategory(Intent.CATEGORY_OPENABLE);
            startActivityForResult(i, IMPORT);
        });
        chooseFolder = new Button(this); chooseFolder.setAllCaps(false);
        chooseFolder.setText("Choose a GDI or CUE folder"); view.addView(chooseFolder);
        chooseFolder.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), IMPORT_FOLDER));
        for (String game : DeviceRecipe.GAMES) {
            Button play = new Button(this); play.setAllCaps(false); view.addView(play); games.add(play);
            play.setOnClickListener(v -> {
                if (DeviceBuild.ready(this, game)) startGame(game);
                else buildGame(game);
            });
        }
        stop = new Button(this); stop.setAllCaps(false); stop.setText("Stop"); view.addView(stop);
        stop.setOnClickListener(v -> {
            if (worker == null) return;
            worker.interrupt();
            stop.setEnabled(false);
            status.setText("Stopping…");
        });
        log = new Button(this); log.setText("Save troubleshooting log"); log.setAllCaps(false); view.addView(log);
        log.setOnClickListener(v -> {
            if (!logFile().isFile()) { message("No log yet", "Build or start the game first."); return; }
            startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT).setType("text/plain")
                .addCategory(Intent.CATEGORY_OPENABLE).putExtra(Intent.EXTRA_TITLE, logFile().getName()), EXPORT_LOG);
        });
        android.widget.ScrollView scroll = new android.widget.ScrollView(this);
        scroll.addView(view); setContentView(scroll);
        // Android 15 draws an app that targets it (targetSdk 35) edge to edge: without the system
        // bars' and the camera cutout's insets the title sat under the status bar and the last
        // buttons under the navigation bar.
        scroll.setOnApplyWindowInsetsListener((v, insets) -> {
            android.graphics.Insets bars = insets.getInsets(
                android.view.WindowInsets.Type.systemBars() | android.view.WindowInsets.Type.displayCutout());
            v.setPadding(bars.left, bars.top, bars.right, bars.bottom);
            return android.view.WindowInsets.CONSUMED;
        });
        update();
        // CI's check of the toolchain in an emulator (a debug APK only): see DeviceBuild.selfTest.
        // Once per launch: not again when the activity is recreated (a rotation, say).
        if (BuildConfig.DEBUG && state == null && getIntent().getBooleanExtra("qilin.selftest", false)) selfTest();
    }
    // "Restore and restart" in the game's menu: it ended and left this file (dreamcast/src/
    // save_history.cpp), because an Android app can't start its own process again.
    @Override protected void onResume() {
        super.onResume();
        if (worker != null || !new File(getFilesDir(), "restart-game").delete()) return;
        String game = getSharedPreferences("launcher", MODE_PRIVATE).getString("last_game", "");
        if (DeviceRecipe.GAMES.contains(game) && DeviceBuild.ready(this, game) && discFile(this, game).isFile()
            && VulkanSupport.enough(vulkanVersion())) startGame(game);
    }
    private void selfTest() {
        Context app = getApplicationContext();
        work("self-test", null, () -> {
            String result;
            try {
                DeviceBuild.selfTest(app, LauncherActivity::progress);
                result = "SELFTEST OK\n";
            } catch (Exception e) {
                result = "SELFTEST FAILED: " + e + "\n";
            }
            java.nio.file.Files.write(DeviceBuild.log(app).toPath(), result.getBytes(java.nio.charset.StandardCharsets.UTF_8),
                java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
            String shown = result.trim();
            post(() -> doneStatus = shown);
        });
    }

    // The operation running (a copy, a build, a game's start), which outlives this screen: a
    // screen made again while it runs (a display size, font or language change) shows its progress
    // and its end, where before the new screen sat idle with its buttons enabled and the result
    // went to the screen that had closed. All of these are used on the main thread only.
    private static final android.os.Handler MAIN = new android.os.Handler(android.os.Looper.getMainLooper());
    private static LauncherActivity current;
    private static Thread worker;
    private static String workerStatus, doneStatus, pendingTitle, pendingText;

    interface Work {
        void run() throws Exception;
    }

    private static void post(Runnable r) { MAIN.post(r); }

    private static void progress(String text) {
        post(() -> {
            workerStatus = text;
            if (current != null && worker != null) current.status.setText(text);
        });
    }

    // Runs `task` on its own thread; a failure is shown under `failure` (null: not shown), a stop as "Stopped.".
    private void work(String name, String failure, Work task) {
        Thread thread = new Thread(() -> {
            String title = null, text = null;
            boolean stopped = false;
            try {
                task.run();
            } catch (InterruptedException | java.io.InterruptedIOException e) {
                stopped = true;
            } catch (Exception e) {
                if (Thread.currentThread().isInterrupted()) stopped = true;
                else { title = failure; text = DiscSheets.describe(e); }
            }
            final String shownTitle = title, shownText = text;
            final boolean wasStopped = stopped;
            post(() -> {
                worker = null;
                workerStatus = null;
                if (wasStopped) doneStatus = "Stopped.";
                if (shownTitle != null) { pendingTitle = shownTitle; pendingText = shownText; }
                if (current != null) current.update();
            });
        }, name);
        worker = thread;
        workerStatus = null;
        doneStatus = null;
        update();
        thread.start();
    }

    @Override protected void onDestroy() {
        if (current == this) current = null;
        super.onDestroy();
    }

    // The newest of the build log and the games' own logs: the one the last "See the build log", or
    // the game last played, meant.
    private File logFile() {
        File newest = DeviceBuild.log(this);
        for (String game : DeviceRecipe.GAMES) {
            File log = new File(getFilesDir(), "qilin/" + game + "/" + game + ".log");
            if (log.isFile() && (!newest.isFile() || log.lastModified() > newest.lastModified())) newest = log;
        }
        return newest;
    }
    private void update() {
        boolean busy = worker != null;
        choose.setEnabled(!busy); chooseFolder.setEnabled(!busy); log.setEnabled(!busy);
        stop.setVisibility(busy ? android.view.View.VISIBLE : android.view.View.GONE);
        stop.setEnabled(busy && !worker.isInterrupted());
        if (busy) {
            for (Button play : games) play.setEnabled(false);
            if (workerStatus != null) status.setText(workerStatus);
            return;
        }
        int vulkan = vulkanVersion();
        int imported = 0, ready = 0;
        for (int i = 0; i < games.size(); ++i) {
            String game = DeviceRecipe.GAMES.get(i);
            boolean has = discFile(this, game).isFile();
            boolean built = has && DeviceBuild.ready(this, game);
            if (has) ++imported;
            if (built) ++ready;
            Button play = games.get(i);
            play.setVisibility(has ? android.view.View.VISIBLE : android.view.View.GONE);
            play.setText((DeviceBuild.installed(this) && !built ? "Build " : "Play ") + DeviceRecipe.title(game));
            play.setEnabled(VulkanSupport.enough(vulkan) && has);
        }
        status.setText(!VulkanSupport.enough(vulkan) ? VulkanSupport.status(vulkan)
            : imported == 0 ? "Choose your game to get started" : ready == imported ? "Ready to play" : "Ready to build your game");
        choose.setText(imported > 0 ? "Add or change a game (CHD file)" : "Choose game (CHD file)");
        if (doneStatus != null) status.setText(doneStatus);
        if (pendingTitle != null) {
            String title = pendingTitle, text = pendingText;
            pendingTitle = pendingText = null;
            message(title, text);
        }
    }
    private void buildGame(String game) {
        Context app = getApplicationContext();
        work("device-build", "Could not build the game", () -> DeviceBuild.build(app, game, LauncherActivity::progress));
    }
    // The game in a new :game process: the last game's, should it still be ending, ends first
    // (DeviceBuild.endGameProcess), so that no process ever holds two games' libraries.
    private void startGame(String game) {
        Context app = getApplicationContext();
        getSharedPreferences("launcher", MODE_PRIVATE).edit().putString("last_game", game).commit();
        work("game-start", "Could not start the game", () -> {
            progress("Starting " + DeviceRecipe.title(game) + "…");
            if (!DeviceBuild.endGameProcess(app)) throw new java.io.IOException("The last game is still closing. Try again in a moment.");
            // (Only onto the screen still shown: a game doesn't open over whatever the player went to meanwhile.)
            post(() -> {
                if (current != null) current.startActivity(new Intent(current, GameActivity.class).putExtra(GameActivity.GAME, game));
            });
        });
    }
    private void message(String title, String text) {
        // A build or copy finishing after this screen was recreated (a font size, display size or
        // language change) or closed: a dialog on it would crash the app.
        if (isFinishing() || isDestroyed()) return;
        new AlertDialog.Builder(this).setTitle(title).setMessage(text).setPositiveButton("OK", null).show();
    }
    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (result != RESULT_OK || data == null || data.getData() == null) return;
        if (worker != null) return;
        Uri uri = data.getData();
        Context app = getApplicationContext();
        android.content.ContentResolver resolver = app.getContentResolver();
        if (request == EXPORT_LOG) {
            File from = logFile();
            work("log-export", "Could not save the log", () -> {
                progress("Exporting log…");
                try (InputStream in = new FileInputStream(from); OutputStream out = resolver.openOutputStream(uri)) {
                    if (out == null) throw new java.io.IOException("Cannot write the log.");
                    byte[] buffer = new byte[65536]; int n;
                    while ((n = in.read(buffer)) != -1) out.write(buffer, 0, n);
                }
            });
            return;
        }
        if (request != IMPORT && request != IMPORT_FOLDER) return;
        work("disc-copy", "Could not complete the copy", () -> {
            progress("Copying disc image…");
            String game;
            if (request == IMPORT_FOLDER) {
                game = DeviceBuild.importDisc(app, incoming(app), g -> importDestination(app, g), "disc.importing", temporary -> {
                    DiscSet.copyFolder(resolver, uri, temporary, (copied, total) ->
                        progress("Preparing your game… " + DiscSheets.copied(copied, total)));
                    progress("Checking which game it is…");
                    return DiscSet.image(temporary);
                });
            } else {
                game = DeviceBuild.importDisc(app, incoming(app), g -> importDestination(app, g), "disc.importing", folder -> {
                    if (!folder.mkdir()) throw new java.io.IOException("Cannot create the game folder.");
                    File temporary = new File(folder, "disc.chd");
                    long total = size(resolver, uri);
                    String shortfall = DiscSheets.spaceShortfall(total, folder.getUsableSpace());
                    if (shortfall != null) throw new java.io.IOException(shortfall);
                    try (InputStream in = resolver.openInputStream(uri);
                         OutputStream out = new FileOutputStream(temporary)) {
                        if (in == null) throw new java.io.IOException("Cannot open the selected file.");
                        // The kind of file is told from its first bytes, before gigabytes of another file are copied.
                        byte[] buffer = new byte[1024 * 1024];
                        int head = in.readNBytes(buffer, 0, 8);
                        if (!DiscSheets.isChd(buffer, head))
                            throw new java.io.IOException("That file isn't a CHD disc image. For a GDI or CUE disc, "
                                + "use \"Choose a GDI or CUE folder\" and pick the folder holding it and its track files.");
                        out.write(buffer, 0, head);
                        long copied = head, shown = -1;
                        for (int n; (n = in.read(buffer)) != -1;) {
                            if (Thread.interrupted()) throw new java.io.InterruptedIOException("Stopped.");
                            out.write(buffer, 0, n); copied += n;
                            if ((copied >> 23) != shown) {
                                shown = copied >> 23;
                                progress("Preparing your game… " + DiscSheets.copied(copied, total));
                            }
                        }
                    }
                    progress("Checking which game it is…");
                    return temporary;
                });
            }
            String found = game;
            post(() -> doneStatus = "This is " + DeviceRecipe.title(found) + ". "
                + (DeviceBuild.ready(app, found) ? "Ready to play." : "Tap Build " + DeviceRecipe.title(found) + "."));
        });
    }
    // The chosen file's size, or -1 where its provider doesn't say.
    private static long size(android.content.ContentResolver resolver, Uri uri) {
        try (android.database.Cursor cursor = resolver.query(uri, new String[] { android.provider.OpenableColumns.SIZE }, null, null, null)) {
            if (cursor != null && cursor.moveToFirst() && !cursor.isNull(0)) return cursor.getLong(0);
        } catch (RuntimeException e) {
            // a provider that refuses the query: the size is unknown
        }
        return -1;
    }
}
