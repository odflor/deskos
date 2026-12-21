param(
    [Parameter(Mandatory = $true)]
    [string] $DiskImage,
    [Parameter(Mandatory = $true)]
    [string] $BootSector
)

$ErrorActionPreference = 'Stop'
$image = [IO.File]::ReadAllBytes($DiskImage)
$sector = [IO.File]::ReadAllBytes($BootSector)
if ($image.Length -ne 349696 -or $sector.Length -ne 256) {
    throw 'A D71 image and a 256-byte autoboot sector are required.'
}

# Track 1, sector 0 is the first sector in the image.
# Reserve it in the track 1 BAM entry at track 18, sector 0.
$trackOneBam = 17 * 21 * 256 + 4
if (($image[$trackOneBam + 1] -band 1) -eq 0) {
    throw 'Track 1, sector 0 is already in use.'
}
$image[$trackOneBam]--
$image[$trackOneBam + 1] = $image[$trackOneBam + 1] -band 0xFE
[Array]::Copy($sector, $image, $sector.Length)
[IO.File]::WriteAllBytes($DiskImage, $image)
Write-Host "C128 autoboot sector installed in $DiskImage"
