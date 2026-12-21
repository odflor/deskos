param(
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin'
)

$ErrorActionPreference = 'Stop'
if (!$PSBoundParameters.ContainsKey('ViceBin') -and !(Test-Path "$ViceBin\c1541.exe")) {
    $ViceBin = 'C:\GTK3VICE-3.7-win32\bin'
}
$root = Split-Path -Parent $PSScriptRoot
$aliases = @{
    'It_doesnt_Matter_Two' = 'matter-two'
    'Space_Oddity_A' = 'space-oddity'
    'Lucy_in_the_Sky_with_Diamonds' = 'lucy-in-sky'
    'When_a_Man_Loves_a_Woman' = 'when-a-man'
    'Imperial_March' = 'imperial'
}
$seen = @{}
$writes = foreach ($file in (Get-ChildItem -LiteralPath (Join-Path $root 'examples\mus') -File |
        Where-Object Extension -in '.mus', '.str', '.wds' | Sort-Object Name)) {
    $stem = $aliases[$file.BaseName]
    if (!$stem) { $stem = $file.BaseName.ToLowerInvariant().Replace('_', '-') }
    if ($stem.Length -gt 12) { $stem = $stem.Substring(0, 12).TrimEnd('-') }
    $name = $stem + $file.Extension.ToLowerInvariant()
    if ($name -notmatch '^[a-z0-9-]{1,12}\.(mus|str|wds)$' -or $seen.ContainsKey($name)) {
        throw "Invalid or duplicate music filename: $name"
    }
    $seen[$name] = $true
    '-write'
    $file.FullName
    $name
}
$disk = Join-Path $root 'build\music.d71'
$c1541 = Join-Path $ViceBin 'c1541.exe'
if (!(Test-Path -LiteralPath $c1541)) { throw "c1541 not found: $c1541" }
New-Item -ItemType Directory -Force (Split-Path -Parent $disk) | Out-Null
& $c1541 -format 'desk-os music,mu' d71 $disk @writes
if ($LASTEXITCODE -ne 0) { throw 'VICE c1541 could not create music.d71.' }
