param(
    [Parameter(Mandatory = $true)] [string] $Original,
    [Parameter(Mandatory = $true)] [string] $Candidate,
    [Parameter(Mandatory = $true)] [string] $Output
)
$ErrorActionPreference = 'Stop'
function Get-PeInfo([string] $Path) {
    $resolved = (Resolve-Path -LiteralPath $Path).Path
    $bytes = [IO.File]::ReadAllBytes($resolved)
    if ($bytes.Length -lt 64 -or $bytes[0] -ne 0x4d -or $bytes[1] -ne 0x5a) { throw "Not a PE file: $Path" }
    $offset = [BitConverter]::ToInt32($bytes, 0x3c)
    if ($offset -lt 0 -or $offset + 26 -gt $bytes.Length -or [BitConverter]::ToUInt32($bytes, $offset) -ne 0x4550) { throw "Invalid PE header: $Path" }
    [PSCustomObject]@{
        Path = $Path
        SHA256 = (Get-FileHash -LiteralPath $resolved -Algorithm SHA256).Hash
        Bytes = $bytes.Length
        Machine = ('0x{0:X4}' -f [BitConverter]::ToUInt16($bytes, $offset + 4))
        PEFormat = ('0x{0:X4}' -f [BitConverter]::ToUInt16($bytes, $offset + 24))
    }
}
$a = Get-PeInfo $Original
$b = Get-PeInfo $Candidate
if ($a.Machine -ne '0x8664' -or $b.Machine -ne '0x8664' -or $a.PEFormat -ne '0x020B' -or $b.PEFormat -ne '0x020B') { throw 'Both executables must be Windows x64 PE32+' }
@(
    'Windows source-build comparison (not a gameplay test)'
    "Original SHA256: $($a.SHA256)"
    "Candidate SHA256: $($b.SHA256)"
    "Identical bytes: $($a.SHA256 -eq $b.SHA256)"
    "Original bytes: $($a.Bytes)"
    "Candidate bytes: $($b.Bytes)"
    "Original machine / PE: $($a.Machine) / $($a.PEFormat)"
    "Candidate machine / PE: $($b.Machine) / $($b.PEFormat)"
    'Different hashes do not by themselves prove functional differences.'
    'Toolchains, linker timestamps, paths, flags, and source revisions can all affect the result.'
) | Set-Content -LiteralPath $Output -Encoding UTF8
Write-Output "::notice title=Executable comparison::Original SHA-256: $($a.SHA256); candidate SHA-256: $($b.SHA256); identical: $($a.SHA256 -eq $b.SHA256). Architecture: x64 PE32+. Not a gameplay test."
Get-Content -LiteralPath $Output
