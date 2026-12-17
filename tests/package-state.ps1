$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$temp = Join-Path ([IO.Path]::GetTempPath()) ("tux-package-test-" + [Guid]::NewGuid())
try {
    $fixture = Join-Path $temp 'checkout'
    New-Item -ItemType Directory -Path $fixture | Out-Null
    foreach ($dir in @('scripts', 'config', 'data', 'docs')) {
        Copy-Item -LiteralPath (Join-Path $root $dir) -Destination $fixture -Recurse
    }
    foreach ($name in @('tuxracer.exe', 'README.txt', 'COPYING')) {
        Copy-Item -LiteralPath (Join-Path $root $name) -Destination $fixture
    }
    Get-ChildItem -LiteralPath $root -Filter '*.dll' -File | Copy-Item -Destination $fixture
    Set-Content -LiteralPath (Join-Path $fixture 'config/options.txt') -Value 'PRIVATE SETTINGS'
    Set-Content -LiteralPath (Join-Path $fixture 'config/test-player.sav') -Value 'PRIVATE SAVE'
    $package = Join-Path $temp 'package with spaces'
    & (Join-Path $fixture 'scripts/package.ps1') -Destination $package
    & (Join-Path $fixture 'scripts/check-package.ps1') -Package $package
    $expected = (Get-FileHash -LiteralPath (Join-Path $fixture 'config/options.default.txt')).Hash
    $actual = (Get-FileHash -LiteralPath (Join-Path $package 'config/options.txt')).Hash
    if ($actual -ne $expected) { throw 'Packaged options do not match clean defaults' }
    if (Get-ChildItem -LiteralPath (Join-Path $package 'config') -File | Where-Object { $_.Name -ne 'options.txt' }) {
        throw 'Unexpected file in packaged config directory'
    }
    Write-Host 'Clean package state test passed.'
} finally {
    if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp -Recurse -Force }
}
