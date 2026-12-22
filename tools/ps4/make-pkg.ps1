<#
.SYNOPSIS
  Packs the LegacyEX PS4 build into an installable homebrew .pkg (OpenOrbis tools).

.DESCRIPTION
  Stages eboot.bin, the PS4 system files (param.sfo, icon, right.sprx, sce_module) and the game
  content, writes the pkg.gp4 project, and runs PkgTool.Core pkg_build.

  The content folder is the "assets" folder that tools/prepare.py makes from your own Wii U
  dumps. It ships in the package as /app0/content, which is where the PS4 build looks.
  A package built with game content holds Nintendo/Mojang data: keep it for your own console.

.EXAMPLE
  .\tools\ps4\make-pkg.ps1 -Eboot build\ps4\eboot.bin -Content assets
.EXAMPLE
  .\tools\ps4\make-pkg.ps1 -Eboot build\ps4\eboot.bin -NoContent     # package only the executable, to test install and start-up
#>
[CmdletBinding()]
param(
    [string]$Eboot = (Join-Path $PSScriptRoot "eboot.bin"),
    [string]$Content,
    [switch]$NoContent,
    [string]$OutDir = (Join-Path $PSScriptRoot "pkg"),
    [string]$Icon,
    # Optional 1920x1080 PNG shown behind the game on the home screen and while it starts.
    [string]$Background,
    [string]$Title = "LegacyEX PS4 (test build)",
    [ValidatePattern('^[A-Z]{4}\d{5}$')][string]$TitleId = "LGCY00001",
    [ValidatePattern('^[A-Z0-9]{16}$')][string]$Label = "LEGACYEXPS400000",
    [ValidatePattern('^\d{2}\.\d{2}$')][string]$Version = "01.00",
    # Space (MiB) the system reserves for /download0, the app's own writable folder.
    [ValidateRange(0, 4096)][int]$DownloadDataMB = 256,
    [string]$Toolchain = $(if ($env:OO_PS4_TOOLCHAIN) { $env:OO_PS4_TOOLCHAIN } else { "$env:LOCALAPPDATA\Programs\OpenOrbis\OpenOrbis\PS4Toolchain" }),
    # Folder holding the .NET Core 3.0 runtime PkgTool.Core needs. Default: the first of
    # %LOCALAPPDATA%\Programs\dotnet-3.0 and DOTNET_ROOT that has it.
    [string]$DotnetRoot
)

$ErrorActionPreference = "Stop"

function Restore-Dotnet { if (Test-Path variable:script:savedDotnetRoot) { $env:DOTNET_ROOT = $script:savedDotnetRoot } }
function Fail([string]$message) { Restore-Dotnet; Write-Error $message; exit 1 }

if (-not $NoContent -and -not $Content) { Fail "Give -Content <prepared assets folder>, or -NoContent for an executable-only test package." }
if ($NoContent -and $Content) { Fail "Use either -Content or -NoContent, not both." }
if (-not (Test-Path $Eboot -PathType Leaf)) { Fail "eboot.bin not found: $Eboot" }
if ($Content -and -not (Test-Path $Content -PathType Container)) { Fail "Content folder not found: $Content" }
$tools = Join-Path $Toolchain "bin\windows"
$pkgTool = Join-Path $tools "PkgTool.Core.exe"
if (-not (Test-Path $pkgTool)) { Fail "PkgTool.Core.exe not found under $tools; check -Toolchain / OO_PS4_TOOLCHAIN." }
function Test-Dotnet3([string]$root) { $root -and (Test-Path (Join-Path $root "shared\Microsoft.NETCore.App\3.0.*")) }
if (-not $DotnetRoot) {
    $DotnetRoot = @("$env:LOCALAPPDATA\Programs\dotnet-3.0", $env:DOTNET_ROOT) | Where-Object { Test-Dotnet3 $_ } | Select-Object -First 1
}
if (-not (Test-Dotnet3 $DotnetRoot)) { Fail ".NET Core 3.0 runtime not found; give -DotnetRoot <folder with shared\Microsoft.NETCore.App\3.0.x>." }
# Only for this script's PkgTool runs; the user's own DOTNET_ROOT is left as it was afterwards.
$savedDotnetRoot = $env:DOTNET_ROOT
$env:DOTNET_ROOT = $DotnetRoot

$sample = Join-Path $Toolchain "samples\hello_world"
if (-not $Icon) { $Icon = Join-Path $sample "sce_sys\icon0.png" }
$contentId = "IV0000-$TitleId" + "_00-$Label"

function Invoke-PkgTool {
    & $pkgTool @args
    if ($LASTEXITCODE -ne 0) { Fail "PkgTool.Core $($args[0]) failed (exit $LASTEXITCODE)" }
}

# 1. Stage the package tree.
$stage = Join-Path $OutDir "stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force (Join-Path $stage "sce_sys\about"), (Join-Path $stage "sce_module") | Out-Null
Copy-Item $Eboot (Join-Path $stage "eboot.bin")
Copy-Item $Icon (Join-Path $stage "sce_sys\icon0.png")
if ($Background) { Copy-Item $Background (Join-Path $stage "sce_sys\pic1.png") }
Copy-Item (Join-Path $sample "sce_sys\about\right.sprx") (Join-Path $stage "sce_sys\about\right.sprx")
Get-ChildItem (Join-Path $sample "sce_module") -Filter *.prx | Copy-Item -Destination (Join-Path $stage "sce_module")
if ($Content) {
    Write-Host "Copying content from $Content ..."
    $null = robocopy $Content (Join-Path $stage "content") /E /NFL /NDL /NJH /NJS /NP
    if ($LASTEXITCODE -ge 8) { Fail "Copying content failed (robocopy exit $LASTEXITCODE)" }
}

