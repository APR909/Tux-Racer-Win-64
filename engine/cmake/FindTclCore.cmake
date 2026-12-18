# FindTclCore.cmake - locate the Tcl *core* library only.
#
# CMake's stock FindTCL module insists on finding Tk as well (it reports on
# "TCLTK"), which is awkward: Tux Racer only embeds the Tcl interpreter, never
# Tk. On MSYS2 and in cross-compiles Tk is often not installed, so this module
# looks for tcl.h + the tcl library and nothing else.
#
# Provides:
#   TclCore_FOUND
#   TCL_INCLUDE_PATH  (cached)
#   TCL_LIBRARY       (cached)
#   TuxRacer::TclCore (imported target)
#
# Both variables may be preset by the caller (a toolchain file, a preset, or
# -DTCL_INCLUDE_PATH=... -DTCL_LIBRARY=...), which is what cross-compiling uses.

find_path(TCL_INCLUDE_PATH
    NAMES tcl.h
    HINTS ${TCL_INCLUDE_PATH_HINTS} ${TCL_INCLUDE_DIR}
    PATHS ${CMAKE_PREFIX_PATH}
    PATH_SUFFIXES include include/tcl8.6 include/tcl
)

find_library(TCL_LIBRARY
    NAMES tcl86t tcl86 tcl8.6 tcl9 tcl
          tcl86t.lib tcl86.lib tcl9.lib tcl.lib
          libtcl86 libtcl9 tclstub86
    HINTS ${TCL_LIBRARY_HINTS}
    PATHS ${CMAKE_PREFIX_PATH}
    PATH_SUFFIXES lib lib64 lib/x86_64-linux-gnu
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(TclCore
    REQUIRED_VARS TCL_LIBRARY TCL_INCLUDE_PATH
    VERSION_VAR TCL_VERSION_STRING
)

if(TclCore_FOUND AND NOT TARGET TuxRacer::TclCore)
    add_library(TuxRacer::TclCore UNKNOWN IMPORTED)
    set_target_properties(TuxRacer::TclCore PROPERTIES
        IMPORTED_LOCATION "${TCL_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${TCL_INCLUDE_PATH}"
    )
    # Tcl needs the Windows socket/thread libraries when linked statically.
    if(WIN32 AND TCL_LIBRARY MATCHES "\\.lib$")
        set_property(TARGET TuxRacer::TclCore APPEND PROPERTY
            INTERFACE_LINK_LIBRARIES "ws2_32;user32;advapi32")
    endif()
endif()

mark_as_advanced(TCL_INCLUDE_PATH TCL_LIBRARY)
