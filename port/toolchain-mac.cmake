# macOS on Apple Silicon, built on a Mac. Apple's Clang compiles and links; DUKEMP_BINUTILS is the folder with llvm-nm, llvm-ar and llvm-objcopy, which Xcode does not have (Homebrew: llvm).
# DUKEMP_SDL: an installed SDL3 (shared, arm64).
set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "")
set(DUKEMP_SDL "" CACHE PATH "")
if(DUKEMP_SDL)
    list(APPEND CMAKE_PREFIX_PATH "${DUKEMP_SDL}")
endif()
set(DUKEMP_BINUTILS "/opt/homebrew/opt/llvm/bin" CACHE PATH "")
