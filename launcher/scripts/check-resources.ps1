# Read the effective Windows resources without starting the executable.
param([Parameter(Mandatory)][string[]]$Paths)
$ErrorActionPreference = "Stop"
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class EvoResource {
[DllImport("kernel32",CharSet=CharSet.Unicode)] public static extern IntPtr LoadLibraryEx(string p,IntPtr h,int f);
[DllImport("kernel32",CharSet=CharSet.Unicode)] public static extern IntPtr FindResource(IntPtr h,int n,int t);
[DllImport("kernel32")] public static extern IntPtr LoadResource(IntPtr h,IntPtr r);
[DllImport("kernel32")] public static extern IntPtr LockResource(IntPtr h);
[DllImport("kernel32")] public static extern int SizeofResource(IntPtr h,IntPtr r);
[DllImport("kernel32")] public static extern bool FreeLibrary(IntPtr h);
}
'@

foreach ($path in $Paths) {
    $file = Get-Item -LiteralPath $path
    $module = [EvoResource]::LoadLibraryEx($file.FullName, 0, 2)
    if (!$module) { throw "Cannot read $path" }
    try {
        $resource = [EvoResource]::FindResource($module, 1, 24)
        if (!$resource) { throw "Missing manifest in $path" }
        $size = [EvoResource]::SizeofResource($module, $resource)
        $ptr = [EvoResource]::LockResource([EvoResource]::LoadResource($module, $resource))
        $xml = [Runtime.InteropServices.Marshal]::PtrToStringUTF8($ptr, $size)
        foreach ($required in @('Microsoft.Windows.Common-Controls', 'level="asInvoker"', '<longPathAware>true</longPathAware>')) {
            if (!$xml.Contains($required)) { throw "Missing $required in $path" }
        }
        $icons = @(1..6 | Where-Object { [EvoResource]::FindResource($module, $_, 3) -ne 0 })
        if ($icons.Count -ne 6) { throw "Missing icon sizes in $path" }
        $icon = [Drawing.Icon]::ExtractAssociatedIcon($file.FullName)
        if (!$icon) { throw "Cannot extract icon from $path" }
        Write-Host "$($file.Name) $($file.VersionInfo.ProductVersion) - manifest OK, 6 icons, extracted $($icon.Width)px"
        $icon.Dispose()
    } finally {
        [void][EvoResource]::FreeLibrary($module)
    }
}
