# The program for the PC with AddressSanitizer and UndefinedBehaviorSanitizer, only for tests: port/tests/sanitize.py. The same Clang as in the normal build; the runtime is that of an
# LLVM for Windows (cache variable DUKEMP_LLVM: its folder), whose DLL runtime.c beside this file connects with MinGW.
include("${CMAKE_CURRENT_LIST_DIR}/../../toolchain-pc.cmake")
set(DUKEMP_LLVM "C:/tools/llvm-23.1.7/clang+llvm-23.1.7-x86_64-pc-windows-msvc" CACHE PATH "LLVM for Windows, for its runtime of AddressSanitizer")
file(GLOB DUKEMP_ASAN "${DUKEMP_LLVM}/lib/clang/*/lib/windows/clang_rt.asan_dynamic-x86_64.dll")
# vptr needs type information, function calls through other types are how the modules load each other, and overflow is defined by -fwrapv. Freed memory and
# new memory get a pattern from the runtime, variables of functions from the compiler.
set(flags "-fsanitize=address,undefined,float-cast-overflow -fno-sanitize=vptr,function,alignment,signed-integer-overflow,shift-base -fsanitize-recover=all -fno-omit-frame-pointer -ftrivial-auto-var-init=pattern")
set(CMAKE_C_FLAGS_INIT "${flags}")
set(CMAKE_CXX_FLAGS_INIT "${flags}")
set(DUKEMP_SANITIZE "${CMAKE_CURRENT_LIST_DIR}/overlay.json" CACHE INTERNAL "")
# not the runtime that the compiler would look for in its own folder: -fno-sanitize=all
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fno-sanitize=all -Wl,--stack,67108864 -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free,--wrap=_msize,--wrap=_strdup,--wrap=strdup -Wl,--wrap=strcpy,--wrap=strcat,--wrap=strncpy,--wrap=strncat,--wrap=strcmp,--wrap=strncmp,--wrap=memcmp,--wrap=strlen,--wrap=strchr,--wrap=strrchr,--wrap=strstr -Wl,--wrap=_vsnprintf,--wrap=vsprintf,--wrap=sprintf,--wrap=fread,--wrap=_read,--wrap=_write")
