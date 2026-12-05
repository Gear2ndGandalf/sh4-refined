<#
.SYNOPSIS
    Installs, updates or uninstalls SH4 Refined (a winmm.dll mod for Silent Hill 4: The Room, GOG v7).

.DESCRIPTION
    Run it from the unpacked release folder (the one holding payload.manifest.csv), with the game closed.
    Install / update:
      - finds the game (-GameDir, else the GOG registry entry, else the default GOG folder, else a folder picker),
      - checks SILENT HILL 4.exe (GOG v7 md5) and goggame-1141086411.info,
      - refuses while the game runs, when the folder is not writable or when less than 250 MB are free (the write
        test makes a temporary file that Windows removes again; under -WhatIf it is skipped, so nothing is created),
      - checks every file of the package (md5) before anything is changed,
      - backs up every file it replaces to SH4Refined\original\<yyyyMMdd-HHmmss>\ (never over an old backup),
      - copies the files, reads each one back (md5), writes SH4Refined\install.manifest.csv (what it installed, what
        it replaced, what it found and kept) and reads it back; if any of that fails it undoes this run's copies and
        puts the earlier manifest back.
    Update rule: a file is replaced only when it is absent or its md5 is a known SH4 Refined md5 (known_md5.csv);
    any other file is left alone and reported. dgVoodoo.conf is never replaced once it exists (the Renderer row
    switches it in game: it is your choice); one that was there before the installer ran is recorded "kept" and
    -Uninstall leaves it. A winmm.dll or d3d9.dll of another mod is backed up and replaced on a fresh install, with a
    warning (-NoRenderer keeps another d3d9.dll).
    Every row of an existing install.manifest.csv is checked first (a game-relative path inside the game folder, no
    "..", no protected file, a known status, an md5); one bad row and nothing is changed.
    Never touched: SH4Refined.ini (in the game folder and in SH4Refined\), your preview pictures (*mine*), logs\,
    save\, textures\, your own content in SH4Refined\custom\ (the install makes that folder, empty, when it is
    missing, and says what is in it), the picture dumps in SH4Refined\custom_dump\ and SH4Refined\widescreen_dump\,
    and the diagnostic files in SH4Refined\diag\.
    SH4 Refined itself moves your settings, logs and F7 pictures into SH4Refined\ at the next game start (the old
    SH4Refined.ini in the game folder is copied there once and kept). The how-to for your own content is
    SH4Refined\custom_example\README.txt (an ordinary package file: replaced on update, removed by -Uninstall).
    The installer never writes through a junction or link below the game folder: it refuses first.

    Uninstall (-Uninstall): sends the files the manifest lists as installed ("ours") to the Recycle Bin when their
    md5 still matches, puts back the files the install replaced (from SH4Refined\original\), leaves the "kept" ones,
    asks before removing your settings, logs and preview pictures, SH4 Refined's sound markers (SH4Refined.muted,
    SH4Refined.muted.adopted), your own content (SH4Refined\custom\), the picture dumps (SH4Refined\custom_dump\,
    SH4Refined\widescreen_dump\) and the diagnostic files (SH4Refined\diag\). Every answer is "no" unless you type y.
    It never touches save\. It refuses (nothing changed) when the manifest has a row it cannot trust (see above). It
    never follows a junction or link: one in SH4Refined\logs\, SH4Refined\custom\, SH4Refined\diag\ (or on the way to
    any file) is left out with a warning, and what it points to is not touched.

    v3.70 TOOLS: when the package holds tools.manifest.csv (and Tools\), the installer also puts SH4 Content Manager
    (SH4Refined\Content Manager\) and SH4 Texture Studio (SH4Refined\Texture Studio\) in place. Every tool file is
    checked (size, md5) before anything is changed, and every row of each tool's install.manifest.csv after the copy.
    Content Manager: app\, the launcher, README.txt and install.manifest.csv are removed and copied new; runtime\ only
    when its manifest rows changed. Texture Studio: the launcher, README.txt, app\painter, app\runtime, app\tools and
    the other program files in app\ are replaced. NEVER touched: the Content Manager's data\ and settings.json,
    SH4Refined\SH4 Content Manager.lnk, SH4Refined\SH4Refined.ini.cmbak, Texture Studio's app\data\. The run is refused
    while the game, the Content Manager (127.0.0.1:8790..8810) or Texture Studio (127.0.0.1:8310..8329) runs.
    -Uninstall removes the tools' program files (Recycle Bin), asks (default No) before removing the Content
    Manager's data\ and settings.json and Texture Studio's app\data\, removes the Content Manager shortcut only when it
    points to the installed launcher, and leaves SH4Refined.ini.cmbak.
    v3.70.1 NO DOWNGRADE: before a tool is put in place its INSTALLED version is read (Content Manager:
    SH4Refined\Content Manager\app\server.py APP_VERSION; Texture Studio: SH4Refined\Texture Studio\app\painter\
    server.py VERSION) and compared (major.minor.patch, as numbers) with the version this package carries. A tool that
    is NEWER than the package is skipped whole (no file written, its records untouched) with an info line; one whose
    version cannot be read is kept too. -ReplaceTools overrides both skips.
    v3.71 PICTURE GUIDES: each tool may carry our own guide files beside its program files (GETTING_STARTED.html,
    guide.css, img\<name>.png; names A-Za-z0-9_-, html / css up to 1 MB, a picture up to 8 MB; nothing else is accepted
    there). They are units like the other top-level files: installed, replaced on an update (the whole img\ folder, so a
    picture the new guide no longer has is removed), recorded in tools.install.csv and removed by -Uninstall. They are
    not in the tool's own install.manifest.csv. A tool kept by the no-downgrade rule keeps its guide too.
    v3.72 VC++ RUNTIME: when the 32-bit Microsoft Visual C++ 2015-2022 Redistributable (msvcp140.dll / vcruntime140.dll in
    SysWOW64, or System32 on 32-bit Windows) is missing, the installer WARNS (GOG's d3d8.dll needs it) and goes on.

.PARAMETER ReplaceTools
    Install the package's tools even when the installed one is newer than the package's, or when its version cannot
    be read (a downgrade or a forced replace). Program files only: the tools' data is never touched.
.PARAMETER GameDir
    The Silent Hill 4 folder (the one with SILENT HILL 4.exe). Found automatically when left out.
.PARAMETER Update
    Replace only absent files and SH4 Refined's own files, even when no earlier SH4 Refined is found (default:
    automatic).
.PARAMETER Uninstall
    Remove SH4 Refined (see above).
.PARAMETER NoRenderer
    Leave out the optional dgVoodoo2 renderer (d3d9.dll, dgVoodoo.conf, SH4Refined\dgVoodoo\).
.PARAMETER TidyOldLayout
    Move (never delete) the old copies of SH4 Refined's own files that v3.65 and older kept in the game folder
    (fonts\, dgVoodoo_variants\, SH4Refined_preview_stock.*) into SH4Refined\original\<time>\root\. Only files whose
    md5 is a known SH4 Refined md5 are moved, and only when the new copy is in place. Without the switch you are asked
    (default: no).
.EXAMPLE
    Install-SH4Refined.cmd -WhatIf
    Shows what would be done and changes nothing.
.EXAMPLE
    Install-SH4Refined.cmd -GameDir "D:\Games\Silent Hill 4" -NoRenderer
#>
[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [string]$GameDir,
    [switch]$Update,
    [switch]$Uninstall,
    [switch]$NoRenderer,
    [switch]$TidyOldLayout,
    # v3.70: leave the tools (Content Manager, Texture Studio) alone: neither installed nor uninstalled.
    [switch]$NoTools,
    # v3.70: only the tools (install / update, or with -Uninstall remove only them): the game files and SH4Refined's
    # own manifest are not touched. The mod author's install script uses it; players use the plain install.
    [switch]$ToolsOnly,
    # v3.70.1: install the bundled tools even when the installed one is newer (or its version cannot be read).
    [switch]$ReplaceTools,
    # TEST ONLY (hidden): the ports probed for a running Content Manager / Texture Studio (default 8790..8810 / 8310..8329).
    [Parameter(DontShow = $true)][int[]]$TestCmPorts,
    [Parameter(DontShow = $true)][int[]]$TestTsPorts,
    # TEST ONLY (hidden): accept this md5 for SILENT HILL 4.exe instead of GOG v7's (a fake game folder).
    [Parameter(DontShow = $true)][string]$TestExeMd5,
    # TEST ONLY (hidden): "recycle" by moving into this folder instead of the Windows Recycle Bin.
    [Parameter(DontShow = $true)][string]$TestRecycleDir,
    # TEST ONLY (hidden): this run's aside folder is named .sh4r_old_<this> instead of using the process id (collision test).
    [Parameter(DontShow = $true)][string]$TestAsideTag,
    # TEST ONLY (hidden, needs -TestExeMd5): answer "yes" to every question (the tests run without a console).
    [Parameter(DontShow = $true)][switch]$TestYes,
    # TEST ONLY (hidden): the folder holding msvcp140.dll / vcruntime140.dll for the VC++ runtime warning (a fixture) instead of SysWOW64 / System32.
    [Parameter(DontShow = $true)][string]$TestSystemDir
)

Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'

# ---------------------------------------------------------------------------------------------------------------
# Constants
# ---------------------------------------------------------------------------------------------------------------
$GogId          = '1141086411'
$GogRegKey      = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1141086411'
$GogDefaultDir  = 'C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4'
$ExeName        = 'SILENT HILL 4.exe'
$ExeMd5GogV7    = '15A85581ECA3D0664089C440B0ACADA1'
$MinFreeMB      = 250
$OwnDirName     = 'SH4Refined'
$PeMinVersion   = [version]'1.26.1'
$GameFolderSrc  = @('Game folder files', 'game')                         # zip name, then the repo's packaging\ name
$RendererSrc    = @('Optional - Renderer (dgVoodoo2)', 'renderer')
$KeepIfPresent  = @('dgVoodoo.conf')                                     # the user's renderer choice: never replaced
$OldLayoutDirs  = @{ 'fonts' = 'SH4Refined\fonts'; 'dgVoodoo_variants' = 'SH4Refined\dgVoodoo' }
$OldLayoutStock = 'SH4Refined_preview_stock.*'                           # root -> SH4Refined\preview\
# install.manifest.csv statuses: ours = installed by SH4 Refined (-Uninstall recycles it while its md5 matches);
# replaced = there before, backed up and replaced (-Uninstall puts it back); kept = there before and left as it was
# (a dgVoodoo.conf the player already had; -Uninstall leaves it).
$ManifestStatuses = @('ours', 'replaced', 'kept')
# v3.68: the player's own content (the dll only reads it; the installer makes the empty folder and never touches what
# is in it), the kind folders inside it (any other sub-folder is a pack; one starting with "_" is off), and the dll's
# picture dumps (written for the player to paint; never touched either). All are protected (Test-Protected).
$CustomRel      = 'SH4Refined\custom'
$CustomKinds    = @('widescreen', 'textures', 'fonts', 'presets', 'preview')
$DumpRels       = @('SH4Refined\custom_dump', 'SH4Refined\widescreen_dump')
# v3.68 MERGE: the dll's diagnostic files (InterpDiag: SH4Refined_pacing.csv and the frame dumps; written only when the
# hidden [Window] InterpDiag asks), protected and asked at -Uninstall like the dumps.
$DiagRel        = 'SH4Refined\diag'
# v3.70: the tools shipped with SH4 Refined. Package: Tools\<Src>\... + tools.manifest.csv (tool,path,size,md5; paths
# relative to the tool folder, backslashes). Installed: SH4Refined\<Dir>\... ; the record of what was installed (unit
# = a top-level program file or folder of the tool) is SH4Refined\tools.install.csv. UserPaths are the user's own
# data inside the tool folder: never written, moved or removed except by -Uninstall after a "yes". Deep = a top-level
# folder whose sub-folders are separate units (Texture Studio's app\: painter, runtime, tools replaced, data kept).
# Skippable = a unit that is left alone when its install.manifest.csv rows did not change (Content Manager runtime\).
$ToolsManifestName = 'tools.manifest.csv'
$ToolsSrcTop       = 'Tools'
$ToolsRecordRel    = 'SH4Refined\tools.install.csv'
$ToolDefs = [ordered]@{
    cm = @{ Key = 'cm'; Name = 'SH4 Content Manager'; Dir = 'Content Manager'; Src = 'Content Manager'
            UserPaths = @('data', 'settings.json'); Deep = @(); Skippable = @('runtime'); Ports = (8790..8810)
            VersionRel = 'app\server.py'; VersionRx = '^APP_VERSION = ''(\d+)\.(\d+)\.(\d+)''\r?$' }
    ts = @{ Key = 'ts'; Name = 'SH4 Texture Studio'; Dir = 'Texture Studio'; Src = 'Texture Studio'
            UserPaths = @('app\data'); Deep = @('app'); Skippable = @(); Ports = (8310..8329)
            VersionRel = 'app\painter\server.py'; VersionRx = '^VERSION = ''(\d+)\.(\d+)\.(\d+)''\r?$' }
}
$CmLnkRel   = 'SH4Refined\SH4 Content Manager.lnk'
$CmBakRel   = 'SH4Refined\SH4Refined.ini.cmbak'

$script:PkgDir   = $PSScriptRoot
$script:Warnings = New-Object System.Collections.ArrayList
$script:Stamp    = Get-Date -Format 'yyyyMMdd-HHmmss'
$script:BackupDir = $null
$script:Done     = New-Object System.Collections.ArrayList
$script:Known    = @{}
$script:PkgVersion = '?'
$script:Game     = ''

# ---------------------------------------------------------------------------------------------------------------
# Small helpers
# ---------------------------------------------------------------------------------------------------------------

# Prints one line of progress.
function Write-Info([string]$Text) { Write-Host $Text }

# Prints and remembers a warning (repeated in the summary).
function Write-Warn([string]$Text) {
    [void]$script:Warnings.Add($Text)
    Write-Host ('WARNING: ' + $Text) -ForegroundColor Yellow
}

# v3.72: GOG's d3d8.dll needs the 32-bit "Microsoft Visual C++ 2015-2022 Redistributable (x86)" (also on 64-bit Windows).
# A missing runtime only WARNS (the install goes on); the 32-bit runtime lives in SysWOW64 on 64-bit Windows, else in System32.
function Test-VcRuntime {
    try {
        $dir = $TestSystemDir
        if (-not $dir) {
            $win = $env:WINDIR; if (-not $win) { $win = 'C:\Windows' }
            $dir = if ([Environment]::Is64BitOperatingSystem) { Join-Path $win 'SysWOW64' } else { Join-Path $win 'System32' }
        }
        $miss = @('msvcp140.dll', 'vcruntime140.dll' | Where-Object { -not [System.IO.File]::Exists((Join-Path $dir $_)) })
        if ($miss.Count) {
            Write-Warn ('The Microsoft Visual C++ 2015-2022 Redistributable (x86) looks missing ({0} not found in {1}). GOG''s d3d8.dll needs it (the 32-bit one, even on 64-bit Windows); without it the game may not start. Get it from https://aka.ms/vs/17/release/vc_redist.x86.exe . The install goes on.' -f ($miss -join ', '), $dir)
        }
    } catch { }
}

