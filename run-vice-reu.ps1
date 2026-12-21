param(
    [string] $ViceBin,
    [ValidateSet(128, 256, 512, 1024, 2048, 4096, 8192, 16384)]
    [int] $ReuSize,
    [string[]] $ViceArguments
)

& (Join-Path $PSScriptRoot 'run-vice.ps1') @PSBoundParameters -Expansion reu
