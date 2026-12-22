param(
    [string] $Cc65Bin = 'D:\temp\cc65\bin',
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin',
    [string] $ImageName = ''
)

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (!$PSBoundParameters.ContainsKey('Cc65Bin') -and !(Test-Path "$Cc65Bin\cl65.exe")) {
    $Cc65Bin = 'C:\cc65\bin'
}
if (!$PSBoundParameters.ContainsKey('ViceBin') -and !(Test-Path "$ViceBin\c1541.exe")) {
    $ViceBin = 'C:\GTK3VICE-3.7-win32\bin'
}
$buildMusic = !$ImageName
$buildDir = Join-Path $projectRoot 'build'
$languageId = 1
if (!$ImageName) { $ImageName = 'desk-os.d71' }
$source = Join-Path $projectRoot 'src\deskos.c'
$program = Join-Path $buildDir 'kernel.prg'
$boot = Join-Path $buildDir 'boot.prg'
$map = Join-Path $buildDir 'boot.map'
$kernelLabels = Join-Path $buildDir 'kernel.lbl'
$memoryInclude = Join-Path $buildDir 'deskos-memory.inc'
$bank1Cfg = Join-Path $projectRoot 'cfg\deskos-app-bank1.cfg'
$bank1Crt0 = Join-Path $projectRoot 'src\runtime\deskos-bank1-crt0.s'
if ($ImageName -notmatch '^[\w-]+\.d71$') { throw 'Specify a D71 image name.' }
$disk = Join-Path $buildDir $ImageName
$bootSector = Join-Path $buildDir 'boot-sector.bin'

New-Item -ItemType Directory -Force $buildDir | Out-Null

