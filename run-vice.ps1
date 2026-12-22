param(
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin',
    [ValidateSet(128, 256, 512, 1024, 2048, 4096, 8192, 16384)]
    [int] $ReuSize = 16384,
    [ValidateSet(512, 1024, 2048, 4096)]
    [int] $GeoRamSize = 4096,
    [ValidateSet('none', 'reu', 'georam')]
    [string] $Expansion = 'none',
    [string[]] $ViceArguments = @()
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (!$PSBoundParameters.ContainsKey('ViceBin') -and !(Test-Path "$ViceBin\x128.exe")) {
    $ViceBin = 'C:\GTK3VICE-3.7-win32\bin'
}
$vice = Join-Path $ViceBin 'x128.exe'
if (!(Test-Path -LiteralPath $vice)) { throw "VICE not found: $vice" }
$image = 'desk-os.d71'
$disk = Join-Path $projectRoot "build\$image"
# A running VICE may still have the previous disk locked. A subsequent
# normal build of desk-os.d71 takes precedence over this staged image.
$staged = Join-Path $projectRoot 'build\desk-os-next.d71'
if ((Test-Path -LiteralPath $staged) -and
    (!(Test-Path -LiteralPath $disk) -or
     (Get-Item -LiteralPath $staged).LastWriteTimeUtc -gt (Get-Item -LiteralPath $disk).LastWriteTimeUtc)) {
    $disk = $staged
}
$musicDisk = Join-Path $projectRoot 'build\music.d71'

if (-not (Test-Path $disk)) {
    & (Join-Path $projectRoot 'build.ps1') -ViceBin $ViceBin
}

if (!(Test-Path $musicDisk)) {
    & (Join-Path $projectRoot 'tools\make-music-disk.ps1') -ViceBin $ViceBin
}

$memory = switch ($Expansion) {
    'reu' { '+georam', '-reu', '-reusize', $ReuSize }
    'georam' { '+reu', '-georam', '-georamsize', $GeoRamSize }
    'none' { '+reu', '+georam' }
}
# Explicitly disable unused cartridges, even if VICE has saved them as defaults.
& $vice -keymap 0 -drive8type 1571 -8 $disk -drive9type 1571 -9 $musicDisk `
    -sidextra 1 -sid2address 0xd420 -VDC16KB -80col @memory -controlport1device 3 -controlport2device 1 -joydev2 1 -mouse @ViceArguments | Out-Host
if ($LASTEXITCODE) { throw "VICE exited with code $LASTEXITCODE." }
