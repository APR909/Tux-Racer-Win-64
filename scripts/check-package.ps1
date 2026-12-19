param([Parameter(Mandatory = $true)] [string] $Package)
$ErrorActionPreference = 'Stop'
$required = @('tuxracer.exe', 'README.txt', 'COPYING', 'SDL2.dll', 'SDL2_mixer.dll',
    'tcl86.dll', 'zlib1.dll', 'libFLAC.dll', 'libmpg123-0.dll', 'libogg-0.dll',
    'libopus-0.dll', 'libopusfile-0.dll', 'libvorbis-0.dll', 'libvorbisfile-3.dll',
    'libwavpack-1.dll', 'libwinpthread-1.dll', 'libxmp.dll', 'config/options.txt',
    'data/tuxracer_init.tcl', 'data/courses/course_idx.tcl', 'data/music/race1-jt.it',
    'data/music/start1-jt-remastered.ogg', 'data/music/options1-jt-remastered.ogg',
    'data/music/race1-jt-remastered.ogg', 'data/music/race2-jt-remastered.ogg',
    'data/music/wonrace1-jt-remastered.ogg', 'data/sounds/tux_snow_slide.wav')
foreach ($item in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $Package $item) -PathType Leaf)) { throw "Missing package file: $item" }
}
if (Get-ChildItem -LiteralPath (Join-Path $Package 'config') -Filter '*.sav' -File) { throw 'Package contains player saves' }
$exe = [System.IO.File]::ReadAllBytes((Join-Path (Resolve-Path $Package).Path 'tuxracer.exe'))
if ($exe.Length -lt 64 -or $exe[0] -ne 0x4d -or $exe[1] -ne 0x5a) { throw 'Invalid executable header' }
$offset = [BitConverter]::ToInt32($exe, 0x3c)
if ($offset -lt 0 -or $offset + 6 -gt $exe.Length -or [BitConverter]::ToUInt32($exe, $offset) -ne 0x4550 -or [BitConverter]::ToUInt16($exe, $offset + 4) -ne 0x8664) { throw 'Executable is not a 64-bit Windows PE' }
Write-Host 'Package structure check passed (game was not launched).'
