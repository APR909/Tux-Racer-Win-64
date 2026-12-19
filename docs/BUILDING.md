# Build provenance and release status

The repository contains both an original Windows binary-and-data distribution
and a later source-based Revamp under `engine/`. The original executable's
exact corresponding source has not been established. The original README
identifies the executable as a tuxracer-modern build, and embedded
paths mention `tuxracer-modern/src`. The public project is
<https://github.com/SkepticLLC/tuxracer-modern>; its build notes are at
<https://github.com/SkepticLLC/tuxracer-modern/blob/main/docs/BUILDING.md>.
This is a lead, **not proof** of the exact revision or of which local changes
were used. The executable is PE x86-64. Its imports include SDL2, SDL2_mixer,
Tcl 8.6, OpenGL and the Windows universal C runtime. These observations do not
identify the compiler, build flags, or dependency versions.

The exact source commit, local patch set, toolchain and dependency versions,
build commands, and source for the distributed binary are **unknown**. A
reproducible executable build cannot honestly be claimed from this checkout.
Before another binary release, the original builder should:

1. Supply the complete corresponding source and local changes, and verify the
   upstream identity and commit. Preserve the source with the release and review
   the GPL source-distribution requirements; a link to a moving branch alone is
   not a substitute for this work.
2. Record exact toolchain, dependency versions and sources, configuration,
   build commands, environment and checksums, including any patches.
3. Rebuild on a clean Windows x64 environment, compare the result with the
   intended binary, and run the checks in TESTING.md. Record any expected
   non-reproducibility (timestamps, toolchain metadata, etc.).
4. Resolve the dependency notice and source questions in THIRD_PARTY.md before
   distribution. These documents do not constitute legal advice.

## Packaging the existing binary

On Windows with PowerShell, from this checkout:

```powershell
./scripts/package.ps1 -Destination "$env:TEMP/Tux Racer clean"
./scripts/check-package.ps1 -Package "$env:TEMP/Tux Racer clean"
```

Use a new destination; the script refuses to overwrite an existing one. This
creates a clean folder, not a rebuilt executable. It includes tracked defaults,
not locally generated options or saves. The packaging check is structural and
does not establish gameplay, compatibility, source correspondence, or license
compliance.

## Supplied source and comparison build

The source provided later by the project owner is in `engine/`. It is related to
but not verified as identical to the source used for the bundled executable.
See [SOURCE-COMPARISON.md](SOURCE-COMPARISON.md) for the Windows comparison
workflow, recorded evidence, and reproducibility limitations. This does not
resolve the dependency licensing review above.
