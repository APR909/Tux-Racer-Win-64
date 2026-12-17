# Third-party inventory and release review

The distribution contains the following binaries. Names identify likely
projects, not verified versions, build options, or exact license terms of the
bundled files. No third-party license texts or source archives were present in
the original checkout. Do not treat this inventory as a completed compliance
notice.

| Files | Likely component to verify |
| --- | --- |
| SDL2.dll, SDL2_mixer.dll | SDL and SDL_mixer |
| tcl86.dll, zlib1.dll | Tcl and zlib |
| libFLAC.dll | FLAC |
| libmpg123-0.dll | mpg123 |
| libogg-0.dll, libvorbis-0.dll, libvorbisfile-3.dll | Ogg and Vorbis |
| libopus-0.dll, libopusfile-0.dll | Opus and opusfile |
| libwavpack-1.dll | WavPack |
| libxmp.dll | libxmp |
| libwinpthread-1.dll | MinGW-w64 winpthreads |

For each binary, the release maintainer must identify the exact version and
source, check its actual license and any bundled/static subcomponents, include
required license texts and attribution, and provide any required source or
relinking materials. Verify the data and music rights too; the existing
`data/music/readme` credits music authors, but is not a full license inventory.
The game license text is in `COPYING`; exact executable source and modifications
remain unverified (see BUILDING.md). Until the missing evidence and notices are
supplied, third-party and GPL distribution compliance is **not established**.
