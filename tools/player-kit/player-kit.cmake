# Archive the libraries shared by the two games once. The two game archives
# keep their build-specific code, menu and host settings separate.
if(QILIN_IOS)
    include(${CMAKE_CURRENT_LIST_DIR}/ios.cmake)
elseif(APPLE)
    include(${CMAKE_CURRENT_LIST_DIR}/macos.cmake)
endif()

# The launcher's rebuild when the kit's CPU flags change (the ARM64 fix,
# MetropolisStreetRacer--QilinRecomp#4): the real launcher with stand-in
# children replaces an old program and ignores objects compiled with the
# previous flags.
if(TARGET qilin_launcher_stub)
    add_executable(qilin_arm64_upgrade_test ${CMAKE_CURRENT_LIST_DIR}/arm64_upgrade_test.cpp)
    target_link_libraries(qilin_arm64_upgrade_test PRIVATE qilin_launcher_core qilin_warnings)
    qilin_tool(qilin_arm64_upgrade_test)
    add_test(NAME qilin_arm64_upgrade_test COMMAND qilin_arm64_upgrade_test "$<TARGET_FILE:qilin_launcher_stub>")
    # About a second on an idle computer; minutes while other builds load every core (it starts a few dozen
    # processes), so the limit is generous, as the launcher's own build test's.
    set_tests_properties(qilin_arm64_upgrade_test PROPERTIES TIMEOUT 600)
endif()

function(qilin_kit_archive archive)
    get_filename_component(directory "${archive}" DIRECTORY)
    set(inputs)
    foreach(library IN LISTS ARGN)
        if(TARGET "${library}")
            list(APPEND inputs "$<TARGET_FILE:${library}>")
        else()
            list(APPEND inputs "${library}")
        endif()
    endforeach()
    if(APPLE)
        find_program(QILIN_APPLE_LIBTOOL NAMES libtool PATHS /usr/bin NO_DEFAULT_PATH REQUIRED)
        set(merge "${QILIN_APPLE_LIBTOOL}" -static -no_warning_for_no_symbols -o "${archive}" ${inputs})
        set(extra_dependencies)
    else()
        string(REPLACE ";" "\nADDLIB " entries "${inputs}")
        set(mri "${archive}.mri")
        file(GENERATE OUTPUT "${mri}" CONTENT "CREATE ${archive}\nADDLIB ${entries}\nSAVE\nEND\n")
        set(merge "${CMAKE_COMMAND}" "-DAR=${CMAKE_AR}" "-DMRI=${mri}" "-DOUT=${archive}"
            -P "${CMAKE_SOURCE_DIR}/tools/player-kit/merge.cmake")
        set(extra_dependencies "${mri}")
    endif()
    add_custom_command(OUTPUT "${archive}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${directory}"
        COMMAND "${CMAKE_COMMAND}" -E rm -f "${archive}"
        COMMAND ${merge}
        DEPENDS ${ARGN} ${extra_dependencies}
        COMMENT "Archiving ${archive}" VERBATIM)
endfunction()

function(qilin_kit_runtime)
    if(NOT TARGET SDL3-static)
        message(FATAL_ERROR "the player kit needs SDL3 built statically (QILIN_HOST=ON)")
    endif()
    if(QILIN_IOS)
        qilin_ios_runtime(${ARGN})
        return()
    endif()
    set(runtime "${CMAKE_BINARY_DIR}/kit/libqilin_runtime.a")
    qilin_kit_archive("${runtime}" ${ARGN})
    add_custom_target(qilin_kit_runtime DEPENDS "${runtime}")
    install(FILES "${runtime}" DESTINATION kit/lib COMPONENT kit)
    if(NOT ANDROID)
        install(TARGETS qilin RUNTIME DESTINATION kit COMPONENT kit)
        include(${CMAKE_SOURCE_DIR}/tools/player-kit/kit-headers.cmake)
        qilin_install_kit_headers(kit)
    endif()
endfunction()

