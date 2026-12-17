param(
    [Parameter(Mandatory = $true)] [string] $Destination
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (Test-Path -LiteralPath $Destination) { throw "Destination already exists: $Destination" }
New-Item -ItemType Directory -Path $Destination | Out-Null
$dest = (Resolve-Path -LiteralPath $Destination).Path
Copy-Item -LiteralPath (Join-Path $root 'tuxracer.exe'), (Join-Path $root 'README.txt'), (Join-Path $root 'COPYING') -Destination $dest
Get-ChildItem -LiteralPath $root -Filter '*.dll' -File | Copy-Item -Destination $dest
Copy-Item -LiteralPath (Join-Path $root 'data') -Destination $dest -Recurse
Copy-Item -LiteralPath (Join-Path $root 'docs') -Destination $dest -Recurse
New-Item -ItemType Directory -Path (Join-Path $dest 'config') | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'config/options.default.txt') -Destination (Join-Path $dest 'config/options.txt')
Write-Host "Clean package created at $dest"
