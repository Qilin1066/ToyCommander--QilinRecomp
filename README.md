# ToyCommander--QilinRecomp

**Plays on Windows, macOS, Linux, Android and iPad / iPhone (iOS).** The Mac download installs it on your iPad or iPhone.

Static recompilations of **Toy Commander** (No Cliché / Sega, Dreamcast, 1999) and **Toy Racer** (No Cliché / Sega, Dreamcast, 2000) into portable C++23 with a Vulkan 1.3 renderer, for 64-bit Windows, Linux and macOS on x86-64 or ARM64. Any GPU with a Vulkan 1.3 driver is in scope, down to the Raspberry Pi 4 (Mesa 24.3+). Macs run it through MoltenVK.

The two games share an engine and most of this repository's code; each has its own program (`toycommander`, `toyracer`). Since 0.19.9 they share one download, one release and [one changelog](CHANGELOG.md) (Toy Racer's earlier releases: [`toyracer/CHANGELOG.md`](toyracer/CHANGELOG.md)).

> **No game data is included, and none ever will be.** You need your own copy: Toy Commander's USA disc (`MK-57020`, `V1.022`) or Toy Racer's European disc (`MK-5114950`, `V1.050`, its only release), as a GD-ROM `.cue` beside its `.bin` files, a `.gdi` with its track files, or a `.chd`. The tools read it from a path you give them.

## Your disc

**Expanded disc inputs.** Multiple CUE tracks can share a single BIN file. Toy Commander (USA) and Toy Racer (Europe) are the pinned builds. Other editions of either game can be identified and lifted as experimental builds, for development.

