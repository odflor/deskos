param(
    [Parameter(Mandatory = $true)]
    [string] $InputFile,
    [Parameter(Mandatory = $true)]
    [string] $OutputFile,
    [Parameter(Mandatory = $true)]
    [ValidateSet('BANK1')]
    [string] $Bank,
    [Parameter(Mandatory = $false)]
    [int] $LoadAddress = 0x1000,
    [Parameter(Mandatory = $false)]
    [int] $ApiVersion = 1,
    [int] $RamSize = 0,
    [ValidateSet(0, 1)]
    [int] $LanguageId = 0,
    [switch] $KeepScreen,
    [switch] $Utility
)

$ErrorActionPreference = 'Stop'

$payload = [System.IO.File]::ReadAllBytes($InputFile)
if ($payload.Length -eq 0) {
    throw "Program $InputFile is empty."
}
if ($LoadAddress -lt 0 -or $LoadAddress -gt 0xFFFF) {
    throw "Invalid load address: $LoadAddress."
}
$bankSize = 0xB000
if (-not $PSBoundParameters.ContainsKey('RamSize')) { $RamSize = $payload.Length }
if ($RamSize -lt $payload.Length -or $RamSize -gt $bankSize) {
    throw "The RAM allocation must cover the executable and fit in the bank ($bankSize bytes)."
}
if ($LoadAddress -ne 0x1000) {
    throw 'BANK1 requires a program of up to 44 KiB linked at $1000.'
}
if ($ApiVersion -ne 1) {
    throw "ABI 1 is required. Requested version: $ApiVersion."
}

if ($Utility -and ($KeepScreen -or $RamSize -gt 0xA000)) {
    throw "Shell utilities must end below the shared console at 0xB000 and cannot request KeepScreen."
}
$flags = 0x02
if ($Utility) { $flags = $flags -bor 0x08 }
if ($KeepScreen) { $flags = $flags -bor 0x04 }

# CMDP v1:
# 00-03 magic, 04 version, 05 flags, 06-07 load address,
# 08-09 entry offset, 0A-0B payload size, 0C API version,
# 0D-0E total RAM size, 0F language (0 neutral, 1 English).
$header = New-Object byte[] 16
$header[0] = 0x43 # C
$header[1] = 0x4D # M
$header[2] = 0x44 # D
$header[3] = 0x50 # P
$header[4] = 1
$header[5] = $flags
$header[6] = [byte]($LoadAddress -band 0xFF)
$header[7] = [byte](($LoadAddress -shr 8) -band 0xFF)
$header[8] = 0
$header[9] = 0
$header[10] = [byte]($payload.Length -band 0xFF)
$header[11] = [byte](($payload.Length -shr 8) -band 0xFF)
$header[12] = [byte]$ApiVersion
$header[13] = [byte]($RamSize -band 0xFF)
$header[14] = [byte]($RamSize -shr 8)
$header[15] = [byte]$LanguageId

$output = New-Object byte[] ($header.Length + $payload.Length)
[Array]::Copy($header, 0, $output, 0, $header.Length)
[Array]::Copy($payload, 0, $output, $header.Length, $payload.Length)
[System.IO.File]::WriteAllBytes($OutputFile, $output)
Write-Host "CMDP program created: $OutputFile"
