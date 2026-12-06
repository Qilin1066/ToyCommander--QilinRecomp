# Run the real runtime path code from each Windows package layout, with an
# unrelated working directory and a Unicode executable path. No game data.
if(NOT DEFINED PROGRAM OR NOT DEFINED WORK OR NOT IS_ABSOLUTE "${WORK}")
    message(FATAL_ERROR "PROGRAM and an absolute WORK folder are required")
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/cwd")

function(check_paths executable expected)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env
        "QILIN_EXPECT_DATA_DIR=${expected}" "LOCALAPPDATA=${WORK}/unused-appdata"
        "${executable}" --portable
        WORKING_DIRECTORY "${WORK}/cwd" RESULT_VARIABLE result)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Portable data check failed: ${executable} (${result})")
    endif()
endfunction()

function(check_saved folder)
    file(READ "${folder}/toycommander.ini" settings)
    file(SIZE "${folder}/memory_card_a1.bin" card_size)
    if(NOT settings STREQUAL "msaa = 4\n" OR NOT card_size EQUAL 128)
        message(FATAL_ERROR "The settings or memory card were lost")
    endif()
endfunction()

foreach(layout IN ITEMS standalone single shared)
    set(top "${WORK}/${layout} 保存 Ж é")
    set(bin "${top}")
    if(NOT layout STREQUAL "standalone")
        file(MAKE_DIRECTORY "${top}/kit")
        file(WRITE "${top}/kit/game.txt" "game=toycommander\n")
        set(bin "${top}/work")
        if(layout STREQUAL "shared")
            set(bin "${bin}/toycommander")
        endif()
    endif()
    file(MAKE_DIRECTORY "${bin}")
    file(COPY_FILE "${PROGRAM}" "${bin}/ToyCommander.exe")
    check_paths("${bin}/ToyCommander.exe" "${top}/data/toycommander")

    # Replace the executable and kit, just as a rebuild and update do.
    file(COPY_FILE "${PROGRAM}" "${bin}/ToyCommander.exe")
    if(NOT layout STREQUAL "standalone")
        file(RENAME "${top}/kit" "${top}/kit.old")
        file(MAKE_DIRECTORY "${top}/kit")
        file(WRITE "${top}/kit/game.txt" "game=toycommander\n# updated\n")
    endif()
    check_saved("${top}/data/toycommander")
    check_paths("${bin}/ToyCommander.exe" "${top}/data/toycommander")

    # Moving the whole download must move its data with it.
    file(RENAME "${top}" "${top} moved")
    string(REPLACE "${top}" "${top} moved" bin "${bin}")
    check_saved("${top} moved/data/toycommander")
    check_paths("${bin}/ToyCommander.exe" "${top} moved/data/toycommander")
endforeach()
if(EXISTS "${WORK}/unused-appdata")
    message(FATAL_ERROR "Portable mode wrote to AppData")
endif()