# The md5 of a file as upper-case hex, or '' when it does not exist. (.NET, not Get-FileHash: in Windows
# PowerShell 5.1 Get-FileHash obeys -WhatIf and then returns nothing.)
function Get-Md5([string]$Path) {
    if (-not [System.IO.File]::Exists($Path)) { return '' }
    $alg = [System.Security.Cryptography.MD5]::Create()
    $fs = [System.IO.File]::Open($Path, 'Open', 'Read', 'Read')
    try { return ([System.BitConverter]::ToString($alg.ComputeHash($fs))).Replace('-', '') }
    finally { $fs.Dispose(); $alg.Dispose() }
}

# Full path of a game-relative path (backslashes).
function Get-GamePath([string]$Rel) { return [System.IO.Path]::Combine($script:Game, $Rel) }

# Makes sure the parent folder of a file exists (.NET: not affected by -WhatIf / -Confirm preferences).
function New-ParentDir([string]$Path) {
    $parent = [System.IO.Path]::GetDirectoryName($Path)
    if (-not [System.IO.Directory]::Exists($parent)) { [void][System.IO.Directory]::CreateDirectory($parent) }
}

# True for paths the installer must never write, move or remove on its own (the user's data): the settings, logs,
# save\, textures\, the preview pictures (*mine*), and (v3.68) SH4Refined\custom\ (the player's own content: the dll
# only reads it), SH4Refined\custom_dump\ and SH4Refined\widescreen_dump\ (the dll's picture dumps for the player to
# paint), and (v3.68 MERGE) SH4Refined\diag\ (the dll's diagnostic files). The path is compared the way Windows
# reads it: empty parts and the dots / spaces that end a part are dropped first ("SH4Refined\\custom.\x" is
# "SH4Refined\custom\x"); the folders themselves count too.
function Test-Protected([string]$Rel) {
    $r = (@($Rel.ToLowerInvariant().Split('\') | ForEach-Object { $_.TrimEnd('.', ' ') } | Where-Object { $_ -ne '' }) -join '\')
    if ($r -eq 'sh4refined.ini' -or $r -eq 'sh4refined\sh4refined.ini') { return $true }
    # v3.70: the tools' user data (Content Manager data\ + settings.json + shortcut + ini backup, Texture Studio app\data\)
    foreach ($top in 'save', 'textures', 'logs', 'sh4refined\logs', 'sh4refined\custom', 'sh4refined\custom_dump',
                     'sh4refined\widescreen_dump', 'sh4refined\diag', 'sh4refined\content manager\data',
                     'sh4refined\content manager\settings.json', 'sh4refined\sh4 content manager.lnk',
                     'sh4refined\sh4refined.ini.cmbak', 'sh4refined\texture studio\app\data') {  # v3.68 MERGE: + diag
        if ($r -eq $top -or $r.StartsWith($top + '\')) { return $true }
    }
    $leaf = [System.IO.Path]::GetFileName($r)
    if ($leaf -like 'sh4refined_preview_mine*' -or $leaf -like '*.ini' -or $leaf -like '*.cmbak') { return $true }
    return $false
}

# Asks a yes / no question; "no" when there is no console to ask (redirected input, -NonInteractive).
function Read-YesNo([string]$Question) {
    if ($TestYes) {
        Write-Info "$Question [y/N] -> Y (test mode)"
        return $true
    }
    if ([Console]::IsInputRedirected -or -not [Environment]::UserInteractive) {
        Write-Info "$Question [y/N] -> N (no console input)"
        return $false
    }
    try { $a = Read-Host "$Question [y/N]" } catch { return $false }
    return ($a -match '^\s*(y|yes)\s*$')
}

# Reads a CSV file whose lines starting with '#' are comments; returns the rows and the '# key=value' comments.
function Read-CommentedCsv([string]$Path) {
    $meta = @{}
    $lines = New-Object System.Collections.ArrayList
    foreach ($l in [System.IO.File]::ReadAllLines($Path)) {
        if ($l -match '^#\s*([A-Za-z_]+)=(.*)$') { $meta[$Matches[1]] = $Matches[2].Trim(); continue }
        if ($l.StartsWith('#') -or $l.Trim() -eq '') { continue }
        [void]$lines.Add($l)
    }
    $rows = @()
    if ($lines.Count -gt 1) { $rows = @($lines | ConvertFrom-Csv) }
    return @{ Rows = $rows; Meta = $meta }
}

# Rejects a manifest path that is absolute, climbs out of the game folder or is the user's data. Also refused (v3.68):
# '~' (8.3 short names such as SH4REF~1), wildcards, control characters and a path part that is empty, '.' or ends in
# a space or dot (Windows would read such a path as another one, e.g. one under SH4Refined\custom\).
function Assert-SafeRel([string]$Rel) {
    $badSeg = $false
    if (-not [string]::IsNullOrEmpty($Rel)) {
        foreach ($seg in $Rel.Split('\')) { if ($seg -eq '' -or $seg -eq '.' -or $seg.Trim() -ne $seg -or $seg.EndsWith('.')) { $badSeg = $true } }
    }
    if ([string]::IsNullOrEmpty($Rel) -or $Rel.IndexOfAny([char[]]'/:~*?"<>|') -ge 0 -or $Rel -match '[\x00-\x1F]' -or
        $Rel.StartsWith('\') -or $badSeg -or
        ($Rel -split '\\' -contains '..')) { throw "the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv has a bad path: '$Rel')" }
    if (Test-Protected $Rel) { throw "the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv names a protected file: '$Rel')" }
}

# Why a game-relative path read from install.manifest.csv may not be used ('' = it may). Refused: empty; '/', ':',
# '~' (8.3 short names such as SAVE~1), wildcards or control characters; a leading '\'; an empty, '.', '..' or
# space / dot-ended segment; a protected file (Test-Protected); SH4Refined\original\ or the manifest itself; a path that
# is not exactly <game folder>\<path> after GetFullPath; a junction or symbolic link on the way (the game folder itself
# may be one). With -Backup the path is relative to SH4Refined\ and must lie under SH4Refined\original\ (only read).
function Get-ManifestPathError([string]$Rel, [switch]$Backup) {
    if ([string]::IsNullOrEmpty($Rel)) { return 'empty path' }
    if ($Rel.IndexOfAny([char[]]'/:~*?"<>|') -ge 0 -or $Rel -match '[\x00-\x1F]') { return 'a character a game-relative path never has' }
    if ($Rel.StartsWith('\')) { return 'an absolute path' }
    foreach ($seg in $Rel.Split('\')) {
        if ($seg -eq '' -or $seg -eq '.' -or $seg -eq '..' -or $seg.Trim() -ne $seg -or $seg.EndsWith('.')) {
            return "a bad path part '$seg' (empty, '.', '..' or ending in a space or dot)"
        }
    }
    $root = $script:Game.TrimEnd('\') + '\'
    if ($Backup) {
        if (-not $Rel.ToLowerInvariant().StartsWith('original\')) { return 'a backup outside SH4Refined\original\' }
        $want = "$OwnDirName\$Rel"
    } else {
        $low = $Rel.ToLowerInvariant()
        if (Test-Protected $Rel) { return 'a protected file (settings, logs, save\, textures\, your preview pictures, your own content, the picture dumps or the diagnostic files)' }
        if ($low.StartsWith('sh4refined\original\') -or $low -eq 'sh4refined\install.manifest.csv') { return 'the installer''s own backups or manifest' }
        $want = $Rel
    }
    try { $full = [System.IO.Path]::GetFullPath([System.IO.Path]::Combine($root, $want)) } catch { return 'not a valid path' }
    if (-not $full.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase) -or
        -not [string]::Equals($full.Substring($root.Length), $want, [System.StringComparison]::OrdinalIgnoreCase)) {
        return 'outside the game folder'
    }
    $p = $root.TrimEnd('\')
    foreach ($seg in $want.Split('\')) {
        $p = $p + '\' + $seg
        if (-not ([System.IO.File]::Exists($p) -or [System.IO.Directory]::Exists($p))) { break }
        if (([System.IO.File]::GetAttributes($p) -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) { return "a junction or link on the way ($p)" }
    }
    return ''
}

# Throws (nothing changed) when any row of an install manifest cannot be trusted: a missing column, an unknown status,
# an md5 that is not 32 hex digits, a bad path (Get-ManifestPathError) or, for "replaced" rows, a bad backup path.
function Assert-InstallManifest($Rows, [string]$Name) {
    $bad = New-Object System.Collections.ArrayList
    foreach ($r in $Rows) {
        $cols = @($r.PSObject.Properties | ForEach-Object { $_.Name })
        $miss = @('path', 'md5', 'status', 'backup' | Where-Object { $cols -notcontains $_ })
        if ($miss.Count) { throw "$Name has no column $($miss -join ', '): it was not written by this installer. Nothing changed." }
        $why = ''
        if ($ManifestStatuses -notcontains [string]$r.status) { $why = "unknown status '$($r.status)'" }
        elseif ([string]$r.md5 -notmatch '^[0-9A-Fa-f]{32}$') { $why = "bad md5 '$($r.md5)'" }
        else { $why = Get-ManifestPathError ([string]$r.path) }
        if (-not $why -and $r.status -eq 'replaced') {
            $why = Get-ManifestPathError ([string]$r.backup) -Backup
            if ($why) { $why = "backup '$($r.backup)': $why" }
        }
        if ($why) { [void]$bad.Add("'$($r.path)' ($($r.status)): $why") }
    }
    if ($bad.Count) {
        foreach ($b in $bad) { Write-Host "  bad row: $b" -ForegroundColor Red }
        throw ("$Name has $($bad.Count) row(s) that cannot be trusted (listed above; changed by hand or by another " +
               "program?). Nothing changed. Put the file right (or restore it) and run again.")
    }
}

# The first junction, symbolic link or other reparse point on the way from the game folder to a full path inside it
# (each existing part below the game folder, the last one included; the game folder itself may be one), '' = none.
# The attributes are those of the link itself (never followed).
function Get-LinkOnPath([string]$Full) {
    $p = $script:Game.TrimEnd('\')
    if ($Full.Length -le $p.Length) { return '' }
    foreach ($seg in $Full.Substring($p.Length).TrimStart('\').Split('\')) {
        if ($seg -eq '') { continue }
        $p = $p + '\' + $seg
        try { $attr = [System.IO.File]::GetAttributes($p) } catch { break }      # does not exist (yet): nothing to follow
        if (($attr -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) { return $p }
    }
    return ''
}

# Throws unless the full path is inside the game folder (and inside $Under, when given) and no part of it below the
# game folder, the file itself included, is a junction or link. With no link on the way the path is the file it
# names, so the target cannot lie outside. The last check before anything is sent to the Recycle Bin.
function Assert-InGame([string]$Path, [string]$Under = '') {
    $full = [System.IO.Path]::GetFullPath($Path)
    foreach ($dir in @($script:Game, $Under)) {
        if (-not $dir) { continue }
        $root = $dir.TrimEnd('\') + '\'
        if (-not $full.StartsWith($root, [System.StringComparison]::OrdinalIgnoreCase) -or $full.Length -le $root.Length) {
            throw "refused: '$Path' is not inside '$($dir.TrimEnd('\'))'"
        }
    }
    $link = Get-LinkOnPath $full
    if ($link) { throw "refused: '$Path' goes through a junction or link ($link); it and what it points to are left as they are" }
}

# Every file under $Dir without entering a junction or link: a linked folder or file is left out with a warning
# (SH4 Refined never makes one; it and what it points to are not touched). '' list when $Dir itself is behind a link.
function Get-FilesNoLinks([string]$Dir) {
    $out = New-Object System.Collections.ArrayList
    $link = Get-LinkOnPath ([System.IO.Path]::GetFullPath($Dir))
    if ($link) { Write-Warn "left out: $link is a junction or link (not followed; it and what it points to are not touched)"; return @() }
    $stack = New-Object System.Collections.Stack
    $stack.Push((New-Object System.IO.DirectoryInfo($Dir)))
    while ($stack.Count -gt 0) {
        $di = $stack.Pop()
        foreach ($e in $di.GetFileSystemInfos()) {
            if (($e.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) {
                Write-Warn "left out: $($e.FullName) is a junction or link (not followed; it and what it points to are not touched)"
                continue
            }
            if ($e -is [System.IO.DirectoryInfo]) { $stack.Push($e) } else { [void]$out.Add($e.FullName) }
        }
    }
    return $out.ToArray()
}

# ---------------------------------------------------------------------------------------------------------------
# The game folder
# ---------------------------------------------------------------------------------------------------------------

# Finds the game folder: -GameDir, the GOG registry entry, the default GOG folder, then a folder picker.
function Find-GameDir {
    if ($GameDir -and $GameDir.Contains('"')) {
        throw ('The -GameDir folder has a " in it. A backslash just before the closing quote (as in "D:\Games\Silent ' +
               'Hill 4\") hides the quote and every option after it: leave out the last backslash. Nothing changed.')
    }
    if ($GameDir) { return $GameDir.TrimEnd('\') }
    $reg = Get-ItemProperty -LiteralPath $GogRegKey -Name 'path' -ErrorAction SilentlyContinue
    if ($reg -and $reg.path -and (Test-Path -LiteralPath (Join-Path $reg.path $ExeName))) {
        Write-Info "Found the game through GOG's entry in Windows."
        return $reg.path.TrimEnd('\')
    }
    if (Test-Path -LiteralPath (Join-Path $GogDefaultDir $ExeName)) { return $GogDefaultDir }
    if ([Console]::IsInputRedirected) { throw 'Silent Hill 4 was not found: give its folder with -GameDir "<folder>".' }
    Write-Info 'Silent Hill 4 was not found automatically: choose its folder (the one with SILENT HILL 4.exe).'
    Add-Type -AssemblyName System.Windows.Forms
    $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
    $dlg.Description = 'Choose the Silent Hill 4 folder (the one with SILENT HILL 4.exe)'
    if ($dlg.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) { throw 'No folder chosen: nothing changed.' }
    return $dlg.SelectedPath.TrimEnd('\')
}

# Checks that the folder holds the GOG v7 game.
function Assert-GameFolder {
    $exe = Get-GamePath $ExeName
    if (-not [System.IO.File]::Exists($exe)) { throw "$ExeName is not in '$script:Game': is this the Silent Hill 4 folder?" }
    $want = $ExeMd5GogV7
    if ($TestExeMd5) { $want = $TestExeMd5.ToUpperInvariant(); Write-Warn "TEST MODE: the exe md5 is checked against $want" }
    $have = Get-Md5 $exe
    if ($have -ne $want) {
        throw "$ExeName has md5 $have, not GOG v7's ($ExeMd5GogV7). SH4 Refined needs the GOG version (v7): nothing changed."
    }
    if (-not [System.IO.File]::Exists((Get-GamePath "goggame-$GogId.info"))) {
        throw "goggame-$GogId.info is missing: SH4 Refined needs the GOG version of Silent Hill 4. Nothing changed."
    }
}

# Refuses while the game runs from this folder (or from a folder that cannot be read: refused to be safe).
# A copy running from another folder is reported only.
function Assert-GameClosed {
    $exe = (Get-GamePath $ExeName).ToLowerInvariant()
    foreach ($p in @(Get-Process -Name 'SILENT HILL 4' -ErrorAction SilentlyContinue)) {
        $path = $null
        try { $path = $p.Path } catch { }
        if (-not $path -or $path.ToLowerInvariant() -eq $exe) { throw 'Silent Hill 4 is running: close it first. Nothing changed.' }
        Write-Info "Note: a Silent Hill 4 from another folder is running ($path); this folder is not in use."
    }
}

# Refuses when the folder (and SH4Refined\ if it exists) cannot be written. Never asks for administrator rights.
# The test file .sh4r_install_probe<n>.tmp is made new (CreateNew: never over an existing file of that name; a taken
# name is skipped) and delete-on-close (Windows removes it when the handle closes, even if the run is stopped); a
# second handle must be allowed to delete it (the install replaces and removes files). The finally block closes both
# and removes the file if it is still there. Under -WhatIf nothing is created: the test is skipped (and said so).
function Assert-Writable {
    if ($WhatIfPreference) {
        Write-Info 'WhatIf: the write test is skipped (it would create a file); the real run makes it.'
        return
    }
    $dirs = @($script:Game)
    $own = Get-GamePath $OwnDirName
    if ([System.IO.Directory]::Exists($own)) { $dirs += $own }
    foreach ($d in $dirs) {
        $probe = ''
        $fs = $null
        $fs2 = $null
        try {
            for ($i = 0; $i -lt 20 -and -not $fs; $i++) {
                $name = '.sh4r_install_probe.tmp'
                if ($i) { $name = ".sh4r_install_probe$i.tmp" }
                $try = [System.IO.Path]::Combine($d, $name)
                if ([System.IO.File]::Exists($try) -or [System.IO.Directory]::Exists($try)) { continue }   # not ours
                try {
                    $fs = New-Object System.IO.FileStream($try, [System.IO.FileMode]::CreateNew, [System.IO.FileAccess]::Write,
                                                          [System.IO.FileShare]::Delete, 1, [System.IO.FileOptions]::DeleteOnClose)
                    $probe = $try
                } catch {
                    if ([System.IO.File]::Exists($try)) { continue }       # made by someone else just now: next name
                    throw
                }
            }
            if (-not $fs) { throw 'no free name for the write test file' }
            $fs.WriteByte(0)
            $fs.Flush()
            $fs2 = New-Object System.IO.FileStream($probe, [System.IO.FileMode]::Open, [System.Security.AccessControl.FileSystemRights]::Delete,
                                                   ([System.IO.FileShare]::ReadWrite -bor [System.IO.FileShare]::Delete), 1,
                                                   [System.IO.FileOptions]::None)
        } catch {
            $msg = $_.Exception.Message
            if ($_.Exception.InnerException) { $msg = $_.Exception.InnerException.Message }
            throw ("The folder '$d' is not writable: the installer needs administrator rights there. It never asks " +
                   "for them itself: run Install-SH4Refined.cmd from an administrator command prompt, or copy the files " +
                   "by hand (README.txt). Nothing changed. ($msg)")
        } finally {
            if ($fs2) { $fs2.Dispose() }
            if ($fs) { $fs.Dispose() }                                     # delete-on-close removes the test file
            if ($probe -and [System.IO.File]::Exists($probe)) {
                try { [System.IO.File]::Delete($probe) }
                catch { Write-Warn "could not remove the test file $probe (delete it by hand)" }
            }
        }
    }
}

# Refuses when the game's drive has less than $MinFreeMB free.
function Assert-FreeSpace([long]$ToolBytes = 0) {
    $root = [System.IO.Path]::GetPathRoot($script:Game)
    if ($root -notmatch '^[A-Za-z]:\\$') { Write-Warn "free space not checked ($root is not a drive letter)"; return }
    $free = (New-Object System.IO.DriveInfo($root)).AvailableFreeSpace / 1MB
    $need = $MinFreeMB + [long][Math]::Ceiling(2 * $ToolBytes / 1MB)         # v3.70: a tool update holds the old and the new copy
    if ($free -lt $need) { throw ("Only {0:N0} MB are free on {1}; the installer needs {2} MB. Nothing changed." -f $free, $root, $need) }
}

# Finds Playable Eileen and warns when its plugin is older than v1.26.1 (it then reads only the root ini).
# Its files are only read.
function Test-PlayableEileen {
    $ini = Get-GamePath 'SH4PlayableEileen.ini'
    $logs = @((Get-GamePath 'SH4EileenWeapons.log'), (Get-GamePath 'SH4EileenWeapons.prev.log'))
    if (-not ([System.IO.File]::Exists($ini) -or [System.IO.File]::Exists($logs[0]))) { return }
    $ver = $null
    foreach ($l in $logs) {
        if (-not [System.IO.File]::Exists($l)) { continue }
        $head = Get-Content -LiteralPath $l -TotalCount 5 -ErrorAction SilentlyContinue
        foreach ($line in $head) { if ($line -match 'SH4EileenWeapons v(\d+\.\d+\.\d+)') { $ver = [version]$Matches[1]; break } }
        if ($ver) { break }
    }
    if (-not $ver) {
        Write-Warn "Playable Eileen found (version not readable): it needs v$PeMinVersion or later to read SH4Refined\SH4Refined.ini."
    } elseif ($ver -lt $PeMinVersion) {
        Write-Warn ("Playable Eileen v$ver found: v$PeMinVersion or later is needed (older versions read only the " +
                    "SH4Refined.ini in the game folder, which SH4 Refined no longer updates). Update Playable Eileen.")
    } else {
        Write-Info "Playable Eileen v$ver found: it reads SH4Refined\SH4Refined.ini (ok). Its files are not changed."
    }
}

# ---------------------------------------------------------------------------------------------------------------
# The package
# ---------------------------------------------------------------------------------------------------------------

# Finds the package file of a manifest row (Game folder files\ first, then the optional renderer folder).
function Find-PayloadSource([string]$Rel) {
    foreach ($top in ($GameFolderSrc + $RendererSrc)) {
        $p = [System.IO.Path]::Combine([System.IO.Path]::Combine($script:PkgDir, $top), $Rel)
        if ([System.IO.File]::Exists($p)) { return $p }
    }
    return $null
}

# Reads payload.manifest.csv (path, md5, size, role) and checks every selected file's size and md5 first.
function Read-Payload {
    $mf = [System.IO.Path]::Combine($script:PkgDir, 'payload.manifest.csv')
    if (-not [System.IO.File]::Exists($mf)) { throw "payload.manifest.csv is not next to the installer ($script:PkgDir): unpack the whole zip first." }
    $csv = Read-CommentedCsv $mf
    $script:PkgVersion = '?'
    if ($csv.Meta.ContainsKey('version')) { $script:PkgVersion = $csv.Meta['version'] }
    $items = New-Object System.Collections.ArrayList
    foreach ($r in $csv.Rows) {
        Assert-SafeRel $r.path
        if ($r.role -notin 'core', 'renderer', 'widescreen') {
            throw "the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv: unknown role '$($r.role)' for $($r.path))"
        }
        if ($NoRenderer -and $r.role -eq 'renderer') { continue }
        $src = Find-PayloadSource $r.path
        if (-not $src) { throw "the package is incomplete: $($r.path) is missing. Unpack the whole zip again. Nothing changed." }
        $len = (New-Object System.IO.FileInfo($src)).Length
        $md5 = Get-Md5 $src
        if ($len -ne [long]$r.size -or $md5 -ne $r.md5.ToUpperInvariant()) {
            throw "the package is damaged: download the zip again. Nothing changed. ($($r.path): md5 $md5, size $len; expected $($r.md5), $($r.size))"
        }
        [void]$items.Add([pscustomobject]@{ Rel = $r.path; Md5 = $md5; Role = $r.role; Src = $src })
    }
    if ($items.Count -eq 0) { throw 'the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv lists no files)' }
    Write-Info ("Package v{0}: {1} file(s) checked (md5)." -f $script:PkgVersion, $items.Count)
    return $items
}

# Reads known_md5.csv (path, md5, source): every md5 SH4 Refined ever shipped, by file name.
function Read-KnownMd5 {
    $script:Known = @{}
    $kf = [System.IO.Path]::Combine($script:PkgDir, 'known_md5.csv')
    if (-not [System.IO.File]::Exists($kf)) { Write-Warn 'known_md5.csv is missing: only identical files count as SH4 Refined''s.'; return }
    foreach ($r in (Read-CommentedCsv $kf).Rows) {
        $leaf = [System.IO.Path]::GetFileName($r.path).ToLowerInvariant()
        if (-not $script:Known.ContainsKey($leaf)) { $script:Known[$leaf] = @{} }
        $script:Known[$leaf][$r.md5.ToUpperInvariant()] = $true
    }
}

# True when the md5 is one SH4 Refined shipped under that file name.
function Test-KnownMd5([string]$Rel, [string]$Md5) {
    $leaf = [System.IO.Path]::GetFileName($Rel).ToLowerInvariant()
    return ($script:Known.ContainsKey($leaf) -and $script:Known[$leaf].ContainsKey($Md5))
}

# ---------------------------------------------------------------------------------------------------------------
# Install / update
# ---------------------------------------------------------------------------------------------------------------

# Reads SH4Refined\install.manifest.csv (or -Path: the new one before it goes in place); empty list when absent.
# Every row is checked (Assert-InstallManifest): one bad row and the run stops before any change.
function Read-InstallManifest([string]$Path) {
    $p = $Path
    if (-not $p) { $p = Get-GamePath "$OwnDirName\install.manifest.csv" }
    if (-not [System.IO.File]::Exists($p)) { return @() }
    $rows = @((Read-CommentedCsv $p).Rows)
    Assert-InstallManifest $rows "SH4Refined\install.manifest.csv"
    return $rows
}

# Decides per payload file: copy (absent), same, replace (ours, older), replace-foreign (fresh install only),
# keep (dgVoodoo.conf present), skip (not ours, update rule).
function Get-InstallPlan($Items, [bool]$UpdateRule) {
    $plan = New-Object System.Collections.ArrayList
    foreach ($it in $Items) {
        $dst = Get-GamePath $it.Rel
        $cur = Get-Md5 $dst
        $known = ($cur -ne '' -and (Test-KnownMd5 $it.Rel $cur))
        if ($cur -eq '')              { $act = 'copy' }
        elseif ($cur -eq $it.Md5)     { $act = 'same' }
        elseif ($KeepIfPresent -contains [System.IO.Path]::GetFileName($it.Rel)) { $act = 'keep' }
        elseif ($known)               { $act = 'replace' }
        elseif ($UpdateRule)          { $act = 'skip' }
        else                          { $act = 'replace-foreign' }
        [void]$plan.Add([pscustomobject]@{ Item = $it; Action = $act; Cur = $cur; Known = $known; Backup = '' })
    }
    return $plan
}

# Lists the root copies of the old layout (v3.65 and before) whose md5 is SH4 Refined's and whose new copy exists
# (or will exist after this run).
function Get-TidyList($Plan) {
    $willExist = @{}
    foreach ($p in $Plan) { if ($p.Action -ne 'skip') { $willExist[$p.Item.Rel.ToLowerInvariant()] = $true } }
    $list = New-Object System.Collections.ArrayList
    $cands = New-Object System.Collections.ArrayList
    $skipped = New-Object System.Collections.ArrayList
    foreach ($d in $OldLayoutDirs.Keys) {
        $full = Get-GamePath $d
        if (-not [System.IO.Directory]::Exists($full)) { continue }
        # v3.68 (IN368-002): a junction or link at the old folder (or above it) is never entered or tidied
        $lk = Get-LinkOnPath $full
        if ($lk) { if (-not $skipped.Contains($lk)) { [void]$skipped.Add($lk) }; continue }
        foreach ($f in [System.IO.Directory]::GetFiles($full)) {
            $leaf = [System.IO.Path]::GetFileName($f)
            [void]$cands.Add(@("$d\$leaf", "$($OldLayoutDirs[$d])\$leaf"))
        }
    }
    foreach ($f in [System.IO.Directory]::GetFiles($script:Game, $OldLayoutStock)) {
        $leaf = [System.IO.Path]::GetFileName($f)
        [void]$cands.Add(@($leaf, "SH4Refined\preview\$leaf"))
    }
    foreach ($c in $cands) {
        if ((Test-Protected $c[0]) -or (Test-Protected $c[1])) { continue }    # v3.68 guard: never the user's data
        # v3.68 (IN368-002): every source (each folder level and the file itself) and the destination must be a plain
        # path; a link is left out and named, never read or moved (what it points to may be the user's own data)
        $lk = Get-LinkOnPath (Get-GamePath $c[0])
        if (-not $lk) { $lk = Get-LinkOnPath (Get-GamePath $c[1]) }
        if ($lk) { if (-not $skipped.Contains($lk)) { [void]$skipped.Add($lk) }; continue }
        $md5 = Get-Md5 (Get-GamePath $c[0])
        if (-not (Test-KnownMd5 $c[0] $md5)) { continue }                       # the user's own file: stays
        $newExists = [System.IO.File]::Exists((Get-GamePath $c[1])) -or $willExist.ContainsKey($c[1].ToLowerInvariant())
        if (-not $newExists) { continue }                                       # the old copy is still the only one
        [void]$list.Add([pscustomobject]@{ Rel = $c[0]; Md5 = $md5; NewRel = $c[1] })
    }
    foreach ($l in $skipped) { Write-Warn "tidy: left out $l (a junction or link; not followed, nothing under it is moved)" }
    return $list
}

# Prints the plan.
function Show-Plan($Plan, $Tidy, [bool]$UpdateRule, [bool]$DoTidy) {
    $mode = 'fresh install'
    if ($UpdateRule) { $mode = 'update (only absent files and SH4 Refined''s own files are replaced)' }
    Write-Info "Game folder: $script:Game"
    Write-Info "Mode: $mode"
    $groups = $Plan | Group-Object Action
    foreach ($g in $groups) { Write-Info ("  {0,-16} {1} file(s)" -f $g.Name, $g.Count) }
    $wide = @($Plan | Where-Object { $_.Item.Role -eq 'widescreen' -and $_.Action -eq 'copy' })
    if ($wide.Count) { Write-Info ("  copy     SH4Refined\widescreen\ ({0} Wide Art file(s))" -f $wide.Count) }
    foreach ($p in $Plan) {
        if ($p.Item.Role -eq 'widescreen' -and $p.Action -eq 'copy') { continue }
        switch ($p.Action) {
            'copy'            { Write-Info "  copy     $($p.Item.Rel)" }
            'replace'         { Write-Info "  replace  $($p.Item.Rel) (an older SH4 Refined file, backed up first)" }
            'replace-foreign' { Write-Info "  REPLACE  $($p.Item.Rel) (a different file, not SH4 Refined's: backed up first, put back by -Uninstall)" }
            'keep'            { Write-Info "  keep     $($p.Item.Rel) (yours: the Renderer row's choice)" }
            'skip'            { Write-Info "  SKIP     $($p.Item.Rel) (changed, or not SH4 Refined's: left as it is)" }
        }
    }
    if ($Tidy.Count -gt 0) {
        $verb = 'found (left where they are; -TidyOldLayout moves them)'
        if ($DoTidy) { $verb = 'to move into SH4Refined\original\<time>\root\' }
        Write-Info ("Old copies of SH4 Refined's files in the game folder: {0} {1}" -f $Tidy.Count, $verb)
        foreach ($t in $Tidy) { Write-Info "  move     $($t.Rel) -> SH4Refined\original\<time>\root\$($t.Rel)" }
    }
    $bak = "SH4Refined\original\<date-time>\"
    foreach ($p in $Plan) {
        $rel = $p.Item.Rel
        if ($p.Action -eq 'replace-foreign') {
            if ($rel -eq 'winmm.dll') {
                Write-Warn ("winmm.dll in the game folder is not SH4 Refined's (another mod?): it is backed up to " +
                            "${bak}winmm.dll and replaced; that mod stops loading while SH4 Refined is installed. " +
                            '-Uninstall puts it back.')
            } elseif ($rel -eq 'd3d9.dll') {
                Write-Warn ("d3d9.dll in the game folder is not SH4 Refined's dgVoodoo2 (another renderer or wrapper, " +
                            "such as ReShade, DXVK or another mod's?): it is backed up to ${bak}d3d9.dll and replaced " +
                            "by dgVoodoo2 (SH4 Refined's optional renderer, switched by the Renderer row); the other " +
                            'tool stops working while SH4 Refined is installed. To keep yours: -Uninstall puts it back, ' +
                            'then install with -NoRenderer (-WhatIf shows this plan without changing anything).')
            } else {
                Write-Warn "$rel is not SH4 Refined's: it is backed up to $bak$rel and replaced. -Uninstall puts it back."
            }
        }
        if ($p.Action -eq 'skip' -and $rel -eq 'winmm.dll') {
            Write-Warn ('winmm.dll is not SH4 Refined''s and an update does not replace it: SH4 Refined is NOT active. ' +
                        'Remove that file and run the installer again.')
        }
        if ($p.Action -eq 'skip' -and $rel -eq 'd3d9.dll') {
            Write-Warn ('d3d9.dll is not SH4 Refined''s and an update does not replace it: the optional dgVoodoo2 renderer ' +
                        '(the Renderer row) is not active; the other d3d9.dll stays in use.')
        }
    }
}

# Returns a new, unused backup folder SH4Refined\original\<stamp>\ (never reuses an existing one).
function New-BackupDir {
    if ($script:BackupDir) { return $script:BackupDir }
    for ($i = 0; $i -lt 5; $i++) {
        $d = Get-GamePath "$OwnDirName\original\$script:Stamp"
        if (-not [System.IO.Directory]::Exists($d)) {
            [void][System.IO.Directory]::CreateDirectory($d)
            $script:BackupDir = $d
            return $d
        }
        Start-Sleep -Seconds 1
        $script:Stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    }
    throw 'could not find an unused backup folder name: nothing changed.'
}

# Copies a game file into the backup folder (never over an existing file) and checks the copy.
function Backup-GameFile([string]$Rel, [string]$Sub) {
    $dir = New-BackupDir
    $rel2 = $Rel
    if ($Sub) { $rel2 = "$Sub\$Rel" }
    $dst = [System.IO.Path]::Combine($dir, $rel2)
    if ([System.IO.File]::Exists($dst)) { throw "backup exists already: $dst" }
    New-ParentDir $dst
    [System.IO.File]::Copy((Get-GamePath $Rel), $dst, $false)
    if ((Get-Md5 $dst) -ne (Get-Md5 (Get-GamePath $Rel))) { throw "the backup of $Rel reads back wrong" }
    return "original\$script:Stamp\$rel2"
}

# Copies one payload file into the game folder and reads it back; remembers it for a rollback.
function Copy-Verified($Step) {
    $dst = Get-GamePath $Step.Item.Rel
    New-ParentDir $dst
    [void]$script:Done.Add($Step)                     # remembered first: a half-written file is undone too
    [System.IO.File]::Copy($Step.Item.Src, $dst, $true)
    $got = Get-Md5 $dst
    if ($got -ne $Step.Item.Md5) { throw "$($Step.Item.Rel) reads back as $got, not $($Step.Item.Md5)" }
}

# Undoes this run's copies: backed-up files are put back, files that were absent are removed again.
function Undo-Copies {
    for ($i = $script:Done.Count - 1; $i -ge 0; $i--) {
        $s = $script:Done[$i]
        $dst = Get-GamePath $s.Item.Rel
        try {
            if ($s.Backup) {
                [System.IO.File]::Copy((Get-GamePath "$OwnDirName\$($s.Backup)"), $dst, $true)
                Write-Info "  rolled back: $($s.Item.Rel) (restored)"
            } elseif ($s.Action -eq 'copy' -and [System.IO.File]::Exists($dst)) {
                [System.IO.File]::Delete($dst)        # a file this run created: removed again
                Write-Info "  rolled back: $($s.Item.Rel) (removed again)"
            }
        } catch { Write-Warn "rollback of $($s.Item.Rel) failed: $($_.Exception.Message)" }
    }
}

# Moves the old-layout root copies into SH4Refined\original\<stamp>\root\ (never replaces, never deletes).
function Invoke-Tidy($Tidy) {
    $n = 0
    foreach ($t in $Tidy) {
        try {
            Assert-InGame (Get-GamePath $t.Rel)                    # the last check: no link on the way (IN368-002)
            $dir = New-BackupDir
            $dst = [System.IO.Path]::Combine($dir, "root\$($t.Rel)")
            New-ParentDir $dst
            [System.IO.File]::Move((Get-GamePath $t.Rel), $dst)    # fails when the target exists: never replaces
            $n++
        } catch { Write-Warn "could not move $($t.Rel): $($_.Exception.Message) (left in place)" }
    }
    if ($n) { Write-Info "Moved $n old copy(ies) into SH4Refined\original\$script:Stamp\root\ (empty old folders are left)." }
}

# Writes SH4Refined\install.manifest.csv: this run's rows over the earlier ones (earlier "replaced" rows stay).
# A dgVoodoo.conf ($KeepIfPresent) is "ours" only when an install created it (this run's copy, or an earlier run's
# "ours" row, which stays); one that was there before is recorded "kept" and -Uninstall leaves it.
# The new text is written to a temp file, read back and checked (Assert-InstallManifest), then put in place and read
# back again; any failure throws (Invoke-Install then undoes the run). The temp file never stays.
function Write-InstallManifest($Plan, $Old) {
    $time = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
    $rows = [ordered]@{}
    foreach ($o in $Old) { $rows[("{0}|{1}" -f $o.path.ToLowerInvariant(), $o.status)] = $o }
    foreach ($p in $Plan) {
        $low = $p.Item.Rel.ToLowerInvariant()
        if ($p.Action -eq 'replace-foreign') {
            $rows["$low|replaced"] = [pscustomobject]@{
                path = $p.Item.Rel; md5 = $p.Cur; status = 'replaced'; version = ''; time = $time; backup = $p.Backup }
        }
        if ($KeepIfPresent -contains [System.IO.Path]::GetFileName($p.Item.Rel) -and $p.Action -ne 'copy') {
            if (-not $rows.Contains("$low|ours")) {         # not created by an install: the player's own file
                $rows["$low|kept"] = [pscustomobject]@{
                    path = $p.Item.Rel; md5 = $p.Cur; status = 'kept'; version = ''; time = $time; backup = '' }
            }
            continue
        }
        if ($p.Action -notin 'copy', 'same', 'replace', 'replace-foreign') { continue }
        if ($rows.Contains("$low|kept")) { $rows.Remove("$low|kept") }    # gone since, and created by this run
        $rows["$low|ours"] = [pscustomobject]@{
            path = $p.Item.Rel; md5 = $p.Item.Md5; status = 'ours'; version = $script:PkgVersion; time = $time; backup = $p.Backup }
    }
    $mf = Get-GamePath "$OwnDirName\install.manifest.csv"
    $text = "# SH4 Refined install manifest (written by Install-SH4Refined.ps1; -Uninstall reads it). ours = installed by`r`n" +
            "# SH4 Refined; replaced = a file that was there before (its backup is under SH4Refined\original\); kept = a`r`n" +
            "# file that was there before and was left as it is (-Uninstall leaves it too).`r`n" +
            (($rows.Values | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
    $tmp = "$mf.tmp$PID"
    try {
        [System.IO.File]::WriteAllText($tmp, $text, [System.Text.Encoding]::ASCII)
        if ([System.IO.File]::ReadAllText($tmp, [System.Text.Encoding]::ASCII) -cne $text) { throw 'the new install manifest reads back wrong' }
        $check = @(Read-InstallManifest $tmp)                 # the same checks -Uninstall makes
        if ($check.Count -ne $rows.Count) { throw "the new install manifest has $($check.Count) row(s), not $($rows.Count)" }
        if ([System.IO.File]::Exists($mf)) { [System.IO.File]::Replace($tmp, $mf, [NullString]::Value) } else { [System.IO.File]::Move($tmp, $mf) }
        if ([System.IO.File]::ReadAllText($mf, [System.Text.Encoding]::ASCII) -cne $text) { throw 'install.manifest.csv reads back wrong' }
    } finally {
        if ([System.IO.File]::Exists($tmp)) { try { [System.IO.File]::Delete($tmp) } catch { } }
    }
}

# Puts the install manifest back as it was before this run ($Had = there was one; $Saved = its copy, '' = no copy:
# then the copy itself failed before anything was changed).
function Undo-Manifest([bool]$Had, [string]$Saved) {
    $mf = Get-GamePath "$OwnDirName\install.manifest.csv"
    try {
        if ($Had) {
            if ($Saved -and (Get-Md5 $mf) -ne (Get-Md5 $Saved)) {
                [System.IO.File]::Copy($Saved, $mf, $true)
                Write-Info '  rolled back: SH4Refined\install.manifest.csv (the earlier one restored)'
            }
        } elseif ([System.IO.File]::Exists($mf)) {
            [System.IO.File]::Delete($mf)
            Write-Info '  rolled back: SH4Refined\install.manifest.csv (removed again)'
        }
    } catch { Write-Warn "rollback of SH4Refined\install.manifest.csv failed: $($_.Exception.Message)" }
}

# Says where the settings and the log are.
function Show-Locations {
    $sub = Get-GamePath "$OwnDirName\SH4Refined.ini"
    $root = Get-GamePath 'SH4Refined.ini'
    if ([System.IO.File]::Exists($sub)) {
        Write-Info "Settings: $sub"
    } elseif ([System.IO.File]::Exists($root)) {
        Write-Info ("Settings: your SH4Refined.ini in the game folder is copied to $sub at the next game start " +
                    "(the old one is kept, but no longer read).")
    } else {
        Write-Info "Settings: $sub (written at the first game start)."
    }
    Write-Info ("Log: " + (Get-GamePath "$OwnDirName\SH4Refined.log") + " (older ones in SH4Refined\logs\).")
}

# SH4Refined\custom\ (v3.68): the player's own content, which the dll only reads. With $Create the empty folder is made
# when it is missing (a folder only: no manifest row, so -Uninstall never lists it as ours); without it (-WhatIf) the
# run only says it would. Then one line counts what is in it (pack folders = sub-folders not starting with "_" and not
# named like a kind folder; files counted without entering a junction or link). Nothing inside is ever written, moved
# or removed. A file, junction or link of that name (or a link on the way) is left as it is, with a warning.
function Show-CustomFolder([bool]$Create) {
    $full = Get-GamePath $CustomRel
    $link = Get-LinkOnPath $full
    if ($link) {
        Write-Warn "$CustomRel goes through a junction or link ($link): left as it is (not followed, not counted)."
        return
    }
    if ([System.IO.File]::Exists($full)) {
        Write-Warn ("$CustomRel is a file, not a folder: left as it is. Your own content goes in a folder of that " +
                    'name: rename or move that file, then run the installer again.')
        return
    }
    if (-not [System.IO.Directory]::Exists($full)) {
        if (-not $Create) { Write-Info "WhatIf: would make $CustomRel\ (an empty folder for your own content)."; return }
        try { [void][System.IO.Directory]::CreateDirectory($full) }
        catch { Write-Warn "could not make $CustomRel\ ($($_.Exception.Message)): make it by hand for your own content."; return }
        Write-Info "Made $CustomRel\ (empty): your own content goes there (how-to: SH4Refined\custom_example\README.txt)."
    }
    $packs = @([System.IO.Directory]::GetDirectories($full) | Where-Object {
        $n = [System.IO.Path]::GetFileName($_)
        (([System.IO.File]::GetAttributes($_) -band [System.IO.FileAttributes]::ReparsePoint) -eq 0) -and
            -not $n.StartsWith('_') -and ($CustomKinds -notcontains $n.ToLowerInvariant())
    })
    $files = @(Get-FilesNoLinks $full)
    Write-Info ("your content: $CustomRel\ ({0} pack folder(s), {1} file(s)): never touched" -f $packs.Count, $files.Count)
}

# Refuses (nothing changed) when a file this run would write or record, the backup folder or the install manifest is
# reached through a junction or link below the game folder (v3.68: such a link could lead into SH4Refined\custom\ or
# out of the game folder). The manifest check refused those paths after the copies before (and undid the run).
function Assert-NoLinkedTargets($Plan) {
    $bad = New-Object System.Collections.ArrayList
    $rels = @($Plan | Where-Object { $_.Action -ne 'skip' } | ForEach-Object { $_.Item.Rel }) +
            @("$OwnDirName\original\x", "$OwnDirName\install.manifest.csv")
    foreach ($rel in $rels) {
        $l = Get-LinkOnPath (Get-GamePath $rel)
        if ($l -and -not $bad.Contains($l)) { [void]$bad.Add($l) }
    }
    if ($bad.Count) {
        throw ("these are junctions or links: $($bad -join '; '). The installer never writes through one (it could " +
               'lead into your own content or out of the game folder). Make them normal folders and run again. Nothing changed.')
    }
}

# ---------------------------------------------------------------------------------------------------------------
# v3.70: the tools (SH4 Content Manager, SH4 Texture Studio)
# ---------------------------------------------------------------------------------------------------------------

# True for a path inside a tool folder that is the user's own data (never part of a package, never replaced).
function Test-ToolUserPath([string]$Tool, [string]$Rel) {
    $r = (@($Rel.ToLowerInvariant().Split('\') | ForEach-Object { $_.TrimEnd('.', ' ') } | Where-Object { $_ -ne '' }) -join '\')
    foreach ($u in $ToolDefs[$Tool].UserPaths) {
        if ($r -eq $u -or $r.StartsWith($u + '\')) { return $true }
    }
    return $false
}

# Why a tool-relative path may not be used ('' = it may): same character and segment rules as the game-relative paths
# (no '~' 8.3 aliases, no '..', no empty / dot / space-ended part), and never the tool's own user data.
function Get-ToolRelError([string]$Tool, [string]$Rel) {
    if ([string]::IsNullOrEmpty($Rel)) { return 'empty path' }
    if ($Rel.IndexOfAny([char[]]'/:~*?"<>|') -ge 0 -or $Rel -match '[\x00-\x1F]') { return 'a character a tool path never has' }
    if ($Rel.StartsWith('\')) { return 'an absolute path' }
    foreach ($seg in $Rel.Split('\')) {
        if ($seg -eq '' -or $seg -eq '.' -or $seg -eq '..' -or $seg.Trim() -ne $seg -or $seg.EndsWith('.') -or $seg.StartsWith('.sh4r_')) {
            return "a bad path part '$seg'"
        }
    }
    if (Test-ToolUserPath $Tool $Rel) { return 'the user''s own data (never part of a package)' }
    return ''
}

# v3.70 Codex PK370-002: why a unit named in tools.install.csv could not have been written by this installer ('' = it could):
# a unit is a top-level file / folder of the tool, or (Deep folders) a sub-folder / file of one; never a Deep folder
# itself, and never a path that equals or contains the tool's user data (Texture Studio's app\data lies inside app).
function Get-ToolUnitShapeError([string]$Tool, [string]$Unit) {
    $def = $ToolDefs[$Tool]
    $low = $Unit.ToLowerInvariant()
    $segs = $low.Split('\')
    if ($segs.Count -eq 1) {
        if ($def.Deep -contains $low) { return 'a whole folder that holds the tool''s user data' }
    } elseif ($segs.Count -eq 2) {
        if ($def.Deep -notcontains $segs[0]) { return 'not a unit this installer installs' }
    } else { return 'not a unit this installer installs' }
    foreach ($u in $def.UserPaths) {
        if ($low -eq $u -or $u.StartsWith($low + '\') -or $low.StartsWith($u + '\')) { return 'the tool''s user data or a folder that holds it' }
    }
    return ''
}

# The unit a tool file belongs to: a top-level file, a top-level folder, or (Deep folders) a sub-folder / file of it.
function Get-ToolUnitKey($Def, [string]$Rel) {
    $segs = $Rel.Split('\')
    if ($segs.Count -eq 1) { return $Rel }
    if ($Def.Deep -contains $segs[0].ToLowerInvariant()) {
        if ($segs.Count -eq 2) { return $Rel }
        return ($segs[0] + '\' + $segs[1])
    }
    return $segs[0]
}

# Reads a tool's install.manifest.csv ("rel path,bytes,md5", no header, '/' or '\'); returns @{ rel(lower, '\') = @(rel, bytes, md5) }.
function Read-ToolInstallRows([string]$Path) {
    $h = @{}
    foreach ($l in [System.IO.File]::ReadAllLines($Path)) {
        $line = $l.Trim()
        if ($line -eq '' -or $line.StartsWith('#')) { continue }
        $i2 = $line.LastIndexOf(',')
        $i1 = $line.LastIndexOf(',', [Math]::Max($i2 - 1, 0))
        if ($i1 -le 0 -or $i2 -le $i1) { throw "$Path has a line that is not 'path,bytes,md5': $line" }
        $rel = $line.Substring(0, $i1)
        if ($rel.Length -ge 2 -and $rel.StartsWith('"') -and $rel.EndsWith('"')) { $rel = $rel.Substring(1, $rel.Length - 2).Replace('""', '"') }
        $rel = $rel.Replace('/', '\')
        $bytes = $line.Substring($i1 + 1, $i2 - $i1 - 1)
        $md5 = $line.Substring($i2 + 1).Trim().ToUpperInvariant()
        if ($bytes -notmatch '^\d+$' -or $md5 -notmatch '^[0-9A-F]{32}$') { throw "$Path has a bad line: $line" }
        $h[$rel.ToLowerInvariant()] = @($rel, [long]$bytes, $md5)
    }
    return $h
}

# Reads tools.manifest.csv and checks every tool file of the package (path rules, size, md5) and each tool's
# install.manifest.csv against the files it lists, before anything is changed. Returns one object per tool in the
# package: Def, Version, Files (Rel, Src, Size, Md5), Units (Key, IsDir, Files, Skip).
#
# v3.71 picture guides: a "guide path" is GETTING_STARTED.html, guide.css or anything under img\ (ours, not the tool's).
# Get-GuideError: '' when the path (+ size) is a guide file we install, else why not; $null when it is not a guide path.
function Get-GuideError([string]$Rel, [long]$Size) {
    $low = $Rel.ToLowerInvariant()
    if ($low -eq 'getting_started.html' -or $low -eq 'guide.css') {
        if ($Rel -cne 'GETTING_STARTED.html' -and $Rel -cne 'guide.css') { return 'a guide file name must be exactly GETTING_STARTED.html or guide.css' }
        if ($Size -gt 1048576) { return 'a guide page or style sheet over 1 MB' }
        return ''
    }
    if ($low.StartsWith('img\')) {
        if ($Rel -cnotmatch '^img\\[A-Za-z0-9_-]{1,64}\.png$') { return 'a guide picture must be img\<A-Za-z0-9_- name>.png (lower-case png)' }
        if ($Size -gt 8388608) { return 'a guide picture over 8 MB' }
        return ''
    }
    return $null
}

function Read-ToolsPackage {
    $mf = [System.IO.Path]::Combine($script:PkgDir, $ToolsManifestName)
    if (-not [System.IO.File]::Exists($mf)) { return @() }
    if ($NoTools) { Write-Info 'Tools: skipped (-NoTools).'; return @() }
    $csv = Read-CommentedCsv $mf
    $files = @{}
    foreach ($k in $ToolDefs.Keys) { $files[$k] = New-Object System.Collections.ArrayList }
    $seen = @{}
    foreach ($r in $csv.Rows) {
        $cols = @($r.PSObject.Properties | ForEach-Object { $_.Name })
        if (@('tool', 'path', 'size', 'md5' | Where-Object { $cols -notcontains $_ }).Count) {
            throw 'the package is damaged: download the zip again. Nothing changed. (tools.manifest.csv has no tool,path,size,md5 columns)'
        }
        $k = ([string]$r.tool).ToLowerInvariant()
        if (-not $ToolDefs.Contains($k)) { throw "the package is damaged: download the zip again. Nothing changed. (tools.manifest.csv: unknown tool '$($r.tool)')" }
        $why = Get-ToolRelError $k ([string]$r.path)
        if ($why) { throw "the package is damaged: download the zip again. Nothing changed. (tools.manifest.csv: '$($r.path)': $why)" }
        if (([string]$r.md5) -notmatch '^[0-9A-Fa-f]{32}$' -or ([string]$r.size) -notmatch '^\d+$') {
            throw "the package is damaged: download the zip again. Nothing changed. (tools.manifest.csv: bad size or md5 for '$($r.path)')"
        }
        $id = $k + '|' + ([string]$r.path).ToLowerInvariant()
        if ($seen.ContainsKey($id)) { throw "the package is damaged: download the zip again. Nothing changed. (tools.manifest.csv lists '$($r.path)' twice)" }
        $seen[$id] = $true
        $src = [System.IO.Path]::Combine([System.IO.Path]::Combine([System.IO.Path]::Combine($script:PkgDir, $ToolsSrcTop), $ToolDefs[$k].Src), [string]$r.path)
        if (-not [System.IO.File]::Exists($src)) { throw "the package is incomplete: Tools\$($ToolDefs[$k].Src)\$($r.path) is missing. Unpack the whole zip again. Nothing changed." }
        $len = (New-Object System.IO.FileInfo($src)).Length
        $md5 = Get-Md5 $src
        if ($len -ne [long]$r.size -or $md5 -ne ([string]$r.md5).ToUpperInvariant()) {
            throw "the package is damaged: download the zip again. Nothing changed. (Tools\$($ToolDefs[$k].Src)\$($r.path): md5 $md5, size $len; expected $($r.md5), $($r.size))"
        }
        [void]$files[$k].Add([pscustomobject]@{ Rel = [string]$r.path; Src = $src; Size = $len; Md5 = $md5 })
    }
    $tools = New-Object System.Collections.ArrayList
    foreach ($k in $ToolDefs.Keys) {
        if ($files[$k].Count -eq 0) { continue }
        $def = $ToolDefs[$k]
        # the tool's own install.manifest.csv must list exactly the other files of the package, with their size and md5
        $imf = @($files[$k] | Where-Object { $_.Rel.ToLowerInvariant() -eq 'install.manifest.csv' })
        if ($imf.Count -ne 1) { throw "the package is damaged: download the zip again. Nothing changed. (Tools\$($def.Src)\install.manifest.csv is missing)" }
        $rows = Read-ToolInstallRows $imf[0].Src
        $others = @($files[$k] | Where-Object { $_.Rel.ToLowerInvariant() -ne 'install.manifest.csv' -and $null -eq (Get-GuideError $_.Rel $_.Size) })
        foreach ($f in $files[$k]) {            # v3.71: a guide path that is not a valid guide file refuses the package
            $ge = Get-GuideError $f.Rel $f.Size
            if ($ge) { throw "the package is damaged: download the zip again. Nothing changed. (Tools\$($def.Src)\$($f.Rel): $ge)" }
        }
        foreach ($f in $others) {
            $row = $rows[$f.Rel.ToLowerInvariant()]
            if (-not $row -or $row[1] -ne $f.Size -or $row[2] -ne $f.Md5) {
                throw "the package is damaged: download the zip again. Nothing changed. (Tools\$($def.Src)\install.manifest.csv does not list $($f.Rel) with its size and md5)"
            }
        }
        if ($rows.Count -ne $others.Count) { throw "the package is damaged: download the zip again. Nothing changed. (Tools\$($def.Src)\install.manifest.csv lists $($rows.Count) file(s), the package holds $($others.Count))" }
        $ver = '?'
        if ($csv.Meta.ContainsKey("${k}_version")) { $ver = $csv.Meta["${k}_version"] }
        $units = [ordered]@{}
        foreach ($f in $files[$k]) {
            $u = Get-ToolUnitKey $def $f.Rel
            if (-not $units.Contains($u)) { $units[$u] = [pscustomobject]@{ Key = $u; IsDir = $false; Files = (New-Object System.Collections.ArrayList); Skip = $false } }
            if ($f.Rel.Length -gt $u.Length) { $units[$u].IsDir = $true }
            [void]$units[$u].Files.Add($f)
        }
        [void]$tools.Add([pscustomobject]@{ Key = $k; Def = $def; Version = $ver; Files = $files[$k]; Units = @($units.Values) })
    }
    if ($tools.Count -eq 0) { throw 'the package is damaged: download the zip again. Nothing changed. (tools.manifest.csv lists no files)' }
    Write-Info ("Tools: {0} file(s) of {1} tool(s) checked (size, md5)." -f (@($tools | ForEach-Object { $_.Files.Count } | Measure-Object -Sum).Sum), $tools.Count)
    return $tools.ToArray()
}

# v3.70.1 no-downgrade rule. Reads the installed tool's version from its own source file (Def.VersionRel / VersionRx:
# one line, multiline regex). Returns @{ State = 'none' | 'unknown' | 'ok'; Ver = @(major, minor, patch); Why = '' }.
# none = no installed program files (no folder, or a folder that holds only the tool's user data): a normal install.
function Get-InstalledToolVersion($Def) {
    $dir = Get-GamePath "$OwnDirName\$($Def.Dir)"
    if (-not [System.IO.Directory]::Exists($dir)) { return @{ State = 'none'; Ver = $null; Why = '' } }
    # a junction / link on the way or inside the tool: not read or judged here; Get-ToolsPlan refuses it as before
    if ((Get-LinkOnPath $dir) -or (Find-LinkInTree $dir)) { return @{ State = 'none'; Ver = $null; Why = '' } }
    $prog = $false
    try {
        foreach ($e in [System.IO.Directory]::GetFileSystemEntries($dir)) {
            $rel = [System.IO.Path]::GetFileName($e)
            if ($rel.StartsWith('.sh4r_')) { continue }
            if (-not (Test-ToolUserPath $Def.Key $rel)) {
                # a Deep folder (Texture Studio's app\) holds program files only when something besides its user data is in it
                $isDeepDir = ($Def.Deep -contains $rel.ToLowerInvariant()) -and [System.IO.Directory]::Exists($e)
                if (-not $isDeepDir) { $prog = $true; break }
                foreach ($e2 in [System.IO.Directory]::GetFileSystemEntries($e)) {
                    if (-not (Test-ToolUserPath $Def.Key ($rel + '\' + [System.IO.Path]::GetFileName($e2)))) { $prog = $true; break }
                }
                if ($prog) { break }
            }
        }
    } catch { return @{ State = 'unknown'; Ver = $null; Why = "the folder cannot be read ($($_.Exception.Message))" } }
    if (-not $prog) { return @{ State = 'none'; Ver = $null; Why = '' } }
    $f = [System.IO.Path]::Combine($dir, $Def.VersionRel)
    if (-not [System.IO.File]::Exists($f)) { return @{ State = 'unknown'; Ver = $null; Why = "$($Def.VersionRel) is missing" } }
    try {
        $text = [System.IO.File]::ReadAllText($f)
        $m = [regex]::Match($text, $Def.VersionRx, [System.Text.RegularExpressions.RegexOptions]::Multiline)
        if (-not $m.Success) { return @{ State = 'unknown'; Ver = $null; Why = "$($Def.VersionRel) has no version line" } }
        return @{ State = 'ok'; Ver = @([long]$m.Groups[1].Value, [long]$m.Groups[2].Value, [long]$m.Groups[3].Value); Why = '' }
    } catch { return @{ State = 'unknown'; Ver = $null; Why = "$($Def.VersionRel) cannot be read ($($_.Exception.Message))" } }
}

# -1 / 0 / 1: the three numbers compared as integers (1.9.0 < 1.10.0).
function Compare-ToolVersion([long[]]$A, [long[]]$B) {
    for ($i = 0; $i -lt 3; $i++) {
        if ($A[$i] -lt $B[$i]) { return -1 }
        if ($A[$i] -gt $B[$i]) { return 1 }
    }
    return 0
}

# v3.70.1: drops from the install the tools that are newer than this package's (or whose installed version cannot be
# read) unless -ReplaceTools; read only. A dropped tool is not written, and its tools.install.csv rows and the
# install.manifest.csv rows stay as they are (Write-ToolsRecord keeps the rows of tools not installed this run).
function Select-ToolsToInstall($Tools) {
    $keep = New-Object System.Collections.ArrayList
    foreach ($t in $Tools) {
        $inst = Get-InstalledToolVersion $t.Def
        $bm = [regex]::Match([string]$t.Version, '^(\d+)\.(\d+)\.(\d+)$')
        if ($inst.State -eq 'none') { [void]$keep.Add($t); continue }          # no installed tool: a normal install
        if ($inst.State -eq 'unknown') {
            if ($ReplaceTools) {
                Write-Info ("Tool: {0}: the installed version could not be read ({1}); -ReplaceTools: replaced." -f $t.Def.Name, $inst.Why)
                [void]$keep.Add($t)
            } else {
                Write-Info ("Tool: {0} kept: its installed version could not be read ({1}). Run again with -ReplaceTools to replace it with this package's {2}." -f $t.Def.Name, $inst.Why, $t.Version)
            }
            continue
        }
        $instText = $inst.Ver -join '.'
        if (-not $bm.Success) { [void]$keep.Add($t); continue }          # this package's version is unknown: install as before
        $bv = @([long]$bm.Groups[1].Value, [long]$bm.Groups[2].Value, [long]$bm.Groups[3].Value)
        if ((Compare-ToolVersion $inst.Ver $bv) -gt 0) {
            if ($ReplaceTools) {
                Write-Info ("Tool: {0} {1} is newer than this package's {2}; -ReplaceTools: replaced." -f $t.Def.Name, $instText, $t.Version)
                [void]$keep.Add($t)
            } else {
                Write-Info ("Tool: {0} {1} kept (newer than this package's {2})" -f $t.Def.Name, $instText, $t.Version)
            }
            continue
        }
        [void]$keep.Add($t)
    }
    return $keep.ToArray()
}

# The first junction or link inside a folder tree ('' = none); the folder itself included.
function Find-LinkInTree([string]$Dir) {
    $stack = New-Object System.Collections.Stack
    $stack.Push((New-Object System.IO.DirectoryInfo($Dir)))
    while ($stack.Count -gt 0) {
        $di = $stack.Pop()
        if (($di.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) { return $di.FullName }
        foreach ($e in $di.GetFileSystemInfos()) {
            if (($e.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) { return $e.FullName }
            if ($e -is [System.IO.DirectoryInfo]) { $stack.Push($e) }
        }
    }
    return ''
}

# Deletes a file or a folder tree, read-only files included (the caller has checked that no link is inside).
function Remove-TreeForce([string]$Path) {
    if ([System.IO.Directory]::Exists($Path)) {
        foreach ($f in [System.IO.Directory]::GetFiles($Path, '*', [System.IO.SearchOption]::AllDirectories)) {
            [System.IO.File]::SetAttributes($f, [System.IO.FileAttributes]::Normal)
        }
        [System.IO.Directory]::Delete($Path, $true)
    } elseif ([System.IO.File]::Exists($Path)) {
        [System.IO.File]::SetAttributes($Path, [System.IO.FileAttributes]::Normal)
        [System.IO.File]::Delete($Path)
    }
}

# True when the installed unit equals the package's: every file of it present with its md5, and nothing else inside.
function Test-UnitUnchanged($Tool, $Unit) {
    $dir = Get-GamePath "$OwnDirName\$($Tool.Def.Dir)"
    $imf = [System.IO.Path]::Combine($dir, 'install.manifest.csv')
    if (-not [System.IO.File]::Exists($imf)) { return $false }
    try { $old = Read-ToolInstallRows $imf } catch { return $false }
    foreach ($f in $Unit.Files) {                     # the installed manifest's rows for this unit equal the package's rows
        $row = $old[$f.Rel.ToLowerInvariant()]
        if (-not $row -or $row[1] -ne $f.Size -or $row[2] -ne $f.Md5) { return $false }
        if ((Get-Md5 ([System.IO.Path]::Combine($dir, $f.Rel))) -ne $f.Md5) { return $false }
    }
    $prefix = ($Unit.Key + '\').ToLowerInvariant()
    foreach ($k in $old.Keys) { if ($k.StartsWith($prefix) -and -not ($Unit.Files | Where-Object { $_.Rel.ToLowerInvariant() -eq $k })) { return $false } }
    $ud = [System.IO.Path]::Combine($dir, $Unit.Key)
    if (-not [System.IO.Directory]::Exists($ud)) { return $false }
    return (@([System.IO.Directory]::GetFiles($ud, '*', [System.IO.SearchOption]::AllDirectories)).Count -eq $Unit.Files.Count)
}

# Works out what the install does with each tool unit (read only), refuses a link on the way, prints the plan.
function Get-ToolsPlan($Tools) {
    foreach ($t in $Tools) {
        $dir = Get-GamePath "$OwnDirName\$($t.Def.Dir)"
        $lk = Get-LinkOnPath $dir
        if ($lk) { throw "$($t.Def.Dir) is behind a junction or link ($lk). The installer never writes through one. Nothing changed." }
        $installed = '(not installed)'
        $rec = @(Read-ToolsRecord | Where-Object { $_.tool -eq $t.Key })
        if ($rec.Count) { $installed = "installed: $($rec[0].version)" }
        Write-Info ("Tool: {0} {1} -> SH4Refined\{2}\ ({3}; user data kept)" -f $t.Def.Name, $t.Version, $t.Def.Dir, $installed)
        foreach ($u in $t.Units) {
            $ud = [System.IO.Path]::Combine($dir, $u.Key)
            $lk = Get-LinkOnPath $ud       # v3.70 Codex PK370-001: every part from the game folder to the unit, not just the tool folder
            if ($lk) { throw "$($t.Def.Dir)\$($u.Key) is behind a junction or link ($lk). The installer never writes through one. Nothing changed." }
            if ([System.IO.Directory]::Exists($ud)) {
                $l2 = Find-LinkInTree $ud
                if ($l2) { throw "$l2 is a junction or link inside an installed tool: it is not followed and not replaced. Nothing changed." }
            } elseif ([System.IO.File]::Exists($ud) -and (([System.IO.File]::GetAttributes($ud) -band [System.IO.FileAttributes]::ReparsePoint) -ne 0)) {
                throw "$ud is a link. Nothing changed."
            }
            if ($t.Def.Skippable -contains $u.Key.ToLowerInvariant() -and (Test-UnitUnchanged $t $u)) { $u.Skip = $true }
            if ($u.Skip) { Write-Info ("  same     {0}\{1} (its manifest rows did not change)" -f $t.Def.Dir, $u.Key) }
            else {
                $verb = 'copy   '
                if ([System.IO.File]::Exists($ud) -or [System.IO.Directory]::Exists($ud)) { $verb = 'replace' }
                Write-Info ("  {0}  {1}\{2} ({3} file(s))" -f $verb, $t.Def.Dir, $u.Key, $u.Files.Count)
            }
        }
    }
}

# 0 when nothing answers GET /api/state with a JSON object on these ports of this PC; else the first port that does.
function Test-ToolAnswering([int[]]$Ports, [string]$Key = '') {
    foreach ($p in $Ports) {
        $resp = $null
        $rd = $null
        try {
            $req = [System.Net.HttpWebRequest]::Create("http://127.0.0.1:$p/api/state")
            $req.Method = 'GET'
            $req.Proxy = $null
            $req.Timeout = 2000
            $req.ReadWriteTimeout = 2000
            $req.KeepAlive = $false
            $resp = $req.GetResponse()
            $rd = New-Object System.IO.StreamReader($resp.GetResponseStream())
            $body = $rd.ReadToEnd().TrimStart()
            if ($body.StartsWith('{')) {
                # v3.70 Codex PK370-006: only a tool's own /api/state counts (CM: app.version; TS: version + instance), not any JSON
                $j = $null
                try { $j = $body | ConvertFrom-Json } catch { $j = $null }
                if ($j) {
                    $names = @($j.PSObject.Properties | ForEach-Object { $_.Name })
                    $isCm = ($names -contains 'app') -and $j.app -and (@($j.app.PSObject.Properties | ForEach-Object { $_.Name }) -contains 'version')
                    $isTs = ($names -contains 'version') -and ($names -contains 'instance')
                    if (($Key -eq 'cm' -and $isCm) -or ($Key -eq 'ts' -and $isTs) -or (-not $Key -and ($isCm -or $isTs))) { return $p }
                }
            }
        } catch { } finally {
            if ($rd) { $rd.Dispose() }
            if ($resp) { $resp.Close() }
        }
    }
    return 0
}

# Refuses (nothing changed) while one of these tools runs: the Content Manager (8790..8810) or Texture Studio (8310..8329).
function Assert-ToolsClosed([string[]]$Keys) {
    foreach ($k in $Keys) {
        $def = $ToolDefs[$k]
        $ports = [int[]]$def.Ports
        if ($k -eq 'cm' -and $TestCmPorts) { $ports = $TestCmPorts }
        if ($k -eq 'ts' -and $TestTsPorts) { $ports = $TestTsPorts }
        $p = Test-ToolAnswering $ports $k
        if ($p) {
            throw ("$($def.Name) is running (it answers on 127.0.0.1:$p): close it (its console window) first. Nothing changed.")
        }
    }
}

# v3.71 Codex PK370-002 (pass 2): the unit names this installer can generate for a tool = the units of the tool's files in
# this package's tools.manifest.csv, of the installed tool's own install.manifest.csv, and install.manifest.csv itself
# (the same Get-ToolUnitKey the install uses). Used by -Uninstall: a recorded unit outside this set is refused.
function Get-ToolKnownUnits([string]$Key) {
    $def = $ToolDefs[$Key]
    $set = @{ 'install.manifest.csv' = $true; 'getting_started.html' = $true; 'guide.css' = $true; 'img' = $true }   # v3.71: the guide units
    $mf = [System.IO.Path]::Combine($script:PkgDir, $ToolsManifestName)
    if ([System.IO.File]::Exists($mf)) {
        foreach ($r in (Read-CommentedCsv $mf).Rows) {
            if (([string]$r.tool).ToLowerInvariant() -ne $Key) { continue }
            $rel = ([string]$r.path).Replace('/', '\')
            if ($rel) { $set[(Get-ToolUnitKey $def $rel).ToLowerInvariant()] = $true }
        }
    }
    $imf = [System.IO.Path]::Combine((Get-GamePath "$OwnDirName\$($def.Dir)"), 'install.manifest.csv')
    if ([System.IO.File]::Exists($imf)) {
        foreach ($k in (Read-ToolInstallRows $imf).Keys) { $set[(Get-ToolUnitKey $def $k).ToLowerInvariant()] = $true }
    }
    return $set
}

# SH4Refined\tools.install.csv: tool,version,unit,time of every tool unit this installer put in place. Rows are checked.
# -ForUninstall: every unit must also be one this installer can generate for that tool (Get-ToolKnownUnits), else it throws.
function Read-ToolsRecord([switch]$ForUninstall) {
    $p = Get-GamePath $ToolsRecordRel
    if (-not [System.IO.File]::Exists($p)) { return @() }
    $rows = @((Read-CommentedCsv $p).Rows)
    $known = @{}
    foreach ($r in $rows) {
        $cols = @($r.PSObject.Properties | ForEach-Object { $_.Name })
        if (@('tool', 'version', 'unit', 'time' | Where-Object { $cols -notcontains $_ }).Count) { throw "SH4Refined\tools.install.csv has no tool,version,unit,time columns. Nothing changed." }
        $k = ([string]$r.tool).ToLowerInvariant()
        if (-not $ToolDefs.Contains($k)) { throw "SH4Refined\tools.install.csv: unknown tool '$($r.tool)'. Nothing changed." }
        $why = Get-ToolRelError $k ([string]$r.unit)
        if ($why) { throw "SH4Refined\tools.install.csv: '$($r.unit)': $why. Nothing changed." }
        $why = Get-ToolUnitShapeError $k ([string]$r.unit)      # v3.70 Codex PK370-002
        if ($why) { throw "SH4Refined\tools.install.csv: '$($r.unit)': $why. Nothing changed." }
        if ($ForUninstall) {
            if (-not $known.ContainsKey($k)) { $known[$k] = Get-ToolKnownUnits $k }
            if (-not $known[$k].ContainsKey(([string]$r.unit).ToLowerInvariant())) {
                throw "SH4Refined\tools.install.csv: '$($r.unit)' is not a unit this installer installs for $($ToolDefs[$k].Name): the tool is not uninstalled. Nothing changed."
            }
        }
    }
    return $rows
}

# Verifies every row of the installed tool's install.manifest.csv on disk (present, bytes, md5); '' = all fine.
function Test-ToolInstalled($Tool) {
    $dir = Get-GamePath "$OwnDirName\$($Tool.Def.Dir)"
    $imf = [System.IO.Path]::Combine($dir, 'install.manifest.csv')
    if (-not [System.IO.File]::Exists($imf)) { return 'install.manifest.csv is missing after the copy' }
    $rows = Read-ToolInstallRows $imf
    foreach ($k in $rows.Keys) {
        $row = $rows[$k]
        $p = [System.IO.Path]::Combine($dir, $row[0])
        if (-not [System.IO.File]::Exists($p)) { return "$($row[0]) is missing" }
        if ((New-Object System.IO.FileInfo($p)).Length -ne $row[1]) { return "$($row[0]) has the wrong size" }
        if ((Get-Md5 $p) -ne $row[2]) { return "$($row[0]) reads back with the wrong md5" }
    }
    return ''
}

# Writes SH4Refined\tools.install.csv (this run's tools over the earlier rows of other tools), read back; the old
# record is kept in $script:ToolRecordSaved for the rollback.
function Write-ToolsRecord($Tools) {
    $p = Get-GamePath $ToolsRecordRel
    $time = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
    $mine = @($Tools | ForEach-Object { $_.Key })
    $rows = New-Object System.Collections.ArrayList
    foreach ($o in @(Read-ToolsRecord)) { if ($mine -notcontains ([string]$o.tool).ToLowerInvariant()) { [void]$rows.Add($o) } }
    foreach ($t in $Tools) {
        foreach ($u in $t.Units) {
            [void]$rows.Add([pscustomobject]@{ tool = $t.Key; version = $t.Version; unit = $u.Key; time = $time })
        }
    }
    $text = "# SH4 Refined tools install record (written by Install-SH4Refined.ps1; -Uninstall reads it).`r`n" +
            (($rows | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
    $tmp = "$p.tmp$PID"
    try {
        [System.IO.File]::WriteAllText($tmp, $text, [System.Text.Encoding]::ASCII)
        if ([System.IO.File]::Exists($p)) { [System.IO.File]::Replace($tmp, $p, [NullString]::Value) } else { [System.IO.File]::Move($tmp, $p) }
        if ([System.IO.File]::ReadAllText($p, [System.Text.Encoding]::ASCII) -cne $text) { throw 'tools.install.csv reads back wrong' }
        [void](Read-ToolsRecord)
    } finally {
        if ([System.IO.File]::Exists($tmp)) { try { [System.IO.File]::Delete($tmp) } catch { } }
    }
}

# Puts the tools in place: per unit the old one is moved aside and the new one copied and read back; then every row of
# each tool's install.manifest.csv is verified; the record is written. Any failure throws (Undo-Tools puts it all back).
function Install-Tools($Tools) {
    $script:ToolUndo = New-Object System.Collections.ArrayList
    $script:ToolAsides = New-Object System.Collections.ArrayList
    $script:ToolAsideKeep = @{}
    $rp = Get-GamePath $ToolsRecordRel
    $script:ToolRecordHad = [System.IO.File]::Exists($rp)
    $script:ToolRecordSaved = ''
    if ($script:ToolRecordHad) {                      # the earlier record, for the rollback
        $script:ToolRecordSaved = "$rp.before$PID"
        [System.IO.File]::Copy($rp, $script:ToolRecordSaved, $true)
    }
    foreach ($t in $Tools) {
        $dir = Get-GamePath "$OwnDirName\$($t.Def.Dir)"
        $created = -not [System.IO.Directory]::Exists($dir)
        [void][System.IO.Directory]::CreateDirectory($dir)
        # v3.70 Codex PK370-003: a fresh aside folder made by this run; one that exists already (an interrupted earlier run's
        # only saved copy) is never reused, moved into or removed
        $atag = "$PID"; if ($TestAsideTag) { $atag = $TestAsideTag }
        $aside = ''
        for ($ai = 0; $ai -lt 1000 -and -not $aside; $ai++) {
            $sfx = ''; if ($ai) { $sfx = "_$ai" }
            $cand = [System.IO.Path]::Combine($dir, ".sh4r_old_$atag$sfx")
            if (-not [System.IO.Directory]::Exists($cand) -and -not [System.IO.File]::Exists($cand)) { $aside = $cand }
        }
        if (-not $aside) { throw "$($t.Def.Dir): no free aside folder name. Nothing changed." }
        [void][System.IO.Directory]::CreateDirectory($aside)
        [void]$script:ToolAsides.Add($aside)
        if ($created) { [void]$script:ToolUndo.Add(@{ Dst = $dir; Aside = ''; Kind = 'dir' }) }
        $n = 0
        foreach ($u in $t.Units) {
            if ($u.Skip) { continue }
            $dst = [System.IO.Path]::Combine($dir, $u.Key)
            $lk = Get-LinkOnPath $dst       # v3.70 Codex PK370-001: re-checked right before the move / copy
            if ($lk) { throw "$($t.Def.Dir)\$($u.Key) is behind a junction or link ($lk). Nothing written." }
            $entry = @{ Dst = $dst; Aside = ''; Kind = 'unit'; Own = $false; Root = $aside }     # Own: Dst holds only this run's copies
            [void]$script:ToolUndo.Add($entry)
            if ([System.IO.Directory]::Exists($dst) -or [System.IO.File]::Exists($dst)) {
                $a = [System.IO.Path]::Combine($aside, $u.Key)
                New-ParentDir $a
                if ([System.IO.Directory]::Exists($dst)) { [System.IO.Directory]::Move($dst, $a) } else { [System.IO.File]::Move($dst, $a) }
                $entry.Aside = $a
            }
            $entry.Own = $true
            foreach ($f in $u.Files) {
                $d = [System.IO.Path]::Combine($dir, $f.Rel)
                New-ParentDir $d
                [System.IO.File]::Copy($f.Src, $d, $false)
                if ((Get-Md5 $d) -ne $f.Md5) { throw "$($t.Def.Dir)\$($f.Rel) reads back wrong" }
                $n++
            }
        }
        $bad = Test-ToolInstalled $t
        if ($bad) { throw "$($t.Def.Name): $bad" }
        Write-Info ("Installed {0} {1}: {2} file(s) written and read back; install.manifest.csv verified row by row." -f $t.Def.Name, $t.Version, $n)
    }
    Write-ToolsRecord $Tools
    foreach ($a in $script:ToolAsides) {                 # done: the old copies are no longer needed
        try { Remove-TreeForce $a } catch { Write-Warn "could not remove the old copy $a ($($_.Exception.Message)): delete it by hand" }
    }
}

# Undoes Install-Tools: the new units are removed, the old ones moved back, the record put back.
function Undo-Tools {
    if (-not (Get-Variable -Name ToolUndo -Scope Script -ErrorAction SilentlyContinue)) { return }
    for ($i = $script:ToolUndo.Count - 1; $i -ge 0; $i--) {
        $e = $script:ToolUndo[$i]
        try {
            if ($e.Kind -eq 'dir') {
                if ([System.IO.Directory]::Exists($e.Dst) -and @([System.IO.Directory]::GetFileSystemEntries($e.Dst)).Count -eq 0) { [System.IO.Directory]::Delete($e.Dst, $false) }
                continue
            }
            if (-not $e.Own) { continue }                  # the move aside failed: the old unit is still in place
            Remove-TreeForce $e.Dst
            if ($e.Aside -and ([System.IO.Directory]::Exists($e.Aside) -or [System.IO.File]::Exists($e.Aside))) {
                New-ParentDir $e.Dst
                if ([System.IO.Directory]::Exists($e.Aside)) { [System.IO.Directory]::Move($e.Aside, $e.Dst) } else { [System.IO.File]::Move($e.Aside, $e.Dst) }
            }
            Write-Info "  rolled back: $($e.Dst)"
        } catch {
            Write-Warn "rollback of $($e.Dst) failed: $($_.Exception.Message)"
            if ($e.Root) { $script:ToolAsideKeep[$e.Root] = $true }       # v3.70 Codex PK370-003: the saved old copy stays
        }
    }
    foreach ($a in $script:ToolAsides) {
        if ($script:ToolAsideKeep.ContainsKey($a)) { Write-Warn "kept the saved old copy $a (a rollback step failed: restore from it by hand)"; continue }
        try { Remove-TreeForce $a } catch { }
    }
    $p = Get-GamePath $ToolsRecordRel
    try {
        if ($script:ToolRecordHad -and $script:ToolRecordSaved) { [System.IO.File]::Copy($script:ToolRecordSaved, $p, $true) }
        elseif (-not $script:ToolRecordHad -and [System.IO.File]::Exists($p)) { [System.IO.File]::Delete($p) }
    } catch { Write-Warn "rollback of tools.install.csv failed: $($_.Exception.Message)" }
}

# Sends a folder tree to the Recycle Bin (or, in a test, moves it into -TestRecycleDir). Refused unless it is inside the
# game folder with no link on the way or inside it.
function Remove-DirToRecycleBin([string]$Path) {
    Assert-InGame $Path
    $l = Find-LinkInTree $Path
    if ($l) { throw "refused: $l is a junction or link inside $Path (not followed)" }
    if ($TestRecycleDir) {
        $rel = $Path.Substring($script:Game.Length).TrimStart('\')
        $dst = [System.IO.Path]::Combine($TestRecycleDir, "$script:Stamp\$rel")
        New-ParentDir $dst
        [System.IO.Directory]::Move($Path, $dst)
        return
    }
    Add-Type -AssemblyName Microsoft.VisualBasic
    [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteDirectory($Path, 'OnlyErrorDialogs', 'SendToRecycleBin')
}

# The target of a .lnk ('' when it cannot be read: not a real shortcut).
function Get-ShortcutTarget([string]$Path) {
    try {
        $sh = New-Object -ComObject WScript.Shell
        return [string]$sh.CreateShortcut($Path).TargetPath
    } catch { return '' }
}

# Uninstall of the tools recorded in SH4Refined\tools.install.csv: program units to the Recycle Bin; the shortcut only
# when it points to the installed launcher; the user's data (Content Manager data\ + settings.json, Texture Studio
# app\data\) only after a "yes" (default No); SH4Refined.ini.cmbak never.
function Invoke-ToolsUninstall($Record) {
    $failedRows = New-Object System.Collections.ArrayList     # v3.70 Codex PK370-005: rows of units that are still installed
    foreach ($k in $ToolDefs.Keys) {
        $def = $ToolDefs[$k]
        $units = @($Record | Where-Object { ([string]$_.tool).ToLowerInvariant() -eq $k })
        if ($units.Count -eq 0) { continue }
        $dir = Get-GamePath "$OwnDirName\$($def.Dir)"
        foreach ($u in $units) {
            $p = [System.IO.Path]::Combine($dir, [string]$u.unit)
            try {
                if ([System.IO.Directory]::Exists($p)) { Remove-DirToRecycleBin $p }
                elseif ([System.IO.File]::Exists($p)) { Remove-ToRecycleBin $p }
            } catch {
                Write-Warn "could not remove $($def.Dir)\$($u.unit): $($_.Exception.Message)"
                [void]$failedRows.Add($u)
            }
        }
        # the user's own data: asked, default No
        foreach ($ud in $def.UserPaths) {
            $p = [System.IO.Path]::Combine($dir, $ud)
            if ([System.IO.Directory]::Exists($p)) {
                $n = @(Get-FilesNoLinks $p).Count
                if (Read-YesNo ("Remove {0}'s data ({1}\{2}\, {3} file(s)) to the Recycle Bin?" -f $def.Name, $def.Dir, $ud, $n)) {
                    try { Remove-DirToRecycleBin $p } catch { Write-Warn "could not remove $p : $($_.Exception.Message)" }
                } else { Write-Info "  kept $($def.Dir)\$ud" }
            } elseif ([System.IO.File]::Exists($p)) {
                if (Read-YesNo ("Remove {0}'s {1} to the Recycle Bin?" -f $def.Name, $ud)) {
                    try { Remove-ToRecycleBin $p } catch { Write-Warn "could not remove $p : $($_.Exception.Message)" }
                } else { Write-Info "  kept $($def.Dir)\$ud" }
            }
        }
        if ($k -eq 'cm') {
            $lnk = Get-GamePath $CmLnkRel
            if ([System.IO.File]::Exists($lnk)) {
                $tg = Get-ShortcutTarget $lnk
                $launcher = [System.IO.Path]::Combine($dir, 'Start SH4 Content Manager.cmd')
                if ($tg -and [string]::Equals($tg, $launcher, [System.StringComparison]::OrdinalIgnoreCase)) {
                    try { Remove-ToRecycleBin $lnk } catch { Write-Warn "could not remove $lnk : $($_.Exception.Message)" }
                } else { Write-Info '  kept     SH4 Content Manager.lnk (it does not point to the installed launcher: not ours, left as it is)' }
            }
            if ([System.IO.File]::Exists((Get-GamePath $CmBakRel))) { Write-Info '  kept     SH4Refined.ini.cmbak (your settings backup: never touched)' }
        }
    }
    $left = @()
    foreach ($k in $ToolDefs.Keys) { $left += @("$OwnDirName\$($ToolDefs[$k].Dir)\app", "$OwnDirName\$($ToolDefs[$k].Dir)") }
    Remove-EmptyDirs $left
    $rp = Get-GamePath $ToolsRecordRel
    if ($failedRows.Count -gt 0) {
        # v3.70 Codex PK370-005: the record keeps the units that could not be removed, so a later -Uninstall can retry them
        $text = "# SH4 Refined tools install record (written by Install-SH4Refined.ps1; -Uninstall reads it).`r`n" +
                (($failedRows | ForEach-Object { [pscustomobject]@{ tool = $_.tool; version = $_.version; unit = $_.unit; time = $_.time } } | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
        [System.IO.File]::WriteAllText($rp, $text, [System.Text.Encoding]::ASCII)
        Write-Warn ("{0} tool unit(s) could not be removed and stay listed in SH4Refined\tools.install.csv: close what uses them and run -Uninstall again." -f $failedRows.Count)
    } elseif ([System.IO.File]::Exists($rp)) { Remove-ToRecycleBin $rp }
}

# -ToolsOnly: install / update just the tools (one transaction; the game files and SH4Refined\install.manifest.csv stay).
function Invoke-InstallToolsOnly {
    $tools = @(Read-ToolsPackage)
    if ($tools.Count -eq 0) { throw 'this package holds no tools (tools.manifest.csv): nothing to do. Nothing changed.' }
    Write-Info "Game folder: $script:Game"
    Write-Info 'Mode: tools only'
    $tools = @(Select-ToolsToInstall $tools)          # v3.70.1: no downgrade
    if ($tools.Count -eq 0) { Write-Info 'Tools: nothing to install (every tool here is kept).'; return }
    $tb = [long](@($tools | ForEach-Object { $_.Files } | ForEach-Object { $_.Size } | Measure-Object -Sum).Sum)
    Assert-FreeSpace $tb
    Assert-ToolsClosed @($tools | ForEach-Object { $_.Key })
    Get-ToolsPlan $tools
    if (-not $PSCmdlet.ShouldProcess($script:Game, ("install {0} tool(s)" -f $tools.Count))) { Write-Info 'WhatIf: nothing changed.'; return }
    $ConfirmPreference = 'None'
    [void][System.IO.Directory]::CreateDirectory((Get-GamePath $OwnDirName))
    try {
        Install-Tools $tools
    } catch {
        Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
        Undo-Tools
        throw 'the tools install failed and this run''s changes were undone.'
    } finally {
        $rs = Get-Variable -Name ToolRecordSaved -Scope Script -ValueOnly -ErrorAction SilentlyContinue
        if ($rs -and [System.IO.File]::Exists($rs)) { try { [System.IO.File]::Delete($rs) } catch { } }
    }
}

# -ToolsOnly -Uninstall: removes only the tools this installer put in place (data asked, default No).
function Invoke-UninstallToolsOnly {
    $trec = @(Read-ToolsRecord -ForUninstall)
    if ($trec.Count -eq 0) { throw 'SH4Refined\tools.install.csv is missing or empty: this installer did not install tools here, so it removes none. Nothing changed.' }
    $trKeys = @($trec | ForEach-Object { ([string]$_.tool).ToLowerInvariant() } | Sort-Object -Unique)
    Assert-ToolsClosed $trKeys
    foreach ($k in $trKeys) { Write-Info ("  recycle  SH4Refined\{0}\ program files; ask: its data ({1})" -f $ToolDefs[$k].Dir, ($ToolDefs[$k].UserPaths -join ', ')) }
    if (-not $PSCmdlet.ShouldProcess($script:Game, 'uninstall the tools')) { Write-Info 'WhatIf: nothing changed.'; return }
    $ConfirmPreference = 'None'
    Invoke-ToolsUninstall $trec
    Write-Info 'The tools are uninstalled (your data stays unless you answered y).'
}

# The whole install / update.
function Invoke-Install {
    if ($ToolsOnly) { Invoke-InstallToolsOnly; return }
    $items = @(Read-Payload)
    $tools = @(Read-ToolsPackage)                    # v3.70: checked (size, md5) before anything is changed
    $tools = @(Select-ToolsToInstall $tools)         # v3.70.1: no downgrade (a newer installed tool is kept whole)
    Read-KnownMd5
    Test-PlayableEileen
    $old = @(Read-InstallManifest)
    $rootDll = Get-Md5 (Get-GamePath 'winmm.dll')
    $updateRule = $Update.IsPresent -or ($old.Count -gt 0) -or ($rootDll -ne '' -and (Test-KnownMd5 'winmm.dll' $rootDll))
    $plan = @(Get-InstallPlan $items $updateRule)
    $tidy = @(Get-TidyList $plan)
    Show-Plan $plan $tidy $updateRule $TidyOldLayout.IsPresent
    Assert-NoLinkedTargets $plan
    if ($tools.Count) {
        $tb = [long](@($tools | ForEach-Object { $_.Files } | ForEach-Object { $_.Size } | Measure-Object -Sum).Sum)
        Assert-FreeSpace $tb
        Assert-ToolsClosed @($tools | ForEach-Object { $_.Key })
        Get-ToolsPlan $tools
    }
    $work = @($plan | Where-Object { $_.Action -in 'copy', 'replace', 'replace-foreign' })
    if (-not $PSCmdlet.ShouldProcess($script:Game, ("install SH4 Refined v{0}: {1} file(s) to write, {2} tool(s)" -f $script:PkgVersion, $work.Count, $tools.Count))) {
        Show-CustomFolder $false
        Write-Info 'WhatIf: nothing changed.'
        return
    }
    $ConfirmPreference = 'None'
    $doTidy = $TidyOldLayout.IsPresent
    if (-not $doTidy -and $tidy.Count -gt 0) {
        $doTidy = Read-YesNo ("Move the {0} old copies of SH4 Refined's files into SH4Refined\original\ (nothing is deleted)?" -f $tidy.Count)
    }
    [void][System.IO.Directory]::CreateDirectory((Get-GamePath $OwnDirName))
    $script:Done = New-Object System.Collections.ArrayList
    # One transaction: backups, copies and the install manifest. A failure in any of them undoes this run's copies and
    # puts the earlier manifest back, so -Uninstall always finds a manifest that matches the files.
    $mf = Get-GamePath "$OwnDirName\install.manifest.csv"
    $hadManifest = [System.IO.File]::Exists($mf)
    $saved = ''
    try {
        if ($hadManifest) {
            [System.IO.File]::Copy($mf, "$mf.before$PID", $true)
            $saved = "$mf.before$PID"
            [System.IO.File]::SetAttributes($saved, [System.IO.FileAttributes]::Normal)   # a read-only manifest's copy too
        }
        foreach ($s in $work) {
            if ($s.Action -ne 'copy') { $s.Backup = Backup-GameFile $s.Item.Rel '' }
        }
        foreach ($s in $work) { Copy-Verified $s }
        Write-InstallManifest $plan $old
        if ($tools.Count) { Install-Tools $tools }
    } catch {
        Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
        if ($tools.Count) { Undo-Tools }
        Undo-Copies
        Undo-Manifest $hadManifest $saved
        throw 'the install failed and this run''s copies were undone (backups stay in SH4Refined\original\).'
    } finally {
        if ($saved -and [System.IO.File]::Exists($saved)) { try { [System.IO.File]::Delete($saved) } catch { } }
        $rs = Get-Variable -Name ToolRecordSaved -Scope Script -ValueOnly -ErrorAction SilentlyContinue
        if ($rs -and [System.IO.File]::Exists($rs)) { try { [System.IO.File]::Delete($rs) } catch { } }
    }
    Write-Info ("Installed: {0} file(s) written and read back." -f $work.Count)
    if ($script:BackupDir) { Write-Info "Backups of the replaced files: $script:BackupDir" }
    Write-Info "Wrote SH4Refined\install.manifest.csv (read back)."
    if ($doTidy -and $tidy.Count -gt 0) { Invoke-Tidy $tidy }
    Show-CustomFolder $true
    Show-Locations
}

# ---------------------------------------------------------------------------------------------------------------
# Uninstall
# ---------------------------------------------------------------------------------------------------------------

# Sends a file to the Recycle Bin (or, in a test, moves it into -TestRecycleDir). Refused (throws) unless the file is
# inside the game folder (and $Under, when given) with no junction or link on the way (Assert-InGame).
function Remove-ToRecycleBin([string]$Path, [string]$Under = '') {
    Assert-InGame $Path $Under
    if ($TestRecycleDir) {
        $rel = $Path.Substring($script:Game.Length).TrimStart('\')
        $dst = [System.IO.Path]::Combine($TestRecycleDir, "$script:Stamp\$rel")
        New-ParentDir $dst
        [System.IO.File]::Move($Path, $dst)
        return
    }
    Add-Type -AssemblyName Microsoft.VisualBasic
    [Microsoft.VisualBasic.FileIO.FileSystem]::DeleteFile($Path, 'OnlyErrorDialogs', 'SendToRecycleBin')
}

# Removes the empty folders left by the uninstall (bottom-up; a folder with anything in it stays, so a SH4Refined\
# holding your settings, logs or custom\ stays; a protected folder such as SH4Refined\custom\ is never removed).
function Remove-EmptyDirs([string[]]$Rels) {
    foreach ($r in ($Rels | Sort-Object Length -Descending)) {
        if (Test-Protected $r) { continue }
        $d = Get-GamePath $r
        if ([System.IO.Directory]::Exists($d) -and @([System.IO.Directory]::GetFileSystemEntries($d)).Count -eq 0) {
            try { [System.IO.Directory]::Delete($d, $false) } catch { }
        }
    }
}

# The files that uninstall only removes when asked: settings, logs, preview pictures (the user's) and SH4 Refined's
# sound markers (SH4Refined.muted, SH4Refined.muted.adopted: runtime files, offered the same way). Each entry is
# @(file, folder it must stay in). Nothing behind a junction or link is listed: SH4Refined\logs\ is walked without
# entering one (Get-FilesNoLinks), and a listed file whose path has one is left out with a warning.
function Get-UserFiles {
    $own = Get-GamePath $OwnDirName
    $logDir = [System.IO.Path]::Combine($own, 'logs')
    $ownContent = 'your own content (SH4Refined\custom\)'
    $dumps = 'the picture dumps (custom_dump\, widescreen_dump\)'
    $diag = 'the diagnostic files (SH4Refined\diag\)'  # v3.68 MERGE
    $sets = [ordered]@{ 'your settings (SH4Refined.ini)' = @(); 'the logs' = @(); 'your preview pictures (F7)' = @()
                        'SH4 Refined''s sound markers (SH4Refined.muted)' = @(); $ownContent = @(); $dumps = @(); $diag = @() }
    $found = [ordered]@{ 'your settings (SH4Refined.ini)' = @(); 'the logs' = @(); 'your preview pictures (F7)' = @()
                         'SH4 Refined''s sound markers (SH4Refined.muted)' = @(); $ownContent = @(); $dumps = @(); $diag = @() }
    # v3.68: SH4Refined\custom\ (the player's own content) and the dll's picture dumps, walked without entering a
    # junction or link (one is left out with a warning; what it points to is never listed). Asked like the logs; the
    # answer is No without a console.
    $c = Get-GamePath $CustomRel
    if ([System.IO.Directory]::Exists($c)) {
        foreach ($f in @(Get-FilesNoLinks $c)) { $found[$ownContent] += , @($f, $c) }
    }
    foreach ($rel in $DumpRels) {
        $d = Get-GamePath $rel
        if ([System.IO.Directory]::Exists($d)) {
            foreach ($f in @(Get-FilesNoLinks $d)) { $found[$dumps] += , @($f, $d) }
        }
    }
    $dg = Get-GamePath $DiagRel  # v3.68 MERGE: walked the same way (a junction in it is left out with a warning)
    if ([System.IO.Directory]::Exists($dg)) {
        foreach ($f in @(Get-FilesNoLinks $dg)) { $found[$diag] += , @($f, $dg) }
    }
    foreach ($p in @((Get-GamePath 'SH4Refined.ini'), [System.IO.Path]::Combine($own, 'SH4Refined.ini'))) {
        if ([System.IO.File]::Exists($p)) { $found['your settings (SH4Refined.ini)'] += , @($p, $script:Game) }
    }
    foreach ($pat in 'SH4Refined.log', 'SH4Refined.prev.log') {
        foreach ($d in $script:Game, $own) {
            $p = [System.IO.Path]::Combine($d, $pat)
            if ([System.IO.File]::Exists($p)) { $found['the logs'] += , @($p, $script:Game) }
        }
    }
    if ([System.IO.Directory]::Exists($logDir)) {
        foreach ($f in @(Get-FilesNoLinks $logDir)) { $found['the logs'] += , @($f, $logDir) }
    }
    foreach ($d in $script:Game, [System.IO.Path]::Combine($own, 'preview')) {
        if ([System.IO.Directory]::Exists($d)) {
            foreach ($f in @([System.IO.Directory]::GetFiles($d, 'SH4Refined_preview_mine*'))) { $found['your preview pictures (F7)'] += , @($f, $d) }
        }
    }
    # SH4 Refined's own sound markers (the dll writes them; never a user file): SH4Refined.muted (the sound sessions it
    # muted, in the game folder or SH4Refined\) and the game folder's SH4Refined.muted.adopted (v3.66: the record of a
    # marker copied out of a read-only SH4Refined\). A .adopted file without the dll's first line "# SH4 Refined:" is not
    # SH4 Refined's and is never offered (the dll never writes or removes it either).
    $mk = 'SH4 Refined''s sound markers (SH4Refined.muted)'
    foreach ($p in @((Get-GamePath 'SH4Refined.muted'), [System.IO.Path]::Combine($own, 'SH4Refined.muted'))) {
        if ([System.IO.File]::Exists($p)) { $found[$mk] += , @($p, $script:Game) }
    }
    $adopted = Get-GamePath 'SH4Refined.muted.adopted'
    if ([System.IO.File]::Exists($adopted)) {
        $first = ''
        try { $first = @(Get-Content -LiteralPath $adopted -TotalCount 1 -ErrorAction Stop)[0] } catch { }
        if ($first -and $first.StartsWith('# SH4 Refined:')) { $found[$mk] += , @($adopted, $script:Game) }
        else { Write-Info '  leave    SH4Refined.muted.adopted (not SH4 Refined''s record: left as it is)' }
    }
    foreach ($k in $found.Keys) {
        foreach ($e in $found[$k]) {
            try { Assert-InGame $e[0] $e[1]; $sets[$k] += , $e }
            catch { Write-Warn "left out: $($_.Exception.Message)" }
        }
    }
    return $sets
}

# Warns about saves that need SH4 Refined (Save Banks 2+ and quick saves); save\ itself is never touched.
function Show-SaveWarning {
    $save = Get-GamePath 'save'
    if (-not [System.IO.Directory]::Exists($save)) { return }
    $banks = @([System.IO.Directory]::GetFiles($save, 'sh4_bank*.sav')).Count
    $quick = 0
    $q = [System.IO.Path]::Combine($save, 'quick')
    if ([System.IO.Directory]::Exists($q)) { $quick = @([System.IO.Directory]::GetFiles($q, 'qs*.bin')).Count }
    Write-Info 'save\ is not touched: your saves stay and load in the stock game.'
    if ($banks + $quick -gt 0) {
        Write-Warn ("$banks save bank file(s) (Save Banks 2 and up) and $quick quick save(s) are only reachable with SH4 " +
                    'Refined; they stay in save\.')
    }
}

# The whole uninstall.
function Invoke-Uninstall {
    if ($ToolsOnly) { Invoke-UninstallToolsOnly; return }
    Read-KnownMd5
    $rows = @(Read-InstallManifest)                  # every row checked first: one bad row and nothing changes
    if ($rows.Count -eq 0) {
        throw ('SH4Refined\install.manifest.csv is missing: this installer did not install SH4 Refined here, so it ' +
               'removes nothing. See Docs\INSTALL.md to remove the files by hand.')
    }
    $remove = New-Object System.Collections.ArrayList
    $keep = New-Object System.Collections.ArrayList
    foreach ($r in @($rows | Where-Object { $_.status -eq 'ours' })) {
        $cur = Get-Md5 (Get-GamePath $r.path)
        $leaf = [System.IO.Path]::GetFileName($r.path)
        $match = ($cur -ne '' -and ($cur -eq $r.md5.ToUpperInvariant() -or
                  ($KeepIfPresent -contains $leaf -and (Test-KnownMd5 $r.path $cur))))
        if ($cur -eq '') { continue }
        if ($match -and -not (Test-Protected $r.path)) { [void]$remove.Add($r) } else { [void]$keep.Add($r) }
    }
    $restore = @($rows | Where-Object { $_.status -eq 'replaced' })
    $found = @($rows | Where-Object { $_.status -eq 'kept' -and [System.IO.File]::Exists((Get-GamePath $_.path)) })
    Write-Info "Game folder: $script:Game"
    Write-Info ("Uninstall: {0} file(s) to the Recycle Bin, {1} file(s) to put back from SH4Refined\original\." -f $remove.Count, $restore.Count)
    $wide = @($remove | Where-Object { $_.path -like 'SH4Refined\widescreen\*' })
    if ($wide.Count) { Write-Info ("  recycle  SH4Refined\widescreen\ ({0} Wide Art file(s))" -f $wide.Count) }
    foreach ($r in $remove) { if ($r.path -notlike 'SH4Refined\widescreen\*') { Write-Info "  recycle  $($r.path)" } }
    foreach ($r in $restore) { Write-Info "  restore  $($r.path) (from SH4Refined\$($r.backup))" }
    foreach ($r in $found) { Write-Info "  keep     $($r.path) (it was there before SH4 Refined was installed: yours, left as it is)" }
    foreach ($r in $keep) { Write-Info "  KEEP     $($r.path) (changed since the install or not SH4 Refined's: left as it is)" }
    $user = Get-UserFiles
    foreach ($k in $user.Keys) { if ($user[$k].Count) { Write-Info ("  ask      {0}: {1} file(s)" -f $k, $user[$k].Count) } }
    # v3.70: the tools this installer put in place (SH4Refined\tools.install.csv); their user data is asked below
    $trec = @()
    if (-not $NoTools) { $trec = @(Read-ToolsRecord -ForUninstall) }
    $trKeys = @($trec | ForEach-Object { ([string]$_.tool).ToLowerInvariant() } | Sort-Object -Unique)
    if ($trKeys.Count) {
        Assert-ToolsClosed $trKeys
        foreach ($k in $trKeys) {
            $d = $ToolDefs[$k]
            Write-Info ("  recycle  SH4Refined\{0}\ program files ({1} unit(s)); ask: its data ({2})" -f $d.Dir, @($trec | Where-Object { ([string]$_.tool).ToLowerInvariant() -eq $k }).Count, ($d.UserPaths -join ', '))
        }
    }
    if (-not $PSCmdlet.ShouldProcess($script:Game, 'uninstall SH4 Refined')) { Write-Info 'WhatIf: nothing changed.'; return }
    $ConfirmPreference = 'None'
    $dirs = @{}
    foreach ($r in $remove) {
        try { Remove-ToRecycleBin (Get-GamePath $r.path); $dirs[[System.IO.Path]::GetDirectoryName($r.path)] = $true }
        catch { Write-Warn "could not remove $($r.path): $($_.Exception.Message)"; [void]$keep.Add($r) }
    }
    foreach ($r in $restore) {
        $dst = Get-GamePath $r.path
        $bak = Get-GamePath "$OwnDirName\$($r.backup)"
        if ([System.IO.File]::Exists($dst)) { Write-Warn "$($r.path) exists: the backup was not put back ($bak)"; [void]$keep.Add($r); continue }
        if ((Get-Md5 $bak) -ne $r.md5.ToUpperInvariant()) { Write-Warn "the backup $bak is missing or changed: not put back"; [void]$keep.Add($r); continue }
        New-ParentDir $dst
        [System.IO.File]::Copy($bak, $dst, $false)
        if ((Get-Md5 $dst) -ne $r.md5.ToUpperInvariant()) { Write-Warn "$($r.path) put back but reads back wrong"; [void]$keep.Add($r) }
        else { Write-Info "  restored $($r.path)" }
    }
    foreach ($k in $user.Keys) {
        if ($user[$k].Count -eq 0) { continue }
        if (Read-YesNo ("Remove {0} ({1} file(s)) to the Recycle Bin?" -f $k, $user[$k].Count)) {
            foreach ($e in $user[$k]) {
                try { Remove-ToRecycleBin $e[0] $e[1] } catch { Write-Warn "could not remove $($e[0]): $($_.Exception.Message)" }
            }
        } else { Write-Info "  kept $k" }
    }
    Remove-EmptyDirs @($dirs.Keys | Where-Object { $_ })
    if ($trKeys.Count) { Invoke-ToolsUninstall $trec }
    $left = @($keep)
    $mf = Get-GamePath "$OwnDirName\install.manifest.csv"
    if ($left.Count -eq 0) { Remove-ToRecycleBin $mf } else {
        $text = "# SH4 Refined install manifest: the rows left after an uninstall (files changed since the install).`r`n" +
                (($left | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
        [System.IO.File]::WriteAllText($mf, $text, [System.Text.Encoding]::ASCII)
    }
    Show-SaveWarning
    Write-Info 'SH4 Refined is uninstalled. Backups stay in SH4Refined\original\ (yours to keep or delete).'
}

# ---------------------------------------------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------------------------------------------
try {
    if ($TestYes -and -not $TestExeMd5) { throw '-TestYes is for the tests only (with -TestExeMd5). Nothing changed.' }
    if ($NoTools -and $ToolsOnly) { throw '-NoTools and -ToolsOnly together do nothing. Nothing changed.' }
    $script:Game = [System.IO.Path]::GetFullPath((Find-GameDir))
    Assert-GameFolder
    Assert-GameClosed
    if (-not $Uninstall) { Test-VcRuntime }      # v3.72: warning only
    Assert-Writable                              # a delete-on-close test file; skipped under -WhatIf (nothing created)
    if ($Uninstall) {
        Invoke-Uninstall
    } else {
        Assert-FreeSpace
        Invoke-Install
    }
    if ($script:Warnings.Count) {
        Write-Host ''
        Write-Host ("{0} warning(s):" -f $script:Warnings.Count) -ForegroundColor Yellow
        foreach ($w in $script:Warnings) { Write-Host "  $w" -ForegroundColor Yellow }
    }
    exit 0
} catch {
    Write-Host ("ERROR: " + $_.Exception.Message) -ForegroundColor Red
    exit 1
}
