# 32-bit Windows, only for tests: pointers of four bytes as on ARMv7, on a computer where every check of the port runs. SSE2, because the x87 counts with more digits than all other targets.
set(DUKEMP_PC i686)
include("${CMAKE_CURRENT_LIST_DIR}/toolchain-pc.cmake")
set(DUKEMP_BINUTILS "${MINGW}/bin" CACHE PATH "")
set(CMAKE_C_FLAGS_INIT "-march=pentium4 -mfpmath=sse")
set(CMAKE_CXX_FLAGS_INIT "-march=pentium4 -mfpmath=sse")
