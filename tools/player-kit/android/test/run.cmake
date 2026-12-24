# The Android app's plain-Java logic on a desktop JDK (ctest android_logic_test):
#   cmake -DJAVAC=<javac> -DJAVA=<java> -DSOURCE=<repo> -DOUT=<folder> -P run.cmake
set(app "${SOURCE}/tools/player-kit/android/app/src/main/java/io/github/qilin1066/toy")
file(REMOVE_RECURSE "${OUT}")
file(MAKE_DIRECTORY "${OUT}")
execute_process(COMMAND "${JAVAC}" -encoding UTF-8 -Xlint:all -Werror -d "${OUT}"
                        "${app}/DiscSheets.java" "${app}/VulkanSupport.java" "${SOURCE}/tools/player-kit/android/test/DiscSheetsTest.java"
                RESULT_VARIABLE compiled)
if(NOT compiled EQUAL 0)
    message(FATAL_ERROR "javac failed (${compiled})")
endif()
# The track sheet cases the launcher's test reads too (the shared reading: launcher/disc_sheet.hpp).
execute_process(COMMAND "${JAVA}" -cp "${OUT}" io.github.qilin1066.toy.DiscSheetsTest
                        "${SOURCE}/tools/player-kit/launcher/disc_sheet_vectors.txt" RESULT_VARIABLE ran)
if(NOT ran EQUAL 0)
    message(FATAL_ERROR "DiscSheetsTest failed (${ran})")
endif()
