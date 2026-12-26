cmake_minimum_required(VERSION 3.25)
# macOS: what players run (the runtime) is built for macOS 10.15, the oldest
# macOS a Vulkan 1.3 MoltenVK runs on; so runtime code avoids std::format,
# which Apple's libc++ only has from 13.3. The developer tools (qilin, the
# tests) need 13.3 and are built for it.
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 10.15 CACHE STRING "oldest macOS the runtime runs on")
endif()
# iPadOS and iOS (-DCMAKE_SYSTEM_NAME=iOS, tools/player-kit/ios.cmake): iOS
# 16, the oldest the iOS kit is built for (docs/platforms.md, the iPad).
if(CMAKE_SYSTEM_NAME STREQUAL "iOS" AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET 16.0 CACHE STRING "oldest iOS the runtime runs on")
endif()
# The single source of the version number (see CHANGELOG.md for the scheme).
project(ToyCommanderQilinRecomp VERSION 0.21.1 LANGUAGES C CXX)

# ---- Language: C++23 everywhere (recompiler, runtime, generated code) ----
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No C++ modules anywhere: without this, Ninja builds scan every C++ source
# for them with clang-scan-deps, which zig's Clang (building on a
# Windows PC without LLVM) doesn't have, and the build stops at the first one.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Minimum compilers for the C++23 language and library features we use:
# GCC 14, Clang 19, Xcode 16 (AppleClang 16), Visual Studio 2022 17.10
# (std::expected, std::print, std::ranges, std::string::contains).
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
    message(FATAL_ERROR "GCC ${CMAKE_CXX_COMPILER_VERSION} is too old: C++23 <print> needs GCC 14 or newer")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 19)
    # Clang 18 lacks the C++20 concepts level libstdc++ requires for std::expected.
    message(FATAL_ERROR "Clang ${CMAKE_CXX_COMPILER_VERSION} is too old: needs Clang 19 or newer")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 16)
    message(FATAL_ERROR "AppleClang ${CMAKE_CXX_COMPILER_VERSION} is too old: needs Xcode 16 or newer")
elseif(MSVC AND MSVC_VERSION LESS 1940)
    message(FATAL_ERROR "MSVC ${MSVC_VERSION} is too old: needs Visual Studio 2022 17.10 or newer")
endif()
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "64-bit hosts only (see docs/roadmap-and-design-targets.md)")
endif()

option(QILIN_WERROR "Treat warnings in our own code as errors" OFF)
# iPadOS and iOS: the game's runtime only (the iOS kit), for a device or the
# Simulator. QILIN_IOS is defined for every compile: the host layer's iOS side
# (host/src/ios.cpp), the disc from the app's Documents (shinobi/src/main.cpp).
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(QILIN_IOS ON)
    add_compile_definitions(QILIN_IOS=1)
else()
    set(QILIN_IOS OFF)
endif()
option(QILIN_REQUIRE_LAUNCHER_TESTS "Require the launcher's build test (CI): a native build, not a cross-compile" OFF)

