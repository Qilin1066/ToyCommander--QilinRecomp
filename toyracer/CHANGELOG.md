# Changelog

All notable changes to this project are recorded here, in the format of [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Past entries are kept as written, never rewritten.

This is Toy Racer's changelog, kept in ToyCommander--QilinRecomp since the two games came into one repository (before that, in ToyRacer--QilinRecomp); Toy Commander's is `CHANGELOG.md`. A change to code both games share is recorded in both. Versions are tagged `toyracer-vX.Y.Z` (`vX.Y.Z` in its own repository); the number lives only in `CMakeLists.txt` (`QILIN_TOYRACER_VERSION`). While the recompiler and runtime are being built, a minor bump (0.**x**) marks a milestone and a patch bump (0.x.**y**) a fix. 1.0.0 will be the first build that plays the game.

## [Unreleased]

Starting with the combined 0.19.6 release, see the [project changelog](../CHANGELOG.md).

## [0.11.3] - 2026-12-14

- Fix Windows launchers reporting a complete player kit as incomplete
- Fix a compiler error in the desktop launcher build
- Verify recovered Dreamcast restore transactions
- Handle long Windows launcher input and tool paths
- Fix Windows launcher reopening player kit files
- Publish display state only after a successful present
- Recover playback across audio device and queue changes
- Journal Dreamcast save restores until the staged replacement commits
- Keep Dreamcast memory card writes and save snapshots consistent during retries
- Keep the active Android game intact until its replacement is ready
- Recover Android on-device builds and serialize game imports
- Keep Dreamcast screen captures and RAM dumps aligned with picture requests
- Preserve pending F9 reports on exit and track accepted presents
- Finish F9 reports with the readable frames collected
- Keep settings navigation in focus and consume picture preview presses
- Route Escape to active settings widgets and reset menu state between visits
- Track settings shortcuts in event order and honor binding deadlines
- Keep settings menus usable after resizing, reopening and controller changes
- Fix Vulkan settings menu initialization and format recovery
- Select a compute-capable Vulkan queue from complete device lists
- Fix swapchain capture policy and reject oversized headless resizes
- Honor screenshot cancellation and complete requests on window close
- Use FSR only for supported viewport upscaling
- Reuse Dreamcast framebuffer attachments and descriptor capacity
- Reclaim idle Dreamcast texture upload buffers

## [0.11.2] - 2026-12-14

### Fixed

- Fixed Windows launchers reporting a complete player kit as incomplete when opening the icon object or another file with an extended-length path.

## [0.11.1] - 2026-12-13

### Added

- `QILIN_CLOCK=2001-02-03T04:05:06` (Metropolis Street Racer's switch, `shinobi/src/rtc.cpp`) starts the console's clock at that local date and time and runs it with the game's time, so a scripted run reads the same date every time; a value not in that form stops at start-up.

### Changed

- **Saves are written off the game's thread** (`dreamcast/src/save_history.cpp`'s `SaveWriter`): a memory-card block or a flash write copies the contents and returns; a writer thread writes the file safely (a temporary file, flushed, renamed over) and makes the save history's backup before the first write of a save. Each block was a whole 128 KB file written and flushed on the game's thread: 8.5 ms on average, up to 28 ms, measured on this PC's drives; a save of many blocks now writes the card once. A write that fails is logged and the next block refused, as before; quitting, a restart and a stop wait for the writes in hand.
- **ftrv computes the four rows at once** (SSE2 on x86-64, NEON on ARM64; `recomp/runtime/guest.hpp`), with the scalar's bits: each element still summed in double in the same order, rounded once and flushed. `qilin_lift_tests` compares the two on 400,000 random matrices and vectors (denormals, infinities, NaNs, terms that cancel). The helper alone runs in 6.1 ns instead of 15.5; in Toy Commander, a headless run to its first mission took 20.7 s of CPU time instead of 23.0, with the saves above.

## [0.11.0] - 2026-12-10

0.10.3 (below) was never tagged or published; this is the first download with its changes.

### Added

- **AMD FidelityFX FSR 1** (F1 → Display → Enhancements, or `fsr` and `sharpness` in the settings file): where the picture is shown larger than it is drawn and not at whole multiples, it is scaled up edge-adaptively (EASU) and sharpened (RCAS, sharpness 0 to 100). From Metropolis Street Racer's and 18 Wheeler's present pass; FSR 1 is MIT and fetched at a pinned commit.
- **SMAA 1x** (`antialiasing = smaa`): jagged edges smoothed on the picture at the game's resolution, before it is scaled to the window; with MSAA or a higher internal resolution, smoother still. SMAA is MIT and fetched at a pinned commit.
- **Aspect ratio** (F1 → Display → Picture, or `aspect` in the settings file): Auto (the screen's own shape, as before) or 4:3, 16:10, 16:9, 21:9 (64:27), 32:9 or any width:height up to 4:1. The game's world is widened to it and the window shows black bars where it is another shape; the HUD keeps to the game's Screen Borders and movies stay 4:3.
- `QILIN_SHOT_SCREEN=1` (headless, with `QILIN_SHOT`): each shot is also written as the screen shows it (`screen_<n>.ppm`, after scaling, SMAA, FSR and the look).
- **Stick dead zone** (F1 → Controls, or `stick_deadzone` in [controls]): 0 (the default: the game's own handling, as on the console) to 50 percent of a pad's left stick's travel reads as the centre, the rest spread over the whole range, for a stick that drifts.

### Changed

- **Steadier under a busy computer**: on Windows the game runs at above-normal priority (`QILIN_PRIORITY=normal` keeps it normal), so other programs keeping every core busy (a build, say) no longer take the processor from the game's, the interrupt clock's and the sound's threads (from Grabbed by the Ghoulies). Two copies side by side headless while seven compilers ran: at normal priority the vertical blanks came every 27 ms in the median (the game at little more than half speed), 1 in 100 later than 78 ms, the worst 300 ms; above normal, 16.7 ms, 18.0 ms and 30 ms, none past 33 ms. The renderer's background threads (the pipeline cache's writer, the texture pack reader) go to the lowest level within it, which is other programs' normal. Ghoulies' render thread and deeper GPU queue were not taken: the game is paced by its own clock, and in the first mission (256 draws) a render costs the game's thread about 1.2 ms (0.6 to build, 0.5 to record and submit), the wait for the one before it under 0.05 ms.
- Renderer, on wide screens: a picture with a 2D panel against the screen's left or right edge, its full height, is shown at 4:3 (the game composed it for that frame), and a 2D sprite covering more than the whole screen (a fade) is spread with the scene to cover the wider picture. The HUD viewports take up to four centred rectangles: a piece wholly inside one stays where the game draws it and joins no group. Render and HUD tests cover each.
- The renderer, video code and pixel shader are the same as Metropolis Street Racer's and 18 Wheeler's, which now share this port's HUD placement. From them: on a wide screen, a picture with no world in it (the logos, the loading screens) is shown at 4:3 between bars, never widened. A widened overlay is also kept to the game's 4:3 screen: the title's blue backdrop, drawn a tile past the screen's right edge, no longer shows there. The HUD overlay test now counts sprites as flat, as their corners may have different depths.
- Shared runtime brought up to Metropolis Street Racer's again, as 18 Wheeler's was. Interrupts (`dreamcast/src/interrupts.cpp`, `interrupt_clock.cpp`, `sh4.cpp`, now the same files as there): the 60 Hz host thread that woke the game for each vertical blank is replaced by a clock that sleeps until the next blank or timer deadline in guest time, and parks while guest time is paused. The service takes nothing while SR.BL is set, then the graphics chip's interrupts, the system bus's and the timers' underflow interrupts, in the console's order. The game's side of `dreamcast/src/game.hpp` is now the other ports' three hooks (`graphics_interrupt`, `system_bus_interrupt`, `timer_interrupt`); Shinobi's level-4 handler, which acknowledges each system bus event and runs its chain, moved into `shinobi/src/chain.cpp` unchanged, and an event enabled with nothing to take it now stops with the reason instead of being ignored. The timers' interrupts are taken by their priority in IPRA, which reads 0 here as at reset (neither game enables one; one would stop). Toy Racer's race clock now advances exactly 20 seconds every 1,200 pictures (60 a second), where a vertical blank woken a little early in guest time was sometimes taken a frame late and the game missed a picture (20.15 to 20.21 seconds before); the console's blank is always on time. Toy Commander's missions run at 30 pictures a second, as before. Also from there: `pvr.cpp` whole; the sound chip's hook for a lifted sound CPU and `sound_registers()` (unused here); one reusable read-back buffer in the renderer and `read_back(const Picture&)`; the stop report shows SR, and a backtrace stops at RAM's end. Kept as this repository has them: the disc reader's type in `aica.*` and `sound.*`, the HUD's placement and fractional scaling in the renderer, `video.cpp` and `pvr.frag`, and the runtime's `guest.hpp`, `dispatch.cpp`, `memory.*`, `bus.*` and `system.*`, which this lifter's output is built against (`docs/runtime.md`, step 74).
- The settings file and the F1 menu are the same code as Metropolis Street Racer's and 18 Wheeler's (`dreamcast/src/settings.*`, `menu.*`). New here from them: mistakes in the settings file are shown on screen at start, not only in the log; `frame_rate` is read and written (the menu offers it only in a game that can change it, not these two). Game → Previous saves shows each copy's time as the computer's own, not UTC (Metropolis Street Racer's, from Mario Kart: Double Dash). `clock.cpp` and `maple.cpp` match theirs too.
- Scripted runs share one parser with Metropolis Street Racer and 18 Wheeler (`dreamcast/src/frame_tools.cpp`, from 18 Wheeler's): `QILIN_PRESS` also takes analogue values (`rt=210@1100+800`, `stick-x=90@1370+30`, 128 the stick's centre) and a port in front (`2:a@500`); `QILIN_PRESS_2` to `_4` and held repeats work as before, and a whole script is refused, by event, if any of it is wrong. `QILIN_SHOT` takes a window (`<folder>,<every>,<first>-<last>`) or just the pictures listed (`<folder>,@600,840`) and makes its folder. `video_options.hpp` is gone; `dreamcast_frame_tools_test` tests the parser.
- `dreamcast/src/video.cpp` is one file in all three Dreamcast ports (only the HUD placement block is this repository's). New here from Metropolis Street Racer and 18 Wheeler: `QILIN_PICTURES=<n>` ends a run at picture n, `QILIN_DUMP=<folder>,<picture>[,...]` writes main RAM at those pictures (`ram_<n>.bin`), and the `QILIN_WAV` capture is closed after its last complete block when the game ends. The stop report's memory dump, which was `QILIN_DUMP=<hex address>,<bytes>`, is now `QILIN_STOP_DUMP`. Host input is read before Maple samples it at each vertical blank, as in the other ports.
- `dreamcast/src/pvr.cpp`, from 18 Wheeler's: the system bus revision is read-only, and the empty modem slot and G2 expansion port read all ones and ignore writes.
- `host/src/paths.cpp` is one file in all three. On Windows, a program started by itself from a launcher download's `work\` follows the kit's `data_folder` (game.txt, then `games\<game>.txt`), as the launcher does; this repository's packaging writes `beside`, so nothing moves. A program outside a kit (a development build) keeps `data\<game>` beside itself (`QILIN_DATA_BESIDE`). `qilin_portable_paths_test` checks every layout, `user` and a refused value included.
- `fipr` pins the same cases as the other ports' runtime tests (one rounding of the sum, its double range, a denormal operand as zero), through lifted code.
- Launcher 17 (`tools/player-kit/launcher/`, from a review of its update and build paths): updates are checked against GitHub's SHA-256 of the download and refuse links; the swap retries renames, keeps the folder without a launcher for one rename only and, if undoing a failed swap fails, says so and keeps the download; Linux and macOS downloads use a private temporary folder and refuse a redirect away from https; a compiler no longer holds another worker's exec-report pipe; a Mac update finds the new app when the title changes; the object cache's key includes the toolchain; the relaunched launcher waits for the old one to let go of the folder. `ADOPTING.md` has the details.
- Launcher 18 (`tools/player-kit/launcher/`, from a review of its build, process, update and window code): a Windows build tool that can't join the build's job or be resumed is ended with the reason; "Show build.log" says why it can't open the log instead of doing nothing; the update's download can be stopped; long paths and sentences wrap and buttons move to the next line instead of running off the window; a `build.log` that can't be written, a `work/obj` that can't be made or an unreadable lifted file is reported plainly; a Linux menu entry survives a `%` or backslash in the download's path and a Windows shortcut a `:` in the title; crash reports have dated names; `repo` is checked. `ADOPTING.md` has the details.
- Packaging: the scripts check their arguments and remove their staging folder however they end; the Linux smoke test no longer lets a failing zig, test program, `objdump` or `readelf` pass unnoticed, and reads game.txt as the launcher does; `check-macos.sh` cleans up after a failed mount and reads build-flags.txt as the launcher does; a title with `&`, `|` or `<` goes into the README and Info.plist as it is; the download workflows fail when there is no download to upload.
- Launcher 16 (`tools/player-kit/launcher/`): this master copy is now the union of every sister project's copy (Wii Play's Dolphin disc images, Road Rage's image extraction, shader preparation, disc library scan and crash report, Metropolis Street Racer's bounded file reads and safer program swaps, the shared parser tests), each game-specific feature a `game.txt` key that is off by default; ADOPTING.md lists them and every project now carries the folder unchanged. Windows data beside the launcher is now `data_folder = beside`, which `games.sh` writes, so Toy Commander's and Toy Racer's players keep `data/<game>`.
- Shared code brought up to Metropolis Street Racer's (its 9611f55 and d70bcbf, 0.11.5 and 0.11.6), keeping this repository's interrupts, sound driver stand-in, scaling and HUD placement: the renderer maps each frame's vertex and index buffers once, replaces a frame buffer only after the frame using it has finished, and sizes the auto-sort lists to the render's clip with a pixel's first fragment in its own slot (an overflow falls back to sorting by triangle); the sound chip mixes in blocks and keeps no more than 150 ms of stale sound after a stall; a CHD's last four hunks are kept decompressed. `QILIN_PRESENT_STATS=1` logs presentation waits and timeouts.
- The tile accelerator keeps each hardware list's strips apart (`Scene::strips(list)`); the HUD's placement numbers them list by list.
- Ports B to D take a pad's trigger remaps and digital stick bindings as port A does. `QILIN_PRESS` repeats take a hold (`<button>@<first>-<last>/<every>+<length>`); malformed and overflowing ones are refused.

### Fixed

- Build and tools review: CMake stops on `QILIN_PLAYER_KIT` without the host layer (no kit was made, silently) or with `QILIN_SANITIZE`, and sanitizer builds stop at the first report (`-fno-sanitize-recover=all`); `tools/check/check_natives.py` fails (exit 2) on a folder `qilin lift` didn't write or a game folder without `build.hpp` instead of passing with nothing checked; `tools/build_shaders.py`, `fsr_spirv.sh` and `smaa_spirv.sh` show glslang's errors (they were thrown away), no longer truncate the committed file when a shader fails, and write LF on Windows; CI checks that no ignored file is tracked.
- Documentation checked against the code: the renderer test's name (`dreamcast_render_test`), `QILIN_SCALE`'s default and range, and the driver and diagnosis switches `QILIN_NO_DYNAMIC_BLEND`, `QILIN_NO_PRESENT_WAIT`, `QILIN_INPUT_LOG`, `QILIN_SOUND_STATS` (`docs/runtime.md`); `tools/check/` and `tools/player-kit/` described as they are, and the fetched dependencies listed in full (`README.md`).
- Shinobi review (`shinobi/`): the allocator refuses a size that wrapped near 4 GB, and its walks are bounded; a free of a block outside the heap, misaligned, already free or merged into a neighbour stops naming it (the guest's walk looped for ever); the heap's set-up must be RAM; the interrupt chains' links, `chain_remove`'s index, the scheduler's thread count, an odd GD-ROM destination outside RAM and a clock month outside 1 to 12 stop by name; the host clock and the threads' set-up and joins are checked; a language above 5 is refused; the boot file must fit in RAM.
- `QILIN_TIMEOUT`, `QILIN_DUMP`, `QILIN_RAM_DUMP` and `QILIN_STACK` check what they are given (a number in range, an address in RAM, a write that worked, an r15 on the main stack) instead of reading past RAM inside the stop report; `QILIN_TRACE_HUD=0` is off.
- New `toycommander_shinobi_test` and `toyracer_shinobi_test` (ctest): the shared natives at each game's addresses (allocator, chains, clock, scheduler, GD-ROM checks, copy and fill, settings).
- Toy Racer: Shinobi's date-to-count (`0x8C0C6088`) counted every date 65,536 years late (the guest's literal `0xF862` is sign-extended); a month outside 1 to 12 stops; the C runtime's start and end tables are checked for bounds before their functions are called.
- Disc reader: ISO 9660 files that are interleaved or carry an extended attribute record, and a root directory with one, are refused by name (their data isn't where the record says); from Metropolis Street Racer's reader.
- Runtime review (shared `dreamcast/` and `host/` code): changing anisotropic filtering no longer frees a let-go texture's descriptor sets a second time (the pools' reset had taken them back already); every Vulkan enumeration's result is checked and a queue family whose presentation support can't be confirmed is no longer chosen; a refused fullscreen switch or window move is said in the log and under F1 → Display instead of nothing happening.
- F1 menu: a capture's time stamp no longer uses `localtime`'s shared buffer; a restore's failure note shows under the previous saves, not under the controls table; "Refresh previous saves" is drawn from the first frame; the sound devices are listed again each time the list opens (a headset plugged in since shows up); an anisotropy above the GPU's limit says what is used, as MSAA does.
- Clearer messages: the console flash, the memory card and the settings file are named, with their sizes, when they can't be read or are the wrong size; anisotropy has one sentence for every wrong value; a failed `.ini.bad` copy, an unwritable `QILIN_SHOT` file, a refused G2 DMA, an invalid sound buffer and unknown key names say what and why, in the log file too; the save folder's message names only what this system reads.
- Quitting from the F1 menu, or closing the window while the menu or the app was parked, keeps the pipelines made since the last save, as closing the window during play did.
- Faster: silent ADPCM voices are skipped as silent PCM ones were; YUV textures (movies) convert in whole numbers, bit for bit as before; capture PNGs build their rows in place; the vblank timer no longer wakes once per missed frame after a stall. New tests: YUV422 against the manual's conversion, the tile accelerator's sprites, user tile clips with modifier volumes and two-volume intensity colours, and settings, tar and file-store edges.
- Sound: a one-shot sound effect that had played to its end could stay silent when the game next started it through "play several" (driver command 0x9C). The driver's key-off of an ended channel lost its KYONEX strobe when key-on and key-off became a strobe, so the channel stayed keyed on.
- Development switches that name a file (`QILIN_SHOT`, `QILIN_WAV`, `QILIN_RAM_DUMP`) take a path with any characters on Windows: they were read with `getenv` and opened with `fopen`, both in the ANSI code page, so a folder outside it (in Japanese, say) couldn't be named. `qilin_paths_test` writes one under a Japanese, Cyrillic and accented folder. (Metropolis Street Racer's b68e3ff.)
- `QILIN_TRACE_SOUND=1` also logs each CD audio play (its tracks and repeats), beside the driver's commands.
- VMU: a block read between a block write's parts and its write done returns the parts already written, as a VMU writes each part as it arrives; it returned the block as it was before the write.
- Sound and errors, from Metropolis Street Racer's host: a sound device chosen by name that stops asking for sound (unplugged, a Bluetooth headset gone) is left for the system's default within a second or two; it stayed silent for the rest of the run, as no SDL call fails. The host layer's fatal errors (Vulkan, SDL, the sound device) end the game through its own fatal path, so they reach the log file too, and the system's volume mixer shows the game's name. `qilin_audio_callback_test` stops a device and `qilin_vktest` checks a lost device's message.
- Disc reader: a raw sector past 99 minutes is read. A GD-ROM's high-density area runs to about 122 minutes, and past 99 the header's minute goes on with a hex tens digit (0xC1 is 121); the sector-header check taken from Metropolis Street Racer refused it as invalid BCD (found on 18 Wheeler's disc, whose boot file starts at sector 547,944). `qilin_tests` reads a `.gdi` track at sector 460,000.
- Disc reader: names from the disc that Windows would change when extracted (a trailing space or dot), read as a stream (`:`), refuse (`<>"|?*`, control characters) or open as a device (`NUL`, `CON.BIN`, `COM1`…) are refused, so two disc names can't extract to one file; a directory reached twice is reported as a loop. A file name ending in a bare dot (`README.;1`) loses the dot, as in the sister projects.
- Settings: a key whose name has a `#` or a `,` in it (`#` on UK keyboards, `,`, `Keypad #`, `Keypad ,`) is saved in double quotes (`key:"#"`) and read back whole, where the menu used to write it bare and the next start cut it at the `#` or the comma (Metropolis Street Racer's review fixes, 2026-12-08).
- Controls: a key name SDL doesn't know (a typo in the settings file) is reported in the log instead of leaving its binding dead without a word; a pad trigger bound to any control no longer also drives its own Dreamcast trigger; `internal_scale = Auto` is read in any letter case.
- Display: the window's pixel format is chosen even when the game starts minimised (the settings menu's pipeline is made for it at start-up and was left undefined); a surface that later changes format under the menu, or offers no format, present mode or composite-alpha mode, stops with the reason instead of waiting silently.
- PowerVR: the background plane's bounds check covers every word its vertices are read for. `QILIN_WAV` stops with a message at the WAV format's 4 GB limit and on a failed write.
- A sorted translucent list's depth writes hide nothing: in auto-sort mode one translucent polygon's depth write no longer keeps a farther one sent after it out (Metropolis Street Racer's issue 6, its fix d033b7d). A presorted list keeps its writes; `dreamcast_render_test` checks all three orders.
- PowerVR: `PT_ALPHA_REF` starts at its reset value, 0xFF, so only opaque punch-through texels pass until the game sets its own threshold (18 Wheeler's fix 2ff3f5b; Toy Commander sets it, Toy Racer's boot file has no constant store to it).
- Disc reader: a GD-ROM `.chd`'s track list read as chdman writes it: FRAMES includes PAD, the unused gap between tracks, and each track is aligned to four frames on its own in the file (18 Wheeler's fix 7e419db, checked there on chdman's images of a real disc).
- Sound: the chip's DAC18B mode (MVOL bit 8) scales the mix down by its two extra bits, and a soft limiter replaces the hard clip at full scale (18 Wheeler's 25196dd).
- SH-4 timers (Metropolis Street Racer's 9611f55): a tick is exactly the prescaler's period, and writing `TCOR`, `TCNT`, `TSTR` or `TCR` no longer loses an underflow already counted or restarts a timer whose setting didn't change.
- PowerVR2 DMA (Metropolis Street Racer's 9611f55 and d70bcbf): PVR-DMA in both directions, channel 2 through either texture path as `LMMODE0`/`LMMODE1` choose, and the G2 DMA's channels into sound RAM and the sound chip's registers; main RAM through any of its views, a word at a time across a mirror's end.
- Presentation (the same): a picture the window can't take yet (a busy GPU, a swap chain not ready, a hidden or minimised window) is tried again at the next blank instead of counted as shown, and time spent hidden is no longer a frame interval. The menu shows the last presented picture again without uploading it.
- Sound (the same): a loop ends at the first sample outside it, a KYONEX strobe is cleared once acted on, the mix is brought up to date before a register write that changes it, and the monitor registers (0x2810, 0x2814) read and write at any width.
- Saves (the same): the memory card's file is staged and committed whole and a failed write is told to the game; flash memory is committed after each write; Maple DMA's spans are checked before use; a damaged save backup no longer takes one of the five usable slots; an invalid control binding no longer hides a later valid one.
- Disc reader (Metropolis Street Racer's d70bcbf, by hand): track sheets over 1 MB or with a NUL, more than 99 tracks, a `FILE` with an empty or misplaced name, a `TRACK` line with extra words and an over-long CHD track description are refused, as is an ISO 9660 directory naming one file twice in different case.

## [0.10.3] - 2026-12-08

### Changed

- Native **Options → Display → Screen Borders** follows the current viewport, including its rounded preview panel and adjustment cursor. Race HUDs use each local player’s safe rectangle, keeping icons, counters and shadows together in split screen.
- Menu text and 3D selectors fit proportionally on portrait displays, including pause/resume.
- Shared camera/renderer geometry accepts portrait, square and ultrawide viewports, fitting overlays proportionally on narrow screens and bounding image extents by GPU limits.
- The shared system-bus revision register now reports retail hardware, allowing Shinobi to enable controller port D.
- Shared settings read Toy Commander's retired `hud_placement`, `hud_inset_x` and `hud_inset_y` keys without a warning.

## [0.10.2] - 2026-12-08

- Shared SH-4 `ftrc` conversion now returns the specified invalid-conversion sentinels instead of stopping when FPU traps are disabled.
- Hardened disc and boot-file reads and launcher validation; Linux packaging builds the launcher cleanup test before running CTest.
- Fixed the shared renderer's MSAA transparency seams: sample coverage is preserved and transparent fragments are blended per sample before resolving. GPUs without optional post-depth coverage support use triangle sorting with MSAA; the Vulkan 1.3 baseline is unchanged. Includes GPU ribbon, occlusion and fallback regressions.
- The shared renderer supports optional per-player HUD placement for Toy Commander. Toy Racer keeps its existing placement and does not show the new controls.

### Fixed

- Keep compiler cache entries separate when source paths, compiler arguments, or environment overrides differ.
- Preserve complete launcher records during concurrent writes. Keep both streams when child output and errors share a log.
- Validate update names and sizes, honor cancellation before unpacking, and preserve files when a new launcher name is already in use.
- Validate headless screen size, render scale, and screenshot intervals before using them.
- Fix SH-4 square root handling for subnormal inputs and expand float-to-integer conversion coverage.

## [0.10.1] - 2026-12-07

- Windows downloads keep settings, saves, logs, captures and caches in `data/<game>/` beside the launcher, preserved through updates and recompilation (issue #5). The switch from AppData starts fresh once and leaves the old files alone; `QILIN_SAVE_DIR` still overrides the location.
- Ported Road Rage cache-persistence handling: checked synced replacement preserves the previous cache on failure, pending writes retry without another pipeline, and shader compilation during a save remains pending.

### Changed

- Updated the project code and documentation notices to all rights reserved.

## [0.10.0] - 2026-12-04

### Added
- **F9 captures the next frames for a bug report**: the next four pictures shown as PNG (with the settings menu open, the paused one; with the game showing no new picture for a second after F9, the picture as it is, marked as stuck), the log so far, the settings and what the program knows of the machine, in one `.tar` in `captures` in the data folder; where it went is shown on screen and logged. F9 can no longer be bound to a control. From Mario Kart: Double Dash!!'s and Ridge Racer 7's, with their writers' test (`qilin_capture_test`).
- **The game keeps a log of its own**: `toycommander.log` (`toyracer.log`) in the data folder for this run and `.old.log` for the run before, so starting the game again after a crash keeps what the crash said, and a game started without the launcher leaves one too. It holds the log's lines, fatal errors, stop reports and crash lines, as stderr does (from Punch-Out's and Ridge Racer 7's). The iPad keeps its `log.txt`.
- **A crash says what happened**: a fault in the port's own code now leaves a line with what it was and where (on Windows, Linux and macOS), and an error nobody handled leaves its message, in the launcher's `run.log`; before, the window just closed (the Windows half from Metropolis Street Racer). On Windows the crash filter hands on to the C runtime's own, which is what brings an uncaught exception to that message (found by APB's crash test).
- **A sound device setting** (the menu's Sound section, `sound_device` in the settings file): the system's default, followed when it changes, or one by name, from the next start. A device that isn't there falls back to the default (from Metropolis Street Racer). A named device unplugged while playing stays silent until the game is started again.
- **A low latency setting** (on by default; the menu's Display page, `low_latency` in the settings file): with vsync, the window keeps the fewest pictures the driver allows, so at most one finished picture waits for the display, a refresh less lag where the driver can't bound the queue itself (MoltenVK, a Raspberry Pi's driver). Off: one more, smoother where the graphics processor's time varies (from Metropolis Street Racer).

### Changed
- **Play on iPad copes with a game whose iPad app asks for entitlements** (launcher 6; this game's asks for none, so nothing changes for it: the change is for the sister projects that share the launcher). When signing fails with a free Apple ID's team, or Xcode says it refused an entitlement, the app is built again without them and the player is told what that may cost; a kit whose game can't do without them has a free team told before building that a paid Apple Developer Program team is needed. For such an app the launcher no longer says only that a free Apple ID works (`tools/player-kit/launcher/ADOPTING.md`, "Entitlements").
- **Hardware registers are found faster**: an access outside RAM (the PowerVR2's, the sound chip's, the timers') looks its device up in a table of 64 KB pages instead of searching the list of devices (from Metropolis Street Racer; not timed here).
- **A mistake in the settings file no longer stops the game**: the lines that read are kept, the others go back to their defaults, the file as it was is kept beside it as `.ini.bad`, and the log says which lines. A setting left over from another version is enough to need this (from Mario Kart: Double Dash!!'s 0.1.6).
- **A data folder that can't be written no longer stops the first start**: the game plays with the default settings and the log says they won't be kept.
- **A graphics error names itself**: a failed Vulkan call is reported by its result's name, and a lost device or exhausted memory says what to do about it (from Mario Kart: Double Dash!!'s host).
- **The downloads are checked harder before a release**: the Windows zip's files, its file list and its game details are checked; the Linux check starts the stand-in game, and the macOS check tests how the launcher asks the recompiler about a disc; and a release tag whose version isn't the one in `CMakeLists.txt` is refused. Nothing changes in the downloads themselves.
- **The repository's text files have one line ending everywhere** (`.gitattributes`): a Windows checkout's shell scripts now run from Git Bash or WSL.

### Fixed
- **Sound no longer stops after about five days of play, and the game's clock can't jump when the settings menu opens or closes**: the clock's pause and resume are now read as one consistent state by the sound thread, and the conversion from time to sound samples no longer overflows (from Metropolis Street Racer's 0.9.3, with its test).
- **A damaged copy in the saves' history can no longer replace a working save**: a backup that isn't a complete 128 KB image is refused, whether the restore is asked from the menu or by a hand-written `restore-save.txt` (from Metropolis Street Racer's 0.9.2).
- **A memory card's buzzer command is answered** instead of stopping the game, and any other command the card doesn't know is named in the log before the stop (from Metropolis Street Racer; neither game is known to send one).
- **A screenshot that can't be written stops the run with a message** (`QILIN_SHOT`, a development switch): the picture is written in one piece and the write is checked, where a full drive used to leave cut-off files without a word (from Metropolis Street Racer).
- **A display or graphics device with a `#` in its name is remembered**: the settings file writes such a name in double quotes, where it used to be cut at the `#` as a comment and lost at the next start.
- **A refused value in the settings file leaves nothing of itself behind** (`anisotropy = 3` no longer stores 3, a control with one bad input keeps its old list).
- **The window survives more of what a desktop does to it**: a lost Vulkan surface (the display driver restarted, the window moved to a display another graphics adapter drives) is made again instead of ending the game; a compositor that stops handing out images costs a dropped picture, not a frozen game; a swapchain that stays "suboptimal" is rebuilt three times instead of at every frame; a display change or a restored window rebuilds it; and the settings menu no longer spins a processor core while the window is minimised (from Mario Kart: Double Dash!!'s host).
- **Full screen switched with F11 or Alt+Enter is remembered at the next start**; before, only if the settings menu was opened afterwards (from Mario Kart: Double Dash!!'s 0.1.5).
- **Moving a full-screen window to another monitor from the menu stays there** when the desktop's refresh rate isn't a multiple of 60 Hz: the full-screen mode is chosen on the display being moved to (from Billy Hatcher's host).
- **A mouse click in another program's window is no longer a press in the game**, and integer scaling can't divide by zero for a picture too narrow to have a width (from the sister projects' hosts).
- **On iPad, a log file that can't be opened no longer silences every later message**: the log is opened first and then put in stderr's place (from Billy Hatcher's host).

## [0.9.2] - 2026-11-29

### Added

- The launcher supports controller navigation. Use the D-pad or left stick to move and A/Cross to select Play, build options, or updates.

### Fixed
- **Messages about the data folder and texture packs work when your Windows user name has characters outside the system's code page** (Japanese or Cyrillic on an English Windows): the paths in the messages are written in UTF-8 instead of with question marks for those characters (an MSVC build stopped on them instead), and a texture pack file is matched by its name the same way. A test now saves and reads a memory card and a settings file in a data folder with a Japanese name.

## [0.9.1] - 2026-11-28

### Fixed
- **The launcher's build cache works when your data folder's path is very long**: past Windows' 260-character limit it used to fail without a word, so every build compiled everything again; a file it can't cache is now noted in build.log (launcher 4).

## [0.9.0] - 2026-11-28

### Added
- **Play on iPad**, in the Mac download: with Xcode (free, from the App Store) and your Apple ID (a free one works), the Mac app builds Toy Racer for your iPad from your disc, installs it and copies the disc over; on the iPad it finds the disc itself and plays with a controller (Xbox, PlayStation or MFi). With a free Apple ID the iPad app works for 7 days at a time: the Mac app shows until when, and reinstalls it in one click.

## [0.8.0] - 2026-11-28

### Added
- **Linux downloads**, for x86-64 and for ARM64 (the Raspberry Pi 4 and 5 on the 64-bit Raspberry Pi OS): unpack, double-click `Play Toy Racer`, choose your disc. The compiler comes with it (zig); the launcher can add the game to the applications menu.
- **A macOS download**: one disk image for Apple silicon and Intel Macs (macOS 14.5 or later), `Toy Racer.app` to drag to Applications. It builds the game with Apple's free command line tools, and offers Apple's installer if they're missing. The app isn't notarised: the first time, open it from System Settings, Privacy & Security, "Open Anyway".
- **A check before building that the graphics driver has Vulkan 1.3**, with what to do if it hasn't (on a Raspberry Pi: update Raspberry Pi OS).

### Changed
- **The launcher builds no more files at once than memory allows**, so a computer with little memory (a 2 GB Raspberry Pi) builds slowly rather than running out.
- **The launcher starts faster**: it remembers what it has checked of the download instead of reading it all at every start.

## [0.7.1] - 2026-11-28

### Changed
- **The download's folder stays tidy**: unzipped over an older version, it removes at its first start what that version left behind (the `.bat` of the first downloads, Ninja, files the new kit no longer has: `kit\files.txt` lists every file a release holds). The disc an older version remembered is kept. Only the launcher's own files are touched.
- **Only what you need at the top of the folder**: `Play <Title>.exe`, `README.txt`, `LICENSES` and `kit`; the built game and its logs are in `work\`. The executable kept from before a new build is deleted once the new one has run and closed normally.

### Added
- **An icon** for the launcher and the game, with the file details Windows shows in Properties, and a manifest (runs without administrator rights, sharp on high-DPI screens).
- **"Add a desktop shortcut"** in the launcher.

## [0.7.0] - 2026-11-27

### Added
- **Disc images as `.gdi` or `.chd`**, as well as a Redump `.cue` with its `.bin` tracks. A `.chd` is read with libchdr (BSD licence); its licence and those of what it bundles are in the download's `LICENSES` folder. Each data track is placed by the addresses written in its own sectors, so a `.gdi` whose last track is listed at its pregap's end or its start reads the same.
- **A plain message before building on a nearly full drive**: a build needs about 2 GB.

### Changed
- **A faster first build**: the recompiled code is split into 64 files of about equal size, compiled side by side on every core, the biggest first; the launcher compiles them itself (no console windows; the compilers' output goes to `work\build.log`).

### Changed
- **The Windows download starts with `Play Toy Racer.exe`**, a window in place of the `.bat` and its console: choose your disc (or drag it onto the window) and it says at once whether it's the right disc, the other game's or another version; a progress bar while the game is built; Play; and Check for updates, which installs a newer release from the Releases page and leaves the old one working if anything fails. The disc is remembered in `%LOCALAPPDATA%\qilin\toyracer`, and compiled files are cached there, so a new download folder or an update recompiles only what changed. Ninja is no longer in the download.

## [0.6.0] - 2026-11-27

### Added
- **A ready-made Windows download on the Releases page**: the first version published there as a GitHub Release, so playing needs no build tools or GitHub account.

### Changed
- **The game no longer keeps a CPU core busy while it waits**: the game's thread used a whole core spinning in the graphics library's waits for the GPU; it now sleeps until the interrupt it waits for. About three quarters less CPU in a mission, the same frame rate and pictures.
- **Fewer GPU commands a frame**: each draw sets only the state that differs from the draw before it. The same pictures. Not timed yet.
- **Faster texture updates**: a texture that changes every frame (movies, pictures drawn by the game) is read, decoded and uploaded with fewer passes over its data and less work a texel. The same pictures. Not timed yet.
- **Less work in the sound driver**: its per-frame pass brings the sound up to date once, not once or twice for each playing channel. Not timed yet.
- **One copy of the natives both games share**: 35 small replacements (memory fill and copy, the allocator's entry points, the console settings, timer and cache calls, the interrupt set-up) that each game had its own copy of now live once in `shinobi/src/library.cpp`, at each game's addresses. No change in behaviour.
- **Cheaper calls to native code**: each replaced function finds its native once instead of on every call, and the release build no longer compares every register before and after it (development builds still check). Not timed yet.
- **Faster loading**: the disc's data is read a request at a time with its file kept open, instead of opening the file again for every 2 KB sector, and copied into memory in one go. Not timed yet.
- **Less register traffic in the recompiled code**: a function stores back only the registers it changes, and after a call reloads only those the callee may change (3% to 6% fewer of each across the game's code). Not timed yet.
- **Less data sent to the GPU a frame**: a smooth-shaded strip's vertices are sent once and its triangles as indices, instead of three copies of each inner vertex (a quad's data 26% smaller, a ten-vertex strip's 51%). The same pictures. Not timed yet.
- **Faster texture decoding**: a twiddled texture's texels are placed by two small tables a level rather than a loop over the bits for each texel (16-bit, paletted and compressed textures). The same pictures (checked for every size). Not timed yet.
- **Faster calls through pointers**: an indirect call's target is looked up in a small cache before the function table's binary search, so a repeat (the usual case: object and callback tables) is one compare. Not timed yet.
- **Fewer loads in lifted code**: each function keeps guest memory's base in a local rather than reading the global again after every store (a store through a byte pointer could, as far as the compiler knows, change it). Not timed yet.
- **Calls into native code save fewer registers too**: each native's registers are worked out from its source (50 of Toy Commander's 61 natives, 70 of Toy Racer's 83), so a call to one, or to code that reaches only such natives, stores and reloads only those; a native that changes any other register stops the game, naming it. Stores and reloads around a direct call: 22.5 on average in Toy Commander (23.7 before, 33.8 originally), 22.1 in Toy Racer (25.3, 34.1). Not timed yet.
- **The renderer builds a scene while the GPU finishes the previous one** (not timed yet): it waited for the GPU before converting the scene's vertices and decoding its textures; now it waits only when it reaches what the GPU's work in flight uses.
- **Less work around calls between lifted functions** (not timed yet): a direct call stores and reloads only the registers the function called (and what it calls) can read or change, instead of all of the caller's: 30% fewer of those around Toy Commander's 11,223 calls, 26% around Toy Racer's 12,561. The same code otherwise.
- **The two games' system layers are one copy** (`shinobi/src`): the start-up and the replacements of Shinobi's allocator, interrupt chains, clock, GD-ROM calls and threads, which each game had its own copy of, differing only in addresses; each game now gives its addresses in its `build.hpp`. The same natives at the same addresses as before.
- The recompiler keeps each supported build's facts (regions, replaced functions, known entries, data blocks, indirect call tables) in one record, found once by the boot file's hash; the lifted code is byte for byte what it was.
- README rewritten to the layout shared by the QilinRecomp projects: what works and how to build and play it, without the development history.

### Added
- **Texture packs**: `dump_textures = true` saves every texture the game draws to `textures/dump` in the data folder as `<width>x<height>_<hash>.png`; PNG files so named in `textures/load` (or folders in it) are drawn in those textures' place, at any size (`texture_packs`, on by default). Both on the menu's Graphics page, with a Reload button that reads the folder again while the game runs; a texture is hashed only while there are replacements or a dump, and replacements are read on a thread of their own, so a large pack doesn't stall the game (the original shows until its replacement is ready).
- **Multisample anti-aliasing**: `msaa = 1, 2, 4 or 8` in the settings file and "Anti-aliasing (MSAA)" in the menu's Game page, at most what the GPU has, changed while the game runs. The `desktop` preset has 4x; `original` and `low-end` none. Polygons' edges are smoothed; the translucent list's per-pixel sort blends after the samples are resolved, so its own edges stay as they were. A race's two renders a frame each resolve only their own lines.

### Fixed
- **A render could draw the next scene, half built** (shared with Metropolis Street Racer--QilinRecomp, where it showed): the tile accelerator kept one scene, and a game that builds its next scene's lists in a second parameter buffer while the last renders, and starts that render late, had the new scene drawn with only the lists sent so far (MSR at 144 frames a second: no trees, fences, shadows or HUD on most pictures). The tile accelerator now keeps the scene finished in each parameter buffer (TA_ISP_BASE when its lists began), and STARTRENDER draws the one PARAM_BASE names; with one buffer, as before. A finished scene goes into its own buffer's slot, else a free one, else the one kept longest. Not seen in either game here; not run.
- **The SH-4 timers count smoothly**: a timer moved in steps of 12 or 13 ticks (whole microseconds); it now counts every tick of guest time.
- **Two crashes that could have happened are fixed**: an error in the sound driver's work on the mixer thread now gives a report instead of a silent exit, and clearing memory through RAM's uncached addresses no longer crashes.
- **The console flash memory's save history keeps whole saves**: a copy was kept before each 64-byte write, so one save filled the history's five copies with itself half-written; now one copy is kept a save, as the memory card does.
- **CD music no longer reads the disc with the sound lock held**: the next 0.2 seconds are read ahead in the background from a track file kept open, instead of opening the file and reading while the game's thread waits for the sound chip.
- **The texture cache lets go of textures unused for a while** (1,200 renders): it kept every texture ever drawn, each with its own GPU memory and descriptor sets, which over a long session could reach the device's allocation limit.
- **Less memory traffic a render**: a render draws, stores and resolves only its own area (a race's two renders a frame each their own lines), instead of loading and storing the whole picture; with multisampling, one shared multisampled image whose samples are never stored, instead of one kept per frame buffer for nothing.
- **The sound chip's interrupt from position events** is no longer raised from the mixer thread into the system bus's status register while the game's thread reads and acknowledges it (it could be lost); it waits in a mailbox the game's thread takes in.
- **A stop's report and exit code** are no longer at risk at the end: the program ends without static destructors while the sound mixer and the display's threads still run (after a stop, at the game's end and on a fatal error).
- **`qilin lift` fails if any function wasn't lifted**, and the FPSCR mode pass stops `qilin` if it doesn't settle, instead of going on with modes that could be incomplete.
- **Builds with zig's Clang on Windows**: CMake no longer scans the C++ sources for modules (the project has none), which needed `clang-scan-deps` and stopped the build before it compiled anything.
- **Widescreen from the first frame**: the picture stayed 4:3 until the game's options were changed or loaded from a save (the game widens its camera only then); it's now widened from the start, and follows the window when it's resized. A race checked at 21:9.

## [0.5.1] - 2026-11-22

### Tests
- The five-controller regression identifies the promoted device by its input rather than its display name: SDL's Xbox mapping may give every virtual pad the same name. It checks admission before a new press, then verifies that the fifth pad's unique button reaches only port A. Controller runtime behaviour is unchanged from the preceding version.

## [0.5.0] - 2026-11-22

### Fixed
- A controller that pressed while all four ports were full remains eligible for a vacant port. It no longer needs another unplug/replug; connected players keep their assignments.
- Rumble uses a renewable 300 ms lease rather than a 60-second command. Constant-strength vibration renews every 100 ms; stalled producers expire, disconnect/order reset stops motors, and non-finite strengths stop vibration.
- Destroying a display releases its own video/gamepad subsystem references rather than calling global `SDL_Quit`, preserving audio owned by another component.
- Missing playback devices and recoverable stream-operation failures no longer terminate the game. Output is retried at most once per second, stale queued sound is discarded, and saved volume/mute settings are applied before restarting playback. Stream lifecycle is serialised separately from the callback's SDL lock; callback errors are reported on the originating thread.
- Save history refuses linked folders that the restore validator would reject. Snapshot inspection/listing/pruning failures are reported instead of silently succeeding. Restore requests are bounded to 1024 bytes and accept UTF-8 BOMs/CRLF while still rejecting multiple lines or embedded NULs.

### Tests
- Added real SDL startup-failure/recovery and subsystem-reference checks alongside the concurrent callback/format/volume stress test.
- Extended the graphics-backed pad test with five-controller promotion, rumble renewal/expiry and audio ownership across display destruction. Linux CI requires it to run.
- Added linked-history, Windows-edited restore-request and oversized-request regressions. [Validation record](../docs/validation-0.12-0.5.md).

## [0.4.0] - 2026-11-22

### Fixed
- The Windows launcher hashes files through streamed .NET SHA-256, including headers, compiler, manifest and launcher content. Runtime-only updates force a link even with older timestamps; header/compiler/CPU changes invalidate compiled objects. `-Rebuild` cleans generated outputs, and choosing a disc on the quick path remembers it.
- Windows command lines are decoded from UTF-16. Disc, CUE track names, lift/extraction/output folders, save directories and menu paths use explicit native/UTF-8 conversion. New launches retain literal Unicode and shell metacharacters; stdout and stderr go to `run.log` and `run-errors.log`.
- VMU packet writes check bounds, the existing image size, seek, write, flush and close. Failed opens no longer fall back to truncating an existing file. Card and flash loads distinguish missing files from unreadable/malformed ones and bound reads to the image size.
- Settings, flash and save-history copies share checked, flushed file storage with unique temporary files and replacement on success. Failed copies preserve the destination. Settings accept UTF-8 BOMs and refuse to overwrite unreadable existing files with defaults.

### Tests
- Added storage tests for Unicode paths, bounded reads, packet writes, malformed images, multi-chunk copies, copying to self, failed replacements and Windows locked destinations. Settings/history tests cover Unicode folders, repeated replacement and BOMs.
- Windows CI requires real-Ninja launcher checks for both games: stale timestamps, header/compiler/CPU changes, unchanged reuse, forced rebuild, locked-update recovery, Unicode child arguments and the real recompiler's Unicode input/output paths.
- Added optional `QILIN_SANITIZE` for GCC/Clang. [Validation record](../docs/validation-reliability-2026-11-22.md); no complete-game compatibility claim is made.

### Added
- **Movies are never stretched** (shared with Toy Commander, whose 4:3 movies stay 4:3 in its 16:9 mode); Toy Racer has no movies, so nothing changes in its pictures.
- **The picture as wide as the screen**: the game's camera is widened as far as the screen is wider than 4:3 (16:9, 21:9, up to three times as wide) and the scene drawn that wide; the HUD and the menus' text keep their shape, in the middle. Nothing is stretched, and (Toy Commander's) movies stay 4:3. The game's own 16:9 option no longer changes anything.

## [0.3.0] - 2026-11-22
The game runs into a race and is driven there with a controller: from its start-up through the menus, drawn by the Vulkan 1.3 renderer with everything the PowerVR2 draws, with sound, CD music, saves, the settings menu, four controllers and the Jump Pack, built in Toy Commander's repository from the code the two games share.

### Added
- **The translucent list sorted for each pixel** in auto-sort mode, as the hardware does: where translucent surfaces cross (smoke, glass, effects in Toy Commander's missions) each pixel blends them from the farthest. Devices without fragment-shader atomics keep the sort by triangle.
- **CI runs the graphical tests**: on Linux, under Xvfb and Mesa's software Vulkan, the renderer's, the Vulkan layer's and the pads' tests run on every push instead of skipping (`QILIN_REQUIRE_GRAPHICS=1` makes a skip a failure), as in Punch-Out's CI.
- **The saves' history** (from Punch-Out's): before the memory card or the console's flash memory changes, a copy is kept (the five latest of each); the menu's Game page lists them and can restore one and restart. The flash memory is now written through a temporary file, so a crash mid-write leaves the old one.
- **A modifier volume's user tile clip**: the volume counts only inside (or outside) its clip, for the opaque volumes (in the stencil) and the translucent ones (in the fragment shader's test); the render test checks both.
- **Controllers take their ports by their first press**: a virtual pad or a wheel listed first no longer takes port A from the real controller; a controller plugged in to replace an unplugged one takes its port; the menu shows each port's controller and can choose them again.
- **From Punch-Out's later work**: the sound queue that can't come to lag the picture (bounded, emptied by SDL's callback as the device plays; a new test runs it under SDL's real callbacks); input and rumble ignored while another window has the keyboard; settings for anisotropic filtering (the textures the game filters; 16x in the desktop preset), rumble strength, volume and muting when unfocused, in the file and the menu.
- **The rest of the PowerVR2's drawing** (`renderer.cpp`, `pvr.frag`, `ta.cpp`): the two-volume mode (a polygon's second volume drawn inside the modifier volumes, opaque, punch-through and translucent), vertex fog, the fog table's second mode, the colour clamp and the user tile clip. The render test checks each. Neither game's scenes so far use them.
- **Table fog is drawn** (`renderer.cpp`, `pvr.frag`): how the PowerVR2 picks a fog value from a pixel's depth was measured against the emulator as a black box (`qilin_dcref --fog`, a probe that sets the chip up itself and reads its renders back), and our own definition (`renderer::table_fog`) agrees with all 4,200 bands it drew, to within the 16-bit format's rounding. Polygons in fog mode 0 now go towards the fog colour by the table's value at each pixel's depth; the render test checks it. Nothing changes in the scenes seen so far, whose tables leave it invisible.
- **Fog is reported only where it could show**: table fog whose table is 0 everywhere has a fog factor of 0 at every depth, so drawing those polygons unfogged is already exact (Toy Racer's races). Both games' menus have a table with only its first entry set, which the renderer still reports, because how depth picks an entry is still to be measured against the emulator.
- **Every replaced function its lifted code can reach has a native** (`tools/check/check_natives.py`, new): Shinobi's copies over the G2 bus are lifted, and the expansion port's callbacks stop (only a network library that found a device reaches them).
- **The console's flash memory** (`dreamcast/src/flash.*`) under Shinobi's flash functions, now lifted; the network libraries' software helpers lifted; natives for the web browser's loader (stops: another program), the boot ROM exit (quits), part of Shinobi's shutdown, the extension check's answer and the modem library's handler table and poll. 4 replaced functions its lifted code can reach have no native yet: Shinobi's G2 bus DMA and the callbacks on event 0xB60.
- **Toy Racer: 15 more natives, and its GD-ROM calls as Toy Commander's** (`toyracer/src/`): its CD audio now plays through the sound chip; the interrupt chain's removal, the clock's exit, the sound mode, Shinobi's call on its own stack and the date-to-count conversion the game calls are natives; three software-only Shinobi ranges are lifted, as in Toy Commander. 19 replaced functions its lifted code can reach have no native yet (`docs/toyracer/runtime.md`).
- **Every byte of Toy Racer's boot file accounted for**: 5,140 functions, 4,053 lifted, 1,087 replaced, none left, and 0 unknown bytes in every region (`docs/toyracer/code-analysis.md`, "Every byte"). Three general changes came with it (`docs/recompiler-core.md`, "Three more rules from Toy Racer"): a layout's entry is tried even after a pointer guess at the same address failed; filler shorter than 32 bytes that ends on a 32-byte boundary is padding; and the FPSCR mode pass follows a branch into a delay slot, so the instructions after such a slot get a proven mode. Toy Commander's lift output is unchanged.
- **Toy Racer's own sound driver** (`dreamcast/src/aica.cpp`): Toy Racer's `AUDIO64.DRV` is version 1.90h.2, Toy Commander's 1.80d.2. The stand-in now knows both, from the offsets table the installed image publishes, and stops on any other: 1.90's records are elsewhere in sound RAM, its open closes first, its level is the total level, its sends set the direct level, and its stops drop events (`docs/runtime.md`, "Two versions of the driver"). Position events (commands `0x92` and `0xAD`) are now done as both drivers do them, posting the port's number as a message when the channel passes them; Toy Racer uses them, and stopped at its first one.
- **The lift step quotes its paths**: a Redump dump's name has parentheses and commas, which broke `-DQILIN_<GAME>_BOOT=<the .cue>`.
- **One repository for Toy Commander and Toy Racer, a program and a release for each** (the owner, 2026-11-21: "one repo, two releases"): the code both games share is `dreamcast/` (the hardware the port provides, the renderer, sound, the controller, memory card and Jump Pack, the settings file and menu), each game's own is `toycommander/src/` and `toyracer/src/`, and the recompiler knows both builds (`qilin info`, `layout`, `lift`). `qilin` now also takes a disc's `.cue` wherever it takes a boot file, reading the boot file from the dump.
- **A Windows download for each game** (`tools/player-kit`, `.github/workflows/player-kit.yml`, as Punch-Out's): `ToyCommander--QilinRecomp-X.Y.Z-windows-x64.zip` and `ToyRacer--QilinRecomp-X.Y.Z-windows-x64.zip`, nothing from the game in either. Unpack, double-click `Play <game>.bat`, choose your own dump's `.cue`: the bundled recompiler lifts its boot file and the bundled compiler (LLVM-MinGW) links it with the prebuilt rest of the game, once. Each game's tag builds and attaches its own.
- **Each game's program is checked without its disc**: its whole program but the lifted code is the library `<game>_game`, linked in every build with an empty function table (`<game>_link_check`), so CI compiles and links both games with every compiler.
- **The GD-ROM, at the boot ROM's system calls**, from Toy Commander's bring-up through the code match: Shinobi's file system (gdFs, `0x8C0C7D30`â€“`0x8C0C9BE8`) and GD-ROM driver (gdd, `0x8C0D18B4`â€“`0x8C0D216C`) are lifted regions with no unknown bytes, and the system-call wrappers under them are replaced over the player's disc dump (`toyracer/src/gdrom_bios.*`). With them: Shinobi's interrupt chains (`chain.*`), its real-time clock over the host's time (`rtc.*`), and its cache operations (no-ops). gdFs's initialisation and the middleware's directory loading run as on the console, on this game's disc.
- **Discovery takes a function-pointer table's entry that points into a known function** as a function when the words beside it point at function entries (Toy Commander's rule, for gdFs's driver table): 5,103 functions; 2,853 lifted.
- **The C runtime's initialisation and exit lists** (`0x8C0C54DA`, `0x8C0C552C`), natively. Their entries are the modem library's static constructors and destructors, which the port answers with nothing: it has no modem.
- **The game now runs past the middleware's system initialisation into `main`'s own start-up**, to Kamui 2's first DMA: the same place as Toy Commander's bring-up at that moment.
- **Toy Commander's interrupts, DMA controller, tile accelerator decoder, display timing and Maple work**, moved here through the code match (`toyracer/src/interrupts.*`, `ta.*`, `pvr.cpp`, `sh4.cpp`; interrupts taken at loops' backward branches; `QILIN_TIMEOUT`). This project had written its own versions of the first four at the same time; they were dropped for Toy Commander's, so the two games share one implementation.
- **Shinobi's peripheral library (pd), memory-card file system (bu) and Maple driver are lifted**, as in Toy Commander, in regions found by matching its functions (`recomp/src/layout.cpp`): 5,118 functions, 3,167 lifted, 0 unknown bytes in every lifted region.
- **Shinobi 1.71's extension check** (`0x8C0D0DC0`), which looks for the modem and for devices on the expansion port: answered natively with "nothing there".
- **The graphics start-up completes** (textures load, display lists are decoded, frames go by, with no renderer yet), and the run goes on into the audio manager's initialisation.
- **Toy Commander's sound RAM and sound chip registers** (`aica.*`) **and bu's threads on host threads** (`threads.*`), moved here: the sound driver's installation runs. The run stops at the first CD audio command the audio set-up sends to the drive (command 22), which is next.
- **CD audio's drive commands and the sub-channel command**, from Toy Commander (`gdrom_bios.cpp`: play, pause, and command 34's Q-channel data, the last written in Toy Commander's repo from this project's bring-up).
- **Shinobi's keyboard library (pdKbd) is lifted** (`0x8C0C5924`â€“`0x8C0C5AFC`): 3,186 functions lifted.
- **The game reaches its menu's main loop** and keeps running: it builds about 51 scenes a second, unrendered (no renderer, sound output or controller yet).

### Changed
- **The game's program is `toycommander`** (Toy Racer's `toyracer`), no longer `qilin_run`, built with `-DQILIN_TOYCOMMANDER_BOOT=<1GUTH.BIN or the .cue>` (`-DQILIN_TOYRACER_BOOT`) in place of `-DQILIN_GAME_BOOT`. Its window, data folder (`qilin/<game>`) and settings file are each game's own.
- A shared runtime piece Toy Commander hasn't written is no longer waited for: it is written in Toy Commander's repo and moved here (the owner, 2026-11-21: "i'd rather it didnt wait").
- **The first pictures**, from Toy Commander (written there for this project): the Vulkan 1.3 renderer of the tile accelerator's scenes, the PowerVR2's texture formats, an SDL3 window, and the sister projects' host layer (`host/`). The game draws its start-up screens and its title screen.
- **Toy Commander's answer to the sound driver's mailbox** (`aica.cpp`), moved here.
- **Controllers and the first races**, from Toy Commander (written there for this project): the Maple bus answered from the host's first pad and the keyboard, with the standard pad's product name this game requires; frame buffers kept between renders, so the races' frames, rendered in two parts, compose. The game goes from the title through the menus into a race and drives.
- **Calls made with `bra` and PR loaded by hand** are found as calls (Toy Commander's core change, moved here): no function here changed.
- Toy Commander's level-4 interrupts and bu threads at their caller's mask, and the drive's release command, moved here.

### Fixed
- The renderer's descriptor sets could keep pointing at a buffer that had been made again with the same handle (wrong pixels or a crash now and then); they're rewritten whenever anything they name is remade.

## [0.2.0] - 2026-11-21
The runtime's bring-up begins, from Toy Commander's: the game's own lifted code runs from the start-up through `main` and Kamui 2's initialisation to the first file access.

### Added
- **The runtime** (`recomp/runtime/`, `toyracer/src/`, `docs/runtime.md`), brought over from ToyCommander--QilinRecomp: guest memory (4 GB reserved, RAM committed), the bus for everything outside RAM, the registry of native replacements with its stop that names an unregistered function and its caller, the stop report with the guest call chain, the SR model in the lifter (40 more functions lifted; 2 left, which read VBR), `qilin lift --files`, and `qilin_run`, built only from the player's own boot file (`-DQILIN_GAME_BOOT`).
- **Toy Commander's natives, moved here by matching the two boot files' code.** Functions whose instruction words agree once the link-dependent fields are masked pair up, 1,322 of them, and their literal pools pair 2,131 addresses. Through that map came the native start-up, Shinobi's initialisation, settings (answered as a European console on a VGA cable), hardware set-up and allocator, the store-queue fill and clear, Shinobi's copy and clear, Kamui 2's interrupt registration, and the hardware under Kamui 2 (the PowerVR2's registers, video memory, timer 0). Each constant was checked against this boot file.
- **The compiler's structure copy, natively** (`0x8C04DE3C`, `0x8C04DE48`): a jump through a table into an unrolled run of loads and stores, which discovery can't follow and which was the first stop.
- **Where it stops now:** gdFs's initialisation (`0x8C0C83A2`), exactly where Toy Commander's bring-up stands. The GD-ROM file system over the disc reader is next, for both.

### Changed
- **No online mode**, the owner's decision (2026-11-21). The roadmap's step 10 is gone: the network libraries are replaced by "not connected" for good, and the menu's Network entry will say the port has none. The port is the local game. (The three core rules of v0.1.0 are now in ToyCommander--QilinRecomp too, as the owner asked.)

### Fixed
- **MSVC rejected the lifted code around a hang.** `rt::hang` was marked `noreturn`, so MSVC called everything after a call to a function that ends in one unreachable, an error with warnings as errors. It is now an ordinary function defined out of line (`dispatch.cpp`), and the lifted code returns after it. CI's Windows job caught it on v0.1.0's first push.

## [0.1.0] - 2026-11-21
The project starts with the whole recompiler core, carried over from Toy Commander, and every function of the game lifted to C++.

### Added
- **The project**, with the requirements and scope of the sister QilinRecomp projects, as the owner asked ("exact same as the other projects"): C++23, Vulkan 1.3 only, static recompilation only, 64-bit Windows, Linux and macOS on x86-64 and ARM64, the same settings menu. The roadmap, the design targets and the naming are in `docs/`.
- **The recompiler core of ToyCommander--QilinRecomp at its v0.8.0**: the GD-ROM reader, the boot file loader, the SH-4 decoder with its Capstone cross-check, function discovery and control flow, coverage per region, the hardware-access profile, the FPSCR mode pass, the lifter with the FPU and the approximate instructions' measured definitions, the unit tests, the end-to-end lifter tests, the differential test (242,496 runs, 0 mismatches), `qilin_dcref`, and CI on six configurations. Toy Commander is the same studio's earlier game on the same engine, so all of it applies unchanged.
- **The supported build:** Toy Racer, Europe (`MK-5114950`, `V1.050`, 2000-11-30), recognised by its boot file's SHA-256. The disc and the boot file are described in `docs/disc-analysis.md`: 14 tracks, ten of them music; 113 files, of which 16 are the game and the rest Sega's web browser, which is out of scope; no movies.
- **The layout** of `1TOYRACE.BIN` (`recomp/src/layout.cpp`, evidence in `docs/code-analysis.md`): the game `0x8C010080`â€“`0x8C04CA58`, the middleware to `0x8C0A5B02`, data to `0x8C0C5440`, Shinobi with Sega's modem library to `0x8C0F9BB4`, their data to the end. The game's boundary is the lowest address above which nothing calls below, with one exception recorded: the authentication module calls four functions at the game's start.
- **Results on the supported build:** 5,102 functions and 33 switch tables; **0 unknown bytes in the game** (0.27% of the image, all in libraries still to be attributed); 96 functions reach hardware at a constant address, none of them in the game; all 33,443 FPU instructions of the game and the middleware have a proven mode; **2,718 functions lifted, every one of the game's 1,018 that anything refers to**, the output warning-free under Clang with warnings as errors.
- **Guesses a real function contains are thrown out** (function discovery). A data word held, by coincidence, the address of the middle of a game function nothing refers to; the code from there decoded, was taken for a function, and the real function was rejected for running on into it, leaving 180 bytes of the game unaccounted for. When a rejected guess with a compiled prologue ran on into a function that came from a pointer and that nothing else supports, that function is now dropped and the analysis run again; the rejected-candidates list says which function it was inside.
- **Far branches inside long functions** (function discovery and the lifter). A function too long for `bra` branches inside itself with `mov.l label,rN ; jmp @rN`. That was read as a tail call to a function at the label, which hid a 7 KB middleware function. A `jmp` to a constant address that the function's other paths reach too is now a branch inside it, lifted as a `goto`. 22 of them in two middleware functions. `qilin cfg` counts them, and its JSON lists them (`computed_branches`).
- **A branch to itself stops loudly** (the lifter and the runtime). `bra` to its own address is how the code stops for good on a fatal error; lifted as an empty loop it compiled with a warning and, being an endless loop with nothing in it, was the compiler's to delete. It is now `rt::hang`, a stop of its own kind that names the instruction. Three places in the supported build.
- **Tests** for the three: unit tests for the far branch (with the label's address as a literal), for a coincidental pointer thrown out and for one that something calls kept; end-to-end programs for a far branch whose delay slot sets a register and for the hang. 128,956 end-to-end checks. Each fails when its rule is broken.
- **The online mode in the roadmap** (step 10, last): the network stack replaced at its socket API by the host's sockets. Until then the network libraries are replaced by "not connected". No modem or PPP is ever emulated.
