# The 32-bit program for the PC that reports memory at addresses which an ARMv7 processor would refuse; tests/sanitize/alignment.cpp. Only for tests: every check runs with it as with the normal one.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
include("${CMAKE_CURRENT_LIST_DIR}/../../toolchain-pc32.cmake")
set(CMAKE_C_FLAGS_INIT "${CMAKE_C_FLAGS_INIT} -fsanitize=alignment -fsanitize-recover=all -fno-autolink")
set(CMAKE_CXX_FLAGS_INIT "${CMAKE_CXX_FLAGS_INIT} -fsanitize=alignment -fsanitize-recover=all -fno-autolink")
set(DUKEMP_ALIGN ON CACHE INTERNAL "")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fno-sanitize=all")  # not the runtime that the compiler would look for in its own folder
