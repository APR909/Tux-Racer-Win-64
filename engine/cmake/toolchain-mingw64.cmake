# CMake toolchain file: cross-compile tuxracer-modern for 64-bit Windows
# from Linux using llvm-mingw (clang + lld + mingw-w64 UCRT headers/libs).
#
# Required environment variables:
#   TUXRACER_MINGW_TOOLCHAIN  root of the llvm-mingw install
#                             (contains bin/x86_64-w64-mingw32-clang)
#   TUXRACER_MINGW_DEPS       prefix with Windows SDL2, SDL2_mixer, Tcl
#                             (headers in include/, DLL import libs in lib/)

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(TUXRACER_TRIPLET x86_64-w64-mingw32)

if(NOT DEFINED ENV{TUXRACER_MINGW_TOOLCHAIN})
    message(FATAL_ERROR "TUXRACER_MINGW_TOOLCHAIN is not set")
endif()
if(NOT DEFINED ENV{TUXRACER_MINGW_DEPS})
    message(FATAL_ERROR "TUXRACER_MINGW_DEPS is not set")
endif()

set(TUXRACER_TOOLCHAIN_DIR "$ENV{TUXRACER_MINGW_TOOLCHAIN}")
set(TUXRACER_DEPS_DIR "$ENV{TUXRACER_MINGW_DEPS}")

set(CMAKE_C_COMPILER   "${TUXRACER_TOOLCHAIN_DIR}/bin/${TUXRACER_TRIPLET}-clang")
set(CMAKE_CXX_COMPILER "${TUXRACER_TOOLCHAIN_DIR}/bin/${TUXRACER_TRIPLET}-clang++")
set(CMAKE_RC_COMPILER  "${TUXRACER_TOOLCHAIN_DIR}/bin/${TUXRACER_TRIPLET}-windres")
set(CMAKE_AR           "${TUXRACER_TOOLCHAIN_DIR}/bin/${TUXRACER_TRIPLET}-ar")
set(CMAKE_RANLIB       "${TUXRACER_TOOLCHAIN_DIR}/bin/${TUXRACER_TRIPLET}-ranlib")
set(CMAKE_STRIP        "${TUXRACER_TOOLCHAIN_DIR}/bin/${TUXRACER_TRIPLET}-strip")

# Link the C/C++ runtime statically so the shipped exe only needs the SDL/Tcl DLLs.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static-libgcc -static-libstdc++")

set(CMAKE_FIND_ROOT_PATH "${TUXRACER_DEPS_DIR}" "${TUXRACER_TOOLCHAIN_DIR}/${TUXRACER_TRIPLET}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Tcl: the game only needs the Tcl core (see cmake/FindTclCore.cmake). Point
# the finder straight at the Windows Tcl in the deps prefix.
set(TCL_INCLUDE_PATH "${TUXRACER_DEPS_DIR}/include" CACHE PATH "")
set(TCL_LIBRARY "${TUXRACER_DEPS_DIR}/lib/libtcl86.dll.a" CACHE FILEPATH "")