$cl65 = Join-Path $Cc65Bin 'cl65.exe'
foreach ($driver in 'reu', 'geo') {
    & $cl65 -t c128 -C (Join-Path $projectRoot 'cfg\deskos-expanded.cfg') `
        -o (Join-Path $buildDir "$driver.drv") (Join-Path $projectRoot "src\kernel\expanded-$driver.s")
    if ($LASTEXITCODE) { throw "CC65 could not compile $driver.drv." }
}
$reuDriverSize = (Get-Item (Join-Path $buildDir 'reu.drv')).Length - 2
$geoDriverSize = (Get-Item (Join-Path $buildDir 'geo.drv')).Length - 2

# A persisted session contains executable code and a saved kernel call context.
$inputs = Get-ChildItem -LiteralPath (Join-Path $projectRoot 'src'), (Join-Path $projectRoot 'cfg') -Recurse -File |
    Where-Object { $_.Extension -in '.c', '.h', '.s', '.cfg', '.inc' } |
    Sort-Object FullName
$fingerprint = ($inputs | Get-FileHash | ForEach-Object Hash) -join ''
$fingerprint += (Get-FileHash -LiteralPath $cl65).Hash
$sha = [Security.Cryptography.SHA256]::Create()
try {
    $digest = $sha.ComputeHash([Text.Encoding]::ASCII.GetBytes($fingerprint))
} finally {
    $sha.Dispose()
}
$tag = [BitConverter]::ToString($digest, 0, 4).Replace('-', '')

$kernelCfg = Join-Path $projectRoot 'cfg\deskos.cfg'
& $cl65 -t c128 -Or -D DESKOS_DISPLAY_BOX -D "DESKOS_BUILD_TAG=0x${tag}UL" -C $kernelCfg -m $map -Ln $kernelLabels -o $program `
    (Join-Path $projectRoot 'src\runtime\deskos-crt0.s') $source `
    (Join-Path $projectRoot 'src\lib\deskosk-tui.c') `
    (Join-Path $projectRoot 'src\kernel\window.c') `
    (Join-Path $projectRoot 'src\kernel\pointer.c') `
    (Join-Path $projectRoot 'src\kernel\desktop.c') `
    (Join-Path $projectRoot 'src\kernel\applications.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-dispatch.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-disk.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-directory.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-copy.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-swap.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-sessions.c') `
    (Join-Path $projectRoot 'src\kernel\deskosk-bank1.c') `
    (Join-Path $projectRoot 'src\kernel\bank1-gate.s') `
    (Join-Path $projectRoot 'src\kernel\reu-volume.c') `
    (Join-Path $projectRoot 'src\kernel\vdc-probe.s')
if ($LASTEXITCODE -ne 0) { throw "CC65 could not compile DESK-OS." }

function Get-LinkAddress([string] $Labels, [string] $Symbol) {
    $match = [regex]::Match([IO.File]::ReadAllText($Labels),
        ('(?m)^al ([0-9A-Fa-f]+) \.' + [regex]::Escape($Symbol) + '\s*$'))
    if (!$match.Success) { throw "Missing $Symbol in $Labels." }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
}

$probeStart = Get-LinkAddress $kernelLabels '_deskos_probe_start'
$stackTop = Get-LinkAddress $kernelLabels '_deskos_kernel_stack_top'
$stackStart = $stackTop - 0x03AE
if ($probeStart + 0x200 -gt $stackStart) { throw "Probe overlaps stack." }
$probeBase = '-D,__PROBE_START__=0x{0:X4}' -f $probeStart
$probe = Join-Path $buildDir 'ramprobe.prg'
& $cl65 -t c128 -Wl $probeBase -C (Join-Path $projectRoot 'cfg\deskos-probe.cfg') -o $probe `
    (Join-Path $projectRoot 'src\runtime\expanded-probe.s') `
    (Join-Path $projectRoot 'src\kernel\reu.s') `
    (Join-Path $projectRoot 'src\runtime\geo-probe.s')
if ($LASTEXITCODE) { throw 'CC65 could not compile the expanded memory probe.' }
$probeSize = (Get-Item -LiteralPath $probe).Length - 2
$kernelSize = (Get-Item -LiteralPath $program).Length - 2
& $cl65 -t c128 -O -D "KERNEL_IMAGE_SIZE=${kernelSize}u" `
    -D ('DESKOS_PROBE_START=0x{0:X4}u' -f $probeStart) `
    -D "REU_DRIVER_SIZE=$reuDriverSize" -D "GEO_DRIVER_SIZE=$geoDriverSize" -D "EXPANDED_PROBE_SIZE=$probeSize" `
    -C (Join-Path $projectRoot 'cfg\deskos-boot.cfg') -o $boot `
    (Join-Path $projectRoot 'src\runtime\deskos-boot-crt0.s') `
    (Join-Path $projectRoot 'src\kernel\deskosk-keyboard.s') `
    (Join-Path $projectRoot 'src\runtime\deskos-boot.c')
if ($LASTEXITCODE -ne 0) { throw 'CC65 could not compile BOOT.' }

# Extract the segment table; LOADADDR is the PRG file prefix, not a RAM segment.
$mapText = [IO.File]::ReadAllText($map)
$segmentTable = [regex]::Match($mapText, '(?ms)^Segment list:\s*\r?\n(.*?)^Exports list').Groups[1].Value
$segments = [regex]::Matches($segmentTable, '(?m)^([A-Z][A-Z0-9_]*)[ \t]+([0-9A-F]{6})[ \t]+([0-9A-F]{6})[ \t]+([0-9A-F]{6})[ \t]+[0-9A-F]{5}\s*$')
if ('STARTUP' -notin @($segments | ForEach-Object { $_.Groups[1].Value })) {
    throw 'Cannot read the segment table in boot.map.'
}
$memoryRows = foreach ($segment in $segments) {
    $name, $start, $end, $size = $segment.Groups[1..4].Value
    if ($name -ne 'LOADADDR' -and $size -ne '000000') {
        $endAddress = [Convert]::ToInt32($end, 16)
        if ($endAddress -ge $probeStart) {
            throw "Kernel segment $name overlaps the probe."
        }
        '    {{ "{0}", 0x{1}, 0x{2}, 0 }},' -f $name, $start, $end
    }
}
$memoryRows += @(
    '    { TXT_MEM_VIC_BACKUP, 0x0400, 0x05F6, 0 },'
    '    { "M: DRV", 0x1300, 0x13FF, 0 },'
    ('    {{ TXT_MEM_KERNEL_STACK, 0x{0:X4}, 0x{1:X4}, 0 }},' -f $stackStart, ($stackTop - 1))
    ('    {{ TXT_MEM_FREE, 0x{0:X4}, 0x{1:X4}, 1 }},' -f $probeStart, ($stackStart - 1))
    # The boot loader runs in this range before releasing it to DESK-OS.
    ('    {{ TXT_MEM_FREE, 0x{0:X4}, 0xBFFF, 1 }},' -f $stackTop)
)
Set-Content -LiteralPath $memoryInclude -Value ($memoryRows | Sort-Object {
    [Convert]::ToInt32([regex]::Match($_, '0x([0-9A-F]+)').Groups[1].Value, 16)
}) -Encoding Ascii

function Get-AppRamSize([string] $Labels, [int] $LoadAddress) {
    return (Get-LinkAddress $Labels '__APP_STACK_TOP__') - $LoadAddress
}

$tuiDisplay = Join-Path $projectRoot 'src\lib\deskosk-tui.c'
$tuiDialogs = Join-Path $projectRoot 'src\lib\tui-service.c'
$tuiMenus = @('deskosk-menu.c', 'deskosk-picker.c', 'deskosk-picker-filter.s' | ForEach-Object {
    Join-Path $projectRoot "src\lib\$_"
})
$musicSource = Join-Path $projectRoot 'src\apps\music.c'
$sidplayerSource = Join-Path $projectRoot 'src\apps\sidplayer.c'
foreach ($app in 'shell', 'hello', 'mem', 'copy', 'chkdsk', 'help', 'run128', 'run64') {
    $appSource = Join-Path $projectRoot "src\apps\$app.c"
    $appRaw = Join-Path $buildDir "$app.raw"
    $appCmd = Join-Path $buildDir "$app.cmd"
    $labels = Join-Path $buildDir "$app.lbl"
    $extraSources = @()
    $appFlags = @()
    $utility = $app -ne 'shell'
    if ($utility) { $extraSources += Join-Path $projectRoot 'src\apps\utility.c' }
    if ($app -eq 'chkdsk') {
        $extraSources += Join-Path $projectRoot 'src\apps\chkdsk-reu.c'
    }
    if ($app -in 'run128', 'run64') {
        $appSource = Join-Path $projectRoot 'src\apps\run-native.c'
        $mode = $app.Substring(3)
        $extraSources += Join-Path $projectRoot "src\runtime\deskos-native$mode.s"
        if ($app -eq 'run64') { $appFlags = @('-D', 'DESKOS_RUN64') }
    }
    & $cl65 -t c128 -O @appFlags -Wa '-D,DESKOS_APP_INITLIB=1' -I $buildDir -C $bank1Cfg -Ln $labels -o $appRaw $appSource $bank1Crt0 @extraSources
    if ($LASTEXITCODE -ne 0) { throw "CC65 could not compile application $app." }

    $ram = Get-AppRamSize $labels 0x1000
    if ($ram -gt 0xA000) { throw "$app overlaps the shared console." }
    & (Join-Path $projectRoot 'tools\make-cmd-program.ps1') `
        -InputFile $appRaw -OutputFile $appCmd -Bank BANK1 -LoadAddress 0x1000 -RamSize $ram -LanguageId $languageId -Utility:$utility
}

foreach ($app in 'edit', 'compose', 'basic', 'basrun', 'play', 'control') {
    $appRaw = Join-Path $buildDir "$app.raw"
    $appCmd = Join-Path $buildDir "$app.cmd"
    $labels = Join-Path $buildDir "$app.lbl"
    $extraSources = @((Join-Path $projectRoot 'src\apps\file-progress.c'))
    $linkFlags = @()
    $appFlags = @()
    $packageFlags = @{}
    $source = Join-Path $projectRoot "src\apps\$app.c"
    if ($app -eq 'control') {
        $extraSources = @()
    } elseif ($app -eq 'compose') {
        $extraSources += @($musicSource, $sidplayerSource)
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x0200')
    } elseif ($app -eq 'edit') {
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x01C0')
    } elseif ($app -eq 'basic') {
        $source = Join-Path $projectRoot 'src\apps\edit.c'
        $appFlags = @('-D', 'DESKOS_BASIC_EDITOR')
        $extraSources += @((Join-Path $projectRoot 'src\apps\basic-compile.c'), (Join-Path $projectRoot 'src\apps\basic-vm.c'))
    } elseif ($app -eq 'play') {
        $extraSources = @($musicSource, $sidplayerSource)
        $appFlags = @('-D', 'MUS_PLAYER')
        $linkFlags = @('-Wl', '-D,__STACKSIZE__=0x0200')
        $packageFlags.KeepScreen = $true
    } else {
        $extraSources = @((Join-Path $projectRoot 'src\apps\basic-vm.c'))
    }
    $extraSources += $tuiDisplay
    if ($app -in 'edit', 'basic', 'compose') {
        $extraSources += @($tuiDialogs) + $tuiMenus
        $appFlags += @('-D', 'DESKOS_DISPLAY_BOX')
    }
    & $cl65 -t c128 -O @linkFlags @appFlags -C $bank1Cfg -Ln $labels -o $appRaw `
        $source $bank1Crt0 @extraSources
    if ($LASTEXITCODE -ne 0) { throw "CC65 could not compile $app." }
    & (Join-Path $projectRoot 'tools\make-cmd-program.ps1') `
        -InputFile $appRaw -OutputFile $appCmd -Bank BANK1 -LoadAddress 0x1000 `
        -RamSize (Get-AppRamSize $labels 0x1000) -LanguageId $languageId @packageFlags
}

& $cl65 -t c128 -C (Join-Path $projectRoot 'cfg\deskos-boot-sector.cfg') -o $bootSector `
    (Join-Path $projectRoot 'src\runtime\deskos-boot-sector.s')
if ($LASTEXITCODE -ne 0) { throw 'CC65 could not compile the autoboot sector.' }

if (Test-Path $disk) { Remove-Item -LiteralPath $disk -Force }
$c1541 = Join-Path $viceBin 'c1541.exe'
& $c1541 -format 'desk-os,co' d71 $disk
if ($LASTEXITCODE -ne 0) { throw 'VICE c1541 could not format the D71 image.' }
& (Join-Path $projectRoot 'tools\make-boot-sector.ps1') -DiskImage $disk -BootSector $bootSector

& $c1541 -attach $disk `
    -write $boot boot `
    -write $program kernel `
    -write (Join-Path $buildDir 'shell.cmd') shell.cmd `
    -write $probe ramprobe `
    -write (Join-Path $buildDir 'reu.drv') reu.drv `
    -write (Join-Path $buildDir 'geo.drv') geo.drv `
    -write (Join-Path $buildDir 'hello.cmd') hello.cmd `
    -write (Join-Path $buildDir 'mem.cmd') mem.cmd `
    -write (Join-Path $buildDir 'chkdsk.cmd') chkdsk.cmd `
    -write (Join-Path $buildDir 'copy.cmd') copy.cmd `
    -write (Join-Path $buildDir 'help.cmd') help.cmd `
    -write (Join-Path $buildDir 'run128.cmd') run128.cmd `
    -write (Join-Path $buildDir 'run64.cmd') run64.cmd `
    -write (Join-Path $buildDir 'edit.cmd') edit.cmd `
    -write (Join-Path $buildDir 'compose.cmd') compose.cmd `
    -write (Join-Path $buildDir 'basic.cmd') basic.cmd `
    -write (Join-Path $buildDir 'basrun.cmd') basrun.cmd `
    -write (Join-Path $projectRoot 'examples\basic\circuit.bas') circuit.bas `
    -write (Join-Path $projectRoot 'examples\basic\sky-arc.bas') sky-arc.bas `
    -write (Join-Path $buildDir 'control.cmd') control.cmd `
    -write (Join-Path $buildDir 'play.cmd') play.cmd
if ($LASTEXITCODE -ne 0) { throw "VICE c1541 could not create the D71 image." }

# c1541 -write imports raw host files as PRG. Mark the BASIC sources as SEQ
# in the directory, leaving their byte streams and block chains intact.
$sourceNames = @('CIRCUIT.BAS', 'SKY-ARC.BAS')
$image = [IO.File]::ReadAllBytes($disk)
$directoryTrack = 357 * 256
$sector = 1
$visited = @{}
while (!$visited.ContainsKey($sector) -and $sector -gt 0 -and $sector -lt 19) {
    $visited[$sector] = $true
    $block = $directoryTrack + $sector * 256
    for ($slot = 0; $slot -lt 8; ++$slot) {
        $entry = $block + $slot * 32 + 2
        if ($image[$entry] -ne 0x82) { continue }
        $name = [Text.Encoding]::GetEncoding(28591).GetString($image, $entry + 3, 16).TrimEnd([char]0xa0)
        if ($name -in $sourceNames) {
            $image[$entry] = 0x81
            $sourceNames = @($sourceNames | Where-Object { $_ -ne $name })
        }
    }
    if ($image[$block] -ne 18) { break }
    $sector = [int]$image[$block + 1]
}
if ($sourceNames.Count) { throw "Missing BASIC files in the D71 directory: $sourceNames" }
[IO.File]::WriteAllBytes($disk, $image)

Write-Host "Image created: $disk"
Write-Host 'Start DESK-OS with run-vice-reu or run-vice-georam. Use run-vice to test without expansion.'
if ($buildMusic) { & (Join-Path $projectRoot 'tools\make-music-disk.ps1') -ViceBin $ViceBin }