# ---- Warnings for our own targets ----
add_library(qilin_warnings INTERFACE)
if(MSVC)
    target_compile_options(qilin_warnings INTERFACE /W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor)
    # fopen/strerror etc. are standard C++; MSVC's "use the _s variants" advice is not.
    target_compile_definitions(qilin_warnings INTERFACE _CRT_SECURE_NO_WARNINGS)
    if(QILIN_WERROR)
        target_compile_options(qilin_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(qilin_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
    if(QILIN_WERROR)
        target_compile_options(qilin_warnings INTERFACE -Werror)
    endif()
endif()

set(QILIN_SANITIZE "" CACHE STRING "Sanitizers for our code, e.g. address,undefined")
if(QILIN_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "QILIN_SANITIZE currently requires GCC or Clang")
    endif()
    # The first report stops the program (UBSan would otherwise print and carry on, and the test pass).
    target_compile_options(qilin_warnings INTERFACE -fsanitize=${QILIN_SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_link_options(qilin_warnings INTERFACE -fsanitize=${QILIN_SANITIZE})
endif()

# Developer tools on macOS: macOS 13.3 or later (std::format).
function(qilin_tool target)
    if(APPLE)
        target_compile_options(${target} PRIVATE -mmacosx-version-min=13.3)
        target_link_options(${target} PRIVATE -mmacosx-version-min=13.3)
    endif()
endfunction()

# ---- libchdr (BSD-3-Clause): reading .chd disc images ----
# v0.3.0, fetched and pinned, built statically with what it bundles: LZMA
# (public domain), miniz (Unlicense), zstd's decompressor (taken under its BSD
# licence) and dr_flac (public domain). Its own CMake project is added by hand
# (SOURCE_SUBDIR points nowhere) so its test programs stay out of the build.
include(FetchContent)
# (Downloaded here, not by FetchContent, whose own tries stop at the first refusal by the server:
# tried again after these pauses in seconds, as host/host.cmake's files are.)
set(chdr_url https://github.com/rtissera/libchdr/archive/93d8c239ff0d4e8d7722985992649fce12d2463b.tar.gz)
set(chdr_sha256 f38fb1b3e907c8927271a57ad6e3c02347eaa2d5803f910880b4b3c3021b3657)
set(chdr_archive ${CMAKE_BINARY_DIR}/third_party/libchdr.tar.gz)
if(NOT FETCHCONTENT_SOURCE_DIR_LIBCHDR AND NOT EXISTS ${chdr_archive})
    foreach(pause 5 15 45 last)
        file(DOWNLOAD ${chdr_url} ${chdr_archive}.partial TLS_VERIFY ON INACTIVITY_TIMEOUT 60 TIMEOUT 300 STATUS chdr_status)
        list(GET chdr_status 0 chdr_code)
        if(chdr_code EQUAL 0)
            file(SHA256 ${chdr_archive}.partial chdr_got)
            if(chdr_got STREQUAL chdr_sha256)
                file(RENAME ${chdr_archive}.partial ${chdr_archive})
                break()
            endif()
            set(chdr_status "it isn't the pinned file: SHA-256 ${chdr_got}")
        endif()
        file(REMOVE ${chdr_archive}.partial)
        if(pause STREQUAL "last")
            message(FATAL_ERROR "can't download ${chdr_url}: ${chdr_status}")
        endif()
        message(STATUS "can't download ${chdr_url} (${chdr_status}): again in ${pause} s")
        execute_process(COMMAND ${CMAKE_COMMAND} -E sleep ${pause})
    endforeach()
endif()
FetchContent_Declare(libchdr
    URL ${chdr_archive}
    URL_HASH SHA256=${chdr_sha256}
    SOURCE_SUBDIR no-cmake)
FetchContent_MakeAvailable(libchdr)
set(qilin_saved_shared ${BUILD_SHARED_LIBS})
set(BUILD_SHARED_LIBS OFF)
set(WITH_SYSTEM_ZLIB OFF CACHE BOOL "" FORCE)
set(WITH_SYSTEM_ZSTD OFF CACHE BOOL "" FORCE)
set(WITH_LZMA_ASM OFF CACHE BOOL "" FORCE)  # plain C: no assembler needed on any target
add_subdirectory(${libchdr_SOURCE_DIR} ${libchdr_BINARY_DIR} EXCLUDE_FROM_ALL SYSTEM)
set(BUILD_SHARED_LIBS ${qilin_saved_shared})
set(QILIN_CHDR_LIBRARIES chdr-static chdr-lzma miniz zstd)
foreach(library IN LISTS QILIN_CHDR_LIBRARIES)
    set_target_properties(${library} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(${library} PRIVATE /W0)  # third-party code: its warnings aren't ours
    else()
        target_compile_options(${library} PRIVATE -w)
    endif()
endforeach()

# ---- The boot file loader and the GD-ROM reader: runtime code too (no std::format) ----
add_library(qilin_disc STATIC recomp/src/bootfile.cpp recomp/src/gdrom.cpp recomp/src/sha256.cpp)
target_include_directories(qilin_disc PUBLIC recomp/src recomp/runtime)
target_link_libraries(qilin_disc PRIVATE chdr-static)
if(WIN32)
    target_link_libraries(qilin_disc PUBLIC shell32)
endif()
target_link_libraries(qilin_disc PRIVATE qilin_warnings)

# ---- Recompiler core ----
add_library(qilin_core STATIC
    recomp/src/bootfile_json.cpp
    recomp/src/identify.cpp
    recomp/src/decoder.cpp
    recomp/src/cfg.cpp
    recomp/src/cfg_report.cpp
    recomp/src/hwaccess.cpp
    recomp/src/layout.cpp
    recomp/src/fpmode.cpp
    recomp/src/lifter.cpp
    recomp/src/lift_output.cpp
)
target_include_directories(qilin_core PUBLIC recomp/src)
target_link_libraries(qilin_core PUBLIC qilin_disc PRIVATE qilin_warnings)
qilin_tool(qilin_core)

add_executable(qilin recomp/src/main.cpp)
target_link_libraries(qilin PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin)
target_compile_definitions(qilin PRIVATE QILIN_VERSION="${PROJECT_VERSION}")

# ---- Tests (no game files needed) ----
enable_testing()
add_executable(qilin_tests recomp/tests/tests.cpp)
target_link_libraries(qilin_tests PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin_tests)
add_test(NAME qilin_tests COMMAND qilin_tests)
# `qilin lift --files` takes a whole count (strtoul read "8x" as 8): checked before any file is read.
add_test(NAME qilin_files_count_test COMMAND qilin lift no-such-boot-file.bin --out unused --files 8x)
set_tests_properties(qilin_files_count_test PROPERTIES PASS_REGULAR_EXPRESSION "--files takes a count from 1 to 4096")
# `--range` with its ends the wrong way round, refused before any file is read (it lifted nothing).
add_test(NAME qilin_range_order_test COMMAND qilin lift no-such-boot-file.bin --out unused --range 8C020000-8C010000)
set_tests_properties(qilin_range_order_test PROPERTIES PASS_REGULAR_EXPRESSION "the low end must be below the high end")
# A mistyped command is named.
add_test(NAME qilin_unknown_command_test COMMAND qilin lfit x)
set_tests_properties(qilin_unknown_command_test PROPERTIES PASS_REGULAR_EXPRESSION "unknown command lfit")
# An option the command doesn't use is refused, not ignored (insns wrote no JSON and exited 0).
add_test(NAME qilin_foreign_option_test COMMAND qilin insns no-such-boot-file.bin --json unused.json)
set_tests_properties(qilin_foreign_option_test PROPERTIES PASS_REGULAR_EXPRESSION "insns doesn't take --json")
# An option where a value belongs is a value left out (it lifted into a folder named --unchecked).
add_test(NAME qilin_option_as_value_test COMMAND qilin lift no-such-boot-file.bin --out --unchecked)
set_tests_properties(qilin_option_as_value_test PROPERTIES PASS_REGULAR_EXPRESSION "--out needs a value")
# identify says its first problem (two files: not "needs --json"), as JSON, exit 2.
add_test(NAME qilin_identify_first_problem_test COMMAND qilin identify a.cue b.cue)
set_tests_properties(qilin_identify_first_problem_test PROPERTIES PASS_REGULAR_EXPRESSION "unexpected argument b.cue")

# The downloads' launcher (tools/player-kit/launcher, the same files in every
# project: ADOPTING.md there): its core and tests here, its program further
# down (qilin_launcher_program, where SDL3 and Dear ImGui are known). Its
# build test runs the real build with stand-in children, and qilin's identify.
if(QILIN_REQUIRE_LAUNCHER_TESTS AND CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "the launcher's build test needs a native build")
endif()
set(QILIN_LAUNCHER_QILIN qilin)
include(tools/player-kit/launcher/launcher.cmake)

# ---- End-to-end lifter tests (no game files needed) ----
# qilin_liftgen lifts synthetic SH-4 programs with the real analysis and
# lifter at build time; qilin_lift_tests compiles that output with the
# compiler under test, with the runtime, and runs it against results computed
# from the instructions' definitions.
add_executable(qilin_liftgen recomp/tests/lift_gen.cpp)
target_include_directories(qilin_liftgen PRIVATE recomp/tests)
target_link_libraries(qilin_liftgen PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin_liftgen)
set(QILIN_LIFT_TEST_GEN ${CMAKE_BINARY_DIR}/lift_test_gen)
set(QILIN_LIFT_TEST_SOURCES
    ${QILIN_LIFT_TEST_GEN}/table.cpp ${QILIN_LIFT_TEST_GEN}/stubs.cpp ${QILIN_LIFT_TEST_GEN}/lifted_000.cpp)
add_custom_command(
    OUTPUT ${QILIN_LIFT_TEST_SOURCES} ${QILIN_LIFT_TEST_GEN}/functions.hpp
    COMMAND qilin_liftgen ${QILIN_LIFT_TEST_GEN}
    DEPENDS qilin_liftgen
    COMMENT "Lifting the synthetic test programs" VERBATIM)  # (a build folder's path may need quoting)
add_executable(qilin_lift_tests recomp/tests/lift_run.cpp recomp/runtime/dispatch.cpp dreamcast/src/fine_condition.cpp recomp/runtime/system.cpp recomp/runtime/memory.cpp recomp/runtime/bus.cpp ${QILIN_LIFT_TEST_SOURCES})
target_include_directories(qilin_lift_tests PRIVATE recomp/runtime dreamcast/src recomp/tests ${QILIN_LIFT_TEST_GEN})
target_compile_definitions(qilin_lift_tests PRIVATE QILIN_CHECKED_MEMORY)
# Lifted code: each guest FPU operation rounds on its own, so the host compiler
# must not fuse a multiply and an add into one (MSVC doesn't by default).
if(NOT MSVC)
    target_compile_options(qilin_lift_tests PRIVATE -ffp-contract=off)
endif()
target_link_libraries(qilin_lift_tests PRIVATE qilin_warnings)
add_test(NAME qilin_lift_tests COMMAND qilin_lift_tests)

# ---- The differential test (no game files needed) ----
# qilin_difftest_gen lifts random encodings of every instruction the lifter
# lifts, and programs for every kind of branch, with the real analysis and
# lifter; qilin_difftest runs them, compiled by the compiler under test,
# against a reference interpreter written separately from the lifter.
add_executable(qilin_difftest_gen recomp/tests/difftest/gen.cpp)
target_include_directories(qilin_difftest_gen PRIVATE recomp/tests recomp/tests/difftest)
target_link_libraries(qilin_difftest_gen PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin_difftest_gen)
set(QILIN_DIFFTEST_GEN ${CMAKE_BINARY_DIR}/difftest_gen)
set(QILIN_DIFFTEST_SOURCES ${QILIN_DIFFTEST_GEN}/table.cpp ${QILIN_DIFFTEST_GEN}/cases.cpp)
foreach(i RANGE 7)
    list(APPEND QILIN_DIFFTEST_SOURCES ${QILIN_DIFFTEST_GEN}/lifted_${i}.cpp)
endforeach()
add_custom_command(
    OUTPUT ${QILIN_DIFFTEST_SOURCES} ${QILIN_DIFFTEST_GEN}/functions.hpp
    COMMAND qilin_difftest_gen ${QILIN_DIFFTEST_GEN}
    DEPENDS qilin_difftest_gen
    COMMENT "Lifting the differential test's cases" VERBATIM)
add_executable(qilin_difftest recomp/tests/difftest/run.cpp recomp/tests/difftest/ref.cpp recomp/runtime/dispatch.cpp dreamcast/src/fine_condition.cpp recomp/runtime/system.cpp recomp/runtime/bus.cpp ${QILIN_DIFFTEST_SOURCES})
target_include_directories(qilin_difftest PRIVATE recomp/runtime dreamcast/src recomp/tests recomp/tests/difftest ${QILIN_DIFFTEST_GEN})
target_compile_definitions(qilin_difftest PRIVATE QILIN_CHECKED_MEMORY)
if(NOT MSVC)
    target_compile_options(qilin_difftest PRIVATE -ffp-contract=off)
else()
    target_compile_options(qilin_difftest PRIVATE /bigobj)
endif()
target_link_libraries(qilin_difftest PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin_difftest)
add_test(NAME qilin_difftest COMMAND qilin_difftest)

# ---- The whole-call-tree differential test (no game files needed) ----
# qilin_calltree_gen writes multi-function programs (random from a fixed seed,
# and hand-written ones) and lifts them as the game build does (write_lifted:
# footprints and linked calls); qilin_calltree runs each against the
# difftest's reference interpreter and compares registers and memory at the end.
add_executable(qilin_calltree_gen recomp/tests/calltree/gen.cpp)
target_include_directories(qilin_calltree_gen PRIVATE recomp/tests recomp/tests/calltree)
target_link_libraries(qilin_calltree_gen PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin_calltree_gen)
set(QILIN_CALLTREE_GEN ${CMAKE_BINARY_DIR}/calltree_gen)
set(QILIN_CALLTREE_SOURCES ${QILIN_CALLTREE_GEN}/table.cpp ${QILIN_CALLTREE_GEN}/stubs.cpp ${QILIN_CALLTREE_GEN}/cases.cpp)
foreach(i RANGE 3)
    list(APPEND QILIN_CALLTREE_SOURCES ${QILIN_CALLTREE_GEN}/lifted_00${i}.cpp)
endforeach()
add_custom_command(
    OUTPUT ${QILIN_CALLTREE_SOURCES} ${QILIN_CALLTREE_GEN}/functions.hpp
    COMMAND qilin_calltree_gen ${QILIN_CALLTREE_GEN}
    DEPENDS qilin_calltree_gen
    COMMENT "Lifting the call-tree test's programs" VERBATIM)
add_executable(qilin_calltree recomp/tests/calltree/run.cpp recomp/tests/difftest/ref.cpp recomp/runtime/dispatch.cpp dreamcast/src/fine_condition.cpp recomp/runtime/system.cpp recomp/runtime/bus.cpp ${QILIN_CALLTREE_SOURCES})
target_include_directories(qilin_calltree PRIVATE recomp/runtime dreamcast/src recomp/tests recomp/tests/calltree recomp/tests/difftest ${QILIN_CALLTREE_GEN})
target_compile_definitions(qilin_calltree PRIVATE QILIN_CHECKED_MEMORY)
if(NOT MSVC)
    target_compile_options(qilin_calltree PRIVATE -ffp-contract=off)
else()
    target_compile_options(qilin_calltree PRIVATE /bigobj)
endif()
target_link_libraries(qilin_calltree PRIVATE qilin_core qilin_warnings)
qilin_tool(qilin_calltree)
add_test(NAME qilin_calltree COMMAND qilin_calltree)

# ---- The shared layers' builds: the same files in every Dreamcast port ----
# host/host.cmake: the file store, and (QILIN_HOST) SDL3, Vulkan, volk, Dear ImGui, FSR 1 and
# SMAA, and the host layer per game; dreamcast/dreamcast.cmake: the Dreamcast layer's sources,
# its menu per game and its tests; tools/shared/shared.cmake: the check that they are the
# master's (docs/shared-code.md).
include(host/host.cmake)
include(dreamcast/dreamcast.cmake)
include(tools/shared/shared.cmake)  # the shared files' check, a test
# The shell scripts (the build script, the packaging and checks) parsed by sh and bash: bash once
# failed to parse a quote inside ${...} that sh took (Simpsons Road Rage's build script).
if(Python3_Interpreter_FOUND)
    add_test(NAME qilin_shell_syntax_test COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/tools/check/shell_syntax_test.py)
    set_tests_properties(qilin_shell_syntax_test PROPERTIES SKIP_RETURN_CODE 77)
endif()
# The Android app's plain-Java decisions (disc sheets, CHD files, compile jobs, free space) on a
# desktop JDK, where one is found: the app itself is built only by build-android-apk.sh.
if(NOT CMAKE_CROSSCOMPILING)
    # GitHub's runners put an older Java first and name a 17 in JAVA_HOME_17_X64 (or _ARM64): FindJava looks at JAVA_HOME first.
    foreach(home "$ENV{JAVA_HOME_17_X64}" "$ENV{JAVA_HOME_17_ARM64}")
        if(home AND NOT DEFINED Java_JAVAC_EXECUTABLE)
            set(ENV{JAVA_HOME} "${home}")
            break()
        endif()
    endforeach()
    find_package(Java 17 COMPONENTS Development QUIET)
    # Java_FOUND, not only the programs: an older JDK on the path (a CI runner's Java 8) sets them too,
    # and the app's Java (List.of, String.isBlank, String.repeat) needs 11 or later.
    if(Java_FOUND AND Java_JAVAC_EXECUTABLE AND Java_JAVA_EXECUTABLE AND NOT Java_VERSION VERSION_LESS 17)
        add_test(NAME android_logic_test COMMAND ${CMAKE_COMMAND} -DJAVAC=${Java_JAVAC_EXECUTABLE} -DJAVA=${Java_JAVA_EXECUTABLE}
                 -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/android-logic-test
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/player-kit/android/test/run.cmake)
    endif()
endif()
# The tests use Toy Commander's host layer and names.
qilin_dreamcast_tests(toycommander "Toy Commander")
if(QILIN_HOST)
    # The host layer and the settings menu, once per game: the game's name in
    # messages, the window's title, the data folder and the settings file.
    qilin_host_library(toycommander "Toy Commander" DATA_BESIDE)
    qilin_dreamcast_menu(toycommander ${PROJECT_VERSION})
    qilin_host_library(toyracer "Toy Racer" DATA_BESIDE)
    qilin_dreamcast_menu(toyracer ${PROJECT_VERSION})
    qilin_host_tests(toycommander DATA_BESIDE)
    # Extra environment for the tests that draw (VAR=value;...). CI's sanitizer run preloads the
    # Vulkan driver, so the loader's dlclose at vkDestroyInstance doesn't unmap it before the leak
    # check, which then can't name (or suppress) what the driver keeps.
    set(QILIN_GRAPHICS_TEST_ENV "" CACHE STRING "Extra environment for the tests that draw (VAR=value;...)")
    if(QILIN_GRAPHICS_TEST_ENV)
        set_property(TEST qilin_vktest qilin_padtest qilin_pipeline_cache_test dreamcast_render_test APPEND PROPERTY ENVIRONMENT ${QILIN_GRAPHICS_TEST_ENV})
    endif()

    # The downloads' launcher, `Play <Title>` (Windows: .exe; macOS: the app's
    # program): one program for both games, which reads kit/game.txt
    # (tools/player-kit/launcher/launcher.cmake).
    qilin_launcher_program(IMGUI_DIR ${imgui_SOURCE_DIR} LIBRARIES qilin_imgui qilin_volk SDL3::SDL3-static Threads::Threads)
    if(WIN32)
        # The launcher's icon for the game too, which the player's PC links
        # (the player kit's icon.o; QILIN_WINDOWS_RESOURCES is launcher.cmake's).
        if(QILIN_WINDOWS_RESOURCES)
            add_library(qilin_game_icon OBJECT tools/player-kit/game_icon.rc)
        elseif(QILIN_PLAYER_KIT)
            message(FATAL_ERROR "the player kit needs QILIN_WINDOWS_RESOURCES=ON (the game's icon)")
        endif()
    endif()
endif()

# The player kits' CMake side, the same in every project: qilin_player_kit
# (Windows and Linux there, macOS in macos.cmake; the iOS kit, iPadOS and
# iOS, a device or the Simulator, the Mac download's too, in ios.cmake).
include(tools/player-kit/player-kit.cmake)

# ---- The games: each built only from the player's own boot file ----
# cmake -DQILIN_TOYCOMMANDER_BOOT=<extracted disc>/files/1GUTH.BIN and/or
# -DQILIN_TOYRACER_BOOT=<extracted disc>/files/1TOYRACE.BIN (or the disc's
# .cue): qilin lift turns each into C++ at build time (into the build tree,
# never the source tree), and the game's program (toycommander, toyracer) is
# linked from it and the rest, which is the library <game>_game: the game's
# own code (<game>/src), the shared Dreamcast code (dreamcast/src) and the
# runtime. That library is built whether or not a boot file is here, and
# linked with an empty function table (<game>_link_check), so CI checks every
# game's program with every compiler. It reads the rest of the game from the
# player's disc dump at run time.
set(QILIN_TOYCOMMANDER_BOOT "" CACHE FILEPATH "Toy Commander (USA, MK-57020, V1.022) 1GUTH.BIN or the disc's .cue: builds toycommander")
set(QILIN_TOYRACER_BOOT "" CACHE FILEPATH "Toy Racer (Europe, MK-5114950, V1.050) 1TOYRACE.BIN or the disc's .cue: builds toyracer")
option(QILIN_RUN_CHECKED "the games check every guest memory access (bring-up; off for the player kit)" ON)
# Another region's or version's disc of either game (the boot file no known build): lifted with
# `qilin lift --unchecked`, the control flow the recompiler finds on its own (docs: the game stops at
# the first indirect jump it can't follow, naming the disc and its hashes).
option(QILIN_LIFT_UNCHECKED "lift boot files no known build is, with qilin lift --unchecked" OFF)
option(QILIN_PLAYER_KIT "Build the player kits (tools/player-kit): each game's library as one archive, for the Windows and Linux downloads" OFF)
set(QILIN_RT_SOURCES recomp/runtime/dispatch.cpp recomp/runtime/system.cpp recomp/runtime/memory.cpp recomp/runtime/bus.cpp)
# (QILIN_DREAMCAST_SOURCES: dreamcast/dreamcast.cmake.)
# Each game's own files (<game>/src: its build.hpp, the addresses), and the
# Shinobi replacements both games share (shinobi/src), compiled into each
# game's library with that game's build.hpp.
set(QILIN_GAME_FILES game natives)
set(QILIN_SHINOBI_SOURCES shinobi/src/main.cpp shinobi/src/boot.cpp shinobi/src/heap.cpp shinobi/src/gdrom_bios.cpp
                          shinobi/src/chain.cpp shinobi/src/rtc.cpp shinobi/src/threads.cpp shinobi/src/library.cpp)
if(QILIN_HOST)
    find_package(Threads REQUIRED)
endif()
# What the lifted code is compiled with, here and in the player kit's
# build-flags.txt: the same flags on both sides of the link.
if(MSVC)
    set(QILIN_LIFTED_OPTIONS /bigobj)
else()
    set(QILIN_LIFTED_OPTIONS -ffp-contract=off)
endif()
function(qilin_game game title boot version)
    if(NOT QILIN_HOST)
        if(boot)
            message(FATAL_ERROR "${game} needs the host layer: QILIN_HOST=ON")
        endif()
        return()
    endif()
    set(own)
    foreach(f IN LISTS QILIN_GAME_FILES)
        list(APPEND own ${game}/src/${f}.cpp)
    endforeach()
    add_library(${game}_game STATIC ${own} ${QILIN_SHINOBI_SOURCES} ${QILIN_DREAMCAST_SOURCES} ${QILIN_RT_SOURCES})
    target_include_directories(${game}_game PUBLIC ${game}/src shinobi/src dreamcast/src recomp/runtime)  # the game's build.hpp first
    target_link_libraries(${game}_game PUBLIC qilin_disc dreamcast_menu_${game} qilin_host_${game} qilin_imgui SDL3::SDL3-static Threads::Threads
                                       PRIVATE qilin_warnings)
    target_compile_definitions(${game}_game PUBLIC QILIN_VERSION="${version}")
    # Both games widen their world (game::widen_to): the F1 menu offers the aspect ratio, with this under it.
    target_compile_definitions(${game}_game PRIVATE QILIN_ASPECT_NOTE="The HUD keeps to the Screen Borders set in the game.")
    target_compile_options(${game}_game PUBLIC ${QILIN_LIFTED_OPTIONS})
    if(QILIN_RUN_CHECKED)
        target_compile_definitions(${game}_game PUBLIC QILIN_CHECKED_MEMORY)
    endif()
    if(MSVC)
        target_link_options(${game}_game INTERFACE /STACK:16777216)  # lifted calls nest as deeply as the guest's
    elseif(WIN32)
        target_link_options(${game}_game INTERFACE -Wl,--stack,16777216)
    endif()
    # The program linked without the lifted code: the library is complete.
    # (iOS: an app, linked by the iOS kit's Xcode project, tools/player-kit/check-ios-kit.sh.)
    if(NOT QILIN_IOS AND NOT ANDROID)
        add_executable(${game}_link_check tools/player-kit/link_check.cpp)
        target_link_libraries(${game}_link_check PRIVATE ${game}_game)
        # The shared Shinobi replacements' tests (shinobi/tests), at this game's addresses: the
        # allocator, the interrupt chains, the clock, the scheduler's and GD-ROM calls' checks.
        add_executable(${game}_shinobi_test shinobi/tests/shinobi_test.cpp)
        target_link_libraries(${game}_shinobi_test PRIVATE ${game}_game qilin_warnings)
        add_test(NAME ${game}_shinobi_test COMMAND ${game}_shinobi_test)
        # Again on a fixed clock (QILIN_CLOCK), where the date, weekday and moon's age are known.
        add_test(NAME ${game}_shinobi_fixed_clock_test COMMAND ${game}_shinobi_test)
        set_tests_properties(${game}_shinobi_fixed_clock_test PROPERTIES ENVIRONMENT "QILIN_CLOCK=2000-11-30T12:00:00")
    endif()

    if(QILIN_PLAYER_KIT)
        qilin_player_kit(${game} ${game}_game dreamcast_menu_${game} qilin_host_${game})
    endif()
    if(NOT boot)
        return()
    endif()
    if(QILIN_IOS)
        message(FATAL_ERROR "iOS builds make the iOS kit only: the game is linked by its Xcode project (tools/player-kit/ios)")
    endif()
    set(QILIN_LIFT_FILES 24)
    set(gen ${CMAKE_BINARY_DIR}/generated/${game})
    set(gen_sources ${gen}/table.cpp ${gen}/stubs.cpp)
    math(EXPR last "${QILIN_LIFT_FILES} - 1")
    foreach(i RANGE ${last})
        string(LENGTH "${i}" len)
        if(len EQUAL 1)
            set(i "00${i}")
        elseif(len EQUAL 2)
            set(i "0${i}")
        endif()
        list(APPEND gen_sources ${gen}/lifted_${i}.cpp)
    endforeach()
    set(unchecked)
    if(QILIN_LIFT_UNCHECKED)
        set(unchecked --unchecked)
    endif()
    add_custom_command(
        OUTPUT ${gen}/functions.hpp ${gen_sources}
        COMMAND qilin lift ${boot} --out ${gen} --files ${QILIN_LIFT_FILES} ${unchecked}
        DEPENDS qilin ${boot}
        COMMENT "Lifting ${title}'s boot file to C++"
        VERBATIM)  # quoted for the shell: a Redump dump's name has parentheses and commas
    add_executable(${game} ${gen_sources})
    target_include_directories(${game} PRIVATE ${gen})
    target_link_libraries(${game} PRIVATE ${game}_game)
endfunction()

if(QILIN_PLAYER_KIT AND QILIN_RUN_CHECKED)
    message(FATAL_ERROR "the player kit is a release build: configure it with -DQILIN_RUN_CHECKED=OFF")
endif()
# (Without the host layer qilin_game makes nothing, so the kit would be silently missing.)
if(QILIN_PLAYER_KIT AND NOT QILIN_HOST)
    message(FATAL_ERROR "the player kit needs the host layer (QILIN_HOST)")
endif()
# (The sanitizers' instrumentation would go into the kit's archive, which players link without their runtime.)
if(QILIN_PLAYER_KIT AND QILIN_SANITIZE)
    message(FATAL_ERROR "the player kit is a release build: configure it without QILIN_SANITIZE")
endif()
if(QILIN_PLAYER_KIT)
    qilin_kit_runtime(qilin_file_store qilin_disc ${QILIN_CHDR_LIBRARIES} qilin_imgui qilin_volk SDL3-static)
endif()
qilin_game(toycommander "Toy Commander" "${QILIN_TOYCOMMANDER_BOOT}" ${PROJECT_VERSION})
qilin_game(toyracer "Toy Racer" "${QILIN_TOYRACER_BOOT}" ${PROJECT_VERSION})

# ---- qilin_dcref: the FPU's approximate instructions against a Dreamcast emulator ----
# A developer tool, not built by default and not in CI: it runs Flycast's
# libretro core (GPL, fetched by tools/dcref/fetch.sh, never committed) as a
# black box. Linux x86-64, with Mesa's EGL (the core needs OpenGL to boot).
option(QILIN_DCREF "Build qilin_dcref (needs QILIN_DCREF_DIR, the folder tools/dcref/fetch.sh filled)" OFF)
set(QILIN_DCREF_DIR "" CACHE PATH "The folder tools/dcref/fetch.sh filled (libretro.h, flycast_libretro.so)")
if(QILIN_DCREF)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
        message(FATAL_ERROR "qilin_dcref runs on Linux x86-64 only")
    endif()
    if(NOT EXISTS "${QILIN_DCREF_DIR}/libretro.h")
        message(FATAL_ERROR "QILIN_DCREF_DIR has no libretro.h: run tools/dcref/fetch.sh <folder> and pass -DQILIN_DCREF_DIR=<folder>")
    endif()
    add_executable(qilin_dcref tools/dcref/dcref.cpp)
    target_include_directories(qilin_dcref PRIVATE recomp/runtime recomp/tests)
    target_include_directories(qilin_dcref SYSTEM PRIVATE "${QILIN_DCREF_DIR}")
    target_compile_options(qilin_dcref PRIVATE -ffp-contract=off)
    target_link_libraries(qilin_dcref PRIVATE qilin_warnings ${CMAKE_DL_LIBS})
    qilin_tool(qilin_dcref)
endif()

# Executable loading must reject oversized files before allocating their contents.
add_executable(qilin_boot_load_test recomp/tests/boot_load_test.cpp)
target_link_libraries(qilin_boot_load_test PRIVATE qilin_disc qilin_warnings)
qilin_tool(qilin_boot_load_test)
add_test(NAME qilin_boot_load_test COMMAND qilin_boot_load_test "${CMAKE_CURRENT_BINARY_DIR}/boot-load-check-$<CONFIG>")

add_executable(qilin_audio_range_test recomp/tests/audio_range_test.cpp)
target_link_libraries(qilin_audio_range_test PRIVATE qilin_disc qilin_warnings)
qilin_tool(qilin_audio_range_test)
add_test(NAME qilin_audio_range_test COMMAND qilin_audio_range_test "${CMAKE_CURRENT_BINARY_DIR}/audio-range-check-$<CONFIG>")

add_executable(qilin_byte_read_test recomp/tests/byte_read_test.cpp)
target_link_libraries(qilin_byte_read_test PRIVATE qilin_disc qilin_warnings)
qilin_tool(qilin_byte_read_test)
add_test(NAME qilin_byte_read_test COMMAND qilin_byte_read_test)

add_executable(qilin_cue_time_test recomp/tests/cue_time_test.cpp)
target_link_libraries(qilin_cue_time_test PRIVATE qilin_disc qilin_warnings)
qilin_tool(qilin_cue_time_test)
add_test(NAME qilin_cue_time_test COMMAND qilin_cue_time_test "${CMAKE_CURRENT_BINARY_DIR}/cue-time-check-$<CONFIG>")

add_executable(qilin_disc_text_test recomp/tests/disc_text_test.cpp)
target_link_libraries(qilin_disc_text_test PRIVATE qilin_disc qilin_warnings)
qilin_tool(qilin_disc_text_test)
add_test(NAME qilin_disc_text_test COMMAND qilin_disc_text_test "${CMAKE_CURRENT_BINARY_DIR}/disc-text-check-$<CONFIG>")
