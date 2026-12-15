# The macOS download's CMake side (tools/player-kit/package-macos.sh lays out
# the app): included by player-kit.cmake on Apple systems.

# (The launcher's macOS part, apple_tools.cpp and ios_install.cpp, is added
# by tools/player-kit/launcher/launcher.cmake.)

# The launcher links the lifted code with the selected game's universal
# archive and the shared runtime, using Apple's Command Line Tools.
function(qilin_player_kit_macos game kit_archive kit_runtime kit_cxxflags)
    if(NOT "arm64" IN_LIST CMAKE_OSX_ARCHITECTURES OR NOT "x86_64" IN_LIST CMAKE_OSX_ARCHITECTURES)
        message(FATAL_ERROR "the macOS player kit is universal: configure it with -DCMAKE_OSX_ARCHITECTURES=\"arm64;x86_64\"")
    endif()
    # What SDL3 links on macOS (its CMakeLists.txt, sdl_link_dependency), and
    # iconv (SDL_iconv). The rest is the C++ library, which clang++ adds.
    set(kit_system_libraries
        -Wl,-framework,Cocoa -Wl,-framework,IOKit -Wl,-framework,ForceFeedback -Wl,-framework,Carbon
        -Wl,-framework,CoreAudio -Wl,-framework,AudioToolbox -Wl,-framework,AVFoundation -Wl,-framework,CoreMedia
        -Wl,-framework,CoreVideo -Wl,-framework,CoreBluetooth -Wl,-framework,CoreGraphics -Wl,-framework,Foundation
        -Wl,-framework,GameController -Wl,-framework,Metal -Wl,-framework,QuartzCore
        -Wl,-weak_framework,UniformTypeIdentifiers -Wl,-weak_framework,CoreHaptics -liconv)
    string(JOIN " " kit_system_text ${kit_system_libraries})
    string(JOIN " " lifted_text ${kit_cxxflags})
    # Read by the launcher (tools/player-kit/launcher/build.cpp): `name = value`
    # lines, $kit the kit's folder; `<name>.<arch>` follows `<name>` for the
    # Mac's own processor (host_architecture()). The game is compiled for the
    # player's Mac only: its processor's architecture and its CPU (Apple
    # clang's -mcpu=native on Apple silicon, -march=native on Intel), and for
    # the macOS it runs (clang's default, the SDK's).
    if(game STREQUAL "toycommander")
        file(WRITE "${CMAKE_BINARY_DIR}/kit/build-flags.txt"
            "# Written by CMake for the player kit (QILIN_PLAYER_KIT), macOS: universal.\n"
            "cxxflags = -O2 -DNDEBUG -std=c++23 -w ${lifted_text} -I$kit/include\n"
            "native.arm64 = -arch arm64 -mcpu=native\n"
            "native.x86_64 = -arch x86_64 -march=native\n"
            "ldflags = -O2\n"
            "ldflags.arm64 = -arch arm64\n"
            "ldflags.x86_64 = -arch x86_64\n"
            "libs = $kit/lib/lib$game_kit.a $kit/lib/libqilin_runtime.a ${kit_system_text}\n")
        install(FILES "${CMAKE_BINARY_DIR}/kit/build-flags.txt" DESTINATION kit COMPONENT kit)
    endif()
    # The kit's archive linked with stand-ins for the lifted code, for both
    # processors (CMAKE_OSX_ARCHITECTURES): it's complete.
    add_executable(${game}_kit_link_check ${CMAKE_SOURCE_DIR}/tools/player-kit/link_check.cpp)
    target_include_directories(${game}_kit_link_check PRIVATE ${CMAKE_SOURCE_DIR}/recomp/runtime)
    target_compile_options(${game}_kit_link_check PRIVATE ${kit_cxxflags})
    target_link_libraries(${game}_kit_link_check PRIVATE "${kit_archive}" "${kit_runtime}" ${kit_system_libraries})
    add_dependencies(${game}_kit_link_check ${game}_kit)
endfunction()
