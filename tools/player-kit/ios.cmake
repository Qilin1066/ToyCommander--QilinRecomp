# The iOS kit's CMake side (iPadOS and iOS; tools/player-kit/package-ios-kit.sh
# lays the kit out): included by player-kit.cmake when CMAKE_SYSTEM_NAME is
# iOS, for a device (CMAKE_OSX_SYSROOT=iphoneos) or the Simulator
# (iphonesimulator), arm64 only.

# MoltenVK's static library for the SDK being built for, from its release
# (MoltenVK.xcframework's ios-arm64 or ios-arm64_x86_64-simulator folder):
# merged into the kit's archive, so the app needs no framework of its own.
set(QILIN_MOLTENVK_STATIC "" CACHE FILEPATH "MoltenVK's libMoltenVK.a for this SDK (its release's static MoltenVK.xcframework)")

function(qilin_ios_runtime)
    if(NOT CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
        message(FATAL_ERROR "the iOS kit is arm64 only: configure it with -DCMAKE_OSX_ARCHITECTURES=arm64")
    endif()
    if(NOT QILIN_MOLTENVK_STATIC OR NOT EXISTS "${QILIN_MOLTENVK_STATIC}")
        message(FATAL_ERROR "the iOS kit needs MoltenVK's static library: -DQILIN_MOLTENVK_STATIC=<MoltenVK.xcframework/.../libMoltenVK.a>")
    endif()
    # The device's SDK or the Simulator's: the lifted code's target.
    if(CMAKE_OSX_SYSROOT MATCHES "[Ss]imulator")
        set(target "arm64-apple-ios${CMAKE_OSX_DEPLOYMENT_TARGET}-simulator")
        set(sdk iphonesimulator)
    else()
        set(target "arm64-apple-ios${CMAKE_OSX_DEPLOYMENT_TARGET}")
        set(sdk iphoneos)
    endif()
    set(kit_dir "${CMAKE_BINARY_DIR}/ios-kit")
    set(archive "${kit_dir}/lib/libqilin_runtime.a")
    qilin_kit_archive("${archive}" ${ARGN} "${QILIN_MOLTENVK_STATIC}")
    add_custom_target(qilin_kit_runtime DEPENDS "${archive}")
    string(JOIN " " lifted_text ${QILIN_LIFTED_OPTIONS})
    # Read by the Mac launcher: `name = value` lines, $kit the ios-kit folder.
    # The player's lifted code is compiled with these (xcrun --sdk <sdk>
    # clang++) and archived into one static library, which the Xcode project
    # links with the kit's (QILIN_LIFTED_LIB, QILIN_KIT_LIB). No native line:
    # the code is built for every arm64 iPad and iPhone the iOS version runs on.
    file(WRITE "${kit_dir}/build-flags.txt"
        "# Written by CMake for the iOS kit (QILIN_PLAYER_KIT, CMAKE_SYSTEM_NAME=iOS): ${sdk}, arm64.\n"
        "sdk = ${sdk}\n"
        "kit_lib = lib/libqilin_runtime.a\n"
        "game_lib = lib/lib$game_ios.a\n"
        "cxxflags = -target ${target} -O2 -DNDEBUG -std=c++23 -w ${lifted_text} -I$kit/include\n")
endfunction()