function(qilin_player_kit game)
    set(kit_CXXFLAGS ${QILIN_LIFTED_OPTIONS})
    set(kit_STACK 16777216)
    if(QILIN_IOS)
        set(kit_archive "${CMAKE_BINARY_DIR}/ios-kit/lib/lib${game}_ios.a")
        qilin_kit_archive("${kit_archive}" ${ARGN})
        add_custom_target(${game}_ios_kit DEPENDS "${kit_archive}")
        return()
    endif()
    set(kit_dir "${CMAKE_BINARY_DIR}/kit")
    set(kit_archive "${kit_dir}/lib${game}_kit.a")
    set(kit_runtime "${kit_dir}/libqilin_runtime.a")
    qilin_kit_archive("${kit_archive}" ${ARGN})
    add_custom_target(${game}_kit ALL DEPENDS "${kit_archive}")
    add_dependencies(${game}_kit qilin_kit_runtime)
    install(FILES "${kit_archive}" DESTINATION kit/lib COMPONENT kit)
    if(APPLE)
        qilin_player_kit_macos(${game} "${kit_archive}" "${kit_runtime}" "${kit_CXXFLAGS}")
        return()
    endif()
    if(ANDROID)
        add_library(${game}_android_link_check SHARED ${CMAKE_SOURCE_DIR}/tools/player-kit/link_check.cpp)
        target_include_directories(${game}_android_link_check PRIVATE ${CMAKE_SOURCE_DIR}/recomp/runtime)
        target_compile_options(${game}_android_link_check PRIVATE ${kit_CXXFLAGS})
        target_link_libraries(${game}_android_link_check PRIVATE "-Wl,--whole-archive" "${kit_archive}" "${kit_runtime}"
                              "-Wl,--no-whole-archive" android log OpenSLES dl m)
        target_link_options(${game}_android_link_check PRIVATE -Wl,--no-undefined -Wl,-z,max-page-size=16384)
        add_dependencies(${game}_android_link_check ${game}_kit)
        return()
    endif()
    string(JOIN " " lifted_text ${kit_CXXFLAGS})
    if(WIN32)
        # The system libraries SDL3 and the runtime need (MinGW names).
        set(kit_system_libraries -lm -lkernel32 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32
            -lsetupapi -lshell32 -ldinput8 -lwinspool -lcomdlg32)
        set(kit_ldflags "-static -O2 -Wl,--stack,${kit_STACK}")  # lifted calls nest as deeply as the guest's
        set(kit_icon " $kit/lib/icon.o")
        set(kit_native "")  # the launcher's default, -march=native
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # SDL3 loads X11, Wayland, the sound servers and Vulkan at run time:
        # the game links only glibc's own libraries (and zig's libc++).
        set(kit_system_libraries -lm -ldl -lpthread -lrt)
        set(kit_ldflags "-O2")
        # -g0: zig c++ writes debug information of its own accord. It took 27 to 35 % of a compile's
        # time and made its object 7 to 14 times as large (measured on lifted code, zig 0.17.1).
        string(PREPEND lifted_text "-g0 ")
        set(kit_icon "")
        # Keep ARM64 portable, as the packaged runtime is. Native CPU-model
        # detection can enable SVE on Snapdragon cores whose firmware/kernel
        # does not expose it. Zig also builds C++ support libraries at link
        # time, so the same target must be passed to both commands
        # (MetropolisStreetRacer--QilinRecomp#4).
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
            set(kit_native "native = -mcpu=generic\n")
            string(APPEND kit_ldflags " -mcpu=generic")
        else()
            set(kit_native "native = -march=native\n")
        endif()
        # The system the game is compiled for, named: the C library this kit was built on, not the player's. Left
        # out, zig looks at the player's system (/usr/bin/env, its libc, /usr/include) at each call, and the game
        # asks for that C library's newest parts: it then stops starting where another one is in place (a Flatpak's
        # or Steam's container, Bazzite and Silverblue gone back to an earlier image).
        if(CMAKE_CXX_COMPILER MATCHES "zig")
            execute_process(COMMAND getconf GNU_LIBC_VERSION OUTPUT_VARIABLE kit_glibc ERROR_QUIET)
            if(NOT kit_glibc MATCHES "^glibc ([0-9]+\\.[0-9]+)")
                message(FATAL_ERROR "getconf names no glibc version (${kit_glibc}): the player kit's compiler needs it")
            endif()
            string(REPLACE arm64 aarch64 kit_target "-target ${CMAKE_SYSTEM_PROCESSOR}-linux-gnu.${CMAKE_MATCH_1}")
            string(PREPEND lifted_text "${kit_target} ")
            string(PREPEND kit_ldflags "${kit_target} ")
        endif()
    else()
        message(FATAL_ERROR "no player kit for ${CMAKE_SYSTEM_NAME} yet")
    endif()
    string(JOIN " " kit_system_text ${kit_system_libraries})
    # Read by the launcher (tools/player-kit/launcher/build.cpp): `name = value`
    # lines, $kit the kit's folder.
    if(game STREQUAL "toycommander")
        file(WRITE "${kit_dir}/build-flags.txt"
            "# Written by CMake for the player kit (QILIN_PLAYER_KIT).\n"
            "cxxflags = -O2 -DNDEBUG -std=c++23 -w ${lifted_text} -I$kit/include\n"
            "${kit_native}"
            "ldflags = ${kit_ldflags}\n"
            "libs = $kit/lib/lib$game_kit.a $kit/lib/libqilin_runtime.a${kit_icon} ${kit_system_text}\n")
        install(FILES "${kit_dir}/build-flags.txt" DESTINATION kit COMPONENT kit)
    endif()
    # The kit's archive linked with stand-ins for the lifted code, as the
    # launcher links it: it's complete.
    add_executable(${game}_kit_link_check ${CMAKE_SOURCE_DIR}/tools/player-kit/link_check.cpp)
    target_include_directories(${game}_kit_link_check PRIVATE ${CMAKE_SOURCE_DIR}/recomp/runtime)
    target_compile_options(${game}_kit_link_check PRIVATE ${kit_CXXFLAGS})
    target_link_libraries(${game}_kit_link_check PRIVATE "${kit_archive}" "${kit_runtime}" ${kit_system_libraries})
    separate_arguments(kit_ldflags_list UNIX_COMMAND "${kit_ldflags}")  # as the launcher splits them
    target_link_options(${game}_kit_link_check PRIVATE ${kit_ldflags_list})
    add_dependencies(${game}_kit_link_check ${game}_kit)
    if(WIN32 AND game STREQUAL "toycommander")
        add_dependencies(${game}_kit qilin_game_icon)
        install(FILES $<TARGET_OBJECTS:qilin_game_icon> DESTINATION kit/lib RENAME icon.o COMPONENT kit)
    endif()
endfunction()