# 2. param.sfo, with the same entries as the OpenOrbis sample Makefile.
$sfo = Join-Path $stage "sce_sys\param.sfo"
Invoke-PkgTool sfo_new $sfo
Invoke-PkgTool sfo_setentry $sfo APP_TYPE --type Integer --maxsize 4 --value 1
Invoke-PkgTool sfo_setentry $sfo APP_VER --type Utf8 --maxsize 8 --value $Version
Invoke-PkgTool sfo_setentry $sfo ATTRIBUTE --type Integer --maxsize 4 --value 0
Invoke-PkgTool sfo_setentry $sfo CATEGORY --type Utf8 --maxsize 4 --value gd
Invoke-PkgTool sfo_setentry $sfo CONTENT_ID --type Utf8 --maxsize 48 --value $contentId
Invoke-PkgTool sfo_setentry $sfo DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value $DownloadDataMB
Invoke-PkgTool sfo_setentry $sfo SYSTEM_VER --type Integer --maxsize 4 --value 0
Invoke-PkgTool sfo_setentry $sfo TITLE --type Utf8 --maxsize 128 --value $Title
Invoke-PkgTool sfo_setentry $sfo TITLE_ID --type Utf8 --maxsize 12 --value $TitleId
Invoke-PkgTool sfo_setentry $sfo VERSION --type Utf8 --maxsize 8 --value $Version

# 3. pkg.gp4 project. Written here rather than by create-gp4, whose --files list would overflow
#    the Windows command line with a full game's content.
function Escape-Xml([string]$text) { [System.Security.SecurityElement]::Escape($text) }
$stageFull = (Resolve-Path $stage).Path.TrimEnd('\') + '\'
function Get-Relative([string]$path) { $path.Substring($stageFull.Length).Replace('\', '/') }

$sb = New-Object System.Text.StringBuilder
[void]$sb.AppendLine('<?xml version="1.0"?>')
[void]$sb.AppendLine('<psproject xmlns:xsd="http://www.w3.org/2001/XMLSchema" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" fmt="gp4" version="1000">')
[void]$sb.AppendLine('  <volume>')
[void]$sb.AppendLine('    <volume_type>pkg_ps4_app</volume_type>')
[void]$sb.AppendLine('    <volume_id>PS4VOLUME</volume_id>')
[void]$sb.AppendLine("    <volume_ts>$((Get-Date).ToString('yyyy-MM-dd HH:mm:ss'))</volume_ts>")
[void]$sb.AppendLine("    <package content_id=`"$contentId`" passcode=`"00000000000000000000000000000000`" storage_type=`"digital50`" app_type=`"full`" />")
[void]$sb.AppendLine('    <chunk_info chunk_count="1" scenario_count="1">')
[void]$sb.AppendLine('      <chunks><chunk id="0" layer_no="0" label="Chunk #0" /></chunks>')
[void]$sb.AppendLine('      <scenarios default_id="0"><scenario id="0" type="sp" initial_chunk_count="1" label="Scenario #0">0</scenario></scenarios>')
[void]$sb.AppendLine('    </chunk_info>')
[void]$sb.AppendLine('  </volume>')
[void]$sb.AppendLine('  <files img_no="0">')
$fileCount = 0
foreach ($file in Get-ChildItem $stage -Recurse -File) {
    $rel = Escape-Xml (Get-Relative $file.FullName)
    [void]$sb.AppendLine("    <file targ_path=`"$rel`" orig_path=`"$rel`" />")
    $fileCount++
}
[void]$sb.AppendLine('  </files>')
[void]$sb.AppendLine('  <rootdir>')
function Add-Dirs([string]$dir, [string]$indent) {
    foreach ($sub in Get-ChildItem $dir -Directory | Sort-Object Name) {
        $name = Escape-Xml $sub.Name
        if (Get-ChildItem $sub.FullName -Directory) {
            [void]$sb.AppendLine("$indent<dir targ_name=`"$name`">")
            Add-Dirs $sub.FullName "$indent  "
            [void]$sb.AppendLine("$indent</dir>")
        } else {
            [void]$sb.AppendLine("$indent<dir targ_name=`"$name`" />")
        }
    }
}
Add-Dirs $stage '    '
[void]$sb.AppendLine('  </rootdir>')
[void]$sb.AppendLine('</psproject>')
$gp4 = Join-Path $stage "pkg.gp4"
[System.IO.File]::WriteAllText($gp4, $sb.ToString(), (New-Object System.Text.UTF8Encoding $false))

# 4. Build the package. pkg_build resolves orig_path from the working directory.
Push-Location $stage
try {
    Invoke-PkgTool pkg_build pkg.gp4 (Resolve-Path $OutDir).Path
} finally {
    Pop-Location
}
Remove-Item $gp4
$pkg = Join-Path $OutDir "$contentId.pkg"
if (-not (Test-Path $pkg)) { Fail "pkg_build finished but $pkg is missing" }
Restore-Dotnet
$size = (Get-Item $pkg).Length
Write-Host ("Built {0} ({1:N1} MB, {2} files). Title ID {3}." -f $pkg, ($size / 1MB), $fileCount, $TitleId)