**Supported releases** (one disc for each game; the recompiler's known builds, `recomp/src/bootfile.cpp`):

| Release | Product | Version | Boot file checked: SHA-256 |
|---|---|---|---|
| Toy Commander (USA) | `MK-57020` | 1.022 | `1GUTH.BIN`: `ee68a326da964fec5892b7226311f2293fd3a0bbf5bac496ec82991964d49bbd` |
| Toy Racer (Europe) | `MK-5114950` | 1.050 | `1TOYRACE.BIN`: `da29a065f9db779f0c95d778de36c019848b211ad93a667244bf58e9a10ee5d4` |

**Files:** a GD-ROM `.cue` with its `.bin` files beside it, a `.gdi` with its track files beside it, or a `.chd` on its own. CUE tracks can share a single BIN file. The download reads them where they are: nothing else is needed, and nothing is uploaded. Other kinds are refused: a `.cdi`, an `.iso`, or a `.zip`/`.7z` of the dump (unpack it first).

**Make one from your own console:** dump your own GD-ROM as a Redump-style dump (a `.cue` and one `.bin` per track); this repository has no dumping guide of its own.

**Check your dump:** the launcher checks it as soon as you choose it, or run `qilin identify <disc.cue> --json` (exit 0 the right disc, or another release of the game, an experimental build; 3 another disc; 2 unreadable). It hashes the boot file the disc's bootstrap names and compares it with the table. The right disc: "This is Toy Commander (USA), MK-57020 version 1.022: the right disc." (or "This is Toy Racer (Europe), MK-5114950 version 1.050: the right disc."). Another game's disc: "This disc isn't a version this download knows…", naming what the disc says it is (product, version, region, kind of file) and what is needed.

The boot filename in `IP.BIN` can use a different case or include an ISO version suffix such as `;1`. The launcher still checks the executable against the build it uses.

**Other versions:** another region's or version's disc of either game (Toy Commander's European or Japanese one), whose bootstrap (IP.BIN) names the game, is taken as an *experimental* build: identify answers exit 0, "a release of the game this port has no description of, so it is built as an experimental build", with its title, product, version, boot file, and the boot file's and IP.BIN's SHA-256 (also on standard error), and the launcher builds it with `qilin lift --unchecked` as that game. It plays only as far as the recompiler's own analysis reaches, without widescreen, the native Sega libraries and the port's other additions: today Toy Commander's experimental build stops at its first instruction (the libraries' start-up is the known build's), with a message naming the disc and its hashes. Please [open an issue](https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues) with that message, so the release can be added. A magazine's demo disc that holds a demo of either game (DREAMON 16 has Toy Commander's Christmas and Summer missions) is named as such and refused: a demo is its own version of the program, not yet described here. Saves are the game's, not the region's: each game keeps one memory card (`memory_card_a1.bin`) in its own data folder (`toycommander`, `toyracer`), whichever disc it was built from.

## Features

Both games have all of these.

### Picture

- **Any screen shape** — portrait, square, widescreen and ultrawide views, with proportional HUD/menu fitting on narrow screens; movies stay 4:3. **Aspect ratio** in the settings: Auto (the screen's shape), or 4:3, 16:10, 16:9, 21:9 or 32:9 with black bars where the window is another shape
- **Native HUD borders** — Toy Commander’s **Options → Graphics → Screen Borders** and Toy Racer’s **Options → Display → Screen Borders** adjust the HUD at all four edges, including native previews and split-screen players
- **Higher resolution** — 1 to 8 times the Dreamcast's 640 by 480, or chosen to match the screen
- **Anti-aliasing and filtering** — MSAA at 2x, 4x or 8x, SMAA 1x, and 2x to 16x anisotropic filtering
- **AMD FidelityFX FSR 1** — edge-adaptive upscaling and sharpening (0 to 100) where the picture is shown larger than it is drawn
- **Texture packs** — replacement PNGs at any size; the game's own textures can be saved out to make one
- **A CRT look** — raster lines and phosphor stripes, each adjustable

### Play

- **Up to four controllers** — any gamepads, the keyboard on player one, and the Jump Pack as rumble with its strength adjustable; every control rebindable in the game
- **Low latency** — vsync with at most one picture waiting, or vsync off; even frames on 144 Hz-class displays (120 Hz in full screen) and G-Sync, FreeSync and VRR support
- **Settings menu in the game** — F1, Esc or Back + Start; F12 saves a screenshot
- **Save history** — a copy of each save is kept before it changes, and the menu puts an earlier one back
- **Windows, Linux and macOS** — on x86-64 and ARM64 (a Raspberry Pi 4 or 5 included), with a launcher that builds the game from your disc; and the iPad, built and installed from the Mac
- **Bug reports in one key** — F9 captures the next pictures, the log and the settings into one file

In F1, tick **Original** to compare the original picture with your current display settings. Untick it to restore your settings.

## Status

**Toy Commander** plays from the movies through the menus into its missions, with sound, saves, the settings menu, four pads and the Jump Pack.

**Toy Racer** plays through its menus into a race, with sound. Its state is in [`docs/toyracer/`](docs/toyracer/).

| Toy Commander | State |
|---|---|
| GD-ROM reader | ✅ reads the supported disc; `qilin disc`, `qilin extract` |
| Boot file loader (`1GUTH.BIN`, by SHA-256) | ✅ |
| SH-4 decoder (209 forms) | ✅ agrees with Capstone on every 16-bit word, reviewed differences listed |
| Function discovery and control flow | ✅ 4,338 functions, 17 jump tables |
| Layout and coverage | ✅ 0 unknown bytes in every region (`docs/code-analysis.md`) |
| Hardware-access profile | ✅ 77 functions reach hardware at constant addresses, none in the game |
| FPSCR modes | ✅ every FPU instruction of the game and the middleware proven |
| Lifter, SH-4 → C++ | ✅ 4,086 functions lifted, 252 replaced natively, none left over |
| Differential test | ✅ 248,016 runs, 0 mismatches; whole call trees to do |
| Runtime: natives, Vulkan 1.3, SDL3 | 🔨 plays into the missions (`docs/runtime.md`) |
| Enhancements | 🔨 internal resolution, anisotropic filtering, MSAA, SMAA, AMD FSR 1, continuous aspect ratios and an aspect override list and native HUD borders in both games, texture packs; a high frame rate in Toy Commander's missions and Toy Racer's races (60, 120, 144 ... 1000, the display's or unlimited) |

Latest reliability checks: [the validation notes](docs/validation-0.12-0.5.md).

**F1 > Graphics > Draw distance** extends the camera clipping distance up to 16x in Toy Commander and Toy Racer.

## Playing

**On Windows, no tools needed:**

1. Go to [**Releases**](https://github.com/Qilin1066/ToyCommander--QilinRecomp/releases) and download the newest `ToyCommander--QilinRecomp-…-windows-x64.zip`. Ignore the "Source code" files.
2. Unzip it anywhere (right-click, **Extract All**).
3. Double-click **`Play Toy Commander and Toy Racer.exe`**. If Windows says "Windows protected your PC", click **More info**, then **Run anyway**.
4. Select your game, click **Choose your disc** and pick your disc's `.cue`, `.gdi` or `.chd` file (or drag it onto the window). It builds the game from your disc once, which takes a few minutes; after that **Play** starts it straight away. **Check for updates** fetches a newer release.

The same launcher includes both games. Each needs its own disc. If you used a separate release, download the combined kit manually once. On Windows, copy `data/toycommander/` and `data/toyracer/` from the respective old kits into the new kit's `data/` directory to keep saves and settings. On macOS and Linux the games continue to use their existing per-user data folders. Updates after that use the combined release.

Something doesn't work? [docs/troubleshooting.md](docs/troubleshooting.md) says what helps.

On Windows, settings (including the F1 menu), saves, logs and caches are kept in `data/<game>/` beside the launcher (`data/toycommander/` or `data/toyracer/`). The switch from AppData starts fresh once; old AppData files are left alone. Subsequent updates and recompilation preserve the portable data folder. Copy it with the game when moving to another folder; deleting the whole folder also deletes its saves. The `QILIN_SAVE_DIR` override still works.

You need 64-bit Windows 10 or 11, a graphics driver with Vulkan 1.3 (any recent NVIDIA, AMD or Intel one), and your own disc dumped as a `.cue` with its `.bin` tracks, a `.gdi` or a `.chd`. The zip's `README.txt` has the controls; **F1** or **Esc** opens the settings menu, and **F9** captures the next pictures for a bug report (with the log and the settings, in one `.tar` in `captures` in the data folder: send it with the report; the log alone is `toycommander.log` or `toyracer.log` there, and `.old.log` the run before). Nothing from the game is in the download, and your game files never leave your PC.

**On Linux:** download `ToyCommander--QilinRecomp-…-linux-x86_64.tar.gz` (an Intel or AMD PC) or `…-linux-arm64.tar.gz` (64-bit ARM, a Raspberry Pi 4 or 5 included) from [**Releases**](https://github.com/Qilin1066/ToyCommander--QilinRecomp/releases), unpack it and run **`Play Toy Commander and Toy Racer`**; then as step 4 above. The compiler is included; you need a Vulkan 1.3 driver (Mesa 24.3 or later on a Raspberry Pi). Saves and settings are in `~/.local/share/qilin/`; the unpacked folder's `README.txt` has the rest.

**On macOS:** download `ToyCommander--QilinRecomp-…-macos.dmg` (Apple silicon and Intel), open it and drag the app to Applications, then open it; if macOS blocks it, **System Settings → Privacy & Security → Open Anyway**. The launcher offers to install Apple's Command Line Tools if they are missing (it builds with them); then as step 4 above. Saves and settings are in `~/Library/Application Support/qilin/`.

**On Android:**

Each release also has `ToyCommander--QilinRecomp-…-android.apk`, one app for both games, as the desktop download is, for a 64-bit ARM phone or tablet with Android 13 or later and a Vulkan 1.3 driver. The app builds the game on the device itself; no PC is needed. You can build the game before selecting a compatible GPU driver. Vulkan 1.3 is checked when you launch it.

1. Download the APK on the device and open it (allow your browser or file manager to install apps when Android asks). If you installed an earlier preview APK, uninstall it first: the release APKs are signed with the project's own key, the same for every release, so later updates install over them.
2. Open the app and choose your disc: **Choose game (CHD file)** for a `.chd`, or **Choose a GDI or CUE folder** for a folder holding the `.gdi` or `.cue` and its track files. It's copied into the app, which tells which game it is.
3. Tap **Build Toy Commander** (or **Build Toy Racer**): the app recompiles and compiles the game on the device (it takes a while), then **Play Toy Commander** (or **Play Toy Racer**). Play with a game controller; without a controller, touch the screen and the Dreamcast controller is drawn on it (its size and a left-handed layout are in the settings menu, which the cog at the top opens). If you have both discs, choose the other one too: each game keeps its own build and saves.

**Optional Turnip driver for Adreno:** In the Android launcher, open **GPU driver** and choose **Choose Turnip ZIP**. Bring an ARM64 Turnip pack for your device from a source you trust. Keep `meta.json` and the native libraries together at the ZIP root or in a single enclosing folder. For a multiplatform bundle with a root `manifest.json`, use its `android/` folder for the Android payload. The app checks the archive, creates a Vulkan 1.3 device, and submits a test command before selecting the pack. If a start ends before its first picture, the next launch attempt restores the previous working driver or switches back to the system driver. The choice applies to both games. **Use system driver** restores the default for the next start.

**If you had the earlier per-game apps** (releases up to 0.20.0 had a Toy Commander app and a Toy Racer app): the new app installs over the Toy Commander app and keeps its saves and its disc (tap **Build Toy Commander** once, as after any update). The old Toy Racer app is a separate app and isn't replaced. Android keeps each app's saves private to it, so they can't be moved into the new app: keep the old Toy Racer app installed for as long as you want its saves (it still plays, but gets no updates); uninstalling it deletes them. Toy Racer in the new app starts with fresh saves.

The APK is built by `.github/workflows/android-apk.yml` (`tools/player-kit/build-android-apk.sh`, the app in `tools/player-kit/android/`), which also runs the on-device toolchain in an Android emulator before each release.

### From the source

Build the project, then the game's program from your boot file ([Using it](#using-it)). F1 or Esc (Back + Start on a controller) opens the settings menu; F12 saves a screenshot; F9 captures frames for a bug report.

## Building

You need CMake 3.25 or later and one of:

| Compiler | Minimum | Notes |
|---|---|---|
| GCC | 14 | Debian 13 / Raspberry Pi OS (Trixie) and Ubuntu 24.04 (`g++-14`) have it |
| Clang | 19 | Older Clang can't use libstdc++'s `std::expected` |
| Apple Clang | Xcode 16 | |
| MSVC | Visual Studio 2022 17.10 | |

SDL3, the Vulkan headers, volk, Dear ImGui and libchdr are fetched and pinned at configure time, and AMD FSR 1's and SMAA's files are downloaded and checked by SHA-256 (into the build folder's `third_party`). On Linux, SDL3 needs the X11, Wayland and sound development packages listed in `.github/workflows/ci.yml`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CI builds with warnings as errors and runs the tests and checks on Linux x64 (GCC 14, Clang 19), Linux ARM64 (GCC 14), macOS ARM64 and x64, and Windows x64 (MSVC); `.github/workflows/player-kit.yml` builds the Windows downloads.

## Using it

```sh
build/qilin disc    path/to/game.cue                 # the disc's bootstrap, tracks and files
build/qilin extract path/to/game.cue --out extracted # its files and IP.BIN, to a folder (never commit them)
build/qilin info    extracted/files/1GUTH.BIN        # SHA-256, supported build, load address (JSON); exit 3 if unsupported
build/qilin insns   extracted/files/1GUTH.BIN -o listing.txt   # every word decoded (a linear sweep)
build/qilin profile extracted/files/1GUTH.BIN        # instruction counts
build/qilin cfg      extracted/files/1GUTH.BIN --json cfg.json  # function discovery and control flow
build/qilin coverage extracted/files/1GUTH.BIN [--list|--map]   # every byte, per region: code, literal, jump table, padding, data or unknown (exit 3 while a lifted region has unknown bytes)
build/qilin suspects extracted/files/1GUTH.BIN        # functions with problems, for review
build/qilin hwaccess extracted/files/1GUTH.BIN        # accesses to hardware at constant addresses, per function
build/qilin fpmode   extracted/files/1GUTH.BIN [--list] # the FPU's mode at every FPU instruction
build/qilin lift     extracted/files/1GUTH.BIN --out gen  # the lifted C++ (gen/ is ignored: never commit it)
```

Toy Racer's boot file is `1TOYRACE.BIN`. To build a game's program and run it:

```sh
cmake -S . -B build -DQILIN_TOYCOMMANDER_BOOT=extracted/files/1GUTH.BIN     # and/or -DQILIN_TOYRACER_BOOT=.../1TOYRACE.BIN
cmake --build build --target toycommander                                    # or toyracer
build/toycommander path/to/game.cue
```

The lifted C++ goes into the build tree only; each program checks that the disc's boot file is the one it was built from. `QILIN_HEADLESS=1` runs without a window (other variables: `docs/runtime.md`).

### Tests

`ctest` needs no game files: unit tests, end-to-end lifter tests on synthetic programs, and the differential test (every lifted instruction from random states against our own reference interpreter).

### Decoder check

The decoder against Capstone on all 65,536 words, reviewed differences apart. No game files needed:

```sh
pip install capstone
python3 tools/check/verify_decoder.py --qilin build/qilin
```

### Native check

Every replaced function lifted code can reach must have a native:

```sh
build/qilin lift extracted/files/1GUTH.BIN --out gen
python3 tools/check/check_natives.py gen toycommander/src    # Toy Racer: toyracer/src
```

After changing a native, run `python3 tools/check/native_footprints.py`; CI fails while its table is out of date.

## Layout

| Path | What |
|---|---|
| `recomp/src/` | Recompiler core: `gdrom` (disc reader), `bootfile` (loader), `decoder` (SH-4), `cfg` (function discovery and control flow), `layout` (the supported builds' regions), `hwaccess`, `fpmode` (the FPSCR mode pass), `lifter` and `lift_output` (SH-4 to C++), `main` (the `qilin` CLI) |
| `recomp/runtime/` | What lifted code needs at run time: the guest context, memory, calls through the function table, the registry of natives, the stop report |
| `recomp/tests/` | Unit tests, end-to-end lifter tests and the differential test (`difftest/`) |
| `dreamcast/` | The hardware both games share: the PowerVR2 and tile accelerator, the renderer, sound, the Maple bus, flash memory, the settings and the menu |
| `shinobi/` | Sega's system library, replaced natively for both games at each game's addresses: start-up, allocator, interrupt chains, clock, GD-ROM calls, threads |
| `host/` | The window, Vulkan 1.3 device, display, sound output and data folder |
| `toycommander/src/` | Toy Commander's own: its addresses (`build.hpp`), natives and game code |
| `toyracer/src/` | Toy Racer's own, the same |
| `tools/check/` | The decoder cross-check (`verify_decoder.py`) and the native checks (`check_natives.py`, `native_footprints.py`) |
| `tools/player-kit/` | Each game's downloads (Windows, Linux, macOS, and the iOS kit inside the Mac app) and their launcher |
| `tools/dcref/` | Measures the FPU's approximate instructions and the PowerVR2's fog against a Dreamcast emulator run as a black box (Linux developer tool; the emulator is fetched, never committed) |
| `docs/` | Design notes: the roadmap, the disc, the code analysis, the recompiler core, the runtime. Toy Racer's are in `docs/toyracer/`, with [the notes from its earlier repository](docs/toyracer/notes-from-its-repo.md) |

## Versions and changes

Starting with `v0.19.9`, one `vX.Y.Z` tag and one release contain both games. The version comes from `CMakeLists.txt` and changes are recorded in [`CHANGELOG.md`](CHANGELOG.md). The previous `toycommander-v*` and `toyracer-v*` tags remain in the release history. [Toy Racer's older changelog](toyracer/CHANGELOG.md) covers its separate releases. A minor bump (0.**x**) marks a milestone and a patch bump (0.x.**y**) a fix.

## Licence

All rights reserved. No licence is granted for this project's own code or documentation: nobody may use, copy, change or distribute it without the owner's explicit written permission ([LICENSE](LICENSE)). Previously released versions remain subject to the licenses under which they were distributed. Versions before 2026-11-21 were released under MIT, and those copies stay under MIT. SDL3, the Vulkan headers, volk, Dear ImGui, AMD FidelityFX FSR 1 and SMAA (both MIT, fetched by CMake at pinned commits and checked by SHA-256; their shaders compiled once to SPIR-V in `host/src/fsr/` and `host/src/smaa/`) keep their own licences, which the downloads carry in `LICENSES/`.

The games themselves are Sega's and are not covered by anything here: you need your own copy, and nothing built from it may be shared.

## Design targets

- **Efficiency and reliability come first.** Every choice is judged by whether it makes the game cheaper to run on low-end hardware, and whether it fails loudly instead of misbehaving quietly.
- **Static recompilation, SH-4 → C++, compiled ahead of time.** No interpreter and no JIT. Hand-written C++ can override any lifted function.
- **Vulkan 1.3 only**, on a small baseline feature set, so one render path runs everywhere.
- **Sega's hardware-facing code is replaced natively** (the Shinobi system layer, the sound driver, the boot ROM's GD-ROM calls); the game, its engine and the software libraries, Kamui 2 included, are lifted for exact behaviour.
- **Ground truth is the original game.**

See [`docs/`](docs/) for the roadmap and the analysis notes.
