param(
    [string] $ViceBin,
    [ValidateSet(512, 1024, 2048, 4096)]
    [int] $GeoRamSize,
    [string[]] $ViceArguments
)

& (Join-Path $PSScriptRoot 'run-vice.ps1') @PSBoundParameters -Expansion georam
