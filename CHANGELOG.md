# Changelog

All notable changes to this project are recorded here, in the format of [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Past entries are kept as written, never rewritten.

Starting with 0.19.9, this is the changelog for both Toy Commander and Toy Racer. Earlier Toy Racer releases are recorded in [its own changelog](toyracer/CHANGELOG.md). Releases use `vX.Y.Z` and the version in `CMakeLists.txt`.

## [Unreleased]

- This update builds the whole game once more, as at the first start; your saves and settings stay as they are.
- The launcher says where the compiled files go as you choose your disc, and lets you pick another folder there.
- Linux and Steam Deck: the downloads read Nintendo's Switch 2 controllers by USB cable (they need the system's libusb, and leave to open the controller, which the `steam-devices` rules give).
- Setting the game up with `--setup` says at once that Vulkan 1.3 or room on the drive is missing. It built the game all the same. A folder with too long a path is named as the reason when a build fails.
- Linux: started by a program that is an AppImage, the launcher no longer takes that program's libraries for a missing graphics driver.
- Reports leave out your account name in Windows' short form (`ALICES~1`), where the home folder is reached by a link, and where the name has accents, too.
- When the game froze and Windows closed it, the launcher says so.
- "This download is incomplete" is said only when a file is gone. A file that an antivirus holds for a moment is waited for.
- The launcher starts faster from FAT and exFAT drives (many USB sticks and cards): the game's files are no longer read whole each time.
- A disc's `.cue` or `.gdi` on a USB drive that got another letter, or on a card that is found in another place, no longer has the game built again.
- Files that Finder or Explorer leave in the download's folder no longer have the game built again.
- Linux: the game is compiled for one C library version (2.35) instead of your system's own. It keeps starting after Bazzite, Silverblue or SteamOS go back to an earlier image, and inside a Flatpak's or Steam's container.
- Settings: a file cut short by a power cut is taken from the last good copy, as an empty one already was.
- Windows: earlier saves are kept in a very long data folder too.
- Android: a Turnip driver that has worked before stays selected after one start that ends before the first picture (#14).
- Android: choosing another Turnip ZIP after such a start keeps the working driver to go back to, and a ZIP with notes, a notice or a Mac's own folder in it is taken (#14).
- Android: a Turnip ZIP with broken file names or metadata is refused with a message. It closed the app.
- Android: a touch on the game takes it out of its pause while another window keeps the focus (a handheld's floating panel, a chat bubble, a split screen), and the pause says why it is there. It no longer begins before the first picture.
- Android: the system's bars no longer lie over the game.
- Android: back from another app, however short the time away, the window's surface is made anew, where some makers' drivers refused the old one until the game ended.
- The game's last picture stays on the screen while it is paused for another window, and while its own window is being resized. It was black, or a start-up movie's last picture.
- A pause for another window no longer wipes another message away, such as the one that a save couldn't be written.
- Windows: the game no longer stands still for good when the graphics driver asks something of the window as the game shows a picture from one of its own threads.
- Phones and tablets: textures no longer in use are given back as the app leaves the front, or when the system is short of memory.
- A disc image that can't be read for a moment (a USB or network drive asleep, unplugged or out of reach) no longer ends the game: it is read again, and if that doesn't help the game pauses and asks you to connect the drive, with "Try again" and "Quit". While a read goes unanswered the game stands still and says so, and its window can still be moved and closed.
- When the graphics driver stops, the log holds the driver's own reason, where it gives one.
- Android: changing the phone's text size or language while the game is in the background no longer ends the game.
- At internal resolutions above 1x, pictures put together from texture tiles no longer show lines where the tiles meet, nor in windows narrower than 4:3, and Toy Racer's title no longer shows a speck beside its flag.
- The graphics memory SMAA and FSR used is given back soon after they are turned off, and a screenshot the graphics card has no memory for is left out instead of ending the game.
- A key or stick held as the menu closes no longer blocks the controls for longer than a moment.
- Full screen moved to another monitor takes that monitor's refresh rate.
- A knock of the Jump Pack that begins and ends between two pictures is felt.
- The files that let the game start with its shaders ready are written when you open the menu or quit, no longer in the middle of play. Quitting closes the window at once.
- Dumping textures and F9's capture no longer hold up the picture: their files are made in the background.
- The settings menu is drawn only a few times a second while nothing in it changes, and it opens without waiting for a slow or sleeping drive.
- PNG textures of a texture pack load a little faster. On Windows they and saved pictures work in very deep folders too.
- Sound: a switch that mutes the game and keeps its volume, on the Game page, and "Mute the sound" on the Controls page, to which you can give a key or a button. New there too: both sides mixed into one (mono), the balance between left and right, and a night mode that makes quiet things louder and holds loud ones down.
- Picture: brightness, contrast, gamma and saturation, and an aid for eyes that see red, green or blue weakly (Display, Colours). Until you move them, the picture is exactly what it was.
- Display, "In one press": Light, Balanced or Best set the picture's quality and the frame rate for a weak, a usual or a strong graphics card; Least delay turns vsync off, so that a press shows sooner (the picture may tear).
- "Test the controllers" on the Controls page shows what each connected controller does just now: its buttons, sticks, triggers and battery. Every button can be tried: the controllers leave the menu alone meanwhile, and B or Circle held for a second ends the test.
- The frame times (F3) say what holds the frame rate back, the graphics card or the processor, when one of them does.
- Phones and tablets: move each control on the screen to where you want it ("Move them"; on a computer with the mouse).
- Android: with no controller connected, the device's own motor can play the rumble, and "Feel each press" adds a short tick to each press. Both are off until you turn them on.
- Phones and tablets: "Ease off..." on the Display page (off until you turn it on) leaves out anti-aliasing and upscaling and keeps to the game's own frame rate while the device is hot or told to save its battery.
- Android: **Save troubleshooting log** puts every log into one file: both games' last two runs with their settings, the driver test's and the build's. It saved only the newest.
- The DREAMON 16 demo disc (Christmas and Summer missions) is recognised and refused with its own name; it can't be played yet (#19). So is any other disc that holds a demo of Toy Commander or Toy Racer, with the details a report needs.
- Android: uninstalling the app offers to keep its data.
- Texture packs: a texture keeps one name every time. Bytes the picture doesn't use (padding, unused colours, the colours' place in memory) no longer change it, in any texture format. Packs made before still work (#16).
- A mistake in a picture's drawing list, or a texture that gives two different sides where the console takes one, no longer ends the game.
- Toy Racer: no more thin line from the middle to the right edge behind the round menus, as Toy Commander's was mended before (#9).
- Toy Racer: choosing the online mode shows the game's own "not registered" message and goes back to the menu; it ended the game.
- A read or write through an empty pointer in the games' own code is passed over and noted in the log. It ended the game.
- Toy Commander: Options, Graphics, Screen Borders can no longer open in its narrow layout for a picture (#6).
- New: [help when something doesn't work](docs/troubleshooting.md).
- Sound: when the system changes to another playback device (a Bluetooth headset connecting), the game no longer stands still until that one is open.
- Steam Deck: in game mode the full screen box in the menu is the desktop's setting only, F11 leaves the game over the whole screen, and the screen's refresh rate is left to game mode.
- The first press of Enter, or of a controller's A, answers the menu's questions ("Disc?", "Quit?", "Sure?"), and one held since the game answers nothing. The first press did nothing, and without the arrows or the D-pad none did. The same goes for the launcher. A controller's B now answers "Quit?" and "Sure?" with no, as Esc does.
- The disc's music comes back a moment after a lost drive does. Up to four seconds more stayed silent, and a repeating track's beginning did at every turn.
- Launcher 48: moving the files folder, or unpacked discs, to another place no longer loses the rest of a file the drive couldn't read to its end. Such a file stays where it is, and the launcher names it.

## [0.22.2] - 2026-12-29

Android only. What it had that isn't Android's comes to the other systems in the next version.

- Phones and tablets with an Adreno chip can use a Turnip driver you bring as a ZIP file (**GPU driver**, on the start screen). The app tries it before it uses it, and goes back to the driver before when a start with it fails (#14).
- The usual Turnip packs are taken as they come: with a folder round them, or with documents or a Linux driver beside. If a driver can't be used, **Save troubleshooting log** says which Vulkan feature it lacks (#14).
- The game can be built before a Vulkan 1.3 driver is there; the app checks when you press **Play** (#14).

## [0.22.0] - 2026-12-27

- The settings menu and the hint at the start call a controller's buttons by the names on your controller: View and Menu, Create and Options, Cross or Circle, instead of an Xbox 360 controller's.
- Android: the app speaks German, French, Spanish and Italian as well as English: your phone's language, or the one chosen for the app in Android's settings.
- On a computer busy with other programs the game keeps its speed: each picture begins at its time, however late the system wakes the game. A mission that needed most of its time for a picture could drop to half its speed. Also waits for the graphics chip end as soon as it is done, never a moment later.
- Linux, Steam Deck, Mac and Android: on a device busy with other programs the game's work goes first, as it already did on Windows. On Android the system is also told how much time the game's pictures need, so that it gives them fast enough processor cores.
- Macs, phones and other ARM devices: pausing can no longer put the game's clock back by a hair (under a ten-thousandth of a millisecond), which could upset one of the game's timers. Found and checked with a stress test on an Apple M1; not seen in play.
- When the graphics driver stops or restarts (a driver update, a graphics card overheating, the PC woken from sleep), the game goes on where it was, each player with the same controller. It ended, and what wasn't saved was lost. While no graphics card is there, the window waits for one and can be closed. If it happens three times within two minutes, the game ends and says why.
- Phones and tablets: play without a controller. Touch the screen and the Dreamcast controller is drawn on it: the stick under one thumb, L and R under the other, pressed further the higher your thumb is. Slide from L or R onto A, B, X or Y to hold both. Size, strength and a left-handed layout are in the menu, and they go away when you connect a controller.
- Phones and tablets: the settings menu works with a finger: it scrolls, and its buttons are larger. The cog at the top of the screen opens it.
- The settings menu and its notices speak English, German, French, Spanish and Italian, in your system's language; "The menu's language" on the Game page changes it. If a wording reads wrong in your language, tell us and it is corrected.
- The settings menu: a long note goes on in the next line, where it ran off the right edge of a smaller screen.
- Phones and tablets: the settings menu leaves out what only a computer has (full screen, the choice of display, refresh rates of monitors, other windows).
- The first time you start the game, its language is your system's, if your disc has it. It was always English. A language you have chosen stays.
- Android: a new installation pauses the game while another app is in front: in split screen, under the notifications, on a call's screen. It goes on when you are back. "Pause when another app is in front" in the menu turns this on or off.
- Phones and tablets: the hint at the start and the list of keys name what a phone has (Back, a controller's Back + Start) instead of F1 and F11.
- Steam Deck: in game mode the game starts full screen. Its small window was enlarged and blurred.
- When the game stops with an error, the launcher offers "Save crash report": one file with the logs and your newest F9 capture, to send with a report. Nothing is sent by itself.
- A save that can't be written (a full or locked drive, one taken out) is told on the screen, kept, and tried again every few seconds until it is written. If the last part of a save failed, the game said it had saved and only the log knew. Closing the game with such a save warns you once first.
- Smoke, explosions and parts of the display no longer lose square or ragged pieces when many see-through things overlap in a picture the game draws in two parts, as Toy Racer's races are.
- Sound: on a Bluetooth headset whose microphone is in use, and other devices of a low sample rate, music and voices no longer have a harsh hiss or ringing over them. Every other device sounds exactly as before.
- Music from the disc no longer stops the other sounds or holds up the game when the drive is slow to answer (one that was asleep, a card reader, a network folder). More than four seconds are read ahead; if the drive takes longer, only the music is silent, and it goes on at the right place.
- "Previous saves" lists each copy under the date it was made on, also after your computer's clock was ahead and then set right.
- After later updates the game is built again only when its code has changed. This update builds it once more.
- The launcher's download line and building time are wholly in German, French, Spanish and Italian. The time left was in English.
- The launcher calls a disc image damaged only when it is. A full drive or a folder that can't be written to is named for what it is.
- Windows: a download or update in the launcher that breaks off goes on where it stopped. It began again from the start.
- The launcher finishes an update that was cut off (a power cut, say) the next time you start it, and its leftover folder of over 1 GB is removed. A "Play ..." file to start is always there.
- The launcher's Update button finishes. 0.21.0 and 0.21.1 still stay at "Unpacking and installing..." when updating to this version, though it is in place by then: end the launcher (on Windows with Task Manager, or restart the computer) and start it again.
- The launcher waits longer for an antivirus that is still reading the game it has just built, and tries once more when one is in the way, where the build used to fail.
- The launcher says so when its folder is on a drive that was taken out during a build, or when the drive with the temporary files is the full one.
- Building leaves less on the disk: the recompiled code goes once the game is built (not on a Mac), and on Linux no second copy of it stays in your home folder.
- "Room on the disk" in the launcher also shows the download itself and what updates that didn't finish left beside it, which can be removed there.
- The launcher's line on which file to choose is in German, French, Spanish and Italian too.
- Windows: the game starts a little sooner.
- Windows: a disc in a very deep folder (paths of more than 260 characters) is found by the launcher and read by the game, on a network drive too, with the track files beside a `.cue` or `.gdi`.
- Windows: a saved copy of the memory card can be restored when the data folder is very deep in others (paths of more than 260 characters).
- Windows: a file with half a character in its name (rare) no longer ends the program when it lies in a folder the game reads (its data folder, texture packs).
- Linux: building the game takes less time and much less room.
- Mac: textures seen from far away have the detail the game asks for. Some were drawn too sharp (shimmering) or too soft.
- Mac: with MSAA on, see-through things no longer hang the graphics and end the game, and are no longer blended two or four times over.
- Mac: with MSAA on, a picture drawn in parts keeps the parts drawn before. Each part blackened the rest.
- Android: a phone that goes off or restarts just after the game was built or copied no longer leaves half a game that counts as ready. The app sees that it isn't whole and offers to build it.
- Android: when memory is short and Android ends a part of the build, that part is started again, up to twice, instead of the whole build stopping. After that the app says that memory ran out.
- Android: a copy or a build that was cut off is told of when you next open the app, with what to do.
- Android: a notification says when a build or a copy has ended while you are in another app, or why it failed.
- Android: a second tap on Play while the game opens no longer closes it.
- Android: plain messages, with what to do, when the game has to be built first, when an SD card or USB drive is taken out during a copy, and when the phone doesn't give the app its storage. In that case the app asked for the game again; it now says that your game is still there.
- Android: a saves file that was cut off while it was copied is always refused, and your saves stay as they are. One cut exactly between two files was taken for whole, and only the saves before the cut came back.
- Android: when restoring saves fails half way, all the saves you had are put back. Some were from the file then, and some your own.
- Leftover files of up to 100 MB in the data folder, from a game that ended while it saved its compiled shaders, are removed.
- RecompLauncher shows a copy of Toy Commander (USA) or Toy Racer (Europe) that matches Redump's record (a `.cue` with one `.bin` per track) as verified, and knows both games' saves.
- The download has the full licence texts of the Vulkan headers.
- A `gamecontrollerdb.txt` saved in Windows' Notepad is read in full. One saved as "Unicode" gave no layouts, one saved as "UTF-8 with BOM" lost its first.
- The screen may turn off, as in other programs, once the game has been paused and untouched for a minute: its menu is open or it waits behind another window. The game kept it lit, on a phone until the battery was empty. The game and its sound wait where they were.
- Android: the phone's screen is asked for the rate of the game's pictures where the frame rate is the game's own, 60 or a number of yours. A 90 Hz screen can then show each for the same time, and one at 120 Hz needn't refresh twice for each.
- What the game draws takes a little less of the processor.

## [0.21.1] - 2026-12-25

- Windows: a memory card that a virus scanner or a cloud folder is using at that moment is waited for, two seconds at most, where the game stopped at once with a message.
- iPad: the picture no longer stands still for the rest of the run once you have left the app, or opened Control Centre or taken a call over it, and come back.
- iPad and Android: out of the app the game waits, its sound too, and goes on where it was when you come back. The settings changed in a menu left open and a save being written are finished as you leave, in case the system ends the app meanwhile.
- Android: the game stays sideways when the phone is held upright, where it became a strip across the middle.
- Android: closing the app while a save is being written gives it up to five seconds to finish.
- Another region's or version's disc is called an experimental build in every message, in the launcher and in the app.
- Linux: started from a launcher that is an AppImage (Quiver's Linux download), the build and the game no longer get that launcher's own programs and libraries, and an update uses the system's curl and tar, not ones packed in the AppImage.
- Linux: the bundled compiler ignores a developer's include and library settings (CPATH, LIBRARY_PATH, Nix's, ZIG_LIB_DIR), which could make it build the game against the wrong headers; build.log says when it left one out.
- Linux: when the system's security rules (SELinux, AppArmor) refuse to start the bundled compiler from where the download was unpacked, the message says so, instead of saying the file isn't marked as a program.
- Bazzite and Fedora Atomic: without Vulkan, the launcher suggests rpm-ostree, as dnf can't install there; and a disc kept in the download folder is still found after the folder is moved, though /home is a link there.

## [0.21.0] - 2026-12-25

- Settings menu: "Quit the game" asks first; "Copy details for a report", "Save a screenshot" and "Open the data folder" on the Game page; on Android the phone's Back button opens and closes the menu instead of leaving the game.
- Settings menu: "Menu size" (60 to 200%) makes the menu's text larger or smaller, "Picture settings back to the defaults" undoes the Display page's picture settings alone, and "Try it" beside the rumble's strength shakes the controller. Going back to the default controls now asks first, as one press threw away every key and button you had set.
- A settings file a power cut left empty or full of zeros no longer means starting from the defaults: the last good start's settings are used, and the damaged file is kept beside it.
- Turning vsync on in full screen picks the even refresh rate at once, not only after leaving full screen.
- A slow or sleeping drive, or a .chd's decompression, no longer holds up the picture and the sound at every read: the disc is read ahead on a thread of its own.
- The Windows download is started on Windows before it is released, and each game can use folders deeper than 260 characters where Windows allows it. The Mac app tells Finder which macOS it needs (14.5), so an older one says so before you start.
- The downloads' README says what to do about Windows 11's Smart App Control, drives formatted as FAT, a controller Linux doesn't find, and how to set the games up on a Steam Deck.
- Android: "Back up saves" and "Restore saves" in the app write and read a zip of both games' memory cards, flash memory, earlier saves and settings, for a new phone or before uninstalling; a restore can be undone.
- Android: copying a disc and building go on with the screen off or another app open, with a notification saying how far they are; Android could end them halfway.
- Android: what a build has compiled is kept, so a stopped build goes on where it was and an update compiles only what changed. A file whose compiler Android ended for want of memory is compiled again on its own.
- Android: when a game stopped with an error or for want of memory, the app says so when you are back in it.
- Android: "Remove a game from this device" frees its disc copy and build, gigabytes; its saves stay.
- Android: a cloud folder still loading is waited for instead of being read half; room Android can free itself counts as free; a device without a file picker is told so. A controller's rumble has the permission it needs.
- F12 saves the picture as a PNG in `screenshots/` in the data folder, unless F12 is one of your controls.
- The window opens where and as large as you left it (maximized too), always within the screen, and can't be made too small to use.
- After the computer has slept the game waits, its settings open (Game page: *Pause when the computer sleeps*, on). Off unless you tick them: pause when another window has the focus, and when a playing controller is disconnected.
- After the computer has slept the game goes on where it was; its clock used to jump ahead by the whole time.
- The "F1 or Esc: settings" hint shows at the game's first start only.
- Controllers: the Share button, back paddles and touch pad can be bound; steering wheels SDL has no layout for work as a controller; a `gamecontrollerdb.txt` in the data folder or beside the game is read; on Linux a controller your account may not read is named, with what to install.
- Alt+Enter works with the keypad's Enter too, and the picture follows the window's size while you drag its edge.
- Sound: when it keeps running dry a little more is held ready until it is calm again, so it stops crackling; changing the volume can't hold up the game; two devices of the same name can be told apart.
- Graphics: if the best graphics card's driver won't start, the next card is used; a processor-drawn one is taken last.
- Graphics: without enough graphics memory for the internal resolution, MSAA, SMAA or FSR you chose, the game lowers it or goes without and says so, instead of ending.
- Graphics: AMD FSR 1 no longer reads past the picture's edges when it sharpens (a wrong line of pixels there on some cards); textures share memory, so new scenes load with fewer hitches; without vsync a G-Sync or FreeSync display keeps following the game.
- Graphics: short of graphics memory, a texture pack's picture gives way to the game's own and a texture is drawn smaller, and a frame's work waits a moment for its memory, where the game ended.
- Graphics: a window whose picture is refused for a moment (the screen changing mode, the graphics driver restarting, another program full screen) no longer ends the game: it is asked for again; and the log says when no picture has reached the window for three seconds.
- Graphics: two graphics cards of the same name can be told apart, and each card keeps its own file of compiled shaders, so changing between two no longer brings the first start's stutter back. Without a graphics driver the log says plainly that the picture is drawn on the processor, and slow isn't taken for hung.
- Graphics: with the disk full or the folder not writable, the compiled shaders are no longer written anew every two seconds, which kept the disk busy for the whole run.
- Graphics: at exactly the window's size the picture is no longer softened in places; on a phone held sideways it can't come out squeezed.
- Mac: with vsync in full screen, a mode of the desktop's size but a quarter of its sharpness is never chosen.
- Windows: a save, a memory card or settings file copied with a read-only mark is written all the same; every save to it failed.
- After a start that never showed a picture, the next one leaves other programs' Vulkan overlays out; `QILIN_VULKAN_LAYERS=off` always does.
- Crash reports say what kind of crash it was and where, and on Windows a box gives the reason when the game was started without the launcher. The log names the computer, the graphics driver, overlays and the settings you changed, and says when the game has stood still for ten seconds.
- Short of memory, the game waits a moment for it instead of ending at once.
- Ctrl+C, closing the console window, or signing out ends the game properly, with the save being written finished; on Linux and macOS closing the terminal it writes to no longer kills it.
- Windows: signing out, restarting or shutting down with the game open ends it properly too, the save and the settings written first; a cancelled sign-out leaves it running. Windows doesn't tell a program with a window this the way it tells of Ctrl+C.
- A crash waits, two seconds at most, for a save or the settings being written at that moment, which were lost with it.
- The settings file isn't written when nothing changed; an edit you make while the game runs is kept as `.edited`; a settings file that is a link stays one.
- "Restore and restart" on Android closes the game ready for the restore instead of failing.
- The launcher is new (40): the big files can go to another folder or drive, split disc images are joined, the window speaks German, French, Spanish and Italian, and a stopped download goes on where it was. The first start after this update compiles the game once in full; later updates compile only what changed.
- Building it yourself: a source file whose download is refused is tried again three times before the build stops.
- Sound chip (shared with 18 Wheeler and Metropolis Street Racer): the lifted sound CPU's hooks (`set_sound_cpu`) are published atomically and read once per access. They were a plain struct, which a port unhooked at its exit while the sound CPU's thread still reached the chip's registers through the bus: a data race, in which an access could find a hook non-null at its check and null at its call.
- Sound chip (shared with 18 Wheeler and Metropolis Street Racer): a thread can stamp its accesses to the chip with a sample of its own (`sound::set_access_time`, `sync_to`), and the mixer can be held a little behind the present (`hold_back`), so the lifted sound CPU's late interrupt handlers key their notes on at the right sample. Toy Commander and Toy Racer, without a sound CPU, are unchanged.
- Toy Commander's Screen Borders preview no longer jumps to the 4:3 layout for a single picture now and then while a border is moved or the page is open (#6).
- Android: a device whose Vulkan is older than 1.3 is told which version it has and that the game needs 1.3; the game's own message names what the driver lacks (#14).
- The mouse cursor hides after three seconds without the mouse over the game's window, and comes back when it moves, clicks or scrolls, or leaves the window (#17).
- Settings and captures: the settings saved by F3, full screen (F11, Alt+Enter), closing the menu and the game's own sound option, and F9's capture for a report, are written on a thread of their own. They were written, with a sync to the disk, on the thread that presents the picture, which stopped while the disk worked (a moment for the settings, longer for a capture of several pictures). The newest settings are the ones written; a failure is still said in the menu and the log; quitting and a fatal stop wait for what is being written.
- Graphics: the device is made with shaderDemoteToHelperInvocation on where the GPU reports it, so a fragment shader whose discard was built as a demote is a valid module (the validation layer reported VUID-VkShaderModuleCreateInfo-pCode-08740); a GPU that doesn't report it is still used as before.
- Recompiler: a function that makes a call by loading PR by hand, whose return point loops back to the call, is found as itself instead of being refused because the return point (taken first as a function of its own from its literal) loads that same literal again; its floating-point mode is then proven and its code lifted.
- Sound chip: the 18-bit output mode (DAC18B) no longer turns the whole mix down by 12 dB: on the chip it only changes the digital output's format for an 18-bit converter, at the same full scale.
- Sound chip: the effects DSP reads its program as the Dreamcast's chip lays it out, not the Saturn's: TEMP's read and write addresses, the ring-buffer address (MADRS, six bits) and each step's own coefficient were taken from the wrong bits, so every game's reverb and echo read and wrote the wrong places with the wrong gains (18 Wheeler's reverb came out two to four times louder than the dry sound and drove the limiter for seconds at a time); a quiet signal through the DSP's ring buffer keeps its low bits.
- Recompiler: on Windows (MSVC) fneg and fabs of a double register written by the instruction before no longer lose their effect on the sign.
- Sound chip: 4-bit ADPCM's difference from one sample to the next is held to 15 bits, as the chip holds it, so a loud sound no longer sticks at the top or bottom of the range and keeps a DC offset to its end (18 Wheeler); the output's DC offset is taken out below 4 Hz, as a line output does, so sounds whose samples sit off zero no longer use up the headroom and get squeezed by the limiter; a CD audio play's first sectors are read from the moment it starts, off the sound lock, instead of when the mixer next runs, under it.
- Recompiler: on the Linux, macOS and Android builds (GCC and Clang) an FPU constant (fldi0, fldi1, a literal through FPUL) is no longer folded at compile time past the SH-4's denormal flush: `x - 0`, `x * 1` and a widened denormal literal gave a denormal where the console gives zero. A thread's crash-report stack is freed as it ends, and the one it had before put back.
- Texture packs: a mip-mapped 16-bit texture has one name. The three texels stored before its smallest level, which nothing draws and the game never writes, are left out of its hash; they held whatever video memory had before, so the same texture was dumped under several names and a replacement matched only some of the time. A replacement saved under such a name is still used when those bytes match, as before.
- Toy Racer: a high frame rate (F1 → Display → Frame rate, or `frame_rate` in the settings file): a race is drawn at 120, 144 … 1000 pictures a second, the display's rate or unlimited, and plays at the same speed at every rate; the menus and the pause stay at 60.
- Saves: on a FAT or exFAT drive (a USB stick or SD card holding the data folder) the memory card, the save history's copies, F9 captures and a bad settings file's backup are written again; they failed every time because those drives have no hard links.
- Crash reports: a used-up stack on the sound, interrupt-clock or a guest thread is reported in the log, as one on the main thread now is on Windows too, instead of the game closing without a word.
- Display: full screen on a desktop whose refresh rate the system doesn't report (some Wayland and remote sessions) keeps the desktop's mode; a driver that keeps an empty pipeline cache no longer has the save retried all run.
- Sound: a channel playing long-stream ADPCM (the chip's fourth format) plays instead of stopping the game, and the chip's mono switch plays every channel and the CD audio centred.
- Memory card: the Visual Memory's clock gives the day of the week, which was always Monday.
- Settings menu: Original also shows the console's draw distance (the Graphics tab's choice waits until it's unticked), and the list of previous saves is current each time the menu opens.
- Graphics: 4444-format textures that should be opaque are no longer slightly see-through; exclusion modifier volumes shade outside the volume, not inside; bump-mapped textures are drawn, lit by the offset colour; a raster texture with the mip-map bit set is drawn from its own pixels; small polygons and sprites are culled in the "cull if small" mode; the graphics chip's YUV converter (YUV420 and YUV422 input), a reserved texture format, an object-list-set parameter, the reserved user tile clip mode and a two-volume background no longer stop the game.
- Disc images: a `.cue` without Redump's density-area remarks is read as a GD-ROM, as a `.gdi` is, and a `.cue` or `.gdi` with classic Mac line endings is read by the launcher and the game.
- Launcher: crash reports and F9 captures made on Linux and macOS write the home folder as `~`; a game Windows ends with a known error says what it means, not only the hex code; on Linux and macOS a failed download says "no such page or file (404)" or "the server is having trouble" as on Windows, and a program that can't start because its folder is missing keeps the last run's logs; a disc that fits no drive names the drive to clear even when another folder couldn't be used.
- Launcher: a split disc image (`game.iso.001`, `.002` …) can be chosen by its first part: the parts are joined into the data folder (free space checked, Stop honoured, a missing part said) and the join is reused while they are unchanged.
- Android: the game is compiled on the device several files at a time; a copy or build can be stopped; a disc that won't fit, or a file that isn't a CHD, is said before anything is copied, and the copy shows its progress; a sheet with a byte-order mark no longer misses its first track; an unrelated odd entry beside the disc no longer refuses the folder; the app says which game the disc is; a screen re-made during a build still shows its progress and result; an error without a message names what went wrong; a game that can't start says why in a dialog.
- Downloads: the release notes come from the project (`tools/game.conf`), and a release the macOS workflow creates lists every download; the Android APK's version is checked against `CMakeLists.txt`, only release tags build it, and a release that never appears is said.
- Sound chip: each channel's envelope is played (its attack, its two decays and the level between them, key-rate scaling, the loop-start link), a key off fades out at the channel's release rate instead of cutting the sound at once, and a channel keyed on while it fades starts again; the LFO's vibrato and tremolo are played; the effects DSP runs the sound driver's program (reverb and echo through its ring buffer in sound RAM) from the channels' effect sends and the CD audio, mixed by its own levels and pans; the chip's monitor reads each channel's envelope stage and level. In Toy Commander and Toy Racer a stopped sound now fades over a few milliseconds instead of clicking off; the rest is for 18 Wheeler and Metropolis Street Racer, whose own sound drivers use it.
- Android: on Android 15 the app's screen no longer has its title under the status bar or camera cutout and its last buttons under the navigation bar.
- Disc images: the launcher, the recompiler and the Android app read a `.cue` or `.gdi` by one set of rules: CATALOG, FLAGS and ISRC lines no longer stop the build, a file named again for the next track goes on in that file, a sheet the build would refuse (a FILE without a track, a track without INDEX 01, tracks out of order, an unknown keyword) is refused by the launcher and the app up front with the line it's on, and the app reads unquoted names with spaces, tracks in subfolders and names matched without regard to case as the build does. `qilin identify <sheet> --json --sheet` prints the sheet as read.
- Recompiler: a function called in one floating-point mode by a caller whose earlier callee changed the mode is no longer analysed for a mode the code never runs in, which left instructions there unproven and not lifted; a new whole-call-tree test lifts multi-function programs as the game build does and checks them against the reference interpreter.
- Sound chip: each channel's resonant low-pass filter is played, with its own envelope (the cutoff moving from FLV0 through FLV1-FLV3 at FAR, FD1R and FD2R, and to FLV4 at FRR after a key off) and its resonance (Q); a channel with LPOFF set is left unfiltered as before.
- Sound: the mixer's thread runs above the game's and wakes on a precise timer, and CD audio is read 853 ms ahead instead of 213 ms, so a busy machine or disk, or a minimised window on Windows 11, makes it fall behind and throw sound away as stale (heard as gaps) far less often; a `QILIN_WAV` capture keeps every sample, and its header is brought up to date once a second instead of 200 times.
- Recompiler: code that jumps into a shared tail restoring the floating-point mode its caller saved is analysed with that save, so the instructions after the restore are lifted instead of left unproven.
- Launcher: an unpacked disc folder with a file manager's own files in it (`.DS_Store`, `._` copies, `Thumbs.db`, `desktop.ini`) is no longer taken as damaged and unpacked again; a wrong Dolphin row in RecompLauncher stops the setup only when a chosen disc needs Dolphin; an update replaces `recomplauncher.json` too, and an update stopped part-way keeps the previous kit instead of the next start removing it.
- Android: the app has its own launcher icon (a toy plane; a themed icon on Android 13 and later).
- Tools: `sync.py --to` carries a shared script's executable bit; the shell syntax test parses the master's shared scripts too; new tests for the sound mixer, the flash memory and the Android app's logic.
- Recompiler: the Windows build (MSVC) no longer folds an FPU constant past the SH-4's denormal flush either (`x * 1` after fldi1 and a widened denormal literal kept a denormal the console flushes), and on every build a value made by `float` from a constant (`mov #1 ; lds ; float`) is no longer folded into `x * 1` or `x - 0`.
- Recompiler: code after a call made by loading PR by hand (`lds rN,pr ; jmp`), whose return address the literal pool makes a function of its own, is analysed in the floating-point mode the call returns in and with the mode its caller saved, instead of the default mode alone, so its instructions are lifted instead of left unproven.
- Sound chip: a channel's filter cutoff follows Yamaha's chart of the cutoff values (about an octave per 0x200: 30 Hz at 0x1000, 400 Hz at 0x1800, 7.7 kHz at 0x1E00) instead of opening far too soon (half the range was 15 kHz), and the filter keeps its level at cutoffs of a few hertz.

## [0.20.3] - 2026-12-21

- Coalesce vertical blanks missed during a slow graphics interrupt and schedule the next future
  refresh, allowing world updates to progress while retaining interrupt priorities and masked events.
- Cull translucent modifier-volume faces with a spatial tree before the existing coverage/depth tests.
  Include traversal checks and opt-in identical-scene verification; retain shadow parity and clipping.
- Expand Dreamcast disc detection and graphics controls.
- Redact local profile paths in crash reports and GPU captures.

## [0.20.2] - 2026-12-18

- Controllers: neither button of the Back + Start menu shortcut reaches the game any more: the first one pressed is held back for 150 ms in case the other follows (Start alone pressed the game's Start, pausing it, before the menu opened), a lone press still reaches the game (a tap shorter than that too), and the Start that closes the menu isn't passed on either. A stick or trigger bound at the lowest threshold (5%) lets go again at 2.5% instead of only at the very centre, where a drifting stick kept a direction held.
- Settings: a settings file saved by Notepad as "Unicode" (UTF-16, either byte order) or with an old Mac editor's line ends is read as it is (every line failed, and the file was replaced by the defaults); a setting or section this version doesn't know (a later version's) is kept in the file as written, and said in the log, instead of counting as a mistake and being dropped when the file was written back.
- Settings menu: keys are shown by the names the keyboard's layout gives them (AZERTY's A key showed as "Q"); the file keeps the layout-independent names.
- Launcher: a game folder can be chosen by something inside it, game.txt's new `input_inside` (for a Wii disc's folder, `sys/main.dol`: its `sys` folder or its `main.dol`), which was refused with "That's a file, not a folder"; documented in `ADOPTING.md`.
- Tests: `qilin_padtest` no longer opens a window on the desktop or takes the keyboard focus: it runs on SDL's offscreen video driver (skipped where Vulkan has no headless surface), and in a real window only with `QILIN_WINDOW_TESTS=1` or `QILIN_REQUIRE_GRAPHICS`, as CI sets. CI compiles every tracked Python script, and the shared tools' own tests (`preflight_test.py`, `shader_build_test.py`) run with ctest.
- Tools: `preflight.py` gives a file the build here doesn't compile (one built only with the generated game code) its own options from the CMake files (`set_source_files_properties`, the target's `target_compile_options`), not only a neighbour's flags: Ridge Racer 7's `shader_check.cpp` failed on a warning its own build turns off.

- Scripts: the packaging scripts and `tools/dcref/fetch.sh` clear `CDPATH`, so with it set a relative `cd` no longer goes to a folder of that name elsewhere or prints the folder into a path (`$(cd ... && pwd)` held it twice); a new test, `qilin_shell_syntax_test`, parses every shell script of its own (not the shared ones) with sh and bash (bash alone for bash scripts)

- Launcher: a disc whose `.cue` or `.gdi` is unchanged but whose track files were replaced (a bad dump made again) is checked again, instead of the earlier answer being reused; several files dropped at once (a `.cue` with its `.bin` tracks) take the sheet, not whichever came last; a disc dropped while the launcher is busy (checking, building, asking for updates) waits and is taken once it can be, instead of being dropped without a word; with one game, a refused disc dropped on a built or failed game keeps its buttons (Play, Try again) and is said as a warning, not in green, and "Checking..." is no longer shown as a warning.
- Launcher (Linux, macOS): a download or update check whose connection stalls ends after a minute instead of waiting forever (which also kept the window from closing); a refusal by a server other than GitHub (Dolphin's) is no longer reported as GitHub's rate limit, and a secure-connection or proxy failure is no longer reported as "is this computer online?".
- Launcher (Linux, macOS): a program that can't be started leaves the last run's `run.log` and `run-errors.log` as they were; a build tool started just as the window closes is stopped with the others; a launcher started with its standard output closed no longer starts tools without one.
- Launcher (Windows): a game being replaced is put back if Windows moves it aside and then can't put the new one in its place (an antivirus holding it), instead of being left missing; a folder path too long for Windows says so and suggests a shorter folder, instead of "The directory name is invalid".
- Launcher: crash reports take the newest F9 capture of the same second (they compared its counter as text); a disc that can't be extracted says "it gave no files", not "exit code 0"; a drive that can't report its free space (some network drives) is tried instead of "needs about 9 GB free"; a recompiler failure quotes its last line of errors, not the first of the last three; RecompLauncher's protocol lines stay one line each when a message has a line break; the Vulkan library is loaded once, not again at each build; a disc for a game waiting its turn that is already built doesn't build it again; the update's cleanup can no longer crash the launcher as it closes.
- Launcher (disc images): a disc being prepared (hashed, Dolphin's disc tool downloaded, the image unpacked: minutes for a Wii disc) has a Stop button, which ends it and leaves nothing half-made; closing the window during it no longer waits for Dolphin to finish. An unpacking folder a crashed or killed launcher left in `discs` (gigabytes) goes at the next unpacking a day on, and one that can't be removed is said in `discs/cleanup.log`. A downloaded Dolphin whose disc tool went missing (an antivirus took it) is downloaded again instead of blocking every image; a full drive while unpacking it on Windows is said, not taken for a whole copy.
- Launcher (macOS): Dolphin's and an update's disk images are mounted on a mount point made for each (never one already there), and Dolphin's is ejected (forced if need be) before its folder is removed; one that can't be ejected is said.
- Launcher (Windows): an update installs in a folder whose name has characters outside Windows' ANSI code page (a Cyrillic or Japanese user name); Windows' `tar.exe` couldn't open the download there.
- Launcher: what couldn't be tidied away at the start, or removed after an update (a file in use), is said in the data folder's `tidy.log` and `update-cleanup.log` until it goes.
- Saves: the memory card's block a game wrote in full is kept when the card is reset before the game said it was done (a real card writes each part as it comes); a stop or fatal error right after a save writes the save first; on macOS and iOS saves are flushed to the drive itself (`F_FULLFSYNC`), not only to its cache.
- Memory card: the Visual Memory's screen and clock descriptions were given end for end (a game sizing its screen writes from them sent the wrong length); a memory card that can't be read, created or is the wrong size now says what to do.
- Sound: a channel that played to its end starts again at the next key on (it needed a key off first); an empty sample plays as silence, not 65,535 samples of whatever follows; CD audio resumed before any play does nothing instead of stopping the game, and a CD audio track the disc image lacks (or has as data) says to make the image again from the whole disc.
- Display: on 24 and 25 Hz screens the waits for a picture no longer time out every frame (their limit was shorter than one refresh); a controller another program holds is reported once, not every second; the settings' backup of a bad settings file is retried for a moment when an antivirus holds it on Windows, instead of turning saving off for the run.
- Windows: a game started just as the last one's `.lock` is let go waits for it instead of running unlocked beside the next copy.
- iPad: the last run's log is kept as `log.old.txt` when the game starts again, so the log of a crash can still be sent.
- `qilin`: an option the command doesn't use is refused (`insns --json` wrote nothing and exited 0), an option given where a value belongs is said to need a value, and identify says its first problem; identify's JSON stays valid for a disc whose bootstrap isn't UTF-8 (a Japanese title), and a bootstrap padded with NULs names its boot file; a Windows command line that isn't valid UTF-16 is reported instead of ending without a word; the function analysis notices a byte or word stored over the saved return address; a stale lifted file named outside the Windows code page no longer fails the lift.
- Diagnosis: `QILIN_RAM_DUMP` and `QILIN_STOP_DUMP` work for a stop in a guest thread too, `QILIN_STOP_DUMP`'s count is decimal as documented, and `QILIN_STACK=0` is off.
- Tools: the shader scripts' new generated files are readable by others (`0644`, the umask respected) instead of `0600`, and their messages and headers name the script that is running instead of always `tools/build_shaders.py`; `trim-toolchain.sh` takes the newest of several `lib/clang/<version>` folders with the Windows builtins instead of failing.
- Tools: `sync.py --check` of a checkout that hasn't adopted the shared files exits 2 (a setup error) as documented, and a new record is readable by others on Linux and macOS; `preflight.py` says what is wrong with a malformed compile database instead of a traceback; `package-android.py` says what is wrong with its NDK or zig in a line.
- Docs: `docs/recompiler-core.md` has `qilin lift`'s `--files` and `--unchecked`; `docs/runtime.md` names where `QILIN_PRIORITY` is read.

## [0.20.1] - 2026-12-18

- Android: one APK for both games, `ToyCommander--QilinRecomp-<version>-android.apk`, instead of one per game, as the desktop download is (one build per release instead of two). Choose a disc and the app tells which game it is (`qilin identify`, each game's build in turn, as the desktop launcher does); with both discs it holds both games, each with its own build and saves (`files/qilin/toycommander`, `files/qilin/toyracer`). It keeps the Toy Commander app's id (`io.github.qilin1066.toycommander.device`), so it installs over that app and keeps its saves and its disc. The earlier Toy Racer app (`io.github.qilin1066.toyracer.device`) is a separate app and is not replaced: Android keeps its saves private to it, so keep it installed for as long as you want them (uninstalling it deletes them); Toy Racer in the new app starts fresh. README "On Android" says so.
- Android: starting a game first ends the last game's process if it is still closing (the game runs in a process of its own), so a game's library is never loaded beside the other game's.

## [0.20.0] - 2026-12-17

- Another region's or version's disc of Toy Commander or Toy Racer (its bootstrap names the game) is now taken by the launcher, as that game: `qilin identify` answers it as "a release of the game this port hasn't been checked with, so it is built unchecked" (exit 0, `"checked": false`) with its title, product, version, boot file, the boot file's and IP.BIN's SHA-256 and where to report it, instead of refusing it; the download's step (desktop and Android) passes `--unchecked` to `qilin lift`, which a known build ignores. Its saves go to that game's memory card. README "Your disc" has a new "Other versions" paragraph.
- Tests no longer fail only because other builds are loading the computer: the sound output test waits for SDL's dummy device to ask for samples (up to 30 s after the old minimum) instead of judging after a fixed 300 ms or 0.3-0.6 s of puts; qilin_lift_tests waits for the raised interrupt (up to 30 s) instead of 100 bounded waits, and times idle_wait against an interleaved control (a plain 2 ms sleep, an empty call) instead of a bare wall-clock bound.
- Another region's or version's disc can be tried unchecked: `qilin lift --unchecked` lifts a boot file the port doesn't know (refused without it, now with a word on how) with the control flow the recompiler finds on its own; the game starts it at its first byte instead of through the native Shinobi, and stops at the first thing it can't follow with the disc's title, product number, version and hash to report (every Dreamcast port: `dreamcast::program::set_unchecked`). Toy Commander's and Toy Racer's own places (widescreen, HUD, menus) moved into their build descriptions (`kGame` in build.hpp). The memory card is the game's, whatever the region of the disc. Both discs' lifts are byte-identical.
- Dreamcast layer (shared): a port's progress report at each vertical blank (`video::on_blank`) runs only with `QILIN_PROGRESS=1`, so Metropolis Street Racer's and 18 Wheeler's players' errors logs no longer fill with a line every five seconds.
- iPad: when the app leaves the front (Control Centre, a call, the home screen), drawing stops at that moment, as the system requires, instead of at the game's next look at its events, by which time a picture could already have been sent to the GPU in the background.
- On a 50 Hz screen with vsync on, the game no longer runs a sixth slow: pictures are presented at most at the screen's rate instead of each present holding up the game's 60 vertical blanks a second.
- A sound output chosen in the settings and then unplugged (a USB or Bluetooth headset) no longer leaves the game silent: the sound moves to the system's default output.
- Overlapping see-through surfaces of one model at the same depth are blended in the order the game drew them (the GPU sort put a later polygon under an earlier one).
- A scene with more than 64 see-through shadow volumes no longer stops the game: the rest are left out, with one line in the log.
- A display that briefly loses its picture (a monitor plugged or unplugged, a mode switch) no longer ends the game; it waits up to five seconds for it to come back.
- Android: the swapchain is no longer rebuilt over and over on phones held in landscape.
- Closing the window while the settings menu is open keeps the changes made in it, and a settings file that can't be saved now shows a message on screen, not only in the log.
- Binding a control in the settings while the left stick is pushed binds the button pressed, not a D-pad direction.
- A save is written even when its history copy can't be made (the log says so); before, the save itself was skipped.
- Sound: a sound started with others just as the last one on its channel ended is no longer dropped, and a looping sound whose loop is empty ends instead of stopping the game.
- Launcher: a CUE or GDI sheet whose track names aren't UTF-8 gives a message instead of crashing; a download error that merely contains "403" or "429" is no longer reported as GitHub's rate limit; crash reports include the newest F9 capture; `--disc=<game>:` with no path skips that game; two results finishing in one frame are both shown; macOS no longer leaves an `open` process behind for each button that opens a page.
- Android: a wrong disc is reported with what the build needs (it said "Disc check failed (3)"); "Save troubleshooting log" saves the build log when a later disc check or build failed; a build that fails after the screen was recreated no longer crashes the app.
- Disc images: a CUE or GDI sheet whose track names aren't UTF-8 is reported as such (save it as UTF-8) instead of "The recompiler failed", and a disc on a RAM disk or network mount that can't give its files' full paths is read all the same.
- Windows: a game restarted by "Restore and restart" writes to the same log as before.
- Docs: the READMEs name each game's own work folder for its logs, the settings file's comment says pad bindings work on every port, and docs/runtime.md names `internal_scale`.
- README: a "Your disc" section says which releases work (Toy Commander USA `MK-57020` 1.022, Toy Racer Europe `MK-5114950` 1.050), which files the download reads (`.cue`/`.bin`, `.gdi`, `.chd`; not `.cdi`, `.iso` or an archive), how to make one from your own console and how to check it (the boot file's SHA-256 and `qilin identify`'s answer).
- `qilin identify` on a disc this download doesn't support now names its region and the kind of file chosen (".gdi image"), as well as its product and version, and, run without `--build`, the release(s) the download is for.
- The launcher: a build that fails because the drive filled up says so, naming the drive and its free space (it said only "failed (exit code 1)", with "No space left on device" in build.log), and its text wraps only between words (a file type such as `.wbfs` was split as "(." and "wbfs").
- Windows: the data folder's `.lock` file is no longer left behind after the game closes. It is deleted when it is let go, by the game or by Windows however the game ends, as in Billy Hatcher; a player took the one left there for a sign the game hadn't closed properly.
- Android: every release now has two APKs, `-toycommander-android.apk` and `-toyracer-android.apk`, each building its game on the phone or tablet from your own disc, with no PC needed. They're signed with the same key every release, so updates install over them; an earlier preview APK must be uninstalled first. You can choose a CHD file, or a folder holding a GDI or CUE sheet and its track files. The game is now linked without OpenGL ES (it draws with Vulkan), which the phone's build was missing. Android's own rotation of the picture is used, so it's no longer shown sideways and stretched in landscape. CI builds the APKs and runs the on-device toolchain in an Android emulator before each release.

## [0.19.10] - 2026-12-16

- Take controller and keyboard input in the settings menu every time it is opened, not only the first time (#11).
- Keep the Screen Borders preview still when a border is set to zero (#6).
- Put the build's version and platform on the first line of every log and crash report.
- Tell the player what to do when the disc image is wrong, can't be opened at start-up or becomes unreadable mid-game, and name the image.
- Show a message on iPad and iPhone when the game stops, instead of closing without one.
- Fix the Android on-device build, which always failed at the disc-extraction step, and the garbled status text in the Android launcher.
- Find `IP.BIN` and `disc.json` in an extracted disc folder whatever the case of their names.
- Make preparing a disc more reliable: retry on Windows while another program briefly holds a file, stay safe when the same image is unpacked twice at once, and extract to Windows folders with names outside the system code page.
- Prepare the game more than twice as fast, and read disc data straight into the game's memory without a second copy held for the whole run.
- Log why Toy Racer stops when the game starts Dream Passport or another program.

## [0.19.9] - 2026-12-15

- Ship both games in one download per platform, with one launcher and shared toolchain and runtime libraries.
- Keep the games' disc choices, saves and settings in their existing separate folders.
- Keep Toy Commander's screen border preview in step with the rendered frame.
- Refresh the native register information used for Toy Commander's colour-vertex submission.
- Build the iPad kit and the universal Mac download on the same Apple silicon runner.

## [0.19.3] - 2026-12-14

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

## [0.19.2] - 2026-12-14

### Fixed

- Fixed Windows launchers reporting a complete player kit as incomplete when opening the icon object or another file with an extended-length path.

## [0.19.1] - 2026-12-13

### Added

- `QILIN_CLOCK=2001-02-03T04:05:06` (Metropolis Street Racer's switch, `shinobi/src/rtc.cpp`) starts the console's clock at that local date and time and runs it with the game's time, so a scripted run reads the same date every time; a value not in that form stops at start-up.
- **A high frame rate** (F1 → Display → Frame rate, or `frame_rate` in the settings file): a mission is drawn at 60, 120, 144 ... up to 1000 pictures a second, the display's refresh (the `desktop` preset) or unlimited, instead of the original 30. They are the game's own pictures, not frames made between others: the game times everything by its own clock (timer 0, in milliseconds), so it plays at the same speed at any rate; only how often it draws (Kamui 2's wait for vertical blanks, `0x8C04C050`, now a native) and the vertical blank's rate change. The menus, the pause and movies stay at 60. Checked headless: the plane covers 599.7 units a second at 30, 600.7 at 120 and 599.3 at 144, and the game counts 119, 144 and 361 (unlimited) pictures a second (`docs/runtime.md`, "Frame rate").

### Changed

- **Saves are written off the game's thread** (`dreamcast/src/save_history.cpp`'s `SaveWriter`): a memory-card block or a flash write copies the contents and returns; a writer thread writes the file safely (a temporary file, flushed, renamed over) and makes the save history's backup before the first write of a save. Each block was a whole 128 KB file written and flushed on the game's thread: 8.5 ms on average, up to 28 ms, measured on this PC's drives; a save of many blocks now writes the card once. A write that fails is logged and the next block refused, as before; quitting, a restart and a stop wait for the writes in hand.
- **ftrv computes the four rows at once** (SSE2 on x86-64, NEON on ARM64; `recomp/runtime/guest.hpp`), with the scalar's bits: each element still summed in double in the same order, rounded once and flushed. `qilin_lift_tests` compares the two on 400,000 random matrices and vectors (denormals, infinities, NaNs, terms that cancel). The helper alone runs in 6.1 ns instead of 15.5; a headless run to the first mission (3,000 pictures, checked memory) took 20.7 s of the game's CPU time instead of 23.0, with the saves above.
- The host layer (`host/`: the window, Vulkan, the picture's passes, sound, input, the data folder) is one copy shared with Metropolis Street Racer, 18 Wheeler and now Tokyo Bus Guide (PlayStation 2), merged with the latter's and made a group of its own, `host`, in `tools/shared/manifest.json` (`docs/shared-code.md`); this repository is its master. With vsync and low latency the swapchain keeps the fewest images, waits for a picture are bounded by the refresh's budget, and a dropped picture is reported. SMAA and FSR 1 are in their own file (`host/src/post.cpp`); `host/THIRD_PARTY.md` lists the third-party files. The data folder's variables are read in one order: `TOYCOMMANDER_SAVE_DIR` (or `TOYRACER_SAVE_DIR`), `QILIN_SAVE_DIR`, the kit's `data_folder`, then beside the program; Toy Commander's and Toy Racer's folders are where they were.
- **Smoother edges at a higher internal resolution** (`host/shaders/plain.frag`): where the picture is drawn larger than the window shows it (supersampling, as the `desktop` preset's scale does), each window pixel is now the average of the frame's pixels under it, in linear light, instead of one bilinear tap that skipped most of them, so edges no longer stay jagged or shimmer when the picture is shrunk. `qilin_vktest` checks a 4x picture of one-pixel stripes comes out as their average.
- SMAA runs at its ULTRA preset (was HIGH): fainter edges found and longer and diagonal edges followed further, for little cost at these games' resolutions.
- `host/host.cmake` builds the pipeline cache's and cache files' code and adds the host tests `qilin_layout_test`, `qilin_pipeline_cache_test`, `qilin_paths_game_variable_test`, `qilin_audio_out_test`, `qilin_folder_lock_test`, `qilin_cache_file_test` and `qilin_analog_test`.

## [0.19.0] - 2026-12-10

0.18.3 (below) was never tagged or published; this is the first download with its changes.

### Added

- **AMD FidelityFX FSR 1** (F1 → Display → Enhancements, or `fsr` and `sharpness` in the settings file): where the picture is shown larger than it is drawn and not at whole multiples, it is scaled up edge-adaptively (EASU) and sharpened (RCAS, sharpness 0 to 100). From Metropolis Street Racer's and 18 Wheeler's present pass; FSR 1 is MIT and fetched at a pinned commit.
- **SMAA 1x** (`antialiasing = smaa`): jagged edges smoothed on the picture at the game's resolution, before it is scaled to the window; with MSAA or a higher internal resolution, smoother still. SMAA is MIT and fetched at a pinned commit.
- **Aspect ratio** (F1 → Display → Picture, or `aspect` in the settings file): Auto (the screen's own shape, as before) or 4:3, 16:10, 16:9, 21:9 (64:27), 32:9 or any width:height up to 4:1. The game's world is widened to it and the window shows black bars where it is another shape; the HUD keeps to the game's Screen Borders and movies stay 4:3.
- `QILIN_SHOT_SCREEN=1` (headless, with `QILIN_SHOT`): each shot is also written as the screen shows it (`screen_<n>.ppm`, after scaling, SMAA, FSR and the look).
- **Stick dead zone** (F1 → Controls, or `stick_deadzone` in [controls]): 0 (the default: the game's own handling, as on the console) to 50 percent of a pad's left stick's travel reads as the centre, the rest spread over the whole range, for a stick that drifts.

### Changed

- **Steadier under a busy computer**: on Windows the game runs at above-normal priority (`QILIN_PRIORITY=normal` keeps it normal), so other programs keeping every core busy (a build, say) no longer take the processor from the game's, the interrupt clock's and the sound's threads (from Grabbed by the Ghoulies). Two copies side by side headless while seven compilers ran: at normal priority the vertical blanks came every 27 ms in the median (the game at little more than half speed), 1 in 100 later than 78 ms, the worst 300 ms; above normal, 16.7 ms, 18.0 ms and 30 ms, none past 33 ms. The renderer's background threads (the pipeline cache's writer, the texture pack reader) go to the lowest level within it, which is other programs' normal. Ghoulies' render thread and deeper GPU queue were not taken: the game is paced by its own clock, and in the first mission (256 draws) a render costs the game's thread about 1.2 ms (0.6 to build, 0.5 to record and submit), the wait for the one before it under 0.05 ms.
- Renderer, on wide screens: a picture with a 2D panel against the screen's left or right edge, its full height, is shown at 4:3 (the game composed it for that frame), and a 2D sprite covering more than the whole screen (a fade) is spread with the scene to cover the wider picture. The HUD viewports take up to four centred rectangles: a piece wholly inside one stays where the game draws it and joins no group. Render and HUD tests cover each.
- The renderer, video code and pixel shader are the same as Metropolis Street Racer's and 18 Wheeler's, which now share this port's HUD placement. From them: on a wide screen, a picture with no world in it (the logos, name entry, the loading screens) is shown at 4:3 between bars, never widened. A widened overlay is also kept to the game's 4:3 screen: a menu backdrop drawn a tile past its right edge no longer shows there. The HUD overlay test now counts sprites as flat, as their corners may have different depths.
- Shared runtime brought up to Metropolis Street Racer's again, as 18 Wheeler's was. Interrupts (`dreamcast/src/interrupts.cpp`, `interrupt_clock.cpp`, `sh4.cpp`, now the same files as there): the 60 Hz host thread that woke the game for each vertical blank is replaced by a clock that sleeps until the next blank or timer deadline in guest time, and parks while guest time is paused. The service takes nothing while SR.BL is set, then the graphics chip's interrupts, the system bus's and the timers' underflow interrupts, in the console's order. The game's side of `dreamcast/src/game.hpp` is now the other ports' three hooks (`graphics_interrupt`, `system_bus_interrupt`, `timer_interrupt`); Shinobi's level-4 handler, which acknowledges each system bus event and runs its chain, moved into `shinobi/src/chain.cpp` unchanged, and an event enabled with nothing to take it now stops with the reason instead of being ignored. The timers' interrupts are taken by their priority in IPRA, which reads 0 here as at reset (neither game enables one; one would stop). Toy Commander's missions run at 30 pictures a second, as before; Toy Racer's race now holds 60 pictures a second exactly, where a blank woken a little early in guest time was sometimes taken a frame late. Also from there: `pvr.cpp` whole; the sound chip's hook for a lifted sound CPU and `sound_registers()` (unused here); one reusable read-back buffer in the renderer and `read_back(const Picture&)`; the stop report shows SR, and a backtrace stops at RAM's end. Kept as this repository has them: the disc reader's type in `aica.*` and `sound.*`, the HUD's placement and fractional scaling in the renderer, `video.cpp` and `pvr.frag`, and the runtime's `guest.hpp`, `dispatch.cpp`, `memory.*`, `bus.*` and `system.*`, which this lifter's output is built against (`docs/runtime.md`, step 74).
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
- Toy Commander: the boot ROM font's three calls each stop at their own address; a request to boot another program names it; the movie count is lowered however the player's call ends.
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

## [0.18.3] - 2026-12-08

### Fixed

- The original **Options → Graphics → Screen Borders** controls now position Toy Commander's HUD across the current viewport, with the same preview and VMU persistence. Icons, text and shadows move together; crosshairs stay centred within their player's view. No extra F1 page is needed (issue #6, thanks TCB13).
- Continuous portrait, square and ultrawide camera/renderer geometry, proportional UI fitting on narrow screens, and GPU-bounded image extents replace the fixed aspect-ratio clamp.
- Apply HUD placement to the 478/479-line split-screen passes as well as the final 480-line pass.
- Report the retail system-bus revision so Shinobi enables controller port D and four-player multiplayer.
- Menu screens fit as one picture at any aspect ratio, so the 3D A/B buttons stay beside their OK/Back labels and the menu selectors beside their items ([issue #6](https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues/6#issuecomment-7515947469), thanks TCB13).
- F1 → Display → HUD (0.18.0 to 0.18.2) is replaced by the game's own Screen Borders. Its saved `hud_placement`, `hud_inset_x` and `hud_inset_y` keys are read without a warning and no longer written.

## [0.18.2] - 2026-12-08

### Fixed

- Keep compiler cache entries separate when source paths, compiler arguments, or environment overrides differ.
- Preserve complete launcher records during concurrent writes. Keep both streams when child output and errors share a log.
- Validate update names and sizes, honor cancellation before unpacking, and preserve files when a new launcher name is already in use.
- Validate headless screen size, render scale, and screenshot intervals before using them.
- Fix SH-4 square root handling for subnormal inputs and expand float-to-integer conversion coverage.

## [0.18.1] - 2026-12-07

- Fixed the `ftrc` gameplay stop reported in [issue #2](https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues/2#issuecomment-7497668289). The SH-4 now returns its specified integer sentinel for infinity, NaN and out-of-range values when FPU traps are disabled. The reported instruction was confirmed against the USA disc; synthetic lifter and differential tests pass. The reported missions have not been replayed.
- Hardened disc and boot-file reads against malformed sizes and timestamps, and accepted a UTF-8 BOM at the beginning of CUE and GDI files.
- Tightened launcher validation and cleanup of remembered disc paths. Linux packaging now builds the launcher cleanup test before running CTest.

## [0.18.0] - 2026-12-07

- Fixed the spider-web lines inside the plane's wing trails with MSAA (TCB13's [issue #4](https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues/4)). The transparency sorter now keeps sample coverage and blends against each opaque colour sample before resolving, so adjoining triangles do not blend twice along their shared edges. GPUs without the optional post-depth coverage support use the existing triangle-sort fallback with MSAA. Covered by GPU ribbon, occlusion and fallback regressions at 1x, 2x, 4x and 8x MSAA.
- Added **Display → HUD** placement (requested by TCB13 in [issue #6](https://github.com/Qilin1066/ToyCommander--QilinRecomp/issues/6)): Original, or Custom with horizontal and vertical insets from 0 to 25% of each player's viewport. Corner HUD groups keep their size; central messages, menus and movies stay in place. Changes preview on the paused picture and are saved; Reset to original restores the default.

## [0.17.1] - 2026-12-07

- Windows downloads keep settings, saves, logs, captures and caches in `data/<game>/` beside the launcher, preserved through updates and recompilation (issue #5). The switch from AppData starts fresh once and leaves the old files alone; `QILIN_SAVE_DIR` still overrides the location.
- Ported Road Rage cache-persistence handling: checked synced replacement preserves the previous cache on failure, pending writes retry without another pipeline, and shader compilation during a save remains pending.

### Changed

- Updated the project code and documentation notices to all rights reserved.

## [0.17.0] - 2026-12-04

### Added
- **F9 captures the next frames for a bug report**: the next four pictures shown as PNG (with the settings menu open, the paused one; with the game showing no new picture for a second after F9, the picture as it is, marked as stuck), the log so far, the settings and what the program knows of the machine, in one `.tar` in `captures` in the data folder; where it went is shown on screen and logged. F9 can no longer be bound to a control. From Mario Kart: Double Dash!!'s and Ridge Racer 7's, with their writers' test (`qilin_capture_test`).
- **The game keeps a log of its own**: `toycommander.log` (`toyracer.log`) in the data folder for this run and `.old.log` for the run before, so starting the game again after a crash keeps what the crash said, and a game started without the launcher leaves one too. It holds the log's lines, fatal errors, stop reports and crash lines, as stderr does (from Punch-Out's and Ridge Racer 7's). The iPad keeps its `log.txt`.
- **The pipelines are kept between runs** (`pipelines.bin` in the data folder), where each start compiled them again: Vulkan's pipeline cache, behind a header of the device and driver that wrote it, its length and hash (one from another device or driver, or a damaged one, is not given to the driver), read at the start, written by a thread of its own at a background priority a couple of seconds after new pipelines are made (never the drawing thread), and when the window is closed. `dreamcast_render_test` checks it: written, given back on the same device, refused when damaged or another device's. Shared with Metropolis Street Racer's recomp. (The sibling recomps' cache, as Ridge Racer 7 and Mario Kart Double Dash keep it.)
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

## [0.16.2] - 2026-11-29

### Added

- The launcher supports controller navigation. Use the D-pad or left stick to move and A/Cross to select Play, build options, or updates.

### Fixed
- **Messages about the data folder and texture packs work when your Windows user name has characters outside the system's code page** (Japanese or Cyrillic on an English Windows): the paths in the messages are written in UTF-8 instead of with question marks for those characters (an MSVC build stopped on them instead), and a texture pack file is matched by its name the same way. A test now saves and reads a memory card and a settings file in a data folder with a Japanese name.

## [0.16.1] - 2026-11-28

### Fixed
- **The launcher's build cache works when your data folder's path is very long**: past Windows' 260-character limit it used to fail without a word, so every build compiled everything again; a file it can't cache is now noted in build.log (launcher 4).

## [0.16.0] - 2026-11-28

### Added
- **Play on iPad**, in the Mac download: with Xcode (free, from the App Store) and your Apple ID (a free one works), the Mac app builds Toy Commander for your iPad from your disc, installs it and copies the disc over; on the iPad it finds the disc itself and plays with a controller (Xbox, PlayStation or MFi). With a free Apple ID the iPad app works for 7 days at a time: the Mac app shows until when, and reinstalls it in one click.

## [0.15.0] - 2026-11-28

### Added
- **Linux downloads**, for x86-64 and for ARM64 (the Raspberry Pi 4 and 5 on the 64-bit Raspberry Pi OS): unpack, double-click `Play Toy Commander`, choose your disc. The compiler comes with it (zig); the launcher can add the game to the applications menu.
- **A macOS download**: one disk image for Apple silicon and Intel Macs (macOS 14.5 or later), `Toy Commander.app` to drag to Applications. It builds the game with Apple's free command line tools, and offers Apple's installer if they're missing. The app isn't notarised: the first time, open it from System Settings, Privacy & Security, "Open Anyway".
- **A check before building that the graphics driver has Vulkan 1.3**, with what to do if it hasn't (on a Raspberry Pi: update Raspberry Pi OS).

### Changed
- **The launcher builds no more files at once than memory allows**, so a computer with little memory (a 2 GB Raspberry Pi) builds slowly rather than running out.
- **The launcher starts faster**: it remembers what it has checked of the download instead of reading it all at every start.

## [0.14.1] - 2026-11-28

### Changed
- **The download's folder stays tidy**: unzipped over an older version, it removes at its first start what that version left behind (the `.bat` of the first downloads, Ninja, files the new kit no longer has: `kit\files.txt` lists every file a release holds). The disc an older version remembered is kept. Only the launcher's own files are touched.
- **Only what you need at the top of the folder**: `Play <Title>.exe`, `README.txt`, `LICENSES` and `kit`; the built game and its logs are in `work\`. The executable kept from before a new build is deleted once the new one has run and closed normally.

### Added
- **An icon** for the launcher and the game, with the file details Windows shows in Properties, and a manifest (runs without administrator rights, sharp on high-DPI screens).
- **"Add a desktop shortcut"** in the launcher.

## [0.14.0] - 2026-11-27

### Added
- **Disc images as `.gdi` or `.chd`**, as well as a Redump `.cue` with its `.bin` tracks. A `.chd` is read with libchdr (BSD licence); its licence and those of what it bundles are in the download's `LICENSES` folder. Each data track is placed by the addresses written in its own sectors, so a `.gdi` whose last track is listed at its pregap's end or its start reads the same.
- **A plain message before building on a nearly full drive**: a build needs about 2 GB.

### Changed
- **A faster first build**: the recompiled code is split into 64 files of about equal size, compiled side by side on every core, the biggest first; the launcher compiles them itself (no console windows; the compilers' output goes to `work\build.log`).

### Changed
- **The Windows download starts with `Play Toy Commander.exe`**, a window in place of the `.bat` and its console: choose your disc (or drag it onto the window) and it says at once whether it's the right disc, the other game's or another version; a progress bar while the game is built; Play; and Check for updates, which installs a newer release from the Releases page and leaves the old one working if anything fails. The disc is remembered in `%LOCALAPPDATA%\qilin\toycommander`, and compiled files are cached there, so a new download folder or an update recompiles only what changed. Ninja is no longer in the download.

## [0.13.0] - 2026-11-27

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
- **Multisample anti-aliasing**: `msaa = 1, 2, 4 or 8` in the settings file and "Anti-aliasing (MSAA)" in the menu's Game page, at most what the GPU has, changed while the game runs. The `desktop` preset has 4x; `original` and `low-end` none. Polygons' edges are smoothed; the translucent list's per-pixel sort blends after the samples are resolved, so its own edges stay as they were.

### Fixed
- **A render could draw the next scene, half built** (shared with Metropolis Street Racer--QilinRecomp, where it showed): the tile accelerator kept one scene, and a game that builds its next scene's lists in a second parameter buffer while the last renders, and starts that render late, had the new scene drawn with only the lists sent so far (MSR at 144 frames a second: no trees, fences, shadows or HUD on most pictures). The tile accelerator now keeps the scene finished in each parameter buffer (TA_ISP_BASE when its lists began), and STARTRENDER draws the one PARAM_BASE names; with one buffer, as before. A finished scene goes into its own buffer's slot, else a free one, else the one kept longest. Not seen in either game here; not run.
- **The SH-4 timers count smoothly**: a timer moved in steps of 12 or 13 ticks (whole microseconds); it now counts every tick of guest time.
- **Two crashes that could have happened are fixed**: an error in the sound driver's work on the mixer thread now gives a report instead of a silent exit, and clearing memory through RAM's uncached addresses no longer crashes.
- **The console flash memory's save history keeps whole saves**: a copy was kept before each 64-byte write, so one save filled the history's five copies with itself half-written; now one copy is kept a save, as the memory card does. (Shared code: Toy Commander doesn't use the flash memory.)
- **CD music no longer reads the disc with the sound lock held**: the next 0.2 seconds are read ahead in the background from a track file kept open, instead of opening the file and reading while the game's thread waits for the sound chip.
- **The texture cache lets go of textures unused for a while** (1,200 renders): it kept every texture ever drawn, each with its own GPU memory and descriptor sets, which over a long session could reach the device's allocation limit.
- **Less memory traffic a render**: a render draws, stores and resolves only its own area, instead of loading and storing the whole picture; with multisampling, one shared multisampled image whose samples are never stored, instead of one kept per frame buffer for nothing.
- **The sound chip's interrupt** is no longer raised from the mixer thread into the system bus's status register while the game's thread reads and acknowledges it (it could be lost); it waits in a mailbox the game's thread takes in.
- **A stop's report and exit code** are no longer at risk at the end: the program ends without static destructors while the sound mixer and the display's threads still run (after a stop, at the game's end and on a fatal error).
- **`qilin lift` fails if any function wasn't lifted**, and the FPSCR mode pass stops `qilin` if it doesn't settle, instead of going on with modes that could be incomplete.
- **Builds with zig's Clang on Windows**: CMake no longer scans the C++ sources for modules (the project has none), which needed `clang-scan-deps` and stopped the build before it compiled anything.
- The launcher check's file hashes resolve a relative path against PowerShell's current folder, not the process's.
- **Widescreen from the first frame**: the picture stayed 4:3 until the game's options were changed or loaded from a save (the game widens its camera only then); it's now widened from the start, and follows the window when it's resized. Toy Commander's in-engine introduction and demo play checked at 21:9.

## [0.12.1] - 2026-11-22

### Tests
- The five-controller regression identifies the promoted device by its input rather than its display name: SDL's Xbox mapping may give every virtual pad the same name. It checks admission before a new press, then verifies that the fifth pad's unique button reaches only port A. Controller runtime behaviour is unchanged from the preceding version.

## [0.12.0] - 2026-11-22

### Fixed
- A controller that pressed while all four ports were full remains eligible for a vacant port. It no longer needs another unplug/replug; connected players keep their assignments.
- Rumble uses a renewable 300 ms lease rather than a 60-second command. Constant-strength vibration renews every 100 ms; stalled producers expire, disconnect/order reset stops motors, and non-finite strengths stop vibration.
- Destroying a display releases its own video/gamepad subsystem references rather than calling global `SDL_Quit`, preserving audio owned by another component.
- Missing playback devices and recoverable stream-operation failures no longer terminate the game. Output is retried at most once per second, stale queued sound is discarded, and saved volume/mute settings are applied before restarting playback. Stream lifecycle is serialised separately from the callback's SDL lock; callback errors are reported on the originating thread.
- Save history refuses linked folders that the restore validator would reject. Snapshot inspection/listing/pruning failures are reported instead of silently succeeding. Restore requests are bounded to 1024 bytes and accept UTF-8 BOMs/CRLF while still rejecting multiple lines or embedded NULs.

### Tests
- Added real SDL startup-failure/recovery and subsystem-reference checks alongside the concurrent callback/format/volume stress test.
- Extended the graphics-backed pad test with five-controller promotion, rumble renewal/expiry and audio ownership across display destruction. Linux CI requires it to run.
- Added linked-history, Windows-edited restore-request and oversized-request regressions. [Validation record](docs/validation-0.12-0.5.md).

## [0.11.0] - 2026-11-22

### Fixed
- The Windows launcher hashes files through streamed .NET SHA-256, including headers, compiler, manifest and launcher content. Runtime-only updates force a link even with older timestamps; header/compiler/CPU changes invalidate compiled objects. `-Rebuild` cleans generated outputs, and choosing a disc on the quick path remembers it.
- Windows command lines are decoded from UTF-16. Disc, CUE track names, lift/extraction/output folders, save directories and menu paths use explicit native/UTF-8 conversion. New launches retain literal Unicode and shell metacharacters; stdout and stderr go to `run.log` and `run-errors.log`.
- VMU packet writes check bounds, the existing image size, seek, write, flush and close. Failed opens no longer fall back to truncating an existing file. Card and flash loads distinguish missing files from unreadable/malformed ones and bound reads to the image size.
- Settings, flash and save-history copies share checked, flushed file storage with unique temporary files and replacement on success. Failed copies preserve the destination. Settings accept UTF-8 BOMs and refuse to overwrite unreadable existing files with defaults.

### Tests
- Added storage tests for Unicode paths, bounded reads, packet writes, malformed images, multi-chunk copies, copying to self, failed replacements and Windows locked destinations. Settings/history tests cover Unicode folders, repeated replacement and BOMs.
- Windows CI requires real-Ninja launcher checks for both games: stale timestamps, header/compiler/CPU changes, unchanged reuse, forced rebuild, locked-update recovery, Unicode child arguments and the real recompiler's Unicode input/output paths.
- Added optional `QILIN_SANITIZE` for GCC/Clang. [Validation record](docs/validation-reliability-2026-11-22.md); no complete-game compatibility claim is made.

### Added
- **Movies are never stretched**: they're 4:3 pictures, so they're shown at 4:3 even in the game's 16:9 mode (the movie player is now a native, so the port knows when one is on screen).
- **The picture as wide as the screen**: the game's camera is widened as far as the screen is wider than 4:3 (16:9, 21:9, up to three times as wide) and the scene drawn that wide; the HUD and the menus' text keep their shape, in the middle. Nothing is stretched, and the movies stay 4:3. The game's own 16:9 option no longer changes anything.

## [0.10.0] - 2026-11-22
The game runs into its first mission and is played there with a controller: from the movies through the menus, drawn by the Vulkan 1.3 renderer with everything the PowerVR2 draws, with sound, CD music, saves, the settings menu, four controllers and the Jump Pack; Toy Racer joins it in this repository.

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
- **`tools/check/check_natives.py`**: checks that every replaced function a game's lifted code can reach has a native, from the lift's output and the game's sources (Toy Commander: 51 reachable, all with natives).
- **The console's flash memory** (`dreamcast/src/flash.*`): the boot ROM's four flash calls over 128 KB kept as `flash.bin` in the data folder, erased until a game formats a partition with its own code. Toy Racer's game uses partition 2; Toy Commander's doesn't call it.
- **Every byte of Toy Racer's boot file accounted for**: 5,140 functions, 4,053 lifted, 1,087 replaced, none left, and 0 unknown bytes in every region (`docs/toyracer/code-analysis.md`, "Every byte"). Three general changes came with it (`docs/recompiler-core.md`, "Three more rules from Toy Racer"): a layout's entry is tried even after a pointer guess at the same address failed; filler shorter than 32 bytes that ends on a 32-byte boundary is padding; and the FPSCR mode pass follows a branch into a delay slot, so the instructions after such a slot get a proven mode. Toy Commander's lift output is unchanged.
- **Toy Racer's own sound driver** (`dreamcast/src/aica.cpp`): Toy Racer's `AUDIO64.DRV` is version 1.90h.2, Toy Commander's 1.80d.2. The stand-in now knows both, from the offsets table the installed image publishes, and stops on any other: 1.90's records are elsewhere in sound RAM, its open closes first, its level is the total level, its sends set the direct level, and its stops drop events (`docs/runtime.md`, "Two versions of the driver"). Position events (commands `0x92` and `0xAD`) are now done as both drivers do them, posting the port's number as a message when the channel passes them; Toy Racer uses them, and stopped at its first one.
- **The lift step quotes its paths**: a Redump dump's name has parentheses and commas, which broke `-DQILIN_<GAME>_BOOT=<the .cue>`.
- **One repository for Toy Commander and Toy Racer, a program and a release for each** (the owner, 2026-11-21: "one repo, two releases"): the code both games share is `dreamcast/` (the hardware the port provides, the renderer, sound, the controller, memory card and Jump Pack, the settings file and menu), each game's own is `toycommander/src/` and `toyracer/src/`, and the recompiler knows both builds (`qilin info`, `layout`, `lift`). `qilin` now also takes a disc's `.cue` wherever it takes a boot file, reading the boot file from the dump.
- **A Windows download for each game** (`tools/player-kit`, `.github/workflows/player-kit.yml`, as Punch-Out's): `ToyCommander--QilinRecomp-X.Y.Z-windows-x64.zip` and `ToyRacer--QilinRecomp-X.Y.Z-windows-x64.zip`, nothing from the game in either. Unpack, double-click `Play <game>.bat`, choose your own dump's `.cue`: the bundled recompiler lifts its boot file and the bundled compiler (LLVM-MinGW) links it with the prebuilt rest of the game, once. Each game's tag builds and attaches its own.
- **Each game's program is checked without its disc**: its whole program but the lifted code is the library `<game>_game`, linked in every build with an empty function table (`<game>_link_check`), so CI compiles and links both games with every compiler.
- **The bring-up goes on** (`docs/runtime.md`): natives for Shinobi's work-area pointer, the console's settings (a USA console, NTSC, English, stereo, a VGA cable), its hardware set-up, its allocator (Shinobi's own algorithm over the same guest RAM, so every block lands where it would on the console), its real-time clock's set-up, the C runtime's `memset` and more. The game now runs through the middleware's whole system initialisation, Kamui 2's included, to the GD-ROM file system's initialisation, which is next.
- **The bus** (`recomp/runtime/bus.*`): RAM at `0x8C000000` stays the one-compare fast path; every other access goes to the bus, which handles RAM's other views, the SH-4's store queues (with QACR0/1) and the devices the port maps, and stops on anything else.
- **Hardware under Kamui 2** (`toycommander/src/pvr.*`, `sh4.*`): the PowerVR2's and the system bus's registers, video memory with its 64-bit view, and the SH-4's timer unit (timer 0 free-running, as Shinobi leaves it, counting guest time).
- **The GD-ROM, at the boot ROM's system calls** (`toycommander/src/gdrom_bios.*`): Shinobi's file system (gdFs) and GD-ROM driver (gdd) are now lifted, and the 13 system-call wrappers under them are replaced over the player's disc dump: the drive's initialisation, its state, its version, PIO and DMA reads (the DMA's end raised as the system bus's event 0xA40 at the next call that can take it). gdFs's initialisation and its directory loading now run as on the console.
- **Shinobi's interrupt chains** (`toycommander/src/chain.*`), natively over the same guest records: Kamui 2's two callbacks (events 0x900 and 0x920) and the system bus's events. **Its real-time clock** (`rtc.*`) over the host's local time (the date, the day of the week and the moon's age as Shinobi computes them), **its timer reads** and **its cache operations** (no-ops: the port has no cache).
- **Discovery takes a function-pointer table's entry that points into a known function** as a function of its own when the words beside it point at function entries: gdFs's driver table points at `0x8C0B1FD6`, which `0x8C0B1704` reaches by a branch that is a tail call. 4,306 functions.
- **Interrupts** (`recomp/runtime/guest.hpp`, `toycommander/src/interrupts.*`): the lifter puts a poll at every backward branch (one relaxed load of `rt::g_irq_pending`), where the runtime takes interrupts as the console would at some instruction of a loop: the stack pointer is passed, the handlers run, every register is put back. The graphics chip's level-6 events go to the handler Kamui 2 installed, one per call as it takes them, while IMASK allows; the vertical blank is raised 60 times a second of guest time. An end-to-end test checks a loop takes a pending interrupt once and computes the same result.
- **The tile accelerator's parameter decoder** (`toycommander/src/ta.*`): the stream Kamui 2 writes (32- and 64-byte parameters: lists, polygon and sprite global parameters with their ISP/TSP and texture words, every vertex type for one and two volumes, sprites, modifier volumes) becomes a scene of strips for the renderer, and each list's end raises its event. Unknown parameters stop.
- **The SH-4's DMA controller and channel 2's transfer** (`sh4.cpp`, `pvr.cpp`): Kamui 2's DMA from RAM to the tile accelerator or to texture memory, with its end event.
- **`QILIN_TIMEOUT=<seconds>`**: a run still going by then reports where the guest is and its call chain (exit code 4), for waits on hardware the port doesn't provide yet.
- **pd, bu and the Maple driver lifted** (`recomp/src/layout.cpp`): Shinobi's peripheral library, its memory card file system and their Maple bus driver, spread over several regions of Shinobi, are lifted like gdFs, for the port to provide the Maple bus beneath them; the natives that skipped their set-up are gone. bu's coroutines stay replaced (next).
- **bu's coroutines over host threads** (`toycommander/src/threads.*`): Shinobi's small thread library is lifted but for its two switches, the scheduler's pass and a thread's yield, which run each guest thread on a host thread of its own (16 MB of stack), one at a time, with the guest's own records kept as the guest code keeps them (the pass starts again from the first thread after every yield, as the guest's does). A stop in a guest thread is reported with that thread's registers.
- **Sound RAM and the sound chip's registers** (`toycommander/src/aica.*`): 2 MB of sound RAM and a register file for the AICA, which the audio manager's set-up writes; the chip's ARM is never started.
- **The movie decoder's handler table** (`indirect_targets` in `recomp/src/layout.cpp`): the layout can name an indirect call's targets, and the FPSCR pass follows the mode into them (the TrueMotion decoder's 13 block handlers, called with SZ = 1).
- **CD audio and the table of contents** (`gdrom_bios.cpp`): play and pause, and each area's table of contents from the disc reader's tracks. **The sound driver's start-up handshake** (`aica.cpp`). **The operand cache's address array** accepted as invalidation. The vibration and screen drivers lifted. `QILIN_DUMP` prints guest memory at a stop.
- **Literals the code rewrites** (`Cfg::patched_literals`): a literal-pool word whose address some function loads as a constant is read from memory at run time instead of being folded from the image. The movie decoder patches its dispatcher's offsets that way; with that, the first movie decodes. `qilin cfg` lists them (23); an end-to-end test covers it.
- **FPU transfers lifted for both sizes** when a function's entry modes disagree on SZ: the lifted code picks by FPSCR.SZ at run time (14, in the movie decoder's block handlers, which copy pixels with 8-byte `fmov`s through the XD registers).
- **RAM comparison with the console:** `qilin_dcref --game` runs the game in Flycast's libretro core as a black box and writes its RAM every few frames; `QILIN_RAM_DUMP` writes the port's at a stop (`docs/runtime.md`). The port's heap matches the console's block for block.
- **The sound driver's mailbox** (`toycommander/src/aica.cpp`): the audio manager's commands in sound RAM are taken as the ARM driver takes them (open, close, play, stop, several at once, the sample rate, play with parameters, volume, pan, CD audio's settings), and each voice's read position advances with guest time at its rate. The movies play through at the console's pace, and the game goes on into its attract sequence (`docs/runtime.md`, steps 19-21).
- **Discovery: a return address pushed and popped.** The register state follows r15's offset from entry and the stack slot of the entry PR, so `lds.l @r15+,pr` of that slot restores it and a later `jmp` through a copy is a return (`0x8C061AA0`, the engine's matrix code); unit tests cover it and a slot overwritten before the pop.
- **Discovery: shared tails.** A pointer guess may fall into code other functions branch to (`docs/recompiler-core.md`): 16 more functions, 44 unknown runs instead of 49, 4,322 functions.

### Changed
- **The game's program is `toycommander`** (Toy Racer's `toyracer`), no longer `qilin_run`, built with `-DQILIN_TOYCOMMANDER_BOOT=<1GUTH.BIN or the .cue>` (`-DQILIN_TOYRACER_BOOT`) in place of `-DQILIN_GAME_BOOT`. Its window, data folder (`qilin/<game>`) and settings file are each game's own.
- **The shared code moves to `dreamcast/`** (toward one repository for Toy Commander and Toy Racer, a program for each): the hardware the port provides, the renderer, sound, the Maple bus, the settings file and menu, with no guest addresses, in namespace `dreamcast`; what a game's program gives it is `dreamcast/src/game.hpp`. Toy Commander's own start-up and replacements stay in `toycommander/src/`. The tests are `dreamcast_render_test` and `dreamcast_settings_test`.
- **The port's GD-ROM drive reports version 1.00** (`gdrom_bios.cpp`): above it, gdFs's CD audio calls take a second path (command 36, the drive's state, after a play; a new play rather than command 23 to go on from a pause); at 1.00, a revision gdFs supports too, they use play, pause and go on (20, 22, 23), which the port answers.
- **The game now runs past the middleware's system initialisation into `main`'s own start-up** and its first frames' set-up, through the lifted peripheral server, to bu's initialisation, which starts a coroutine.
- **Graphics: Kamui 2 is lifted and the port replaces the hardware under it** (the PowerVR2's registers, the tile accelerator's parameter stream, video memory) rather than Kamui 2's API. Without symbols, telling Kamui 2's functions apart inside the interleaved middleware proved unreliable, and Kamui 2 is the code that knows how its own calls become hardware commands: the parameter stream it writes is a small, documented format to decode into Vulkan 1.3 draws. The interrupt registration (`0x8C085E16`) is the one Kamui 2 function replaced.
- **The stop report ends with the guest call chain**, read from the return addresses saved on the stack; `QILIN_STACK=1` dumps the stack too.
- **Three rules from ToyRacer--QilinRecomp's core**, which started from this one and found them on its boot file (`docs/recompiler-core.md`), each with unit and end-to-end tests:
  - a `jmp` to a constant address that the function's other paths reach too is a far branch inside the function, lifted as a `goto`, not a tail call. `0x8C090B1C` has 6; two of its labels had been taken for functions, so the build has 4,305 functions and 2,932 lifted. Nothing else in the lifted code changes, and `qilin_run` stops where it did;
  - a pointer guess is thrown out when a function with a compiled prologue contains it and nothing else supports it (none in this build);
  - `bra` to itself, the code's fatal-error stop, is lifted as `rt::hang`, a stop of its own kind, not as an empty loop (one, at `0x8C087AD0`). `qilin cfg` counts branches by register, and its JSON lists them.
- **The GD-ROM's sub-channel command** (34, `gdrom_bios.cpp`): the drive's audio status and the play position as Q-channel data (format 1, 14 bytes), which Toy Racer's menu polls through gdFs. Written from ToyRacer--QilinRecomp's bring-up; the position stands still until the mixer plays CD audio.
- **The first pictures** (`docs/runtime.md`, "The renderer"): a Vulkan 1.3 renderer of the tile accelerator's scenes (`toycommander/src/renderer.cpp`, the shaders in `toycommander/shaders/`), with the PowerVR2's texture formats decoded from video memory (`texture.cpp`), shown in an SDL3 window at each STARTRENDER (`video.cpp`). The game's start-up logos are drawn. Modifier volumes, fog and the translucent list's sorting are still to come; the renderer names each once when a scene asks for it.
- **The host layer** (`host/`): the sister projects' window, Vulkan device, display (picture scaling, the CRT look), sound output and data folder, from PunchOutWii--QilinRecomp, with the game's name in place of Punch-Out's. SDL3, the Vulkan headers and volk are fetched and pinned at configure time as there. `tools/build_shaders.py` compiles the shaders to the committed `shaders.inc` files; CI checks they are current.
- `QILIN_HEADLESS`, `QILIN_SCALE` and `QILIN_SHOT` for the bring-up; `toycommander_render_test`.
- **Translucent polygons sorted by depth** in the hardware's auto-sort mode (ISP_FEED_CFG bit 0 clear, as Toy Commander sets it): the renderer draws the translucent list's triangles from the farthest to the nearest.
- **Cheap shadows**: the opaque modifier volumes, in SHADOW_SCALE's cheap-shadow mode (bit 8, as Toy Commander sets it), darken the polygons that take shadows inside them by the register's low byte, through the stencil (a depth/stencil attachment now: D32 with S8, or D24 with S8 where a device lacks it), each volume resolved on its own so overlapping ones don't cancel. The toys' shadows on the kitchen table are drawn. Translucent modifier volumes are still named once and not drawn.
- **Shadows on translucent polygons**: the translucent modifier volumes, tested pixel by pixel in the fragment shader at each translucent layer's own depth (the volumes in a storage buffer, each with its bounds on screen). The renderer's test checks a shadow on an opaque and on a translucent surface.
- **The Jump Pack**: every pad has one in its controller's second slot; the game's vibration (set condition, the power 0-7) rumbles that pad at the same strength, for as long as the game keeps sending it, unless the settings turn rumble off. The host layer can rumble every pad, at any strength (`Display::rumble(player, strength)`).
- **Mip-maps**: a mip-mapped texture's every level is decoded from video memory (they used to be dropped for the largest), uploaded and sampled as the polygon asks: nearest level or trilinear, with its D adjust as a level-of-detail bias.
- **`qilin_dcref --game` saves the emulator's pictures and presses buttons** (`QILIN_DCREF_SHOT`, `QILIN_DCREF_PRESS`), to compare the renderer with the emulator's, run as a black box, on the same scenes.
- **Every byte and every function accounted for**: `qilin coverage` reports no unknown byte in any region. Discovery reads tables of code addresses behind a `jmp` (lifted as a switch: before, a short copy through the C runtime's `0x8C081C2C` would have stopped), takes the engine's swapped-`nop` filler as padding, throws out a pointer guess whose entry other code reads as data, and takes what references can't show from the layout (spare entries of the matrix code, data blocks, the debugger stubs' sizes). Unreferenced functions are lifted by default (`--no-orphans` skips them): 4,090 lifted, 248 replaced, none left out. Every replaced function lifted code can reach has a native: the GD-ROM's calls 6 to 9, Shinobi's exit and next-program boot, its interrupt-chain removal, the clock's and settings' exits, the game's sound option (kept in the settings file), Kamui 2's interrupt removal, Shinobi's call on its own stack, and stops that say why for the boot ROM's font and a debugger's break, trap and register. Two software-only parts of Shinobi are lifted instead.
- **Four players**: the host layer opens every gamepad (`Display::pad_state(player)`), and Maple ports B to D are the second to fourth pads.
- **The settings menu** (`toycommander/src/settings.*`, `menu.*`, from PunchOutWii--QilinRecomp's, kept in step): `toycommander.ini` in the data folder, the menu on F1 or Esc (Back + Start) with its Controls, Display and Game pages, the controls bound by pressing them, the Dreamcast's language and sound mode from the file, and the game paused with its clock stopped while it's open. Dear ImGui (MIT) fetched and pinned as there. The settings file's reader and writer have tests (`toycommander_settings_test`).
- **The memory card** (`toycommander/src/maple.cpp`): a Visual Memory in port A's first slot, its storage a 128 KB file in the data folder in the standard layout (made formatted if missing), with the Maple storage commands (media information, block reads and writes). The game makes its system file and saves, and finds them again.
- **Sound** (`toycommander/src/sound.*`, `aica.cpp`): the sound driver's stand-in now does what AUDIO64.DRV's command handlers do to the chip's channel registers and its own records (read from its code, nothing copied: `docs/runtime.md`), and the port plays the chip's channels (16- and 8-bit PCM and Yamaha's 4-bit ADPCM, loops, pitch, level, pan, the master volume) and CD audio from the dump's tracks (play by track, pause, go on, repeats) through the host's sound output, all by guest time. `QILIN_WAV=<file>` records the mix; `QILIN_TRACE_SOUND` prints the driver's commands. The sound chip's interrupt reaches the SH-4 as the system bus's external event 1, delivered at level 4. **`Disc::read_audio`**: CD audio's samples, with unit tests.
- **Level-4 interrupts** (`toycommander/src/interrupts.cpp`): the system bus's events Shinobi chains handlers on (the Maple DMA's end and error, the GD-ROM DMA's end) are delivered after level 6 and their chains run; bu's threads run at the interrupt mask of whoever runs the scheduler's pass, as their saved registers don't include SR (a thread taking the Maple interrupt inside the pass the Maple handler runs looped for ever). CD audio's "go on" after a pause (command 23), texture reads that wrap at the end of video memory, and a timeout report that samples where the guest's time goes.
- **Controllers** (`toycommander/src/maple.cpp`): the Maple bus's DMA answered from the host's first pad and the keyboard, with analogue triggers and stick (`Display::pad_state`, added to the host layer). The game plays: through the menus into the first mission. `QILIN_PRESS` drives it without a window.
- **Discovery: calls made with `bra` and PR loaded by hand** (`lds rN,pr ; bra f`, the `lds` before the branch or in its slot), as the engine's matrix code enters a shared tail. They were taken for tail calls, so the callee returned into the caller's caller. A test program covers both forms.
- **Frame buffers kept between renders**: each render draws into the image of its frame buffer, cleared and drawn only inside its clip, and the vertical blank shows the one the display reads. A frame rendered in parts (Toy Racer's races) now composes as on the console.
- The controller's product name is the standard pad's (Toy Racer ignores pads it doesn't recognise by name); `QILIN_PRESS` ranges.

### Fixed
- The renderer's descriptor sets could keep pointing at a buffer that had been made again with the same handle (wrong pixels or a crash now and then); they're rewritten whenever anything they name is remade.

## [0.9.0] - 2026-11-21
The runtime's bring-up begins: the game's own lifted code runs, from the start-up into `main` and the middleware's system initialisation.

### Added
- **`qilin_run`** (`toycommander/src/`), built only from the player's own boot file: `-DQILIN_GAME_BOOT=<extracted>/files/1GUTH.BIN` makes `qilin lift` write the lifted C++ into the build tree at build time. It reads the boot file from the disc dump, checks it is the build it was lifted from, maps guest RAM and runs Shinobi's start-up natively (the stack fill, the C runtime's section set-up, Shinobi's initialisation, `main`, Shinobi's exit). Anything the port doesn't handle yet stops it with a report naming what was reached, where from, and the registers (exit code 3). `docs/runtime.md` has the design and the bring-up log.
- **The runtime library** (`recomp/runtime/`): guest memory reserved as 4 GB of address space with RAM committed; the registry of native replacements, which the stubs for replaced functions now call (`rt::replaced`); calls from native code into guest code; the stop report.
- **Native replacements** for the store-queue `memclr` and Shinobi's library initialisation and exit.
- **Replaced functions outside the replaced regions** (`replaced_functions` in `layout.cpp`, starting with `memclr`): `qilin lift` writes stubs for them that go through the registry. `qilin lift --files N` writes exactly N files of lifted code, for a build system that must name them in advance.
- **SR is modelled:** lifted code reads it and writes its interrupt mask, which the middleware does around its hardware set-up; a change of mode, register bank, exception blocking or FPU enable stops. 19 more functions lift: **2,934 in all**, only 2 not (exception set-up, to be replaced). The differential test covers the SR forms: 248,016 runs, 0 mismatches.
- **Tests** for the registry (a replaced function stops, naming itself and its caller, until native code is provided), `call_guest` and guest memory.

### Changed
- **The repository is `ToyCommander--QilinRecomp`**, renamed by the owner for readability, like all the QilinRecomp projects (Beat the Beat's is now `RhythmHeavenFever--QilinRecomp`). The docs and their links use the new names.

## [0.8.0] - 2026-11-21
The differential test: every instruction the lifter lifts, against a reference interpreter of our own.

### Added
- **The differential test** (`qilin_difftest`, `recomp/tests/difftest/`), as the sister projects have it. Random valid encodings of all 109 non-privileged instruction forms run on their own, in a delay slot, with 64-bit transfers and in double precision, plus twelve branch programs. The real analysis and lifter lift them at build time, and they run 48 times each from random states, lifted and on a reference interpreter written separately from the instruction definitions (memory byte by byte, the FPU in double with the denormal flush by hand). Registers, flags, MAC, FPUL, FPSCR, both FPU banks, return addresses, stops and a 16 KB memory window must agree: **242,496 runs, 0 mismatches**, in CI on every configuration. Planted bugs (`subc`'s operands swapped, `fcmp/gt` reversed, `bt/s` reading T after its slot) fail at once.

### Changed
- **Everything unarguably legal**, as the owner asked: still no other people's GPL code or tables (an emulator's included) although this project is GPL-3.0, and no Dreamcast BIOS.

### Fixed
- The lifter emitted self-assignments and self-comparisons (`r13 = r13;`, `t = r15 > r15;`) for encodings with one register as both operands, which warnings-as-errors rejects. They now become their known results. The game has none, so its lifted code is unchanged.

## [0.7.0] - 2026-11-21
Every function of the game is lifted. The FPU's approximate instructions are measured against a Dreamcast emulator, as the owner asked with no console at hand.

### Added
- **`fmac`, `fsrra`, `fipr`, `ftrv` and `fsca` in the lifter**, with definitions of our own (`recomp/runtime/guest.hpp`):
  - `fmac` rounds once;
  - `fsrra` divides 1 by the rounded square root;
  - `fipr` and `ftrv` sum in double and round once, with the matrix column-major in the back bank;
  - `fsca` reads a table of the exact sine values, built once at start-up.
  
  With DN = 1, denormal operands are zero, as for every FPU instruction.
- **`qilin_dcref`** (`tools/dcref/`): measures those definitions against Flycast's libretro core, run as a black box. A probe program is booted as an ELF on the emulator's BIOS replacement, with an OpenGL context and no window; its results come from guest RAM. Over 50,000 cases each, `fmac`, `fsrra`, `fipr`, `ftrv` and the ordinary arithmetic agree with the emulator on every input without a denormal; the emulator keeps denormal operands where the manual flushes them. `fsca` agrees on 18,510 of 65,536 angles: the emulator has a table of its own, at most 2⁻²³ from the exact values, and copying a GPL table isn't allowed. `tools/dcref/fetch.sh` fetches the core; nothing of it is committed. Opt-in (`-DQILIN_DCREF=ON`), Linux x86-64.
- **A branch into a delay slot** is lifted: the slot's instruction is copied under its own label after the function's body, followed by a jump on. That function, `0x8C04EEE0`, is the C runtime's store-queue `memset` (`docs/code-analysis.md`): its lifted code stops at the store queue until the runtime replaces it.
- **`mov.l Rn,@-Rn`** stores the register's value from before the decrement, as the emulator does.
- **End-to-end tests** for the five instructions' wiring and exact values (one rounding in `fmac`, the matrix's orientation in `ftrv`, `fsca` at the quarter points and its symmetry), and for `mov.l r14,@-r14`: 128,947 checks.

### Changed
- **Licence: GPL-3.0** (`LICENSE`), as in all the QilinRecomp projects, in place of MIT: anyone may use, share, change and sell it, but whatever they distribute that is built from it must come with its full source under the same licence. Earlier versions stay under MIT.
- **2,916 functions are lifted** (was 2,708): all 1,259 of the game's and 1,657 of the middleware's. Outside Shinobi and the unreferenced functions, only the 21 middleware functions with privileged instructions are left, to be replaced.
- The differential test's reference follows the sister projects: a reference interpreter of our own, written from the manual, with the emulator as a black-box check where the manual leaves room.

## [0.6.0] - 2026-11-21
The lifter's FPU slice: every function of the game is lifted except the 66 that use `fmac`, `fsca` or `fsrra`.

### Added
- **Floating point in the lifter**, in the mode the FPSCR pass proves at each instruction:
  - single and double precision arithmetic, comparisons, conversions and FPUL transfers;
  - `fmov` with 32- and 64-bit transfers, including the back bank's XD registers;
  - `fschg`, `frchg` (the two banks are arrays that swap), and FPSCR loads and stores.
  
  The current bank lives in host `float` locals. Denormals are flushed by the host itself, once `rt::host_fp_setup()` has set FTZ and DAZ on x86-64 or FZ on ARM64, as FPSCR.DN = 1 requires. Generated code is compiled without floating-point contraction. **2,708 functions are lifted** (was 1,832): 1,193 in the game, 1,515 in the middleware.
- **Stops for what isn't pinned down:** `ftrc` out of range or of a NaN, and an FPSCR load that enables FPU exceptions. `fmac`, `fipr`, `ftrv`, `fsca` and `fsrra` aren't lifted until a clean source gives their exact results (206 functions).
- **End-to-end FPU tests:** single-precision arithmetic against exact bit patterns (1/3, √2, denormal operands and results) and 2,000 random operand sets; `ftrc` at its range's edges; 64-bit moves, XD pairs and bank changes, keeping the bits of a signalling NaN and a denormal; double precision over 1,000 random pairs. 121,469 checks in all.

### Fixed
- **The FPSCR pass skipped functions called only from replaced code.** The game's `main`, which only Shinobi's start-up calls, counted as called, so it was never entered in the default mode, and nor was anything reached only through it. They are analysed now: the game has 14,669 FPU instructions (v0.4.0 reported 14,432) and the middleware 21,290 (21,143), all proven.

## [0.5.0] - 2026-11-21
The lifter's first slice: integer code, lifted to C++ and tested end to end under every CI compiler.

### Added
- **The lifter** (`qilin lift`, `recomp/src/lifter.*`, `lift_output.*`): one C++ function per guest function, with guest registers in locals declared only for the registers used. It lifts every integer instruction, delay slots, conditional and delayed branches, calls (direct when the target is a known function, through the function table otherwise, with the return address checked afterwards), tail calls, switch tables as C++ `switch`es, the calls by loaded PR and the returns through a saved PR. Floating point (the next slice) and privileged instructions aren't lifted yet: such functions get a stub that stops as *not lifted*, and Shinobi's functions get stubs that stop as *unregistered*, naming the caller. On the supported build, **1,832 functions are lifted** (730 in the game, 1,102 in the middleware); 1,083 wait for the FPU slice, 21 have privileged instructions and 1 has a branch into a delay slot. `--range` lifts only part of the image, `--orphans` the unreferenced functions too. Output files are rewritten only when they change.
- **The runtime's first pieces** (`recomp/runtime/`): the guest context, memory access with an optional checked mode (`QILIN_CHECKED_MEMORY`) that stops on an access outside the mapped regions and names the instruction, the helpers for the instructions with carries, overflow, division steps, shifts, `cmp/str`, `tas.b`, `mac` and `pref`, and indirect calls through the sorted function table. What can't be pinned down from a clean source (`mac` with S set) or needs the runtime (`pref` of a store queue) stops.
- **End-to-end lifter tests** (`qilin_liftgen`, `qilin_lift_tests`): synthetic SH-4 programs built by a small assembler are lifted at build time by the real analysis and lifter, compiled with the compiler under test, and run with checked memory against results computed from the instructions' definitions: 86,286 checks over 64-bit arithmetic, SHC's signed and unsigned division sequences, shifts, rotates, multiplies, loops, a switch, every kind of call, memory of every size and addressing mode, and the stops. So CI now compiles generated code under GCC 14, Clang 19, Apple Clang and MSVC with warnings as errors.

## [0.4.0] - 2026-11-21
The FPU's mode at every FPU instruction, which the lifter needs to emit the right operations, and the control-flow fixes that finding it uncovered.

### Added
- **The FPSCR mode pass** (`qilin fpmode`, `recomp/src/fpmode.*`): precision (PR), transfer size (SZ), bank (FR), rounding (RM) and denormals (DN) at every FPU instruction, as known bits through `fschg`, `frchg`, `lds`, the read-modify-write sequences and saves on the stack. Interprocedural and context-sensitive: each function is analysed once per mode it is entered in, calls go on in their callee's exit mode, and the default mode (`0x00040000`, which Shinobi's start-up loads) is assumed only for address-taken functions and indirect calls. **All 14,432 FPU instructions of the game and all 21,143 of the middleware are proven.** The game runs entirely in the default mode; the middleware uses double precision (36), 64-bit transfers (214) and bank 1 (209). `--list` prints what it reports, `--json` every function's entry and exit modes.
- **`successors`:** the instructions control reaches next inside a function, through delay slots, calls and tail calls.
- **Tests** for each of these, and for the control-flow changes below.

### Changed
- **The bank (FR) doesn't need to be known:** the lifted code will keep the two banks as two arrays and swap them on `frchg`, as the hardware does. The engine really runs in bank 1 for a while after some of the matrix library's calls, and paths rejoin there in different banks; compiled code never notices which bank is current.
- **Function discovery tracks PR, the return address.** Hand-written code calls by loading PR and jumping (`lds r1,pr ; jmp @r0`) and returns through a saved PR (`jmp @r2`). 2 such calls and 18 such returns were found, all in the matrix library; they were a tail call and indirect jumps, which hid the code that runs after the call. Indirect jumps: 143 → 127.
- **A call clears only the scratch registers its callee can write**, worked out per callee and transitively (all of them if it calls indirectly), instead of all of r0–r7 by convention.
- **The middleware's attribution is driven by bring-up** (`docs/code-analysis.md`): grouping functions by shared global variables names libraries (the audio manager's core is one group) but doesn't give a complete map, since the libraries interleave at a finer grain than object files. The middleware is lifted with the game, and where it stops on hardware names what to replace.

## [0.3.0] - 2026-11-21
The boot file's layout: where the game, the middleware and Shinobi are, what is data, and what reaches hardware. The game's code is now fully accounted for.

### Added
- **The layout of the supported build** (`recomp/src/layout.*`): 13 regions covering the whole image, each with a plan (lift, replace, undecided, data). The evidence for every boundary is in the new `docs/code-analysis.md`. The game is `0x8C010080`–`0x8C0495B8`: no code above it calls into it, while it makes 1,641 calls up into 278 middleware functions. Shinobi's start-up calls the game once, at its `main` (`0x8C02796A`). Function discovery takes the layout as input: no function is found in a data region, and a call into one is reported.
- **Coverage per region** (`qilin coverage`): a table of code, literal, table, padding, data and unknown bytes per region. It exits 3 while a *lifted* region has unknown bytes, as in the sister projects. **The game has 0**; 0.27% of the image is still unknown (2,020 bytes), all in the middleware and Shinobi. `--map` prints every run of every kind with the function that claimed it.
- **Hardware-access profile** (`qilin hwaccess`, `recomp/src/hwaccess.*`): every load, store and cache operation at a constant address outside cached RAM, per function, named by hardware block (the SH-4's registers, the system bus, Maple, GD-ROM, the PowerVR2, the sound chip, video memory, the tile accelerator, the store queues). 76 functions: 1 in the start-up, 30 in the middleware, 45 in Shinobi, **none in the game**.
- **`docs/code-analysis.md`:** the regions and their evidence, the middleware's anchors (functions named by their strings: the audio manager in three places, Kamui 2, `kmdk`, the C runtime, the engine), why the middleware has to be attributed per function, the hardware profile, the indirect jumps by region, and the runtime's to-do list.
- **Tests** for each new rule, the layout, the region map and the profile.

### Changed
- **Function discovery** finds 4,307 functions (was 4,234), and the coverage of the image rose from 86.7% to 99.73% (counting the layout's data regions):
  - integer arithmetic on constants keeps them constant (`add`, `sub`, logic, fixed shifts, extensions);
  - loads from constant addresses near the code (`mova pool,r0 ; fmov @r0,frN`) mark their words as literals: these were most of the small unknown runs, float constants;
  - a branch to another function is a tail call: to the start of a compiled prologue, or to an entry any pass found. The analysis repeats until the set of entries stops growing (two passes). Before, such branches absorbed the function they reached;
  - in gaps whose first word isn't code, the starts of compiled prologues are tried as well.
- `qilin cfg` counts each switch table once: 14 tables with 578 cases. Before, a table reached from several functions through shared code was counted for each (the 21 tables and 718 cases reported for v0.2.0 were counted that way).
- `register_constants` exposes the CFG's dataflow for other passes; `sh4::access_size` and `sh4::register_address` give an instruction's access size and address.

## [0.2.0] - 2026-11-21
Function discovery: the boot file's code found and every byte of it classified.

### Added
- **Function discovery and control flow** (`recomp/src/cfg.*`, `qilin cfg`): recursive descent from the entry point with register constants tracked through literal pools, `mova`, immediates and copies, as a dataflow that keeps a constant across a join only if every path agrees; SHC's `braf` switch tables with their bounds; delay slots; function pointers from literal pools and data; unreferenced code in the gaps ("orphans"). Guessed entries are kept only if all they reach decodes, all they call does too, and they don't run on into known code. On the supported build: 4,234 functions (1 entry, 2,341 call targets, 208 tail-jump targets, 900 from pointers, 784 orphans), 11,911 direct calls resolved, 21 switch tables with 718 cases.
- **`qilin coverage`:** every 16-bit word as code, literal, jump table, padding or unknown; exits 3 while anything is unknown. Today 86.7% is classified (code 77.18%, literal pools 9.05%); the rest is data still to be described, 69,002 bytes of it one block between the code and the libraries.
- **`qilin suspects`:** functions with problems and call targets that aren't code. Its first findings are in `docs/recompiler-core.md`: the development system's debugger hooks (a word outside the decoder's instruction set, called from two functions), two hand-written copy routines that branch into a delay slot, and the 146 indirect jumps without a table.
- **Tests:** function discovery on thirteen synthetic programs, and the registers instructions write.

### Changed
- `docs/disc-analysis.md`: the boot file's layout from function discovery replaces the guess from invalid-word density.

## [0.1.0] - 2026-11-21
The project starts, on the sister projects' architecture and requirements: our own SH-4 → C++23 recompiler, Sega's libraries replaced natively, Vulkan 1.3 only. The first pieces are the disc reader, the boot file loader and an SH-4 decoder checked against Capstone over the whole encoding space.

### Added
- **The design:** `docs/roadmap-and-design-targets.md` (the sister projects' targets applied to the Dreamcast: delay slots, the FPSCR modes, the memory aliases, the library boundary, Kamui 2 and the tile accelerator, sound, the movies, hardware scope, Vulkan baseline, the settings menu, the roadmap), `docs/disc-analysis.md` (the supported release, the dump's tracks, the files, the boot file), `docs/recompiler-core.md`, `docs/prior-art.md`, `docs/naming.md`.
- **GD-ROM reader** (`recomp/src/gdrom.*`): Redump-style dumps (`.cue` and a `.bin` per track), both density areas, Mode 1 sectors checked, the bootstrap's fields, the high-density area's ISO 9660 file system. `std::expected` errors for anything malformed or unsupported.
- **Boot file loader** (`recomp/src/bootfile.*`): the flat image at `0x8C010000`, bounds-checked little-endian reads. The supported build (USA, `MK-57020`, `V1.022`) is recognised by the SHA-256 of `1GUTH.BIN` (`recomp/src/sha256.*`, from the sister projects).
- **SH-4 decoder** (`recomp/src/decoder.*`): all 209 instruction forms of the SH7750 family, table-driven, with operand fields and flags for the analysis passes and the lifter (delayed branches, FPSCR-dependent instructions, privileged ones). The table is checked as it is built: every form defines all 16 bits exactly once and no word decodes two ways. 59,001 of the 65,536 words are instructions; later SuperH cores' additions decode as invalid. Text in objdump's form.
- **`qilin` CLI:** `disc`, `extract`, `info`, `insns`, `disasm`, `profile`, `--version`.
- **Decoder cross-check** (`tools/check/verify_decoder.py`) against Capstone 5.0.7: every word of the encoding space at two addresses. 58,969 words agree, 6,050 are invalid in both, 0 unexplained differences; the two reviewed ones (485 words of later cores that Capstone lets through, 32 words of `fipr`, `fcnvds` and `fcnvsd` that it lacks) are listed in the script and in `docs/recompiler-core.md`.
- **Tests** (`qilin_tests`, no game files): SHA-256 vectors, boot files good and malformed, 60 encodings pinned to their text, 36 words that must not decode, every form's canonical and all-fields-set words, a synthetic five-track GD-ROM and malformed cue sheets.
- **CI** with warnings as errors on Linux x64 (GCC 14, Clang 19), Linux ARM64 (GCC 14), macOS ARM64 and x64, Windows x64 (MSVC), plus the decoder check.
