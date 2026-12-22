param(
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string] $Name,
    [ValidatePattern('^[a-zA-Z0-9\\ ]*$')][string] $Keys = '',
    [int] $Cycles = 200000000,
    [string] $ViceBin = 'D:\temp\GTK3VICE-3.9-win64\bin'
)
$ErrorActionPreference = 'Stop'
# GTK can show a window again after SW_HIDE. Never use the interactive
# desktop, even when creating a private desktop fails.
if (-not ('DeskOsViceTest' -as [type])) {
Add-Type -TypeDefinition @"
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;
public static class DeskOsViceTest {
    [StructLayout(LayoutKind.Sequential, CharSet=CharSet.Unicode)]
    struct Startup {
        public int size;
        public string reserved, desktop, title;
        public int x,y,width,height,cols,rows,fill,flags;
        public short show,bytes;
        public IntPtr extra,input,output,error;
    }
    [StructLayout(LayoutKind.Sequential)]
    struct Info { public IntPtr process, thread; public int pid, tid; }
    [DllImport("user32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr CreateDesktop(string name, IntPtr device, IntPtr mode, int flags, int access, IntPtr security);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr h);
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern bool CreateProcess(string exe, StringBuilder args, IntPtr pa, IntPtr ta,
        bool inherit, int flags, IntPtr env, string cwd, ref Startup start, out Info info);
    [DllImport("kernel32.dll")] static extern uint WaitForSingleObject(IntPtr h, uint ms);
    [DllImport("kernel32.dll")] static extern bool TerminateProcess(IntPtr h, uint code);
    [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
    public static void Capture(string exe, string args, string cwd) {
        Startup s = new Startup();
        s.size = Marshal.SizeOf(s);
        s.desktop = "DeskOsTest" + Guid.NewGuid().ToString("N");
        s.flags = 1; // STARTF_USESHOWWINDOW, SW_HIDE
        IntPtr zero = IntPtr.Zero;
        IntPtr desktop = CreateDesktop(s.desktop,zero,zero,0,0x1ff,zero);
        if (desktop == zero) throw new Win32Exception(Marshal.GetLastWin32Error());
        try {
            Info p;
            if (!CreateProcess(exe,new StringBuilder(args),zero,zero,false,0x08000000,
                               zero,cwd,ref s,out p)) throw new Win32Exception(Marshal.GetLastWin32Error());
            CloseHandle(p.thread);
            try {
                if (WaitForSingleObject(p.process,90000) != 0) {
                    TerminateProcess(p.process,1);
                    WaitForSingleObject(p.process,5000);
                    throw new TimeoutException("Isolated VICE test timed out.");
                }
            } finally { CloseHandle(p.process); }
        } finally { CloseDesktop(desktop); }
    }
}
"@
}
$build = Join-Path (Split-Path -Parent $PSScriptRoot) 'build'
$disk = Get-ChildItem -LiteralPath $build -File | Where-Object { $_.Name -in 'desk-os.d71','desk-os-next.d71' } |
    Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
if (!$disk) { throw 'Build the system disk first.' }
$exe = Join-Path $ViceBin 'x128.exe'
$id = [guid]::NewGuid().ToString('N')
$copy = Join-Path $build "$id.d71"
$shot = Join-Path $build "$id.png"
Copy-Item -LiteralPath $disk.FullName -Destination $copy
try {
    # Start with blank, nonpersistent GeoRAM. Y confirms its initial format.
    $line = '"{0}" -default -keymap 0 +mouse +sound -warp -80col -VDC16KB -drive8type 1571 -8 "{1}" +reu -georam -georamsize 512 -controlport1device 3 -controlport2device 1 -joydev2 1 -keybuf-delay 55 -keybuf "y{2}" -limitcycles {3} -exitscreenshot "{4}"' -f $exe,$copy,$Keys,$Cycles,$shot
    [DeskOsViceTest]::Capture($exe,$line,$ViceBin)
    if (!(Test-Path -LiteralPath $shot)) { throw 'VICE did not produce a screenshot.' }
    Move-Item -LiteralPath $shot -Destination (Join-Path $build "test-$Name.png") -Force
} finally {
    Remove-Item -LiteralPath $copy -Force
}
