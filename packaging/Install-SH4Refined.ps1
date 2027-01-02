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
    Never touched: SH4Refined.ini (in the game folder and in SH4Refined\; the one exception is PLAYABLE EILEEN below),
    your preview pictures (*mine*), logs\,
    save\, textures\, your own content in SH4Refined\custom\ (the install makes that folder when it is missing,
    puts the seven MENU LANGUAGES below into it, and says what else is in it), the picture dumps in SH4Refined\custom_dump\ and SH4Refined\widescreen_dump\,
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
    v3.102 PLAYABLE EILEEN (a separate mod, not in this package): when its zip Playable-Eileen-v<version>.zip, or the
    unpacked folder of it, lies beside this installer, beside its folder or one folder further up, you are asked (default
    No) whether to install it too. Its zip is checked first (SHA256SUMS.txt when that lies beside it, every file's size
    and md5, the SH4 Refined version it needs). SH4 Refined is installed first; then Playable Eileen's own installer runs
    and undoes itself when something fails. Afterwards [Textures] Pack=1 is written into SH4Refined\SH4Refined.ini, only
    when that file is there and has no Pack line of its own. -Update takes it only when it is newer than the one in the
    game. -Uninstall asks (default No) whether to remove it too; its own uninstaller does that.
    v3.112: when no package of it lies there, the installer looks up its newest release on GitHub (one request to
    api.github.com) and asks (default No) whether to download it. The download is checked against that release's own
    SHA256SUMS.txt. Nothing is looked up with -NoEileen, -WhatIf or -Update, or when nobody can answer.
    v4.3.0 MENU LANGUAGES: SH4 Refined's menus in Dutch, French, German, Italian, Portuguese, Russian and Spanish, seven
    folders SH4Refined\custom\<language> Menus\ with two files each (pack.ini, text\refined.txt). You choose one in the
    game: Options, Interface, Menu Words; no setting is changed here. What was put there is recorded with its md5 in
    SH4Refined\data\install\languages.install.csv. An update replaces a text only while it is still the one that was put
    there: one you changed, a folder of the same name that was there before, and a folder you took out stay as they are.
    -Uninstall sends the unchanged ones to the Recycle Bin; a changed one counts as your own content (asked).

.PARAMETER WithEileen
    Install Playable Eileen too when its package lies beside this installer, without asking (with -Uninstall: remove it too).
.PARAMETER NoEileen
    Do not look for Playable Eileen and do not ask (with -Uninstall: leave it in the game).

.PARAMETER NoLanguages
    Do not put the menu languages in and do not update them (see MENU LANGUAGES above).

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
    # the first plain argument is the game folder (or SILENT HILL 4.exe): drop either on Install-SH4Refined.cmd
    [Parameter(Position = 0)][string]$GameDir,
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
    # v3.102: Playable Eileen (a separate mod) beside this installer: install it too / leave it out, without asking. With
    # -Uninstall: remove it too / leave it in.
    [switch]$WithEileen,
    [switch]$NoEileen,
    # v4.3.0: leave the menu languages alone: none is put into SH4Refined\custom\, none there is updated.
    [switch]$NoLanguages,
    # v3.102: one more folder where Playable Eileen's package may lie (the updater passes the folder it was started from).
    # Only an existing folder on a local drive is looked at.
    [string]$AlsoLookIn,
    # TEST ONLY (hidden, needs -TestExeMd5): what is typed at the sharper-skins question ('enter' = just Enter).
    [Parameter(DontShow = $true)][string]$TestSkins,
    # TEST ONLY (hidden, needs -TestExeMd5): a folder that stands for the download place of Playable Eileen (a file "latest"
    # with the release information, and the files it names); it switches the download on.
    [Parameter(DontShow = $true)][string]$TestEileenFrom,
    # TEST ONLY (hidden): the ports probed for a running Content Manager / Texture Studio (default 8790..8810 / 8310..8329).
    [Parameter(DontShow = $true)][int[]]$TestCmPorts,
    [Parameter(DontShow = $true)][int[]]$TestTsPorts,
    # TEST ONLY (hidden, v3.76 F3a): the ports probed for a running tool instead of the real ones, for both tools. With -TestExeMd5
    # and none given nothing is probed (a test never depends on the tool servers running on this PC). -TestCmPorts / -TestTsPorts
    # still override it for their own tool.
    [Parameter(DontShow = $true)][int[]]$TestToolPorts,
    # TEST ONLY (hidden): accept this md5 for SILENT HILL 4.exe instead of GOG v7's (a fake game folder).
    [Parameter(DontShow = $true)][string]$TestExeMd5,
    # TEST ONLY (hidden): "recycle" by moving into this folder instead of the Windows Recycle Bin.
    [Parameter(DontShow = $true)][string]$TestRecycleDir,
    # TEST ONLY (hidden): this run's aside folder is named .sh4r_old_<this> instead of using the process id (collision test).
    [Parameter(DontShow = $true)][string]$TestAsideTag,
    # TEST ONLY (hidden, needs -TestExeMd5): answer "yes" to every question (the tests run without a console).
    [Parameter(DontShow = $true)][switch]$TestYes,
    # TEST ONLY (hidden): the folder holding msvcp140.dll / vcruntime140.dll for the VC++ runtime warning (a fixture) instead of SysWOW64 / System32.
    [Parameter(DontShow = $true)][string]$TestSystemDir,
    # TEST ONLY (hidden): these folders stand for the drive roots of the game scan, and the registry and the default GOG
    # folder are not looked at.
    [Parameter(DontShow = $true)][string[]]$TestSearchRoots,
    # TEST ONLY (hidden, needs -TestExeMd5): the number typed when several games were found.
    [Parameter(DontShow = $true)][int]$TestPick,
    # TEST ONLY (hidden): extra known exe builds, each "<md5>=<name>".
    [Parameter(DontShow = $true)][string[]]$TestKnownBuild,
    # v3.76 (I5, hidden): the restarted-as-administrator copy of this run (waits for a key at the end).
    [Parameter(DontShow = $true)][switch]$ElevatedChild,
    # TEST ONLY (hidden): instead of starting the elevated copy, write the command line it WOULD start into this file; exit 0.
    # The "restart as administrator" question is asked even under -NonInteractive then.
    [Parameter(DontShow = $true)][string]$TestElevate,
    # TEST ONLY (hidden): the write test reports "not writable".
    [Parameter(DontShow = $true)][switch]$TestNotWritable,
    # TEST ONLY (hidden): 'yes' / 'no' instead of asking Windows whether this run is elevated.
    [Parameter(DontShow = $true)][string]$TestIsAdmin,
    # TEST ONLY (hidden, needs -TestExeMd5): the number chosen in the "run again later" menu (I7).
    [Parameter(DontShow = $true)][int]$TestMenu,
    # TEST ONLY (hidden): instead of starting the game, the Content Manager or the browser, write what WOULD be started
    # ("game|cm|url<TAB>target") into this file. With -TestExeMd5 and no -TestStart the end questions are not asked at all.
    [Parameter(DontShow = $true)][string]$TestStart,
    # TEST ONLY (hidden): the folder that stands for the desktop (the desktop shortcut question is only asked then, under -TestExeMd5).
    [Parameter(DontShow = $true)][string]$TestDesktop,
    # TEST ONLY (hidden, needs -TestStart): the answers to the end questions in order, e.g. "y,n,n" (missing = n).
    [Parameter(DontShow = $true)][string]$TestAnswers,
    # v3.123 (hidden): "Install SH4 Refined.cmd -Text": text mode by hand. It changes nothing here: this script IS the text mode.
    [Parameter(DontShow = $true)][switch]$Text,
    # v3.123 (hidden): read only: writes what the setup window must know (game folders, versions, parts, sizes) into this file
    # as JSON and ends. Nothing is changed, nothing is fetched.
    [Parameter(DontShow = $true)][string]$Describe,
    # v3.123 (hidden): the folder in which the setup window (SH4Refined-Setup.ps1) reads this run's events and answers its questions.
    [Parameter(DontShow = $true)][string]$WindowDir,
    # v3.123 (hidden, with -Uninstall): take out only Playable Eileen, with her own uninstaller.
    [Parameter(DontShow = $true)][switch]$OnlyEileen
)

Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'

# v3.76 (I8): everything the run prints is also kept, and written to SH4Refined\logs\install-<time>.txt at the end
# (the console then ends with a short summary). This shadows the cmdlet inside the script.
$script:Report = New-Object System.Collections.ArrayList
# v3.77 (I): the progress bar's state (see Show-Bar). BarState 0 = not decided yet, 1 = on, -1 = off (no console, or it failed once).
$script:BarState = 0
$script:BarDrawn = $false
$script:BarLen = 0
$script:BarClock = $null
$script:BarLastMs = -1000
$script:BarUnicode = $false
function Write-Host {
    [CmdletBinding()]
    param(
        [Parameter(Position = 0, ValueFromRemainingArguments = $true)][object[]]$Object,
        [switch]$NoNewline,
        [object]$Separator = ' ',
        [System.ConsoleColor]$ForegroundColor,
        [System.ConsoleColor]$BackgroundColor
    )
    if ($script:BarDrawn) { Hide-Bar }              # a line of text never lands on top of the bar
    $t = ''
    if ($null -ne $Object) { $t = (@($Object | ForEach-Object { [string]$_ }) -join [string]$Separator) }
    [void]$script:Report.Add($t)
    if ($WindowDir) { Send-Window @($(if ($PSBoundParameters.ContainsKey('ForegroundColor') -and $ForegroundColor -eq 'Red') { 'error' } else { 'info' }), $t) }
    Microsoft.PowerShell.Utility\Write-Host @PSBoundParameters
}
$script:Bound = @{}
foreach ($k in $PSBoundParameters.Keys) { $script:Bound[$k] = $PSBoundParameters[$k] }   # v3.76: for the elevated restart

# ---------------------------------------------------------------------------------------------------------------
# Constants
# ---------------------------------------------------------------------------------------------------------------
$GogId          = '1141086411'
$GogRegKey      = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1141086411'
$GogDefaultDir  = 'C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4'
$ExeName        = 'SILENT HILL 4.exe'
$ExeMd5GogV7    = '15A85581ECA3D0664089C440B0ACADA1'
# Known SILENT HILL 4.exe builds (md5 -> name). An md5 shorter than 32 hex digits is a prefix (all the notes have of it).
# The first row is the only supported build. Sources: SH4_MODDING_KNOWLEDGE.md (GOG v7 md5 15a85581eca3...; a tester's exe
# of the same size, md5 59cb9956..., "an older GOG build: 14 small differences from GOG v7").
$KnownExeBuilds = @(
    @{ Md5 = '15A85581ECA3D0664089C440B0ACADA1'; Name = 'GOG Silent Hill 4, version 7 (2.0.0.7)' }
    @{ Md5 = '59CB9956'; Name = 'an older GOG build of Silent Hill 4 (before version 7)' }
)
$MinFreeMB      = 250
$OwnDirName     = 'SH4Refined'
$PeMinVersion   = [version]'1.26.1'
$GameFolderSrc  = @('Game folder files', 'game')                         # zip name, then the repo's packaging\ name
$RendererSrc    = @('Optional - Renderer (dgVoodoo2)', 'renderer')
$KeepIfPresent  = @('dgVoodoo.conf')                                     # the user's renderer choice: never replaced
$OldLayoutDirs  = @{ 'fonts' = 'SH4Refined\data\fonts'; 'dgVoodoo_variants' = 'SH4Refined\data\dgVoodoo' }   # v3.76 layout 2: root -> data\
$OldLayoutStock = 'SH4Refined_preview_stock.*'                           # root -> SH4Refined\data\preview\
# install.manifest.csv statuses: ours = installed by SH4 Refined (-Uninstall recycles it while its md5 matches);
# replaced = there before, backed up and replaced (-Uninstall puts it back); kept = there before and left as it was
# (a dgVoodoo.conf the player already had; -Uninstall leaves it).
$ManifestStatuses = @('ours', 'replaced', 'kept')
# v3.68: the player's own content (the dll only reads it; the installer makes the empty folder and never touches what
# the player put in it), the kind folders inside it (any other sub-folder is a pack; one starting with "_" is off), and the dll's
# picture dumps (written for the player to paint; never touched either). All are protected (Test-Protected).
$CustomRel      = 'SH4Refined\custom'
$CustomKinds    = @('widescreen', 'textures', 'fonts', 'presets', 'preview')
# v4.3.0: the one thing the installer does put there: the menu languages (see "the menu languages" below).
$LangManifestName = 'languages.manifest.csv'
$LangSrcTop       = 'Menu languages'
$LangRecordRel    = 'SH4Refined\data\install\languages.install.csv'
$LangNames        = @('Dutch Menus', 'French Menus', 'German Menus', 'Italian Menus', 'Portuguese Menus', 'Russian Menus', 'Spanish Menus')
$LangText         = 'text\refined.txt'
$LangFiles        = @('pack.ini', $LangText)                           # the text last: it decides whether a folder is still ours
$DumpRels       = @('SH4Refined\custom_dump', 'SH4Refined\widescreen_dump', 'SH4Refined\logs\custom_dump', 'SH4Refined\logs\widescreen_dump')   # old + new places (layout 2)
# v3.68 MERGE: the dll's diagnostic files (InterpDiag: SH4Refined_pacing.csv and the frame dumps; written only when the
# hidden [Window] InterpDiag asks), protected and asked at -Uninstall like the dumps.
$DiagRel        = 'SH4Refined\diag'
$DiagRels       = @('SH4Refined\diag', 'SH4Refined\logs\diag')                  # old + new place
# v3.70: the tools shipped with SH4 Refined. Package: Tools\<Src>\... + tools.manifest.csv (tool,path,size,md5; paths
# relative to the tool folder, backslashes). Installed: SH4Refined\<Dir>\... ; the record of what was installed (unit
# = a top-level program file or folder of the tool) is SH4Refined\tools.install.csv. UserPaths are the user's own
# data inside the tool folder: never written, moved or removed except by -Uninstall after a "yes". Deep = a top-level
# folder whose sub-folders are separate units (Texture Studio's app\: painter, runtime, tools replaced, data kept).
# Skippable = a unit that is left alone when its install.manifest.csv rows did not change (Content Manager runtime\).
$ToolsManifestName = 'tools.manifest.csv'
$ToolsSrcTop       = 'Tools'
# v3.76 layout 2 (staging\v376\LAYOUT2_SPEC.md): the installer's own records and the tool folders have an OLD and a NEW place.
# Nothing below names them except Get-OwnRel / Get-ToolDirRel (the ONE place that answers "where is item X now"; F3b adds the moves).
$ToolsRecordNewRel = 'SH4Refined\data\install\tools.install.csv'
$ToolsRecordOldRel = 'SH4Refined\tools.install.csv'
$ManifestNewRel    = 'SH4Refined\data\install\install.manifest.csv'
$ManifestOldRel    = 'SH4Refined\install.manifest.csv'
$OriginalNewRel    = 'SH4Refined\data\install\original'
$OriginalOldRel    = 'SH4Refined\original'
$ToolsHomeNewRel   = 'SH4Refined\Tools'                                   # S\tools and S\Tools are one folder on Windows
$ToolsHomeOldRel   = 'SH4Refined'                                         # the old place of a tool folder: S\<Dir>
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
# v3.76: the installed helper files. ToolsDirRel is the ONE place that names the folder of the launchers (a later release
# may move it: the .cmd files find the kept installer from it). The kept installer copy sits beside install.manifest.csv.
$ToolsDirRel      = 'SH4Refined\Tools'
$ToolsDirOldRel   = 'SH4Refined\tools'
$KeptInstallerRel = 'SH4Refined\data\install\Install-SH4Refined.ps1'
$FirstStartRel    = 'SH4Refined\data\first_start.ini'                 # v4.0: Write-FirstStart; read by Playable Eileen's dll
$KeptInstallerOldRel = 'SH4Refined\Install-SH4Refined.ps1'
$CmLauncherName   = 'Start SH4 Content Manager.cmd'
$VcRedistUrl      = 'https://aka.ms/vs/17/release/vc_redist.x86.exe'
$ReleasesUrl      = 'https://github.com/Gear2ndGandalf/sh4-refined/releases'
# v3.102: Playable Eileen. $EileenRepo = the repository ("owner/name") whose newest release may be downloaded when no package
# lies beside the installer; empty = the download is switched off and no text speaks of one.
$EileenRepo       = 'Gear2ndGandalf/sh4-playable-eileen'               # v3.112.0: public since 2026-12-30
$EileenMinRefined = [version]'3.98.0'                                    # when its package names none
$EileenUninstRel  = 'PlayableEileen_Uninstall\Uninstall_PlayableEileen.ps1'
$EileenJournalRel = 'PlayableEileen_install_not_finished.txt'            # there = its last installation was cut off
$EileenWorkMark   = 'sh4refined_work_folder.txt'                         # marks our own folder for its unpacked package
$script:EileenWork  = ''
$script:EileenState = ''                                                 # '' = no part of this run, 'done', 'failed', 'left' (an update without her), 'stays' (could not be removed)
$script:EileenPassedOver = $false                                       # v4.0: a faulty newer package beside the installer was passed over
$script:EileenSkins = $false                                             # the player said yes to Pack=0 becoming Pack=1
$script:AnswerQueue = New-Object System.Collections.ArrayList
if ($TestAnswers) { foreach ($a in $TestAnswers.Split(',')) { [void]$script:AnswerQueue.Add($a.Trim()) } }
$script:Installed  = $false
$script:CmInstalled = $false

$script:PkgDir   = $PSScriptRoot
# v3.76 (I6): in the new package layout the installer sits in files\ and the root holds only the .cmd and README.txt;
# PkgRoot is then that root (the "downloaded from the Internet" mark is removed there too). Flat layout: the same folder.
$script:PkgRoot  = $PSScriptRoot
if ((Split-Path -Leaf $PSScriptRoot) -eq 'files' -and [System.IO.File]::Exists([System.IO.Path]::Combine((Split-Path -Parent $PSScriptRoot), 'Install SH4 Refined.cmd'))) {
    $script:PkgRoot = Split-Path -Parent $PSScriptRoot
}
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

# ---- v4.0: the setup window (SH4Refined-Setup.ps1). It makes -WindowDir with an empty events.txt and keeps the file window.open
# there while it lives (Windows removes that file with the window, also when it crashes). This run writes one line per event into
# events.txt: fields between tabs, \\ \t \n for a backslash, a tab and a new line in them:
#   info <text> | error <text> | warn <text> | bar <what> <done> <total> (total 0 = not known) | ask <id> <key> <question> |
#   fact <name> <value> | endwarn <text> | end <exit code> <error> <closing lines>
# A question is answered by the file answer-<id>.txt ("y" or "n"). No window any more = "no", as with nobody at a console.
$script:WinAsk = 0
$script:WinClock = [System.Diagnostics.Stopwatch]::StartNew()
$script:WinBarMs = -1000
$script:WinBarWhat = ''
$script:EndFrom = -1

function Test-WindowOpen { return [System.IO.File]::Exists([System.IO.Path]::Combine($WindowDir, 'window.open')) }

# Writes one event. It never makes a file and never throws: a window that is gone must not stop an installation.
function Send-Window([string[]]$Fields) {
    if (-not $WindowDir) { return }
    try {
        $l = (@($Fields | ForEach-Object { ([string]$_).Replace('\', '\\').Replace("`t", '\t').Replace("`r", '').Replace("`n", '\n') }) -join "`t") + "`n"
        $b = [System.Text.Encoding]::UTF8.GetBytes($l)
        $fs = [System.IO.File]::Open([System.IO.Path]::Combine($WindowDir, 'events.txt'), 'Open', 'Write', 'ReadWrite')
        try { [void]$fs.Seek(0, 'End'); $fs.Write($b, 0, $b.Length) } finally { $fs.Dispose() }
    } catch { }
}

# The progress bar's numbers, at most ten times a second.
function Send-WindowBar([string]$What, [long]$Done, [long]$Total) {
    $ms = $script:WinClock.ElapsedMilliseconds
    if ($What -eq $script:WinBarWhat -and ($ms - $script:WinBarMs) -lt 100) { return }
    $script:WinBarMs = $ms; $script:WinBarWhat = $What
    Send-Window @('bar', $What, [string]$Done, [string]$Total)
}

# Asks the window: $true only for a clear "y". Waits as long as the window is there; without it the answer is "no".
function Read-WindowAnswer([string]$Question, [string]$Key = '') {
    $script:WinAsk++
    $id = "$PID-$script:WinAsk"
    $a = 'n'; $who = 'the window is closed'
    if (Test-WindowOpen) {
        Send-Window @('ask', $id, $Key, $Question)
        $f = [System.IO.Path]::Combine($WindowDir, "answer-$id.txt")
        while ($true) {
            $open = Test-WindowOpen                                  # looked at first: an answer given just before the end counts
            if ([System.IO.File]::Exists($f)) {
                try { $a = [System.IO.File]::ReadAllText($f).Trim(); $who = 'setup window'; [System.IO.File]::Delete($f); break } catch { }
            } elseif (-not $open) { break }
            Start-Sleep -Milliseconds 100
        }
    }
    $yes = ($a -match '^(y|yes)$')
    Write-Info ("$Question [y/N] -> " + $(if ($yes) { 'Y' } else { 'N' }) + " ($who)")
    return $yes
}

# The last event of a run: the warnings that still stand, the exit code, the error, the closing lines.
function Send-WindowEnd([int]$Code, [string]$Problem) {
    if (-not $WindowDir) { return }
    foreach ($w in $script:Warnings) { Send-Window @('endwarn', $w) }
    $last = ''
    if ($script:EndFrom -ge 0) { $last = (@($script:Report.ToArray()) | Select-Object -Skip $script:EndFrom) -join "`n" }
    Send-Window @('end', [string]$Code, $Problem, $last)
    if (-not (Test-WindowOpen)) {                                    # nobody left to read it: our two small files go
        try {
            [System.IO.File]::Delete([System.IO.Path]::Combine($WindowDir, 'events.txt'))
            [System.IO.Directory]::Delete($WindowDir, $false)
        } catch { }
    }
}

# Only a plain folder that holds the window's own events.txt is used (no junction or link).
function Assert-WindowDir {
    $ok = $false
    try {
        $script:WindowDir = [System.IO.Path]::GetFullPath($WindowDir)
        $ev = [System.IO.Path]::Combine($WindowDir, 'events.txt')
        $ok = ([System.IO.File]::Exists($ev) -and -not (([System.IO.File]::GetAttributes($WindowDir) -bor [System.IO.File]::GetAttributes($ev)) -band [System.IO.FileAttributes]::ReparsePoint))
    } catch { }
    if (-not $ok) { $script:WindowDir = ''; throw '-WindowDir is not a folder of the setup window. Nothing changed.' }
}

# Prints one line of progress.
function Write-Info([string]$Text) { Write-Host $Text }

# Prints and remembers a warning (repeated in the summary).
function Write-Warn([string]$Text) {
    [void]$script:Warnings.Add($Text)
    if ($WindowDir) { Send-Window @('warn', $Text) }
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
            if (Read-EndAnswer 'Open Microsoft''s download page now?') { Invoke-Start 'url' $VcRedistUrl '' }   # v3.76 (I9)
        }
    } catch { }
}

# v3.76: a question at the end of a run (or the VC++ page question): "no" without asking when nobody can be asked
# (-NonInteractive, no console). Tests: -TestYes answers yes, -TestAnswers one answer per question; under -TestExeMd5
# without -TestStart nothing is asked (a test run never starts anything).
function Read-EndAnswer([string]$Question) {
    if ($TestExeMd5 -and -not $TestStart) { return $false }
    if ($TestAnswers) {
        $a = ''
        if ($script:AnswerQueue.Count) { $a = [string]$script:AnswerQueue[0]; $script:AnswerQueue.RemoveAt(0) }
        $yes = ($a -match '^(y|yes)$')
        Write-Info ("$Question [y/N] -> " + $(if ($yes) { 'Y' } else { 'N' }) + ' (test mode)')
        return $yes
    }
    if ($TestYes) { return (Read-YesNo $Question) }
    if (Test-NoConsole) { return $false }
    return (Read-YesNo $Question)
}

# v3.76: starts a program, a file or a web page; with -TestStart it only writes "kind<TAB>target" into that file.
function Invoke-Start([string]$Kind, [string]$Target, [string]$WorkDir) {
    if ($TestStart) { [System.IO.File]::AppendAllText($TestStart, "$Kind`t$Target`r`n", [System.Text.Encoding]::ASCII); return }
    try {
        if ($WorkDir) { Start-Process -FilePath $Target -WorkingDirectory $WorkDir } else { Start-Process -FilePath $Target }
    } catch { Write-Warn "could not start $Target ($($_.Exception.Message))" }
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

# ---- v3.76 layout 2: "where is item X now" -------------------------------------------------------------------------------
function Test-OwnFile([string]$Rel) { return [System.IO.File]::Exists((Get-GamePath $Rel)) }
function Test-OwnDir([string]$Rel) { return [System.IO.Directory]::Exists((Get-GamePath $Rel)) }

# True when the install's records are at the OLD places only (an install made by v3.70 .. v3.75 that was not moved yet).
function Test-OldLayoutInstall {
    if ((Test-OwnFile $ManifestNewRel) -or (Test-OwnFile $ToolsRecordNewRel)) { return $false }
    return ((Test-OwnFile $ManifestOldRel) -or (Test-OwnFile $ToolsRecordOldRel))
}

# The game-relative place of one of the installer's own items, NOW: a record is read at the new place first, then the old;
# a new record is written where the other one is (an old-layout install keeps its records where they are; only a fresh
# install uses the new places throughout). Items: manifest, toolsrec, original (backups folder), kept (the installer copy),
# toolsdir (the helper .cmd files). F3b's moves change this function and nothing else.
function Get-OwnRel([string]$Item) {
    switch ($Item) {
        'manifest' {
            if (Test-OwnFile $ManifestNewRel) { return $ManifestNewRel }
            if ((Test-OwnFile $ManifestOldRel) -or (Test-OldLayoutInstall)) { return $ManifestOldRel }
            return $ManifestNewRel
        }
        'toolsrec' {
            if (Test-OwnFile $ToolsRecordNewRel) { return $ToolsRecordNewRel }
            if ((Test-OwnFile $ToolsRecordOldRel) -or (Test-OldLayoutInstall)) { return $ToolsRecordOldRel }
            return $ToolsRecordNewRel
        }
        'original' {
            if (Test-OwnDir $OriginalNewRel) { return $OriginalNewRel }
            if (Test-OldLayoutInstall) { return $OriginalOldRel }
            return $OriginalNewRel
        }
        'kept'     { if (Test-OldLayoutInstall) { return $KeptInstallerOldRel } return $KeptInstallerRel }
        'toolsdir' { if (Test-OldLayoutInstall) { return $ToolsDirOldRel } return $ToolsDirRel }
    }
    throw "Get-OwnRel: unknown item '$Item'"
}
function Get-OwnPath([string]$Item) { return (Get-GamePath (Get-OwnRel $Item)) }

# The game-relative folder of a tool: S\Tools\<Dir> when it exists, else S\<Dir> when it exists, else the new place.
function Get-ToolDirRel($Def) {
    $new = "$ToolsHomeNewRel\$($Def.Dir)"
    if (Test-OwnDir $new) { return $new }
    $old = "$ToolsHomeOldRel\$($Def.Dir)"
    if (Test-OwnDir $old) { return $old }
    return $new
}
function Get-ToolDir($Def) { return (Get-GamePath (Get-ToolDirRel $Def)) }
function Get-CmLauncherRel { return ((Get-ToolDirRel $ToolDefs['cm']) + '\' + $CmLauncherName) }

# The relative path from a folder (game-relative) to a file (game-relative): "..\data\install\x.ps1".
function Get-RelFromTo([string]$FromDir, [string]$ToFile) {
    $f = @($FromDir.Split('\')); $t = @($ToFile.Split('\')); $i = 0
    while ($i -lt $f.Count -and $i -lt ($t.Count - 1) -and $f[$i] -ieq $t[$i]) { $i++ }
    return (('..\' * ($f.Count - $i)) + (($t[$i..($t.Count - 1)]) -join '\'))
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
                     'sh4refined\sh4refined.ini.cmbak', 'sh4refined\texture studio\app\data',  # v3.68 MERGE: + diag
                     # v3.76 layout 2: the new places of the same items (the old ones above stay protected) + the dll's state in data\
                     'sh4refined\tools\content manager\data', 'sh4refined\tools\content manager\settings.json',
                     'sh4refined\tools\texture studio\app\data', 'sh4refined\logs\custom_dump', 'sh4refined\logs\widescreen_dump',
                     'sh4refined\logs\diag', 'sh4refined\data\sh4refined.muted', 'sh4refined\data\presets_undo.ini',
                     'sh4refined\sh4refined.muted', 'sh4refined\presets_undo.ini', 'sh4refined\custom\preview') {
        if ($r -eq $top -or $r.StartsWith($top + '\')) { return $true }
    }
    $leaf = [System.IO.Path]::GetFileName($r)
    if ($leaf -like 'sh4refined_preview_mine*' -or $leaf -like '*.ini' -or $leaf -like '*.cmbak') { return $true }
    return $false
}

# True when no one can be asked (redirected input, no user session, -NonInteractive).
function Test-NoConsole {
    if ($WindowDir) { return (-not (Test-WindowOpen)) }              # v3.123: the setup window is asked instead
    return ([Console]::IsInputRedirected -or -not [Environment]::UserInteractive -or
            ([Environment]::GetCommandLineArgs() -contains '-NonInteractive'))
}

# ---------------------------------------------------------------------------------------------------------------
# v3.77 (I): a one-line progress bar for the slow steps (md5 checks, copies), so the window does not look frozen.
# It is drawn only in a real console (never when output is redirected or no one can be asked), redrawn in place with a
# carriage return at most ten times a second, and switched off for the rest of the run at the first console error.
# Rust-red fill on dark grey (Silent Hill 4's Room 302); '#' and '-' when the console cannot show block characters.
# ---------------------------------------------------------------------------------------------------------------

# The console's width and whether its output encoding can show the two block characters.
function Get-BarEnv {
    $uni = $false
    try {
        $enc = [Console]::OutputEncoding
        $s = ([string][char]0x2588) + ([string][char]0x2591)
        $uni = ($enc.GetString($enc.GetBytes($s)) -ceq $s)
    } catch { $uni = $false }
    return @{ Width = [int][Console]::WindowWidth; Unicode = $uni; Redirected = [Console]::IsOutputRedirected }
}

# Writes one piece of the bar (the only place that touches the console; not the report).
function Write-BarText([string]$Text, [string]$Color) {
    Microsoft.PowerShell.Utility\Write-Host $Text -NoNewline -ForegroundColor $Color
}

# Decided once: is there a real console to draw in?
function Test-BarOn {
    if ($script:BarState -ne 0) { return ($script:BarState -gt 0) }
    $script:BarState = -1
    try {
        if ($env:SH4R_NOBAR) { return $false }
        if (Test-NoConsole) { return $false }
        $e = Get-BarEnv
        if ($e.Redirected) { return $false }
        if ($e.Width -lt 30) { return $false }
        $script:BarUnicode = [bool]$e.Unicode
        $script:BarClock = [System.Diagnostics.Stopwatch]::StartNew()
        $script:BarState = 1
    } catch { $script:BarState = -1 }
    return ($script:BarState -gt 0)
}

# The pieces of one frame, in order: @{ T = text; C = colour }. Never longer than Width - 1 characters.
function Get-BarParts([string]$Phase, [long]$Done, [long]$Total, [int]$Width, [bool]$Unicode) {
    if ($Total -lt 1) { $Total = 1; $Done = 0 }
    if ($Done -lt 0) { $Done = 0 }
    if ($Done -gt $Total) { $Done = $Total }
    $ci = [System.Globalization.CultureInfo]::InvariantCulture
    $pct = [int][math]::Floor(100.0 * $Done / $Total)
    $label = '{0} {1} / {2}' -f $Phase, $Done.ToString('N0', $ci), $Total.ToString('N0', $ci)
    $inner = 24
    $max = $Width - 1
    while ($inner -gt 10 -and (2 + 1 + $inner + 2 + 4 + 2 + $label.Length) -gt $max) { $inner-- }
    $room = $max - (2 + 1 + $inner + 2 + 4 + 2)
    if ($room -lt 0) { $room = 0 }
    if ($label.Length -gt $room) { $label = $label.Substring(0, $room) }
    $fill = [int][math]::Floor([double]$inner * $Done / $Total)
    $fc = '#'; $rc = '-'
    if ($Unicode) { $fc = [string][char]0x2588; $rc = [string][char]0x2591 }
    return @(
        @{ T = '  ['; C = 'DarkGray' },
        @{ T = ($fc * $fill); C = 'DarkRed' },
        @{ T = ($rc * ($inner - $fill)); C = 'DarkGray' },
        @{ T = '] '; C = 'DarkGray' },
        @{ T = ('{0,3}%' -f $pct); C = 'Gray' },
        @{ T = ('  ' + $label); C = 'Gray' }
    )
}

# The plain text of a frame (what the console shows, without colours).
function Get-BarFrame([string]$Phase, [long]$Done, [long]$Total, [int]$Width, [bool]$Unicode) {
    return (@(Get-BarParts $Phase $Done $Total $Width $Unicode | ForEach-Object { $_.T }) -join '')
}

# Draws (or redraws in place) the bar. Draws nothing without a console; at most about ten frames a second.
function Show-Bar([string]$Phase, [long]$Done, [long]$Total) {
    if ($WindowDir) { Send-WindowBar $Phase $Done $Total; return }
    if (-not (Test-BarOn)) { return }
    try {
        $ms = $script:BarClock.ElapsedMilliseconds
        if ($script:BarDrawn -and ($ms - $script:BarLastMs) -lt 100) { return }
        $script:BarLastMs = $ms
        $e = Get-BarEnv
        $parts = @(Get-BarParts $Phase $Done $Total $e.Width $script:BarUnicode)
        $len = 0
        foreach ($p in $parts) { $len += $p.T.Length }
        Write-BarText "`r" 'Gray'
        foreach ($p in $parts) { if ($p.T.Length) { Write-BarText $p.T $p.C } }
        if ($script:BarLen -gt $len) { Write-BarText (' ' * ($script:BarLen - $len)) 'Gray'; Write-BarText (("`b") * ($script:BarLen - $len)) 'Gray' }
        $script:BarLen = $len
        $script:BarDrawn = $true
    } catch { $script:BarState = -1; $script:BarDrawn = $false }
}

# Wipes the bar line (the cursor goes back to its start), so the next line of text starts clean.
function Hide-Bar {
    if (-not $script:BarDrawn) { return }
    $script:BarDrawn = $false
    try {
        Write-BarText ("`r" + (' ' * $script:BarLen) + "`r") 'Gray'
    } catch { $script:BarState = -1 }
    $script:BarLen = 0
}

# v3.76 (run from inside the zip): the package files (payload.manifest.csv) must be beside the installer.
function Assert-PackageBeside {
    if ([System.IO.File]::Exists([System.IO.Path]::Combine($script:PkgDir, 'payload.manifest.csv'))) { return }
    Write-Host 'Right-click the zip, choose Extract All, then run Install-SH4Refined.cmd from the extracted folder.' -ForegroundColor Red
    Send-WindowEnd 3 'The files of SH4 Refined are not beside the installer. Unpack the whole zip first (right-click it, choose Extract All).'
    if (-not $WindowDir -and -not $env:SH4R_FROM_CMD -and -not (Test-NoConsole)) {      # the .cmd pauses itself
        Write-Host 'Press any key to close.'
        try { [void][Console]::ReadKey($true) } catch { }
    }
    exit 3
}

# v3.76: removes the "downloaded from the Internet" mark (Zone.Identifier) from the files of the package folder only
# (never through a junction or link). Errors are ignored. Under -WhatIf nothing is changed.
function Unblock-PackageFiles {
    if ($WhatIfPreference) { Write-Info 'WhatIf: the "downloaded from the Internet" mark of the package files is left as it is.'; return }
    try {
        $n = 0
        $stack = New-Object System.Collections.Generic.Stack[string]
        $stack.Push($script:PkgRoot)
        while ($stack.Count) {
            foreach ($e in @(Get-ChildItem -LiteralPath $stack.Pop() -Force -ErrorAction SilentlyContinue)) {
                if ($e.Attributes -band [System.IO.FileAttributes]::ReparsePoint) { continue }
                if ($e.PSIsContainer) { $stack.Push($e.FullName); continue }
                if (Get-Item -LiteralPath $e.FullName -Stream 'Zone.Identifier' -ErrorAction SilentlyContinue) {
                    Unblock-File -LiteralPath $e.FullName -ErrorAction SilentlyContinue
                    $n++
                }
            }
        }
        if ($n) { Write-Info "Removed the 'downloaded from the Internet' mark from $n package file(s)." }
    } catch { }
}

# Asks a yes / no question; "no" when there is no console to ask (redirected input, -NonInteractive).
# $Key (v4.0) names the question for the setup window, which may have asked it on its own page before.
function Read-YesNo([string]$Question, [string]$Key = '') {
    if ($TestYes) {
        Write-Info "$Question [y/N] -> Y (test mode)"
        return $true
    }
    if ($WindowDir) { return (Read-WindowAnswer $Question $Key) }
    if (Test-NoConsole) {                       # v3.76: also -NonInteractive (Read-Host would only fail there)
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
    if (-not (Test-PlainRel $Rel)) { throw "the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv has a bad path: '$Rel')" }
    if (Test-Protected $Rel) { throw "the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv names a protected file: '$Rel')" }
}

# The path rules of Assert-SafeRel alone (v3.102: also for the names in Playable Eileen's package): $true = a plain relative path.
function Test-PlainRel([string]$Rel) {
    if ([string]::IsNullOrEmpty($Rel) -or $Rel.IndexOfAny([char[]]'/:~*?"<>|') -ge 0 -or $Rel -match '[\x00-\x1F]' -or $Rel.StartsWith('\')) { return $false }
    foreach ($seg in $Rel.Split('\')) {
        if ($seg -eq '' -or $seg -eq '.' -or $seg -eq '..' -or $seg.Trim() -ne $seg -or $seg.EndsWith('.')) { return $false }
    }
    return $true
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
        $bl = $Rel.ToLowerInvariant()
        if (-not ($bl.StartsWith('original\') -or $bl.StartsWith('data\install\original\'))) { return 'a backup outside SH4Refined\original\ or SH4Refined\data\install\original\' }
        $want = "$OwnDirName\$Rel"
    } else {
        $low = $Rel.ToLowerInvariant()
        if (Test-Protected $Rel) { return 'a protected file (settings, logs, save\, textures\, your preview pictures, your own content, the picture dumps or the diagnostic files)' }
        if ($low.StartsWith('sh4refined\original\') -or $low.StartsWith('sh4refined\data\install\original\') -or $low -eq 'sh4refined\install.manifest.csv' -or $low -eq 'sh4refined\data\install\install.manifest.csv') { return 'the installer''s own backups or manifest' }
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

# A registry value, or '' when the key has none (strict mode: a missing property would throw).
function Get-RegText($Key, [string]$Name) {
    $p = $Key.PSObject.Properties[$Name]
    if ($p -and $p.Value) { return [string]$p.Value }
    return ''
}

# The folders GOG's entries in Windows name: the game's own key, then its uninstall entry (InstallLocation, or the
# folder of the uninstaller).
function Get-RegistryGameDirs {
    $out = New-Object System.Collections.ArrayList
    try {
        $reg = Get-ItemProperty -LiteralPath $GogRegKey -Name 'path' -ErrorAction SilentlyContinue
        if ($reg) { $t = Get-RegText $reg 'path'; if ($t) { [void]$out.Add($t.TrimEnd('\')) } }
        foreach ($root in @('HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall', 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall')) {
            foreach ($k in @(Get-ChildItem -LiteralPath $root -ErrorAction SilentlyContinue)) {
                $p = Get-ItemProperty -LiteralPath $k.PSPath -ErrorAction SilentlyContinue
                if (-not $p) { continue }
                if (-not ($k.PSChildName -like "*$GogId*" -or (Get-RegText $p 'DisplayName') -like 'Silent Hill 4*')) { continue }
                $t = Get-RegText $p 'InstallLocation'
                if ($t) { [void]$out.Add($t.Trim('"').TrimEnd('\')) }
                $u = (Get-RegText $p 'UninstallString').Trim('"')
                if ($u -match '^(.*)\\[^\\]*$') { [void]$out.Add($Matches[1].Trim('"')) }
            }
        }
    } catch { }
    return @($out | Where-Object { $_ } | Select-Object -Unique)
}

# The usual game folders of each fixed drive (or of each -TestSearchRoots folder): the exe at depth 1 or 2 below
# \GOG Games\, \Games\, GOG Galaxy's and Steam's library folders. Returns the folders holding SILENT HILL 4.exe.
function Find-GameDirsOnDisk {
    $roots = @()
    if ($TestSearchRoots) { $roots = @($TestSearchRoots) }
    else {
        foreach ($d in [System.IO.DriveInfo]::GetDrives()) {
            try { if ($d.DriveType -eq 'Fixed' -and $d.IsReady) { $roots += $d.RootDirectory.FullName } } catch { }
        }
    }
    $bases = @('GOG Games', 'Games', 'Program Files (x86)\GOG Galaxy\Games', 'Program Files (x86)\Steam\steamapps\common')
    $found = New-Object System.Collections.ArrayList
    $subs = {
        param([string]$Dir)
        $r = @()
        try {
            foreach ($x in [System.IO.Directory]::GetDirectories($Dir)) {
                if (-not ([System.IO.File]::GetAttributes($x) -band [System.IO.FileAttributes]::ReparsePoint)) { $r += $x }
            }
        } catch { }
        return $r
    }
    foreach ($root in $roots) {
        foreach ($b in $bases) {
            $base = [System.IO.Path]::Combine($root, $b)
            if (-not [System.IO.Directory]::Exists($base)) { continue }
            foreach ($d1 in (& $subs $base)) {
                foreach ($c in (@($d1) + @(& $subs $d1))) {
                    if ([System.IO.File]::Exists([System.IO.Path]::Combine($c, $ExeName)) -and $found -notcontains $c) { [void]$found.Add($c) }
                }
            }
        }
    }
    return @($found | Sort-Object)
}

# Several games found: a numbered list (path, supported build or not); the user types the number.
function Select-GameDir([string[]]$Dirs) {
    $want = $ExeMd5GogV7
    if ($TestExeMd5) { $want = $TestExeMd5.ToUpperInvariant() }
    Write-Info 'Silent Hill 4 was found in more than one place:'
    for ($i = 0; $i -lt $Dirs.Count; $i++) {
        $tag = 'not the supported build'
        if ((Get-Md5 (Join-Path $Dirs[$i] $ExeName)) -eq $want) { $tag = 'supported build: GOG v7' }
        Write-Info ('  {0}) {1}   [{2}]' -f ($i + 1), $Dirs[$i], $tag)
    }
    if ($TestPick) { $a = [string]$TestPick }
    elseif ($WindowDir -or (Test-NoConsole)) {                       # the window always names the folder itself
        Write-Info 'No console to ask: none taken.'
        throw 'Several copies of Silent Hill 4 were found and none was chosen: give the folder with -GameDir "<folder>" (or drop it on Install-SH4Refined.cmd). Nothing changed.'
    } else {
        try { $a = Read-Host 'Type the number of the game to use (or press Enter to stop)' } catch { $a = '' }
    }
    $n = 0
    if (-not ([int]::TryParse(([string]$a).Trim(), [ref]$n)) -or $n -lt 1 -or $n -gt $Dirs.Count) { throw 'No valid number chosen: nothing changed.' }
    return $Dirs[$n - 1]
}

# Finds the game folder: -GameDir (or the first plain argument: a folder, or the exe itself), GOG's entries in Windows
# (its game key, its uninstall entry), GOG's default folder, a scan of the usual game folders of each fixed drive (a
# list to choose from when there are several), then a folder picker.
function Find-GameDir {
    if ($GameDir -and $GameDir.Contains('"')) {
        throw ('The -GameDir folder has a " in it. A backslash just before the closing quote (as in "D:\Games\Silent ' +
               'Hill 4\") hides the quote and every option after it: leave out the last backslash. Nothing changed.')
    }
    if ($GameDir) {
        $g = $GameDir.TrimEnd('\')
        if ([System.IO.File]::Exists($g)) { $g = [System.IO.Path]::GetDirectoryName($g) }     # the exe was given
        return $g
    }
    if (-not $TestSearchRoots) {
        foreach ($d in (Get-RegistryGameDirs)) {
            if (Test-Path -LiteralPath (Join-Path $d $ExeName)) {
                Write-Info "Found the game through GOG's entry in Windows."
                return $d
            }
        }
        if (Test-Path -LiteralPath (Join-Path $GogDefaultDir $ExeName)) { return $GogDefaultDir }
    }
    $hits = @(Find-GameDirsOnDisk)
    if ($hits.Count -eq 1) { Write-Info "Found the game in $($hits[0])"; return $hits[0] }
    if ($hits.Count -gt 1) { return (Select-GameDir $hits) }
    if ($WindowDir -or (Test-NoConsole)) { throw 'Silent Hill 4 was not found: give its folder with -GameDir "<folder>" (or drop the folder on Install-SH4Refined.cmd).' }
    Write-Info 'Silent Hill 4 was not found automatically: choose its folder (the one with SILENT HILL 4.exe).'
    Add-Type -AssemblyName System.Windows.Forms
    $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
    $dlg.Description = 'Choose the Silent Hill 4 folder (the one with SILENT HILL 4.exe)'
    if ($dlg.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) { throw 'No folder chosen: nothing changed.' }
    return $dlg.SelectedPath.TrimEnd('\')
}

# The name of a known exe build ('' when the md5 is not in the table; -TestKnownBuild adds rows "<md5>=<name>").
function Get-ExeBuildName([string]$Md5) {
    $rows = @($KnownExeBuilds)
    foreach ($t in @($TestKnownBuild)) {
        if ($t -and $t -match '^([0-9A-Fa-f]+)=(.+)$') { $rows += @{ Md5 = $Matches[1].ToUpperInvariant(); Name = $Matches[2] } }
    }
    foreach ($r in $rows) { if ($Md5.StartsWith($r.Md5)) { return $r.Name } }
    return ''
}

# Checks that the folder holds the GOG v7 game.
function Assert-GameFolder {
    $exe = Get-GamePath $ExeName
    if (-not [System.IO.File]::Exists($exe)) { throw "$ExeName is not in '$script:Game': is this the Silent Hill 4 folder?" }
    $want = $ExeMd5GogV7
    if ($TestExeMd5) { $want = $TestExeMd5.ToUpperInvariant(); Write-Warn "TEST MODE: the exe md5 is checked against $want" }
    $have = Get-Md5 $exe
    if ($have -ne $want) {
        $name = Get-ExeBuildName $have
        if ($name) { $what = "This is $name." }
        else {
            $ver = ''; try { $ver = (Get-Item -LiteralPath $exe).VersionInfo.FileVersion } catch { }
            if (-not $ver) { $ver = 'none' }
            $what = "This is an unknown build (md5 $have, file version $ver, $((Get-Item -LiteralPath $exe).Length) bytes)."
        }
        throw ("$what SH4 Refined needs the GOG release, version 7 (2.0.0.7).  It is not GOG v7 (md5 $ExeMd5GogV7).  " +
               "What to do: install Silent Hill 4 from GOG (version 7; GOG Galaxy updates it) and run this again with that game folder, " +
               "or give the right folder with -GameDir. Nothing changed.")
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

# v3.76 (I5): true when this run has administrator rights.
function Test-Elevated {
    if ($TestIsAdmin) { return ($TestIsAdmin -eq 'yes') }
    try {
        $p = New-Object System.Security.Principal.WindowsPrincipal([System.Security.Principal.WindowsIdentity]::GetCurrent())
        return $p.IsInRole([System.Security.Principal.WindowsBuiltInRole]::Administrator)
    } catch { return $false }
}

# v3.76 (I5): one argument as the command line of the restarted copy needs it (quoted; a trailing backslash doubled).
function ConvertTo-ArgText([string]$Text) {
    if ($Text -eq '' -or $Text -match '[\s"]') { return ('"' + ($Text -replace '(\\+)$', '$1$1') + '"') }
    return $Text
}

# v3.76 (I5): the arguments of this run for the elevated copy: the same ones plus the game folder (and a mode chosen in
# the menu); the hidden test switches that only steer the elevation are left out.
function Get-ElevatedArgs {
    $skip = @('GameDir', 'TestElevate', 'TestNotWritable', 'TestIsAdmin', 'ElevatedChild', 'Update', 'Uninstall')
    $a = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (ConvertTo-ArgText (Join-Path $script:PkgDir 'Install-SH4Refined.ps1')),
           '-GameDir', (ConvertTo-ArgText $script:Game))
    foreach ($k in $script:Bound.Keys) {
        if ($skip -contains $k) { continue }
        $v = $script:Bound[$k]
        if ($v -is [System.Management.Automation.SwitchParameter]) { if ($v.IsPresent) { $a += "-$k" }; continue }
        $a += "-$k"
        $a += (@($v) | ForEach-Object { ConvertTo-ArgText ([string]$_) }) -join ','
    }
    if ($Update.IsPresent) { $a += '-Update' }
    if ($Uninstall.IsPresent) { $a += '-Uninstall' }
    $a += '-ElevatedChild'
    if ($WindowDir) { $a = @('-NonInteractive') + $a }                # v3.123: it speaks through the setup window too
    return $a
}

# v3.76 (I5): the game folder is not writable. Not elevated and a console to ask: asks once and, on yes, restarts this
# installer with administrator rights (same arguments plus -GameDir) and exits with its code. Returns (the caller then
# refuses) when elevated already, when nobody can be asked, or on "no".
function Invoke-ElevatedRestart {
    if (Test-Elevated) { return }
    if ((Test-NoConsole) -and -not $TestElevate) { return }
    if (-not (Read-YesNo 'The game folder needs administrator rights. Restart the installer as administrator?' 'admin')) { return }
    $argv = Get-ElevatedArgs
    $line = 'powershell.exe ' + ($argv -join ' ')
    if ($TestElevate) {
        [System.IO.File]::WriteAllText($TestElevate, $line + "`r`n", [System.Text.Encoding]::ASCII)
        Write-Info "TEST MODE: the elevated command line was written to $TestElevate"
        exit 0
    }
    try {
        $style = @{}; if ($WindowDir) { $style = @{ WindowStyle = 'Hidden' } }        # v3.123: the setup window shows what it does
        $p = Start-Process -FilePath 'powershell.exe' -ArgumentList $argv -Verb RunAs -Wait -PassThru @style
    } catch {
        throw "The administrator window was not started ($($_.Exception.Message)). Nothing changed."
    }
    $code = $null
    try { $code = $p.ExitCode } catch { }
    if ($null -eq $code) { Write-Info 'A second window (administrator) continues the installation.'; exit 0 }
    Write-Info "The administrator window finished (exit code $code)."
    exit ([int]$code)
}

# Refuses when the folder (and SH4Refined\ if it exists) cannot be written. Since v3.76 it offers to restart as
# administrator first (Invoke-ElevatedRestart).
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
            if ($TestNotWritable) { throw 'test mode: the folder is reported as not writable' }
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
            Invoke-ElevatedRestart                                     # exits when it restarts as administrator
            throw ("The folder '$d' is not writable: the installer needs administrator rights there. To run it as " +
                   "administrator by hand: right-click Command Prompt (or Windows PowerShell), choose Run as administrator, " +
                   "and start the installer .cmd from there. Or copy the files by hand (README.txt). Nothing changed. ($msg)")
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

# Half removed (v3.122): her dsound.dll gone, her henry01.bin still there (not the size of the game's own, which her installer keeps),
# and another file of hers beside it: after her own uninstaller a player's body mod may be there.
function Test-EileenHalf {
    $size = { param($rel) $f = New-Object System.IO.FileInfo (Get-GamePath $rel); if ($f.Exists) { $f.Length } else { 0 } }
    $own = & $size 'PlayableEileen_Uninstall\vanilla\data\henry01.bin'; $now = & $size 'data\henry01.bin'
    $more = (& $size 'data\henry01_healthy_dress_clean.bin') + (& $size 'data\eileen_hd.manifest')
    return [bool]($own -and $now -and $own -ne $now -and $more -and -not (& $size 'dsound.dll'))
}

# Finds Playable Eileen and warns when its plugin is older than v1.26.1 (it then reads only the root ini).
# Its files are only read.
function Test-PlayableEileen {
    # v3.122: half removed: the game then crashes between world 3 and world 4. Installing her again repairs it (and takes this
    # warning back).
    if (Test-EileenHalf) {
        Write-Warn ('Playable Eileen found, but only half of it: its dsound.dll is missing and its data\henry01.bin is still there. ' +
                    'The game crashes later in the story like this. Install Playable Eileen again, or take it out with ' +
                    'PlayableEileen_Uninstall\Uninstall_PlayableEileen.bat in the game folder.')
        return
    }
    $ini = Get-GamePath 'SH4PlayableEileen.ini'
    $logs = @((Get-GamePath 'SH4EileenWeapons.log'), (Get-GamePath 'SH4EileenWeapons.prev.log'))
    if (-not ([System.IO.File]::Exists($ini) -or [System.IO.File]::Exists($logs[0]))) { return }
    $ver = Get-GameEileen                             # v4.0: what is in the folder; the log only tells the last start
    if ($ver -eq [version]'0.0.0') { $ver = $null }
    foreach ($l in $logs) {
        if ($ver) { break }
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
        Write-Info "Playable Eileen v$ver found: it reads SH4Refined\SH4Refined.ini (ok)."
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
    $bn = 0; $bt = @($csv.Rows).Count
    foreach ($r in $csv.Rows) {
        Show-Bar 'checking the package' $bn $bt; $bn++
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
        [void]$items.Add([pscustomobject]@{ Rel = $r.path; Md5 = $md5; Role = $r.role; Src = $src; Text = '' })
    }
    Hide-Bar
    if ($items.Count -eq 0) { throw 'the package is damaged: download the zip again. Nothing changed. (payload.manifest.csv lists no files)' }
    Write-Info ("Package v{0}: {1} file(s) checked (md5)." -f $script:PkgVersion, $items.Count)
    return $items
}

# v3.76: the helper files of an install, as payload-like items (so the manifest lists them and -Uninstall removes them):
# a COPY of this installer in SH4Refined\ (it runs -Uninstall from there) and two launchers in $ToolsDirRel.
function Get-HelperItems {
    $tdir = Get-OwnRel 'toolsdir'; $keptRel = Get-OwnRel 'kept'      # an old-layout install keeps its helpers at the old places
    $kept = '%~dp0' + (Get-RelFromTo $tdir $keptRel)                 # from the launcher's folder to the kept installer
    $uninst = "@echo off`r`n" +
        "rem Uninstalls SH4 Refined with the copy of the installer kept in the SH4Refined folder (written by the installer).`r`n" +
        "if not exist `"$kept`" (`r`n" +
        "  echo The installer copy is missing. Unpack the SH4 Refined zip again and run its Install SH4 Refined.cmd, then choose Uninstall.`r`n" +
        "  pause`r`n  exit /b 1`r`n)`r`n" +
        "powershell -NoProfile -ExecutionPolicy Bypass -File `"$kept`" -Uninstall & pause & exit /b`r`n"
    $upd = "@echo off`r`n" +
        "rem Updates SH4 Refined (written by the installer).`r`n" +
        "if exist `"%~dp0Update-SH4Refined.ps1`" (`r`n" +
        "  powershell -NoProfile -ExecutionPolicy Bypass -File `"%~dp0Update-SH4Refined.ps1`" %*`r`n" +
        ") else (`r`n" +
        "  echo Update-SH4Refined.ps1 is not here. Download the newest SH4 Refined from $ReleasesUrl and run its Install SH4 Refined.cmd.`r`n)`r`n" +
        "pause`r`n"
    $list = New-Object System.Collections.ArrayList
    foreach ($h in @(@("$tdir\Uninstall SH4 Refined.cmd", $uninst), @("$tdir\Update SH4 Refined.cmd", $upd))) {
        $md5 = ([System.BitConverter]::ToString([System.Security.Cryptography.MD5]::Create().ComputeHash([System.Text.Encoding]::ASCII.GetBytes($h[1])))).Replace('-', '')
        [void]$list.Add([pscustomobject]@{ Rel = $h[0]; Md5 = $md5; Role = 'helper'; Src = ''; Text = $h[1] })
    }
    [void]$list.Add([pscustomobject]@{ Rel = $keptRel; Md5 = (Get-Md5 $PSCommandPath); Role = 'helper'; Src = $PSCommandPath; Text = '' })
    return $list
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
    if (-not $p) { $p = Get-OwnPath 'manifest' }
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
        elseif ($known -or $it.Role -eq 'helper') { $act = 'replace' }      # v3.76: the helper files are ours: always replaced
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
        [void]$cands.Add(@($leaf, "SH4Refined\data\preview\$leaf"))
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
    # v3.76 F3b rule 5: the root SH4Refined.ini goes only when S\SH4Refined.ini exists, is not empty and has a [section] line, AND an
    # installed Texture Studio (if any) is >= 1.19.5 after this run (older ones read the root ini only). Moved like the others.
    $rootIni = Get-GamePath 'SH4Refined.ini'; $ownIni = Get-GamePath "$OwnDirName\SH4Refined.ini"
    if ([System.IO.File]::Exists($rootIni) -and [System.IO.File]::Exists($ownIni) -and -not (Get-LinkOnPath $rootIni) -and -not (Get-LinkOnPath $ownIni)) {
        $okIni = $false
        try { $okIni = ((New-Object System.IO.FileInfo($ownIni)).Length -gt 0) -and ([System.IO.File]::ReadAllText($ownIni) -match '(?m)^\s*\[[^\]\r\n]+\]') } catch { }
        $tsOk = -not $script:TsVerUnknown      # REV376 INS-376-02: Texture Studio is there but its version cannot be read = keep the root ini
        if ($script:TsVerAfter) { $tsOk = ((Compare-ToolVersion ([long[]]$script:TsVerAfter) ([long[]]$ToolLayout2Min['ts'])) -ge 0) }
        if ($okIni -and $tsOk) { [void]$list.Add([pscustomobject]@{ Rel = 'SH4Refined.ini'; Md5 = (Get-Md5 $rootIni); NewRel = "$OwnDirName\SH4Refined.ini" }) }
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
    foreach ($wg in @($wide | Group-Object { [System.IO.Path]::GetDirectoryName($_.Item.Rel) })) { Write-Info ("  copy     {0}\ ({1} picture file(s))" -f $wg.Name, $wg.Count) }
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
        if ($DoTidy) { $verb = ("to move into " + (Get-OwnRel 'original') + "\<time>\root\") }
        Write-Info ("Old copies of SH4 Refined's files in the game folder: {0} {1}" -f $Tidy.Count, $verb)
        foreach ($t in $Tidy) { Write-Info "  move     $($t.Rel) -> $(Get-OwnRel 'original')\<time>\root\$($t.Rel)" }
    }
    $bak = (Get-OwnRel 'original') + "\<date-time>\"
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
        $d = Get-GamePath ((Get-OwnRel 'original') + "\$script:Stamp")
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
    return ((Get-OwnRel 'original').Substring($OwnDirName.Length + 1) + "\$script:Stamp\$rel2")      # relative to SH4Refined\
}

# Copies one payload file into the game folder and reads it back; remembers it for a rollback.
function Copy-Verified($Step) {
    $dst = Get-GamePath $Step.Item.Rel
    New-ParentDir $dst
    [void]$script:Done.Add($Step)                     # remembered first: a half-written file is undone too
    if ($Step.Item.Text) { [System.IO.File]::WriteAllText($dst, $Step.Item.Text, [System.Text.Encoding]::ASCII) }
    else { [System.IO.File]::Copy($Step.Item.Src, $dst, $true) }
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
    if ($n) { Write-Info "Moved $n old copy(ies) into $((Get-OwnRel 'original'))\$script:Stamp\root\ (empty old folders are left)." }
    try {       # v3.76 F3b: an EMPTY G\logs (before v3.66) goes; anything in it stays
        $gl = Get-GamePath 'logs'
        if ($n -and [System.IO.Directory]::Exists($gl) -and -not (Get-LinkOnPath $gl) -and @([System.IO.Directory]::GetFileSystemEntries($gl)).Count -eq 0) { [System.IO.Directory]::Delete($gl, $false) }
    } catch { }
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
    $mf = Get-OwnPath 'manifest'
    New-ParentDir $mf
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
    $mf = Get-OwnPath 'manifest'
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

# v3.76 F3a: S\tools and S\Tools are one folder on Windows; when it exists with another case than "Tools" it is renamed through
# a temporary name. A failure is ignored: nothing depends on the case. It is written to the report only, not to the console.
function Set-ToolsFolderCase {
    try {
        $own = Get-GamePath $OwnDirName
        if (-not [System.IO.Directory]::Exists($own)) { return }
        foreach ($d in @([System.IO.Directory]::GetDirectories($own))) {
            $n = [System.IO.Path]::GetFileName($d)
            if ($n -ieq 'Tools' -and $n -cne 'Tools') {
                $lk = Get-LinkOnPath $d
                if ($lk) { throw "a junction or link on the way ($lk)" }
                $tmpd = Join-Path $own ("Tools.sh4r_case$PID")
                if ([System.IO.Directory]::Exists($tmpd) -or [System.IO.File]::Exists($tmpd)) { throw "$tmpd exists" }
                [System.IO.Directory]::Move($d, $tmpd)
                try { [System.IO.Directory]::Move($tmpd, (Join-Path $own 'Tools')) }
                catch { try { [System.IO.Directory]::Move($tmpd, $d) } catch { }; throw }
            }
        }
    } catch {
        [void]$script:Report.Add("note: could not change the case of the Tools folder ($($_.Exception.Message)); it works as it is.")
    }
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
# run only says it would. Then one line counts what is in it, without the menu languages that are as they were put there (pack folders = sub-folders not starting with "_" and not
# named like a kind folder; files counted without entering a junction or link). Nothing of it is ever written, moved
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
    $langs = @(Get-LangUntouched)                    # v4.3.0
    $packs = @([System.IO.Directory]::GetDirectories($full) | Where-Object {
        $n = [System.IO.Path]::GetFileName($_)
        (([System.IO.File]::GetAttributes($_) -band [System.IO.FileAttributes]::ReparsePoint) -eq 0) -and
            -not $n.StartsWith('_') -and ($CustomKinds -notcontains $n.ToLowerInvariant()) -and ($langs -notcontains $n)
    })
    $files = @(Get-FilesNoLinks $full | Where-Object { -not (Test-LangFile $_ $langs) })
    Write-Info ("your content: $CustomRel\ ({0} pack folder(s), {1} file(s)): never touched" -f $packs.Count, $files.Count)
}

# Refuses (nothing changed) when a file this run would write or record, the backup folder or the install manifest is
# reached through a junction or link below the game folder (v3.68: such a link could lead into SH4Refined\custom\ or
# out of the game folder). The manifest check refused those paths after the copies before (and undid the run).
function Assert-NoLinkedTargets($Plan) {
    $bad = New-Object System.Collections.ArrayList
    $rels = @($Plan | Where-Object { $_.Action -ne 'skip' } | ForEach-Object { $_.Item.Rel }) +
            @(((Get-OwnRel 'original') + '\x'), (Get-OwnRel 'manifest'))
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
    $bn = 0; $bt = @($csv.Rows).Count
    foreach ($r in $csv.Rows) {
        Show-Bar 'checking the tools' $bn $bt; $bn++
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
    Hide-Bar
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
    $dir = Get-ToolDir $Def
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
    $dir = Get-ToolDir $Tool.Def
    $imf = [System.IO.Path]::Combine($dir, 'install.manifest.csv')
    if (-not [System.IO.File]::Exists($imf)) { return $false }
    try { $old = Read-ToolInstallRows $imf } catch { return $false }
    $bn = 0; $bt = @($Unit.Files).Count
    foreach ($f in $Unit.Files) {                     # the installed manifest's rows for this unit equal the package's rows
        Show-Bar 'comparing the installed tool' $bn $bt; $bn++
        $row = $old[$f.Rel.ToLowerInvariant()]
        if (-not $row -or $row[1] -ne $f.Size -or $row[2] -ne $f.Md5) { return $false }
        if ((Get-Md5 ([System.IO.Path]::Combine($dir, $f.Rel))) -ne $f.Md5) { return $false }
    }
    Hide-Bar
    $prefix = ($Unit.Key + '\').ToLowerInvariant()
    foreach ($k in $old.Keys) { if ($k.StartsWith($prefix) -and -not ($Unit.Files | Where-Object { $_.Rel.ToLowerInvariant() -eq $k })) { return $false } }
    $ud = [System.IO.Path]::Combine($dir, $Unit.Key)
    if (-not [System.IO.Directory]::Exists($ud)) { return $false }
    return (@([System.IO.Directory]::GetFiles($ud, '*', [System.IO.SearchOption]::AllDirectories)).Count -eq $Unit.Files.Count)
}

# Works out what the install does with each tool unit (read only), refuses a link on the way, prints the plan.
function Get-ToolsPlan($Tools) {
    foreach ($t in $Tools) {
        $dir = Get-ToolDir $t.Def
        $lk = Get-LinkOnPath $dir
        if ($lk) { throw "$($t.Def.Dir) is behind a junction or link ($lk). The installer never writes through one. Nothing changed." }
        $installed = '(not installed)'
        $rec = @(Read-ToolsRecord | Where-Object { $_.tool -eq $t.Key })
        if ($rec.Count) { $installed = "installed: $($rec[0].version)" }
        Write-Info ("Tool: {0} {1} -> {2}\ ({3}; user data kept)" -f $t.Def.Name, $t.Version, (Get-ToolDirRel $t.Def), $installed)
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
        if ($TestExeMd5) { $ports = @(); if ($TestToolPorts) { $ports = $TestToolPorts } }   # F3a: a test never probes the real ports
        if ($k -eq 'cm' -and $TestCmPorts) { $ports = $TestCmPorts }
        if ($k -eq 'ts' -and $TestTsPorts) { $ports = $TestTsPorts }
        $p = 0
        if (@($ports).Count) { $p = Test-ToolAnswering ([int[]]$ports) $k }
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
    $imf = [System.IO.Path]::Combine((Get-ToolDir $def), 'install.manifest.csv')
    if ([System.IO.File]::Exists($imf)) {
        foreach ($k in (Read-ToolInstallRows $imf).Keys) { $set[(Get-ToolUnitKey $def $k).ToLowerInvariant()] = $true }
    }
    return $set
}

# SH4Refined\tools.install.csv: tool,version,unit,time of every tool unit this installer put in place. Rows are checked.
# -ForUninstall: every unit must also be one this installer can generate for that tool (Get-ToolKnownUnits), else it throws.
function Read-ToolsRecord([switch]$ForUninstall) {
    $p = Get-OwnPath 'toolsrec'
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
    $dir = Get-ToolDir $Tool.Def
    $imf = [System.IO.Path]::Combine($dir, 'install.manifest.csv')
    if (-not [System.IO.File]::Exists($imf)) { return 'install.manifest.csv is missing after the copy' }
    $rows = Read-ToolInstallRows $imf
    $bn = 0; $bt = $rows.Count
    foreach ($k in $rows.Keys) {
        Show-Bar 'checking what was copied' $bn $bt; $bn++
        $row = $rows[$k]
        $p = [System.IO.Path]::Combine($dir, $row[0])
        if (-not [System.IO.File]::Exists($p)) { return "$($row[0]) is missing" }
        if ((New-Object System.IO.FileInfo($p)).Length -ne $row[1]) { return "$($row[0]) has the wrong size" }
        if ((Get-Md5 $p) -ne $row[2]) { return "$($row[0]) reads back with the wrong md5" }
    }
    Hide-Bar
    return ''
}

# Writes SH4Refined\tools.install.csv (this run's tools over the earlier rows of other tools), read back; the old
# record is kept in $script:ToolRecordSaved for the rollback.
function Write-ToolsRecord($Tools) {
    $p = Get-OwnPath 'toolsrec'
    $time = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
    $mine = @($Tools | ForEach-Object { $_.Key })
    $rows = New-Object System.Collections.ArrayList
    foreach ($o in @(Read-ToolsRecord)) { if ($mine -notcontains ([string]$o.tool).ToLowerInvariant()) { [void]$rows.Add($o) } }
    foreach ($t in $Tools) {
        foreach ($u in $t.Units) {
            [void]$rows.Add([pscustomobject]@{ tool = $t.Key; version = $t.Version; unit = $u.Key; time = $time })
        }
    }
    # F3a: a second run changes nothing: the record is left as it is when no tool row changed (only its time column would)
    if ([System.IO.File]::Exists($p)) {
        $oldKeys = @(@(Read-ToolsRecord) | ForEach-Object { ("{0}|{1}|{2}" -f ([string]$_.tool).ToLowerInvariant(), $_.version, ([string]$_.unit).ToLowerInvariant()) } | Sort-Object)
        $newKeys = @($rows | ForEach-Object { ("{0}|{1}|{2}" -f ([string]$_.tool).ToLowerInvariant(), $_.version, ([string]$_.unit).ToLowerInvariant()) } | Sort-Object)
        if ($oldKeys.Count -eq $newKeys.Count -and (($oldKeys -join "`n") -ceq ($newKeys -join "`n"))) { return }
    }
    $text = "# SH4 Refined tools install record (written by Install-SH4Refined.ps1; -Uninstall reads it).`r`n" +
            (($rows | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
    New-ParentDir $p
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
    $rp = Get-OwnPath 'toolsrec'
    $script:ToolRecordHad = [System.IO.File]::Exists($rp)
    $script:ToolRecordSaved = ''
    if ($script:ToolRecordHad) {                      # the earlier record, for the rollback
        $script:ToolRecordSaved = "$rp.before$PID"
        [System.IO.File]::Copy($rp, $script:ToolRecordSaved, $true)
    }
    $bn = 0; $bt = 0
    foreach ($t in $Tools) { foreach ($u in $t.Units) { if (-not $u.Skip) { $bt += @($u.Files).Count } } }
    foreach ($t in $Tools) {
        $dir = Get-ToolDir $t.Def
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
                Show-Bar 'copying the tools' $bn $bt; $bn++
                $d = [System.IO.Path]::Combine($dir, $f.Rel)
                New-ParentDir $d
                [System.IO.File]::Copy($f.Src, $d, $false)
                if ((Get-Md5 $d) -ne $f.Md5) { throw "$($t.Def.Dir)\$($f.Rel) reads back wrong" }
                $n++
            }
        }
        Hide-Bar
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
    $p = Get-OwnPath 'toolsrec'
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
    $toolRels = @{}                                            # F3a: where each tool folder was (it may be gone, or empty, afterwards)
    foreach ($k in $ToolDefs.Keys) { $toolRels[$k] = Get-ToolDirRel $ToolDefs[$k] }
    foreach ($k in $ToolDefs.Keys) {
        $def = $ToolDefs[$k]
        $units = @($Record | Where-Object { ([string]$_.tool).ToLowerInvariant() -eq $k })
        if ($units.Count -eq 0) { continue }
        $dir = Get-ToolDir $def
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
                if (Read-YesNo ("Remove {0}'s data ({1}\{2}\, {3} file(s)) to the Recycle Bin?" -f $def.Name, $def.Dir, $ud, $n) "data:$k\$ud") {
                    try { Remove-DirToRecycleBin $p } catch { Write-Warn "could not remove $p : $($_.Exception.Message)" }
                } else { Write-Info "  kept $($def.Dir)\$ud" }
            } elseif ([System.IO.File]::Exists($p)) {
                if (Read-YesNo ("Remove {0}'s {1} to the Recycle Bin?" -f $def.Name, $ud) "data:$k\$ud") {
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
    foreach ($k in $ToolDefs.Keys) { $left += @("$($toolRels[$k])\app", $toolRels[$k]) }
    $left += $ToolsHomeNewRel                                  # S\Tools itself, when nothing else is in it
    Remove-EmptyDirs $left
    $rp = Get-OwnPath 'toolsrec'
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
    $items += @(Get-HelperItems)                     # v3.76: the kept installer copy + the two launchers (manifest rows)
    $tools = @(Read-ToolsPackage)                    # v3.70: checked (size, md5) before anything is changed
    $tools = @(Select-ToolsToInstall $tools)         # v3.70.1: no downgrade (a newer installed tool is kept whole)
    $langs = @(Read-LangPackage)                     # v4.3.0: the menu languages, checked too
    Read-KnownMd5
    Test-PlayableEileen
    $old = @(Read-InstallManifest)
    $rootDll = Get-Md5 (Get-GamePath 'winmm.dll')
    $updateRule = $Update.IsPresent -or ($old.Count -gt 0) -or ($rootDll -ne '' -and (Test-KnownMd5 'winmm.dll' $rootDll))
    $plan = @(Get-InstallPlan $items $updateRule)
    $script:TsVerAfter = $null; $script:TsVerUnknown = $false
    $tsPkg = @($tools | Where-Object { $_.Key -eq 'ts' })
    if ($tsPkg.Count) { $m = [regex]::Match([string]$tsPkg[0].Version, '^(\d+)\.(\d+)\.(\d+)$'); if ($m.Success) { $script:TsVerAfter = @([long]$m.Groups[1].Value, [long]$m.Groups[2].Value, [long]$m.Groups[3].Value) } }
    else { $ti = Get-InstalledToolVersion $ToolDefs['ts']; if ($ti.State -eq 'ok') { $script:TsVerAfter = $ti.Ver } elseif ($ti.State -ne 'none') { $script:TsVerUnknown = $true } }
    if ($tsPkg.Count -and -not $script:TsVerAfter) { $script:TsVerUnknown = $true }   # REV376 INS-376-02: a version that cannot be judged keeps the root ini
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
        Install-Languages $langs $false
        Show-EileenPlan                              # v3.102: says nothing when no package of it lies beside the installer
        Write-Info 'WhatIf: nothing changed.'
        return
    }
    $ConfirmPreference = 'None'
    $doTidy = $TidyOldLayout.IsPresent
    if (-not $doTidy -and $tidy.Count -gt 0) {
        $doTidy = Read-YesNo ("Move the {0} old copies of SH4 Refined's files into SH4Refined\original\ (nothing is deleted)?" -f $tidy.Count)
    }
    $eileen = Request-Eileen                         # v3.102: found, asked and checked before anything is written; $null = not wanted or not usable
    [void][System.IO.Directory]::CreateDirectory((Get-GamePath $OwnDirName))
    $script:Done = New-Object System.Collections.ArrayList
    $script:ToolsHomeMade = -not (Test-OwnDir $ToolsHomeNewRel)
    # One transaction: backups, copies and the install manifest. A failure in any of them undoes this run's copies and
    # puts the earlier manifest back, so -Uninstall always finds a manifest that matches the files.
    $mf = Get-OwnPath 'manifest'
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
        $bn = 0; $bt = @($work).Count
        foreach ($s in $work) { Show-Bar 'installing the files' $bn $bt; $bn++; Copy-Verified $s }
        Hide-Bar
        Write-InstallManifest $plan $old
        if ($tools.Count) { Install-Tools $tools }
    } catch {
        Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
        if ($tools.Count) { Undo-Tools }
        Undo-Copies
        Remove-MadeEmptyToolsHome
        Undo-Manifest $hadManifest $saved
        throw ('the install failed and this run''s copies were undone (backups stay in ' + (Get-OwnRel 'original') + '\).')
    } finally {
        if ($saved -and [System.IO.File]::Exists($saved)) { try { [System.IO.File]::Delete($saved) } catch { } }
        $rs = Get-Variable -Name ToolRecordSaved -Scope Script -ValueOnly -ErrorAction SilentlyContinue
        if ($rs -and [System.IO.File]::Exists($rs)) { try { [System.IO.File]::Delete($rs) } catch { } }
    }
    Write-Info ("Installed: {0} file(s) written and read back." -f $work.Count)
    if ($script:BackupDir) { Write-Info "Backups of the replaced files: $script:BackupDir" }
    Write-Info "Wrote $(Get-OwnRel 'manifest') (read back)."
    if ($doTidy -and $tidy.Count -gt 0) { Invoke-Tidy $tidy }
    Show-CustomFolder $true
    Show-Locations
    Invoke-Layout2Moves                    # v3.76 F3b: an existing install moves into layout 2 (never under -WhatIf: returned above)
    Set-ToolsFolderCase
    Install-Languages $langs $true         # v4.3.0: SH4 Refined is finished; a problem here ends in a warning
    $script:Installed = $true
    $script:CmInstalled = (@($tools | Where-Object { $_.Key -eq 'cm' }).Count -gt 0)
    if ($null -ne $eileen) {                             # v3.102: SH4 Refined is finished; a problem here ends in a warning
        $new = ($eileen.Bundled -and -not $updateRule -and $null -eq (Get-GameEileen) -and
                -not [System.IO.File]::Exists((Get-GamePath 'SH4PlayableEileen.ini')) -and -not [System.IO.File]::Exists((Get-GamePath 'SH4EileenWeapons.ini')))
        Install-Eileen $eileen
        Write-FirstStart $new
    }
}

# ---------------------------------------------------------------------------------------------------------------
# v4.3.0: the menu languages (SH4 Refined's menus in seven languages; each is a folder SH4Refined\custom\<name>\ with two files)
#
# They lie in the player's own folder, because that is where the game looks for translations, and SH4Refined\custom\ is
# otherwise never written (Test-Protected, which stays as it is: no row of payload.manifest.csv can name it). This part is
# the one narrow way in: exactly the seven folders and two files named below, checked against the package's list, and a
# record of what was put there (SH4Refined\data\install\languages.install.csv).
#   - not there, never put there before -> put in          - not there, but put there once -> the player took it out: stays away
#   - there, exactly as it was put there -> brought up to date          - there, but changed or not ours -> left alone
# It runs when SH4 Refined itself is finished; a problem here ends in one warning. No setting is changed: the player
# chooses a language in the game (Options, Interface, Menu Words).
# ---------------------------------------------------------------------------------------------------------------

function Get-BytesMd5([byte[]]$Bytes) {
    $alg = [System.Security.Cryptography.MD5]::Create()
    try { return ([System.BitConverter]::ToString($alg.ComputeHash($Bytes))).Replace('-', '') } finally { $alg.Dispose() }
}

# The languages of this package, checked (exactly the files named above, size, md5) before anything is changed, and kept in
# memory: what was checked is what gets written. An empty list when the package has none or with -NoLanguages.
function Read-LangPackage {
    $mf = [System.IO.Path]::Combine($script:PkgDir, $LangManifestName)
    if (-not [System.IO.File]::Exists($mf)) { return @() }
    if ($NoLanguages) { Write-Info 'Menu languages: skipped (-NoLanguages).'; return @() }
    $bad = 'the package is damaged: download the zip again. Nothing changed.'
    $rows = @{}
    foreach ($r in @((Read-CommentedCsv $mf).Rows)) {
        $cols = @($r.PSObject.Properties | ForEach-Object { $_.Name })
        if (@('language', 'file', 'size', 'md5' | Where-Object { $cols -notcontains $_ }).Count) { throw "$bad ($LangManifestName has no language,file,size,md5 columns)" }
        $id = "$($r.language)\$($r.file)"
        if ($LangNames -cnotcontains [string]$r.language -or $LangFiles -cnotcontains [string]$r.file) { throw "$bad (${LangManifestName}: '$id' is not a file of the menu languages)" }
        if (([string]$r.md5) -notmatch '^[0-9A-Fa-f]{32}$' -or ([string]$r.size) -notmatch '^\d{1,7}$') { throw "$bad (${LangManifestName}: bad size or md5 for '$id')" }
        if ($rows.ContainsKey($id)) { throw "$bad ($LangManifestName lists '$id' twice)" }
        $rows[$id] = $r
    }
    $out = New-Object System.Collections.ArrayList
    foreach ($n in $LangNames) {
        $files = @{}
        foreach ($f in $LangFiles) {
            $r = $rows["$n\$f"]
            if (-not $r) { throw "$bad ($LangManifestName does not list '$n\$f')" }
            $src = [System.IO.Path]::Combine($script:PkgDir, "$LangSrcTop\$n\$f")
            if (-not [System.IO.File]::Exists($src)) { throw "the package is incomplete: $LangSrcTop\$n\$f is missing. Unpack the whole zip again. Nothing changed." }
            $b = [System.IO.File]::ReadAllBytes($src)
            $md5 = Get-BytesMd5 $b
            if ($b.Length -ne [long]$r.size -or $md5 -ne ([string]$r.md5).ToUpperInvariant()) { throw "$bad ($LangSrcTop\$n\${f}: md5 $md5, size $($b.Length); expected $($r.md5), $($r.size))" }
            $files[$f] = [pscustomobject]@{ Bytes = $b; Md5 = $md5 }
        }
        [void]$out.Add([pscustomobject]@{ Name = $n; Files = $files })
    }
    Write-Info "Menu languages: $($out.Count) checked (size, md5)."
    return $out.ToArray()
}

# What this installer put there: folder name -> @{ file -> md5 }. Throws when the record cannot be trusted (then nothing of
# the languages is touched).
function Read-LangRecord {
    $p = Get-GamePath $LangRecordRel
    $rec = @{}
    if (Get-LinkOnPath $p) { throw "$LangRecordRel goes through a junction or link" }
    if (-not [System.IO.File]::Exists($p)) { return $rec }
    foreach ($r in @((Read-CommentedCsv $p).Rows)) {
        $cols = @($r.PSObject.Properties | ForEach-Object { $_.Name })
        if (@('language', 'file', 'md5' | Where-Object { $cols -notcontains $_ }).Count) { throw "$LangRecordRel has no language,file,md5 columns" }
        $n = [string]$r.language; $f = [string]$r.file
        if ($LangNames -cnotcontains $n -or $LangFiles -cnotcontains $f -or ([string]$r.md5) -notmatch '^[0-9A-F]{32}$') { throw "$LangRecordRel has a row that is not ours ('$n\$f')" }
        if (-not $rec.ContainsKey($n)) { $rec[$n] = @{} }
        if ($rec[$n].ContainsKey($f)) { throw "$LangRecordRel lists '$n\$f' twice" }
        $rec[$n][$f] = [string]$r.md5
    }
    foreach ($n in $rec.Keys) { if ($rec[$n].Count -ne $LangFiles.Count) { throw "$LangRecordRel does not list every file of '$n'" } }
    return $rec
}

function Write-LangRecord($Rec) {
    $time = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
    $rows = @(foreach ($n in $LangNames) { if ($Rec.ContainsKey($n)) { foreach ($f in $LangFiles) { [pscustomobject]@{ language = $n; file = $f; md5 = $Rec[$n][$f]; version = $script:PkgVersion; time = $time } } } })
    $text = "# SH4 Refined menu languages (written by Install-SH4Refined.ps1): what it put into SH4Refined\custom\. A folder that was changed since is the player's.`r`n" +
            (($rows | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
    $p = Get-GamePath $LangRecordRel
    $lk = Get-LinkOnPath $p
    if ($lk) { throw "$lk is a junction or link" }
    New-ParentDir $p
    $tmp = "$p.tmp$PID"
    try {
        [System.IO.File]::WriteAllText($tmp, $text, [System.Text.Encoding]::ASCII)
        if ([System.IO.File]::Exists($p)) { [System.IO.File]::Replace($tmp, $p, [NullString]::Value) } else { [System.IO.File]::Move($tmp, $p) }
        if ([System.IO.File]::ReadAllText($p, [System.Text.Encoding]::ASCII) -cne $text) { throw "$LangRecordRel reads back wrong" }
    } finally { if ([System.IO.File]::Exists($tmp)) { try { [System.IO.File]::Delete($tmp) } catch { } } }
}

# One language folder as it is now. There = something of that name exists; Link = a junction or link on the way or inside;
# Md5 = its two files ('' = missing); Only = it holds these two files and nothing else.
function Get-LangNow([string]$Name) {
    $dir = Get-GamePath "$CustomRel\$Name"
    $now = [pscustomobject]@{ There = $false; Link = $false; Only = $false; Md5 = @{} }
    foreach ($f in $LangFiles) { $now.Md5[$f] = '' }
    if (Get-LinkOnPath $dir) { $now.There = $true; $now.Link = $true; return $now }
    if ([System.IO.File]::Exists($dir)) { $now.There = $true; return $now }
    if (-not [System.IO.Directory]::Exists($dir)) { return $now }
    $now.There = $true
    if (Find-LinkInTree $dir) { $now.Link = $true; return $now }
    foreach ($f in $LangFiles) { $now.Md5[$f] = Get-Md5 ([System.IO.Path]::Combine($dir, $f)) }
    $in = @([System.IO.Directory]::GetFileSystemEntries($dir, '*', [System.IO.SearchOption]::AllDirectories) | ForEach-Object { $_.Substring($dir.Length + 1) } | Sort-Object)
    $now.Only = (($in -join '|') -ieq ((@($LangFiles) + 'text' | Sort-Object) -join '|'))
    return $now
}

# The folders that are still exactly as this installer put them (nothing changed, nothing added): these are not the player's
# own content. None when the record cannot be trusted.
function Get-LangUntouched {
    $out = @()
    try { $rec = Read-LangRecord } catch { return $out }
    foreach ($n in $LangNames) {
        if (-not $rec.ContainsKey($n)) { continue }
        try {
            $now = Get-LangNow $n
            if ($now.Only -and @($LangFiles | Where-Object { $now.Md5[$_] -ne $rec[$n][$_] }).Count -eq 0) { $out += $n }
        } catch { }                                              # cannot be read now: not ours to touch
    }
    return $out
}

# True for a file that lies in one of these language folders.
function Test-LangFile([string]$Full, [string[]]$Names) {
    foreach ($n in @($Names)) { if ($n -and $Full.StartsWith((Get-GamePath "$CustomRel\$n") + '\', [System.StringComparison]::OrdinalIgnoreCase)) { return $true } }
    return $false
}

# Writes one file of a language by way of the work folder (the same drive), and reads it back. $OldMd5 = the file that is replaced:
# when another one came out (saved by an editor since the look at it), that one goes back and nothing is written.
function Set-LangFile([string]$Work, [string]$Dst, [byte[]]$Bytes, [string]$Md5, [string]$OldMd5) {
    $lk = Get-LinkOnPath $Dst
    if ($lk) { throw "$lk is a junction or link" }
    $tmp = [System.IO.Path]::Combine($Work, 'one.tmp')
    [System.IO.File]::WriteAllBytes($tmp, $Bytes)
    $was = [System.IO.Path]::Combine($Work, 'one.old')
    if ([System.IO.File]::Exists($was)) { [System.IO.File]::Delete($was) }
    [System.IO.File]::Replace($tmp, $Dst, $was)
    if ((Get-Md5 $was) -ne $OldMd5) {
        [System.IO.File]::Replace($was, $Dst, [NullString]::Value)
        throw "$Dst was changed a moment ago"
    }
    if ((Get-Md5 $Dst) -ne $Md5) { throw "$Dst reads back wrong" }
}

# $Do = $false (-WhatIf): only says what it would do.
function Install-Languages($Langs, [bool]$Do) {
    $Langs = @($Langs)
    if ($Langs.Count -eq 0) { return }
    $root = Get-GamePath $CustomRel
    if ((Get-LinkOnPath $root) -or [System.IO.File]::Exists($root)) {
        Write-Info "Menu languages: not put in, because $CustomRel is not an ordinary folder. Nothing else is missing."
        return
    }
    try { $rec = Read-LangRecord }
    catch {
        Write-Warn ("the menu languages were left as they are: $($_.Exception.Message). Delete $LangRecordRel and run the installer again to have them looked after. " +
                    'SH4 Refined itself is installed.')
        return
    }
    $names = @{ new = @(); update = @(); same = @(); away = @(); yours = @() }
    $failed = @(); $why = ''
    $undo = New-Object System.Collections.ArrayList
    $changed = $false
    $workRel = [System.IO.Path]::GetDirectoryName($LangRecordRel) + "\languages.work$PID"
    $work = Get-GamePath $workRel
    try {
        if ($Do) {
            # a work folder that an interrupted run left behind is ours: gone first
            $home1 = [System.IO.Path]::GetDirectoryName($work)
            if (Get-LinkOnPath $home1) { throw "$home1 goes through a junction or link" }
            if ([System.IO.Directory]::Exists($home1)) {
                foreach ($d in @([System.IO.Directory]::GetDirectories($home1, 'languages.work*'))) {
                    if ([System.IO.Path]::GetFileName($d) -match '^languages\.work\d+$' -and -not (Find-LinkInTree $d)) { Remove-TreeForce $d }
                }
            }
            [void][System.IO.Directory]::CreateDirectory($work)
        }
        foreach ($l in $Langs) {
            $n = $l.Name
            $from = $undo.Count
            try {
                $now = Get-LangNow $n
                $r = $rec[$n]
                $dir = Get-GamePath "$CustomRel\$n"
                $same = @($LangFiles | Where-Object { $now.Md5[$_] -ne $l.Files[$_].Md5 }).Count -eq 0
                if (-not $now.There) {
                    # a folder that is gone was taken out by the player (the Content Manager switches one off with a "_" before its name)
                    if ($r -or [System.IO.Directory]::Exists((Get-GamePath "$CustomRel\_$n"))) { $names.away += $n; continue }
                    if ($Do) {
                        $mk = [System.IO.Path]::Combine($work, $n)
                        foreach ($f in $LangFiles) {
                            $p = [System.IO.Path]::Combine($mk, $f)
                            New-ParentDir $p
                            [System.IO.File]::WriteAllBytes($p, $l.Files[$f].Bytes)
                            if ((Get-Md5 $p) -ne $l.Files[$f].Md5) { throw "$n\$f reads back wrong" }
                        }
                        if (-not [System.IO.Directory]::Exists($root) -or (Get-LinkOnPath $root)) { throw "$CustomRel is not an ordinary folder" }
                        [System.IO.Directory]::Move($mk, $dir)       # whole or not at all
                        [void]$undo.Add(@{ Dir = $dir; Back = $mk })
                        $rec[$n] = @{}
                        foreach ($f in $LangFiles) { $rec[$n][$f] = $l.Files[$f].Md5 }
                        $changed = $true
                    }
                    $names.new += $n
                } elseif ($now.Link) { $names.yours += $n }
                elseif ($same) {
                    if ($Do -and (-not $r -or @($LangFiles | Where-Object { $r[$_] -ne $l.Files[$_].Md5 }).Count)) {
                        $rec[$n] = @{}
                        foreach ($f in $LangFiles) { $rec[$n][$f] = $l.Files[$f].Md5 }
                        $changed = $true
                    }
                    $names.same += $n
                } elseif ($r -and $now.Md5[$LangText] -and ($now.Md5[$LangText] -eq $r[$LangText] -or $now.Md5[$LangText] -eq $l.Files[$LangText].Md5)) {
                    # the text is still the one that was put there; the other file is replaced only when it is, too
                    $wrote = $false
                    $newRow = @{}
                    foreach ($f in $LangFiles) {
                        $want = $l.Files[$f].Md5
                        $newRow[$f] = $r[$f]
                        if ($now.Md5[$f] -eq $want) { $newRow[$f] = $want }
                        elseif ($now.Md5[$f] -eq $r[$f]) {
                            if ($Do) {
                                $p = [System.IO.Path]::Combine($dir, $f)
                                $old = [System.IO.File]::ReadAllBytes($p)
                                if ((Get-BytesMd5 $old) -ne $r[$f]) { throw "$n\$f was changed a moment ago" }
                                [void]$undo.Add(@{ File = $p; Old = $old; OldMd5 = $r[$f]; NewMd5 = $want })
                                Set-LangFile $work $p $l.Files[$f].Bytes $want $r[$f]
                            }
                            $newRow[$f] = $want
                            $wrote = $true
                        }
                    }
                    if ($Do -and @($LangFiles | Where-Object { $newRow[$_] -ne $r[$_] }).Count) { $rec[$n] = $newRow; $changed = $true }
                    if ($wrote) { $names.update += $n } else { $names.same += $n }
                } else { $names.yours += $n }
            } catch {
                $failed += $n
                if (-not $why) { $why = $_.Exception.Message }
                Undo-Languages $undo $from $work
            }
        }
        if ($Do -and $changed) {
            try { Write-LangRecord $rec }
            catch { Undo-Languages $undo 0 $work; throw }
        }
    } catch {
        Write-Warn "the menu languages were not put in or updated: $($_.Exception.Message). SH4 Refined itself is installed."
        return
    } finally {
        if ($Do) { try { if ([System.IO.Directory]::Exists($work) -and -not (Find-LinkInTree $work)) { Remove-TreeForce $work } } catch { } }
    }
    if ($Do -and ($names.new + $names.update + $names.same).Count) { Send-Window @('fact', 'languages', [string]($names.new + $names.update + $names.same).Count) }
    $w = $(if ($Do) { '' } else { 'WhatIf: would be ' })
    if ($names.new.Count) { Write-Info "Menu languages: ${w}put in: $($names.new -join ', '). In the game: Options, Interface, Menu Words." }
    if ($names.update.Count) { Write-Info "Menu languages: ${w}brought up to date: $($names.update -join ', ')." }
    if ($names.same.Count) { Write-Info "Menu languages: up to date: $($names.same -join ', ')." }
    if ($names.away.Count) { Write-Info "Menu languages: not put back, because you took them out: $($names.away -join ', ')." }
    if ($names.yours.Count) { Write-Info "Menu languages: left alone, because the folder in $CustomRel is yours or was changed: $($names.yours -join ', ')." }
    if ($failed.Count) { Write-Warn "these menu languages could not be put in or updated: $($failed -join ', ') ($why). SH4 Refined itself is installed; run the installer again to try once more." }
}

# Takes back what this run did to the language folders, newest first, down to entry $From.
function Undo-Languages($Undo, [int]$From, [string]$Work) {
    for ($i = $Undo.Count - 1; $i -ge $From; $i--) {
        $u = $Undo[$i]
        try {
            if ($u.ContainsKey('Dir')) {
                if ([System.IO.Directory]::Exists($u.Dir) -and -not (Get-LinkOnPath $u.Dir)) { [System.IO.Directory]::Move($u.Dir, $u.Back) }
            } elseif ((Get-Md5 $u.File) -eq $u.NewMd5) { Set-LangFile $Work $u.File $u.Old $u.OldMd5 $u.NewMd5 }   # only what this run wrote: an edit made since stays
        } catch { Write-Warn "a menu language could not be put back as it was: $($_.Exception.Message)" }
        $Undo.RemoveAt($i)
    }
}

# -Uninstall: the folders that are still exactly as they were put there go to the Recycle Bin; a changed one is the player's.
function Invoke-LangUninstall([string[]]$Names) {
    foreach ($n in @($Names)) {
        try {
            if (@(Get-LangUntouched) -notcontains $n) { throw 'it was changed a moment ago' }
            Remove-DirToRecycleBin (Get-GamePath "$CustomRel\$n")
        } catch { Write-Warn "could not remove $CustomRel\${n}: $($_.Exception.Message)" }
    }
    try { if (Test-OwnFile $LangRecordRel) { Remove-ToRecycleBin (Get-GamePath $LangRecordRel) } } catch { Write-Warn "could not remove ${LangRecordRel}: $($_.Exception.Message)" }
}

# ---------------------------------------------------------------------------------------------------------------
# v3.76 F3b: the moves of an existing install into layout 2 (LAYOUT2_SPEC.md section 2/3). Every move is a rename on one volume,
# never over an existing target, never through a link; a failure is one report line and the old place keeps working. Nothing is
# copied, merged or deleted (shipped leftovers go to the Recycle Bin). Runs after this run's files are installed and verified.
# ---------------------------------------------------------------------------------------------------------------
# Tool builds that read BOTH layouts: a tool folder moves into Tools\ only when its installed version after this run is >= this.
$ToolLayout2Min = @{ cm = @(0, 8, 0); ts = @(1, 19, 5) }
# old shipped folders (under SH4Refined\) -> their new place (under SH4Refined\)
$OldShippedMap = @(@('fonts', 'data\fonts'), @('widescreen', 'data\widescreen'), @('dgVoodoo', 'data\dgVoodoo'), @('custom_example', 'data\custom_example'))

# manifest paths (lower case) of the shipped files at their OLD places
$OldShippedRowRx = '^sh4refined\\((fonts|widescreen|dgvoodoo|custom_example)\\|preview\\sh4refined_preview_stock\.|tools\\preset_keys\.txt$)'

function Add-LayoutLine([string]$Kind, [string]$OldRel, [string]$NewRel, [string]$Why) {
    [void]$script:LayoutLines.Add(("{0}`t{1}`t{2}`t{3}" -f $Kind, $OldRel, $NewRel, $Why))
    # v3.77: the per-item line goes to the report only (logs\install-<time>.txt, as before); the console gets one count line
    # at the end of the step (Invoke-Layout2Moves). layout.txt is unchanged.
    [void]$script:Report.Add(("layout: {0,-7} {1} -> {2} ({3})" -f $Kind, $OldRel, $NewRel, $Why))
}

# One rename (file or folder) from an old place to the new one. $true = moved. Nothing to move = silent $false.
function Move-OwnItem([string]$OldRel, [string]$NewRel, [switch]$Dir) {
    $old = Get-GamePath $OldRel; $new = Get-GamePath $NewRel
    if ($Dir) { $has = [System.IO.Directory]::Exists($old) } else { $has = [System.IO.File]::Exists($old) }
    if (-not $has) { return $false }
    if ([System.IO.File]::Exists($new) -or [System.IO.Directory]::Exists($new)) {
        Add-LayoutLine 'kept' $OldRel $NewRel 'a second copy, not touched'
        return $false
    }
    $lk = Get-LinkOnPath $old
    if (-not $lk) { $lk = Get-LinkOnPath $new }
    if ($lk) { Add-LayoutLine 'refused' $OldRel $NewRel "a junction or link on the way ($lk): left out"; return $false }
    try {
        New-ParentDir $new
        if ($Dir) { [System.IO.Directory]::Move($old, $new) } else { [System.IO.File]::Move($old, $new) }
        Add-LayoutLine 'moved' $OldRel $NewRel 'renamed'
        return $true
    } catch {
        $why = $_.Exception.Message
        if ($why -match 'device|volume') { $why = "not the same volume ($why)" }
        Add-LayoutLine 'refused' $OldRel $NewRel "$why; the old place keeps working"
        return $false
    }
}

# Rule 1: shipped files left at the old places go to the Recycle Bin when they are SH4 Refined's (ours row with the same md5, or a
# known md5) AND the new copy exists; anything else stays. Returns the manifest paths (lower case) that were recycled.
function Invoke-ShippedLeftovers {
    $dropped = New-Object System.Collections.ArrayList
    $ours = @{}
    foreach ($r in @(Read-InstallManifest)) { if ($r.status -eq 'ours') { $ours[([string]$r.path).ToLowerInvariant()] = ([string]$r.md5).ToUpperInvariant() } }
    $pairs = New-Object System.Collections.ArrayList
    $dirsToTry = New-Object System.Collections.ArrayList
    foreach ($m in $OldShippedMap) {
        $od = Get-GamePath "$OwnDirName\$($m[0])"
        if (-not [System.IO.Directory]::Exists($od)) { continue }
        $lk = Get-LinkOnPath $od
        if ($lk) { Add-LayoutLine 'refused' "$OwnDirName\$($m[0])" "$OwnDirName\$($m[1])" "a junction or link on the way ($lk): not entered"; continue }
        foreach ($f in @(Get-FilesNoLinks $od)) {
            $sub = $f.Substring($od.Length).TrimStart('\')
            [void]$pairs.Add(@("$OwnDirName\$($m[0])\$sub", "$OwnDirName\$($m[1])\$sub"))
        }
        foreach ($d in @([System.IO.Directory]::GetDirectories($od, '*', [System.IO.SearchOption]::AllDirectories))) { [void]$dirsToTry.Add($d.Substring($script:Game.Length).TrimStart('\')) }
        [void]$dirsToTry.Add("$OwnDirName\$($m[0])")
    }
    $pv = Get-GamePath "$OwnDirName\preview"
    if ([System.IO.Directory]::Exists($pv) -and -not (Get-LinkOnPath $pv)) {
        foreach ($f in @([System.IO.Directory]::GetFiles($pv, 'SH4Refined_preview_stock.*'))) {
            $leaf = [System.IO.Path]::GetFileName($f)
            [void]$pairs.Add(@("$OwnDirName\preview\$leaf", "$OwnDirName\data\preview\$leaf"))
        }
        [void]$dirsToTry.Add("$OwnDirName\preview")
    }
    $pk = Get-GamePath "$OwnDirName\tools\preset_keys.txt"
    if ([System.IO.File]::Exists($pk)) { [void]$pairs.Add(@("$OwnDirName\tools\preset_keys.txt", "$OwnDirName\data\preset_keys.txt")) }
    foreach ($p in $pairs) {
        $full = Get-GamePath $p[0]
        $lk = Get-LinkOnPath $full
        if (-not $lk) { $lk = Get-LinkOnPath (Get-GamePath $p[1]) }
        if ($lk) { Add-LayoutLine 'refused' $p[0] $p[1] "a junction or link on the way ($lk): left out"; continue }
        if (-not [System.IO.File]::Exists((Get-GamePath $p[1]))) { Add-LayoutLine 'kept' $p[0] $p[1] 'no copy at the new place: the old one stays'; continue }
        $md5 = Get-Md5 $full
        $isOurs = ($ours.ContainsKey($p[0].ToLowerInvariant()) -and $ours[$p[0].ToLowerInvariant()] -eq $md5) -or (Test-KnownMd5 $p[0] $md5)
        if (-not $isOurs -or (Test-Protected $p[0])) {
            Add-LayoutLine 'kept' $p[0] $p[1] 'kept (not SH4 Refined''s or changed)'
            # REV376 UPD-376-02: a changed old-place file is the player's now: its "ours" row goes (no package carries that path any
            # more, so the updater's -Repair could never put it right); the file stays where it is
            if ($ours.ContainsKey($p[0].ToLowerInvariant())) { [void]$dropped.Add($p[0].ToLowerInvariant()) }
            continue
        }
        try {
            Remove-ToRecycleBin $full
            [void]$dropped.Add($p[0].ToLowerInvariant())
            Add-LayoutLine 'moved' $p[0] 'Recycle Bin' 'an old copy; the new place has the file'
        } catch { Add-LayoutLine 'refused' $p[0] $p[1] "$($_.Exception.Message); the old place keeps working" }
    }
    Remove-EmptyDirs @($dirsToTry)
    return $dropped
}

# Rules 2 + the manifest follow-up. $Dropped = manifest paths recycled by rule 1.
function Invoke-RecordMoves($Dropped) {
    $man = Move-OwnItem $ManifestOldRel $ManifestNewRel
    $trc = Move-OwnItem $ToolsRecordOldRel $ToolsRecordNewRel
    $kpt = Move-OwnItem $KeptInstallerOldRel $KeptInstallerRel
    $org = Move-OwnItem $OriginalOldRel $OriginalNewRel -Dir
    # REV376 INS-376-03: the rows are put right from what is on disk, at EVERY run, so a run that stopped between the renames and
    # the manifest write is repaired by the next one: a backup path is rewritten when the backup is only at the new place, and the
    # old kept copy's row goes when that file is gone and the new copy exists.
    $own = Get-GamePath $OwnDirName
    $keptGone = (-not [System.IO.File]::Exists((Get-GamePath $KeptInstallerOldRel))) -and [System.IO.File]::Exists((Get-GamePath $KeptInstallerRel))
    $all = @(Read-InstallManifest)
    $repair = $false
    foreach ($r in $all) {
        $b = [string]$r.backup
        if ($b.ToLowerInvariant().StartsWith('original\') -and -not [System.IO.File]::Exists((Join-Path $own $b)) -and [System.IO.File]::Exists((Join-Path $own ('data\install\' + $b)))) { $repair = $true; break }
        if ($keptGone -and ([string]$r.path).ToLowerInvariant() -eq $KeptInstallerOldRel.ToLowerInvariant()) { $repair = $true; break }
    }
    # REV376 UPD-376-02: an "ours" row of an OLD shipped place whose file is gone (recycled by a run that stopped) goes too
    $gone = New-Object System.Collections.ArrayList
    foreach ($r in $all) {
        $low = ([string]$r.path).ToLowerInvariant()
        if ($r.status -eq 'ours' -and $low -match $OldShippedRowRx -and -not [System.IO.File]::Exists((Get-GamePath ([string]$r.path)))) { [void]$gone.Add($low) }
    }
    $Dropped = @($Dropped) + @($gone)
    if (-not ($man -or $kpt -or $org -or $Dropped.Count -or $repair)) { return }
    $rows = New-Object System.Collections.ArrayList
    foreach ($r in $all) {
        $low = ([string]$r.path).ToLowerInvariant()
        if ($Dropped -contains $low) { continue }
        if ($keptGone -and $low -eq $KeptInstallerOldRel.ToLowerInvariant()) { continue }     # the helper plan writes the new row
        $b = [string]$r.backup
        if ($b.ToLowerInvariant().StartsWith('original\') -and -not [System.IO.File]::Exists((Join-Path $own $b)) -and [System.IO.File]::Exists((Join-Path $own ('data\install\' + $b)))) { $r.backup = 'data\install\' + $b }
        [void]$rows.Add($r)
    }
    # the helper files are regenerated for the records' new place (the uninstall .cmd names the kept copy's way), then the manifest is rewritten
    $plan = @(Get-InstallPlan @(Get-HelperItems) $true)
    foreach ($s in @($plan | Where-Object { $_.Action -in 'copy', 'replace' })) { Copy-Verified $s }
    Write-InstallManifest $plan @($rows)
}

# Rule 3 (+ the order of the tools): the two tool folders, one rename each. Returns the keys that moved.
function Invoke-ToolFolderMoves {
    $moved = New-Object System.Collections.ArrayList
    foreach ($k in $ToolDefs.Keys) {
        $def = $ToolDefs[$k]
        $oldRel = "$ToolsHomeOldRel\$($def.Dir)"; $newRel = "$ToolsHomeNewRel\$($def.Dir)"
        if (-not (Test-OwnDir $oldRel)) { continue }
        if (Test-OwnDir $newRel) { Add-LayoutLine 'kept' $oldRel $newRel 'kept: a second copy, not touched (the Tools\ one is the installed one)'; continue }
        $inst = Get-InstalledToolVersion $def
        if ($inst.State -ne 'ok') { Add-LayoutLine 'kept' $oldRel $newRel "kept where it is: its installed version cannot be judged ($($inst.State) $($inst.Why))"; continue }
        if ((Compare-ToolVersion ([long[]]$inst.Ver) ([long[]]$ToolLayout2Min[$k])) -lt 0) {
            Add-LayoutLine 'kept' $oldRel $newRel ("kept where it is: version {0} is not a both-layout build (needs {1} or newer)" -f ($inst.Ver -join '.'), ($ToolLayout2Min[$k] -join '.'))
            continue
        }
        try { Assert-ToolsClosed @($k) } catch { Add-LayoutLine 'kept' $oldRel $newRel "kept where it is: $($def.Name) answers on its port (close it, then run the installer again)"; continue }
        if (Move-OwnItem $oldRel $newRel -Dir) { [void]$moved.Add($k) }
    }
    return $moved
}

# Rule 4: the two shortcuts, only when the old target was exactly this game folder's old launcher and the tool is at the new place.
function Update-ToolShortcuts {
    $items = @(
        @{ Key = 'cm'; Lnk = (Get-GamePath $CmLnkRel); Launcher = 'Start SH4 Content Manager.cmd'; Dir = 'Content Manager' }
        @{ Key = 'ts'; Lnk = ''; Launcher = 'Start SH4 Texture Studio.cmd'; Dir = 'Texture Studio' }
    )
    $desk = $TestDesktop
    if (-not $desk -and -not $TestExeMd5) { $desk = [Environment]::GetFolderPath('Desktop') }
    foreach ($i in $items) {
        $lnk = $i.Lnk
        if ($i.Key -eq 'ts') { if ($desk) { $lnk = Join-Path $desk 'SH4 Texture Studio.lnk' } }
        if (-not $lnk -or -not [System.IO.File]::Exists($lnk)) { continue }
        $oldL = Get-GamePath "$ToolsHomeOldRel\$($i.Dir)\$($i.Launcher)"
        $newL = Get-GamePath "$ToolsHomeNewRel\$($i.Dir)\$($i.Launcher)"
        $tg = Get-ShortcutTarget $lnk
        if ($tg -and ($tg -ieq $oldL) -and [System.IO.File]::Exists($newL) -and -not (Test-OwnDir "$ToolsHomeOldRel\$($i.Dir)")) {
            try {
                $sh = New-Object -ComObject WScript.Shell
                $s = $sh.CreateShortcut($lnk)
                $s.TargetPath = $newL
                $s.WorkingDirectory = [System.IO.Path]::GetDirectoryName($newL)
                $s.Save()
                Add-LayoutLine 'moved' $oldL $newL "shortcut $lnk retargeted"
            } catch { Add-LayoutLine 'refused' $oldL $newL "shortcut $lnk could not be changed ($($_.Exception.Message))" }
        } elseif ($tg) {
            Add-LayoutLine 'kept' $lnk $newL 'shortcut left as it is (its target is not this game folder''s old launcher, or the tool did not move)'
        }
    }
}

# v4.0 (the user, 2026-12-31: "Both in, start as Henry"): somebody who installs both for the first time starts as Henry and picks Eileen in the
# title menu. Her settings file is made by her dll at the first start, so the wish waits in data\first_start.ini: her dll reads it when
# there is no settings file of hers at all. Not for a game that had SH4 Refined, her, or settings of hers before.
function Write-FirstStart([bool]$New) {
    if (-not $New -or $script:EileenState -ne 'done') { return }
    try {
        $p = Get-GamePath $FirstStartRel
        $lk = Get-LinkOnPath $p
        if ($lk) { throw "a junction or link on the way: $lk" }
        New-ParentDir $p
        [System.IO.File]::WriteAllText($p, "[PlayableEileen]`r`nEnable=0`r`n", [System.Text.Encoding]::ASCII)
        Write-Info 'You start as Henry. To play as Eileen, change Henry to Eileen in the title menu.'
        Send-Window @('fact', 'start', 'henry')
    } catch { Write-Info "The first start is with Eileen (data\first_start.ini not written: $($_.Exception.Message)); the title menu changes it." }
}

# data\install\layout.txt: layout=2, the date, one line per item; rewritten whole at each run; no program decides anything from it.
function Write-LayoutFile {
    $p = Get-GamePath "$OwnDirName\data\install\layout.txt"
    $lk = Get-LinkOnPath $p
    if ($lk) { Write-Info "layout.txt not written: a junction or link on the way ($lk)"; return }
    New-ParentDir $p
    $text = "layout=2`r`n" + (Get-Date -Format 'yyyy-MM-dd') + "`r`n" + (($script:LayoutLines.ToArray()) -join "`r`n")
    if ($script:LayoutLines.Count) { $text += "`r`n" }
    [System.IO.File]::WriteAllText($p, $text, [System.Text.Encoding]::ASCII)
}

function Invoke-Layout2Moves {
    $script:LayoutLines = New-Object System.Collections.ArrayList
    if (Test-OldLayoutInstall) { Write-Info 'Folder layout: moving what sits at an old place to its new place (SH4Refined\data\, logs\, Tools\). Nothing is replaced.' }
    $dropped = @()
    try { $dropped = @(Invoke-ShippedLeftovers) } catch { Write-Info "layout: the shipped leftovers step stopped: $($_.Exception.Message) (nothing is lost)" }
    try { Invoke-RecordMoves $dropped } catch { Write-Info "layout: the records step stopped: $($_.Exception.Message) (the old places keep working)" }
    try { [void](Invoke-ToolFolderMoves) } catch { Write-Info "layout: the tool folder step stopped: $($_.Exception.Message) (the old places keep working)" }
    try { Update-ToolShortcuts } catch { Write-Info "layout: the shortcut step stopped: $($_.Exception.Message)" }
    try { Write-LayoutFile } catch { Write-Info "layout.txt not written: $($_.Exception.Message)" }
    if ($script:LayoutLines.Count) {                 # v3.77: one line for the console instead of one per item
        $kinds = @($script:LayoutLines | ForEach-Object { ([string]$_).Split("`t")[0] })
        $parts = @($kinds | Group-Object | Sort-Object Name | ForEach-Object { '{0} {1}' -f $_.Count, $_.Name })
        Write-Info ("layout: {0} item(s) ({1}); the full list is in the report and in SH4Refined\data\install\layout.txt." -f $script:LayoutLines.Count, ($parts -join ', '))
    }
}

# F3b: Undo-Tools leaves nothing behind: an empty S\Tools made by this run goes again (after Undo-Copies removed the helpers).
function Remove-MadeEmptyToolsHome {
    try {
        $d = Get-GamePath $ToolsHomeNewRel
        if ($script:ToolsHomeMade -and [System.IO.Directory]::Exists($d) -and -not (Get-LinkOnPath $d) -and @([System.IO.Directory]::GetFileSystemEntries($d)).Count -eq 0) { [System.IO.Directory]::Delete($d, $false) }
    } catch { }
}

# v3.76 (I8): writes the whole run's text to SH4Refined\logs\install-<yyyy-MM-dd-HHmm>.txt; returns the path ('' = not saved).
function Save-InstallReport {
    try {
        $dir = Get-GamePath "$OwnDirName\logs"
        $lk = Get-LinkOnPath $dir
        if ($lk) { throw "a junction or link on the way ($lk)" }
        [void][System.IO.Directory]::CreateDirectory($dir)
        $base = Join-Path $dir ('install-' + (Get-Date -Format 'yyyy-MM-dd-HHmm'))
        $path = "$base.txt"
        for ($i = 2; [System.IO.File]::Exists($path) -and $i -lt 100; $i++) { $path = "$base-$i.txt" }
        $text = "SH4 Refined install report ($((Get-Date).ToString('yyyy-MM-dd HH:mm')))`r`n" + (($script:Report.ToArray()) -join "`r`n") + "`r`n"
        [System.IO.File]::WriteAllText($path, $text, (New-Object System.Text.UTF8Encoding($false)))
        return $path
    } catch {
        Write-Warn "the report could not be saved ($($_.Exception.Message))"
        return ''
    }
}

# v3.76 (I8): the short end of an install: at most five lines, then the questions (default No, none without a console).
function Show-InstallEnd {
    $report = Save-InstallReport
    $ini = Get-GamePath "$OwnDirName\SH4Refined.ini"
    Write-Host ''
    $script:EndFrom = $script:Report.Count
    Write-Host "SH4 Refined v$script:PkgVersion is installed."
    if ($script:EileenState -eq 'done') { Write-Host 'Playable Eileen is installed too. In the game: Options, Gameplay, Player: who you play.' }
    if ($script:EileenState -eq 'left') { Write-Host 'Playable Eileen is part of SH4 Refined now. To add her, start "Install SH4 Refined.cmd" and choose her there.' }
    if ($script:EileenState -eq 'failed') { Write-Host 'Playable Eileen was NOT put in (see the warning above).' }
    Write-Host "Settings file: $ini (made at the first game start)."
    Write-Host 'In the game: open Options from the menu; SH4 Refined''s settings are on its six pages (Display, Controls, Interface, Sound, Effects, Gameplay).'
    Write-Host 'To undo: run the installer again and choose Uninstall.'
    if ($report) { Write-Host "Copy the report: $report" } else { Write-Host 'The full report could not be saved (see the warning above).' }
    Send-Window @('fact', 'version', $script:PkgVersion)
    Send-Window @('fact', 'eileen', $script:EileenState)
    Send-Window @('fact', 'report', $report)
    # v3.123: the setup window has its own buttons for the game and the Content Manager (they then start without this run's rights)
    if (-not $WindowDir -and (Read-EndAnswer 'Start the game now?')) { Invoke-Start 'game' (Get-GamePath $ExeName) $script:Game }
    $cm = Get-GamePath (Get-CmLauncherRel)
    if ($script:CmInstalled -and [System.IO.File]::Exists($cm)) {
        if (-not $WindowDir -and (Read-EndAnswer 'Open the Content Manager?')) { Invoke-Start 'cm' $cm ([System.IO.Path]::GetDirectoryName($cm)) }
        if (-not ($TestExeMd5 -and -not $TestDesktop) -and (Read-EndAnswer 'Put a shortcut to the Content Manager on your desktop?')) { New-DesktopShortcut $cm }
    }
}

# v3.76: SH4 Content Manager.lnk on the desktop (-TestDesktop in tests); never replaces one that is there.
function New-DesktopShortcut([string]$Launcher) {
    try {
        $dir = $TestDesktop
        if (-not $dir) { $dir = [Environment]::GetFolderPath('Desktop') }
        $lnk = Join-Path $dir 'SH4 Content Manager.lnk'
        if ([System.IO.File]::Exists($lnk)) { Write-Info "There is a SH4 Content Manager shortcut on the desktop already: left as it is."; return }
        $sh = New-Object -ComObject WScript.Shell
        $s = $sh.CreateShortcut($lnk)
        $s.TargetPath = $Launcher
        $s.WorkingDirectory = [System.IO.Path]::GetDirectoryName($Launcher)
        $s.Save()
        Write-Info "Made the desktop shortcut: $lnk (delete it by hand when you uninstall)."
    } catch { Write-Warn "could not make the desktop shortcut ($($_.Exception.Message))" }
}

# ---------------------------------------------------------------------------------------------------------------
# v3.102: Playable Eileen, a separate mod, as an optional part. SH4 Refined's package holds none of its files: the part is
# there only when its zip (Playable-Eileen-v<version>.zip) or the unpacked folder of it lies beside this installer. SH4
# Refined is installed first and finished; then Playable Eileen's own installer runs as its own process (it checks its
# package once more, keeps what it replaces and undoes itself when something fails). Nothing here makes an install of SH4
# Refined fail: every problem ends in one sentence, and SH4 Refined stays.
# ---------------------------------------------------------------------------------------------------------------

# A size for the player: "79 MB".
function Get-SizeText([long]$Bytes) {
    return ([math]::Max(1, [math]::Round($Bytes / 1MB))).ToString('N0', [System.Globalization.CultureInfo]::InvariantCulture) + ' MB'
}

# The file version in a dll's bytes (its fixed version record), $null = none. $Text = the bytes, one character each.
function Get-DllVersion([string]$Text) {
    $sig = [string][char]0xBD + [char]0x04 + [char]0xEF + [char]0xFE + [char]0 + [char]0 + [char]1 + [char]0
    $i = $Text.IndexOf($sig, [System.StringComparison]::Ordinal)
    if ($i -lt 0 -or $i + 16 -gt $Text.Length) { return $null }
    $w = @(8, 10, 12, 14 | ForEach-Object { [int]$Text[$i + $_] + 256 * [int]$Text[$i + $_ + 1] })      # minor, major, revision, build
    return (New-Object System.Version($w[1], $w[0], $w[3]))
}

# "v1.49.0" / "an older version" (a dll without a version).
function Get-EileenVersionText($Version) {
    if ($Version -eq [version]'0.0.0') { return 'an older version' }
    return "v$Version"
}

# The version of Playable Eileen in the game folder ($null = not there; 0.0.0 = there, no version in it). Its dsound.dll is
# known by its own name inside; another mod's dsound.dll does not count.
function Get-GameEileen {
    $dll = Get-GamePath 'dsound.dll'
    if (-not [System.IO.File]::Exists($dll)) { return $null }
    try { $t = [System.Text.Encoding]::GetEncoding(28591).GetString([System.IO.File]::ReadAllBytes($dll)) } catch { return $null }
    if ($t.IndexOf('SH4EileenWeapons', [System.StringComparison]::Ordinal) -lt 0) { return $null }
    $v = Get-DllVersion $t
    if ($null -eq $v) { $v = [version]'0.0.0' }
    return $v
}

# The newest package lying beside the installer ($null = none): beside it, beside the unpacked SH4 Refined folder and one
# folder further up; a zip, or the unpacked folder (also one folder deeper, as "Extract All" makes it). Names only.
# -AlsoLookIn when it is an existing folder on a local drive ("X:\..."; no network share or mapped drive), else ''.
function Get-AlsoLookIn {
    if (-not $AlsoLookIn) { return '' }
    try {
        if ($AlsoLookIn -match '^[A-Za-z]:\\' -and [System.IO.Directory]::Exists($AlsoLookIn) -and
            (New-Object System.IO.DriveInfo($AlsoLookIn.Substring(0, 1))).DriveType -ne [System.IO.DriveType]::Network) {
            return [System.IO.Path]::GetFullPath($AlsoLookIn)
        }
    } catch { }
    Write-Info "Not searched for Playable Eileen (not an existing folder on this PC): $AlsoLookIn"
    return ''
}

function Find-EileenPackage {
    $rx = '^Playable[- ]Eileen[- ]v(\d+\.\d+\.\d+)(?![\d.]*\d)'
    $dirs = New-Object System.Collections.ArrayList
    $up1 = Split-Path -Parent $script:PkgRoot
    $up2 = ''
    if ($up1) { $up2 = Split-Path -Parent $up1 }
    foreach ($d in @($script:PkgDir, $script:PkgRoot, $up1, $up2, (Get-AlsoLookIn))) { if ($d -and $dirs -notcontains $d) { [void]$dirs.Add($d) } }
    $best = $null
    $own = $null                                                     # v4.0: the one that is part of this package
    foreach ($d in $dirs) {
        $here = @()
        try {
            foreach ($f in [System.IO.Directory]::GetFiles($d, 'Playable*Eileen*.zip')) {
                $n = [System.IO.Path]::GetFileName($f)
                if ($n -match $rx -and $n -like '*.zip') { $here += @{ Path = $f; IsZip = $true; Version = [version]$Matches[1] } }
            }
            foreach ($s in [System.IO.Directory]::GetDirectories($d, 'Playable*Eileen*')) {
                if ((Split-Path -Leaf $s) -notmatch $rx) { continue }
                $v = [version]$Matches[1]
                foreach ($c in (@($s) + @([System.IO.Directory]::GetDirectories($s, 'Playable*Eileen*')))) {
                    if ([System.IO.File]::Exists([System.IO.Path]::Combine($c, 'files\manifest.csv'))) {
                        $here += @{ Path = $c; IsZip = $false; Version = $v }
                        break
                    }
                }
            }
        } catch { }                                                  # a folder that may not be listed: nothing there for us
        foreach ($h in $here) {
            if ($null -eq $best -or $h.Version -gt $best.Version -or
                ($h.Version -eq $best.Version -and $h.IsZip -and -not $best.IsZip)) { $best = $h }
            if ((Test-EileenBundled $h.Path $h.IsZip) -and ($null -eq $own -or $h.Version -gt $own.Version)) { $own = $h }
        }
    }
    if ($null -eq $best) { return $null }
    if ($null -ne $own -and $best.Path -ne $own.Path) {              # a newer one lies beside the installer: only when nothing is wrong with it
        $bad = Get-EileenProblem (New-EileenItem $best.Path $best.IsZip $best.Version)
        if ($bad) {
            if (-not $Describe -and -not $script:EileenPassedOver) { Write-Warn "Playable Eileen v$($best.Version) beside this installer is left out, and the v$($own.Version) of this package is used: $bad" }
            $script:EileenPassedOver = $true
            $best = $own
        }
    }
    return (New-EileenItem $best.Path $best.IsZip $best.Version)
}

# v4.0: is this her zip that is part of SH4 Refined's own package (files\)? Only under its exact name.
function Test-EileenBundled([string]$Path, [bool]$IsZip) {
    return ($IsZip -and (Split-Path -Parent $Path) -ieq $script:PkgDir -and (Split-Path -Leaf $Path) -match '^Playable-Eileen-v\d+\.\d+\.\d+\.zip$')
}

# What is known of a package: from its name first; Read-EileenPackage puts in what its files say.
function New-EileenItem([string]$Path, [bool]$IsZip, [version]$Version) {
    $size = 0L
    try {
        if ($IsZip) { $size = (New-Object System.IO.FileInfo($Path)).Length }
        else { foreach ($f in [System.IO.Directory]::GetFiles($Path, '*', [System.IO.SearchOption]::AllDirectories)) { $size += (New-Object System.IO.FileInfo($f)).Length } }
    } catch { }
    return [pscustomobject]@{
        Path = $Path; IsZip = $IsZip; Name = 'Playable Eileen'; Version = $Version; Size = $size; MustSum = $false
        Bundled = (Test-EileenBundled $Path $IsZip)
        MinRefined = $EileenMinRefined; HasSkins = $false; Zip = $null; Items = $null; Bytes = 0L; Count = 0
    }
}

# Where the package is, as the start of a sentence.
function Get-EileenPlace($E) {
    if ($E.Bundled) { return "$($E.Name) v$($E.Version) is part of this package ($(Get-SizeText $E.Size))" }
    return "$($E.Name) v$($E.Version) lies beside this installer ($(Get-SizeText $E.Size))"
}

# A file of the package (path below the folder that holds files\) as an open stream, $null = not there.
function Open-EileenFile($E, [string]$Rel) {
    if ($E.IsZip) {
        if (-not $E.Items.ContainsKey($Rel)) { return $null }
        return $E.Items[$Rel].Open()
    }
    $p = [System.IO.Path]::Combine($E.Path, $Rel)
    if (-not [System.IO.File]::Exists($p)) { return $null }
    return [System.IO.File]::Open($p, 'Open', 'Read', 'Read')
}

# The whole file as bytes, $null = not there.
function Read-EileenBytes($E, [string]$Rel) {
    $s = Open-EileenFile $E $Rel
    if ($null -eq $s) { return $null }
    $m = New-Object System.IO.MemoryStream
    try { $s.CopyTo($m) } finally { $s.Dispose() }
    return , $m.ToArray()
}

function Close-EileenPackage($E) {
    if ($E.Zip) { $E.Zip.Dispose(); $E.Zip = $null; $E.Items = $null }
}

# Opens the package (a zip stays open until Close-EileenPackage) and reads who it is: files\package.txt (key=value: name,
# version, min_refined), else the version in its dll. Throws "damaged ..." when the zip cannot be used.
function Read-EileenPackage($E) {
    if ($E.IsZip) {
        Add-Type -AssemblyName System.IO.Compression
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $E.Zip = [System.IO.Compression.ZipFile]::OpenRead($E.Path)
        $all = New-Object 'System.Collections.Generic.Dictionary[string,object]' ([System.StringComparer]::OrdinalIgnoreCase)
        $top = @()
        foreach ($z in $E.Zip.Entries) {
            $n = $z.FullName.Replace('/', '\')
            $dir = $n.EndsWith('\')
            if ($dir) { $n = $n.Substring(0, $n.Length - 1) }
            if (-not (Test-PlainRel $n)) { throw "it holds a file name that does not belong in it ('$($z.FullName)')" }
            if ($dir) { continue }
            if ($all.ContainsKey($n)) { throw "it holds a file twice ('$($z.FullName)')" }
            $all[$n] = $z
            if ($n -match '^([^\\]+\\)?files\\manifest\.csv$') { $top += $n }
        }
        if ($top.Count -ne 1) { throw 'its list of files is missing' }
        $pre = $top[0].Substring(0, $top[0].Length - 'files\manifest.csv'.Length)
        $E.Items = New-Object 'System.Collections.Generic.Dictionary[string,object]' ([System.StringComparer]::OrdinalIgnoreCase)
        foreach ($k in $all.Keys) { if ($k.StartsWith($pre, [System.StringComparison]::OrdinalIgnoreCase)) { $E.Items[$k.Substring($pre.Length)] = $all[$k] } }
    }
    $said = $null
    $b = Read-EileenBytes $E 'files\package.txt'
    if ($null -ne $b) {
        foreach ($l in ([System.Text.Encoding]::UTF8.GetString($b).TrimStart([char]0xFEFF) -split "`r?`n")) {
            if ($l -notmatch '^\s*([a-z_]+)\s*=\s*(.*?)\s*$') { continue }
            $val = $Matches[2]
            switch ($Matches[1]) {
                'name'        { if ($val -match '^[A-Za-z0-9][A-Za-z0-9 .''-]{0,39}$') { $E.Name = $val } }
                'version'     { if ($val -match '^\d+\.\d+\.\d+$') { $said = [version]$val } }
                'min_refined' { if ($val -match '^\d+\.\d+\.\d+$') { $E.MinRefined = [version]$val } }
            }
        }
    }
    if ($null -eq $said) {
        $b = Read-EileenBytes $E 'files\game\dsound.dll'
        if ($null -ne $b) { $said = Get-DllVersion ([System.Text.Encoding]::GetEncoding(28591).GetString($b)) }
    }
    if ($null -ne $said) { $E.Version = $said }
}

# The SHA-256 a SHA256SUMS.txt gives for a file name ('' = no line for it).
function Get-SumFor([string]$Sums, [string]$Name) {
    foreach ($l in ($Sums -split "`r?`n")) {
        if ($l -match '^\s*([0-9A-Fa-f]{64})\s+\*?(.+?)\s*$' -and $Matches[2] -ieq $Name) { return $Matches[1].ToLowerInvariant() }
    }
    return ''
}

# Why the package may not be installed, as the end of the sentence "Playable Eileen v... is not installed: ..." ('' = it may). Every
# file is checked (SHA256SUMS.txt beside the zip, safe names, size and md5 of its own list). Reads only.
function Get-EileenProblem($E) {
    $again = ' Download it again.'
    try {
        if ($E.IsZip) {
            $sums = [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($E.Path), 'SHA256SUMS.txt')
            $want = ''
            if ([System.IO.File]::Exists($sums)) { $want = Get-SumFor ([System.IO.File]::ReadAllText($sums)) ([System.IO.Path]::GetFileName($E.Path)) }
            if ($E.MustSum -and -not $want) { return 'the checksum of its download is missing.' }
            if ($want) {                                             # (no line for it: that list belongs to something else)
                $alg = [System.Security.Cryptography.SHA256]::Create()
                $fs = [System.IO.File]::Open($E.Path, 'Open', 'Read', 'Read')
                try { $have = ([System.BitConverter]::ToString($alg.ComputeHash($fs))).Replace('-', '').ToLowerInvariant() }
                finally { $fs.Dispose(); $alg.Dispose() }
                if ($have -ne $want) { return "its zip is not the one SHA256SUMS.txt beside it names.$again" }
            }
        }
        Read-EileenPackage $E
        $b = Read-EileenBytes $E 'files\Install-PlayableEileen.ps1'
        if ($null -eq $b) { return "its package is not complete (its installer is missing).$again" }
        $tok = $null; $err = $null                                   # its list of files does not name the installer itself: is it readable?
        $sr = New-Object System.IO.StreamReader((New-Object System.IO.MemoryStream(, $b)), [System.Text.Encoding]::Default, $true)
        $ast = [System.Management.Automation.Language.Parser]::ParseInput($sr.ReadToEnd(), [ref]$tok, [ref]$err)
        if (@($err).Count) { return "its package is damaged (its installer).$again" }
        $E.HasSkins = ($null -ne $ast.ParamBlock -and @($ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq 'Skins' }).Count -gt 0)   # v1.49.0 and newer
        $b = Read-EileenBytes $E 'files\manifest.csv'
        if ($null -eq $b) { return "its package is not complete (its list of files is missing).$again" }
        $rows = @([System.Text.Encoding]::ASCII.GetString($b) | ConvertFrom-Csv)
        if ($rows.Count -eq 0) { return "its package is damaged (its list of files is empty).$again" }
        $n = 0
        $E.Bytes = 0L
        foreach ($r in $rows) {
            Show-Bar 'checking Playable Eileen' $n $rows.Count; $n++
            if (-not (Test-PlainRel $r.source) -or ($r.target -and -not (Test-PlainRel $r.target))) { return "its list of files names a place outside the game folder ('$($r.source)' to '$($r.target)').$again" }
            if ($r.target -match '^(save|SH4Refined)\\|^(winmm|d3d9|d3d8)\.dll$|\.exe$') { return "its list of files names a file that is not its own ('$($r.target)').$again" }
            $s = Open-EileenFile $E ('files\' + $r.source)
            if ($null -eq $s) { return "its package is not complete ('$($r.source)' is missing).$again" }
            $alg = [System.Security.Cryptography.MD5]::Create()
            try {
                $len = if ($E.IsZip) { $E.Items['files\' + $r.source].Length } else { $s.Length }
                $md5 = if ($len -eq [long]$r.size) { ([System.BitConverter]::ToString($alg.ComputeHash($s))).Replace('-', '') } else { '' }
            } finally { $s.Dispose(); $alg.Dispose() }
            if (-not $md5 -or $md5 -ne $r.md5) { return "its package is damaged ('$($r.source)').$again" }
            $E.Bytes += $len
        }
        $E.Count = $rows.Count
        $pv = $null
        if (-not [version]::TryParse($script:PkgVersion, [ref]$pv) -or $pv -lt $E.MinRefined) {
            return "it needs SH4 Refined v$($E.MinRefined) or newer, and this one is v$script:PkgVersion."
        }
        $root = ''
        if ($script:Game) { $root = [System.IO.Path]::GetPathRoot($script:Game) }      # (-Describe knows no game folder yet)
        if ($root -match '^[A-Za-z]:\\$') {
            $need = 2 * $E.Bytes + 100MB + $MinFreeMB * 1MB          # its unpacked copy, its files in the game, what both installers keep free
            if ((New-Object System.IO.DriveInfo($root)).AvailableFreeSpace -lt $need) { return "$(Get-SizeText $need) of free space are needed on $root for it." }
        }
        return ''
    } catch {
        $m = $_.Exception.Message
        if ($_.Exception.InnerException) { $m = $_.Exception.InnerException.Message }
        return "its package cannot be used ($($m.TrimEnd('.'))).$again"
    } finally {
        Hide-Bar
        Close-EileenPackage $E
    }
}

# Finds the package, asks, checks it. Returns it when it is to be installed, else $null. Nothing in the game folder changes.
function Request-Eileen {
    if ($NoEileen) { return $null }
    $e = Find-EileenPackage
    if ($null -eq $e) { return (Request-EileenDownload) }
    try { Read-EileenPackage $e } catch { } finally { Close-EileenPackage $e }     # its true version; what is wrong with it is said after the question
    $have = Get-GameEileen
    $cut = [System.IO.File]::Exists((Get-GamePath $EileenJournalRel))
    $what = "$($e.Name) v$($e.Version)"
    $lies = Get-EileenPlace $e
    $go = [bool]$WithEileen
    if ($cut) { $q = "$lies. Its last installation was cut off in the middle. Finish it now?"; if ($e.Bundled -and $Update) { $go = $true } }      # an update asks nobody: it finishes what was begun
    elseif ($null -eq $have) {
        if ($e.Bundled -and $Update -and -not $go) { $script:EileenState = 'left'; Write-Info "$lies. The game is without it, and an update does not add it."; return $null }
        $q = "$lies. Install it too?"
    }
    elseif ($e.Version -gt $have) { $q = "$lies; the game has $(Get-EileenVersionText $have). Update it too?"; if ($e.Bundled -and $Update) { $go = $true } }      # one mod, one update
    elseif ($e.Version -lt $have) { Write-Info "$lies, but the game has a newer one (v$have): that one stays."; return $null }
    elseif ($Update -and -not ($e.Bundled -and $go)) { Write-Info "$what is in the game already."; return $null }      # (-Update -WithEileen: the window's Repair puts her files back too)
    else { $q = "$lies and is in the game already. Install it once more?" }
    if ($go) { Write-Info "$lies and is installed too." }
    elseif (-not (Read-YesNo $q)) { return $null }
    return (Confirm-Eileen $e)
}

# The package when nothing is wrong with it, else one sentence and $null.
function Confirm-Eileen($E) {
    $bad = Get-EileenProblem $E
    if ($bad) { $script:EileenState = 'failed'; Write-Warn "$($E.Name) v$($E.Version) is not installed: $bad"; return $null }
    Write-Info "$($E.Name) v$($E.Version): $($E.Count) file(s) checked."
    Request-EileenSkins
    return $E
}

# A player's own Pack=0 is changed only on a yes (Enter = yes). Nobody to ask: it stays, Set-EileenSettings says how.
function Request-EileenSkins {
    $p = Get-PackLine
    if ($p.State -ne 'off' -or -not $p.Writable) { return }
    $q = "Show Playable Eileen's sharper skins? This switches texture replacement on (Pack=1). [Y/n]"
    if ($TestSkins) { $a = $TestSkins -replace '^enter$', ''; Write-Info "$q -> $TestSkins (test mode)" }
    elseif ($TestYes) { $a = 'y'; Write-Info "$q -> Y (test mode)" }
    elseif ($WindowDir) { $a = 'n'; if (Read-WindowAnswer ($q -replace ' \[Y/n\]$', '') 'skins') { $a = 'y' } }
    elseif (Test-NoConsole) { return }
    else { try { $a = Read-Host $q } catch { return } }
    $script:EileenSkins = ($a -match '^\s*(y|yes)?\s*$')
}

# -WhatIf: what a real run would do with it. Reads only.
function Show-EileenPlan {
    if ($NoEileen) { return }
    $e = Find-EileenPackage
    if ($null -eq $e) { return }
    $bad = Get-EileenProblem $e
    $what = Get-EileenPlace $e
    if ($bad) { Write-Info "WhatIf: $what, but it would not be installed: $bad"; return }
    $have = Get-GameEileen
    $cut = [System.IO.File]::Exists((Get-GamePath $EileenJournalRel))
    if (-not $cut -and $null -ne $have -and
        ($e.Version -lt $have -or ($Update -and $e.Version -eq $have))) { Write-Info "WhatIf: $what; the game has v$have already, so it stays as it is."; return }
    if ($WithEileen -or ($e.Bundled -and $Update -and ($cut -or $null -ne $have))) { Write-Info "WhatIf: $what and would be installed after SH4 Refined ($($e.Count) files)." }
    elseif ($e.Bundled -and $Update) { Write-Info "WhatIf: $what. The game is without it, and an update does not add it." }
    else { Write-Info "WhatIf: $what. You would be asked whether to install it too ($($e.Count) files, after SH4 Refined)." }
}

# The folder for the unpacked package: new, on the game's drive beside the game folder; where that is not allowed, in SH4
# Refined's own install folder, else in Windows' folder for temporary files. Left-over ones of a run that was cut off go first.
function New-EileenWork {
    if ($script:EileenWork) { return $script:EileenWork }
    $places = @()
    $parent = Split-Path -Parent $script:Game
    if ($parent) { $places += $parent }
    if (Test-OwnDir 'SH4Refined\data\install') { $places += (Get-GamePath 'SH4Refined\data\install') }
    $places += [System.IO.Path]::GetTempPath().TrimEnd('\')
    foreach ($p in $places) {
        try {
            foreach ($o in [System.IO.Directory]::GetDirectories($p, 'sh4r_eileen_*')) {
                if ((Split-Path -Leaf $o) -notmatch '^sh4r_eileen_(\d+)$' -or -not [System.IO.File]::Exists((Join-Path $o $EileenWorkMark))) { continue }
                if (Get-Process -Id ([int]$Matches[1]) -ErrorAction SilentlyContinue) { continue }
                if (-not (Find-LinkInTree $o)) { Remove-TreeForce $o }
            }
        } catch { }
    }
    foreach ($p in $places) {
        $d = [System.IO.Path]::Combine($p, "sh4r_eileen_$PID")
        if ([System.IO.Directory]::Exists($d) -or [System.IO.File]::Exists($d)) { continue }
        try {
            [void][System.IO.Directory]::CreateDirectory($d)
            $script:EileenWork = $d                                  # from here on Remove-EileenWork takes it away
            [System.IO.File]::WriteAllText([System.IO.Path]::Combine($d, $EileenWorkMark), "A folder of the SH4 Refined installer. It can be deleted when no installer is running.`r`n", [System.Text.Encoding]::ASCII)
            return $d
        } catch { Remove-EileenWork }
    }
    throw 'no folder could be made to unpack it'
}

function Remove-EileenWork {
    $d = $script:EileenWork
    if (-not $d) { return }
    for ($i = 0; $i -lt 10; $i++) {                                  # a virus scanner may hold a file for a moment
        try { if ([System.IO.Directory]::Exists($d)) { Remove-TreeForce $d }; $script:EileenWork = ''; return } catch { Start-Sleep -Milliseconds 300 }
    }
    $script:EileenWork = ''
    Write-Warn "a temporary folder could not be removed; you can delete it: $d"
}

# Unpacks files\ of the checked zip into the work folder; returns the folder that holds files\.
function Expand-Eileen($E) {
    $to = [System.IO.Path]::Combine((New-EileenWork), 'p')
    try {
        Read-EileenPackage $E
        $names = @($E.Items.Keys | Where-Object { $_ -like 'files\*' })
        $n = 0
        foreach ($k in $names) {
            Show-Bar 'unpacking Playable Eileen' $n $names.Count; $n++
            $dst = [System.IO.Path]::Combine($to, $k)
            New-ParentDir $dst
            $in = $E.Items[$k].Open()
            try {
                $out = [System.IO.File]::Open($dst, 'CreateNew', 'Write', 'None')
                try { $in.CopyTo($out) } finally { $out.Dispose() }
            } finally { $in.Dispose() }
        }
    } finally { Hide-Bar; Close-EileenPackage $E }
    return $to
}

# Runs one of Playable Eileen's scripts as its own process (no questions; it has this run's rights) and shows its lines.
# Lines like $Hide are left out. Returns @{ Code; Lines }.
function Invoke-EileenScript([string]$Script, [string[]]$Arguments, [string]$Hide) {
    $ps = Join-Path $PSHOME 'powershell.exe'
    if (-not [System.IO.File]::Exists($ps)) { $ps = 'powershell.exe' }
    $lines = New-Object System.Collections.ArrayList
    if ($WindowDir) { Send-WindowBar $(if ($Script -like '*Uninstall*.ps1') { 'removing Playable Eileen' } else { 'installing Playable Eileen' }) 0 0 }
    $ErrorActionPreference = 'Continue'                              # its error lines are text here, not errors of this run
    & $ps -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $Script @Arguments 2>&1 | ForEach-Object {
        $t = ([string]$_).TrimEnd()
        [void]$lines.Add($t)
        if ($t -and -not ($Hide -and $t -match $Hide)) { Write-Host "  | $t" }
    }
    return @{ Code = $LASTEXITCODE; Lines = $lines.ToArray() }
}

# After SH4 Refined is in: Playable Eileen through its own installer. Never throws.
function Install-Eileen($E) {
    $what = "$($E.Name) v$($E.Version)"
    $script:EileenState = 'failed'
    Write-Host ''
    Write-Info "SH4 Refined is in. Now $what (this can take a minute) ..."
    try {
        $root = $E.Path
        if ($E.IsZip) { $root = Expand-Eileen $E }
        $pack = (Get-PackLine).State
        $more = @()
        if ($E.HasSkins) { $more = @('-Skins', $(if ($pack -eq 'none' -or $script:EileenSkins) { 'yes' } else { 'no' })) }    # yes also writes over a line of the player's own
        $r = Invoke-EileenScript ([System.IO.Path]::Combine($root, 'files\Install-PlayableEileen.ps1')) (@('-GameDir', $script:Game, '-Settings', 'no') + $more + @('-Yes')) 'sharper skins need Pack=1'
        if ($r.Code -ne 0 -or $null -eq (Get-GameEileen)) {
            $why = ''
            foreach ($l in $r.Lines) { if ($l -match '^NOT INSTALLED:\s*(.+)$') { $why = " Its installer says: $($Matches[1])" } }
            if ([System.IO.File]::Exists((Get-GamePath $EileenJournalRel)) -or @($r.Lines | Where-Object { $_ -like 'NOT put back*' }).Count) {
                Write-Warn "$what is not installed, and not everything of it could be undone.$why Run this installer again and answer yes for Playable Eileen: it puts everything back first. SH4 Refined is installed."
            } else {
                Write-Warn "$what is not installed.$why The game is as it was before that part; SH4 Refined is installed."
            }
            return
        }
    } catch {
        Write-Warn "$what is not installed ($($_.Exception.Message)). SH4 Refined is installed."
        return
    } finally { Hide-Bar; Remove-EileenWork }
    $script:EileenState = 'done'
    foreach ($w in @($script:Warnings | Where-Object { $_ -like 'Playable Eileen*found*' })) { $script:Warnings.Remove($w) }   # said of the version that was there before
    Set-EileenSettings $pack $E.HasSkins
}

# The value of a key in an ini text ($null = no line for it), as Windows reads it: the first section of that name, the first
# line of that key. $At gets the place just after the section's own line (-1 = no such section).
function Get-IniLine([string]$Text, [string]$Section, [string]$Key, [ref]$At) {
    $At.Value = -1
    foreach ($m in [regex]::Matches($Text, '[^\r\n]*(\r\n|\n|\r|$)')) {
        $l = $m.Value.Trim()
        if ($l -match '^\[([^\]]*)\]') {
            if ($At.Value -ge 0) { return $null }
            if ($Matches[1].Trim() -ieq $Section) { $At.Value = $m.Index + $m.Length }
        } elseif ($At.Value -ge 0 -and $l -match '^([^;=][^=]*?)\s*=\s*(.*)$' -and $Matches[1] -ieq $Key) { return $Matches[2] }
    }
    return $null
}

# What the player's settings file says about [Textures] Pack: State = 'nofile', 'on' / 'off' (a line of their own), 'none' (no
# line for it) or 'cannot' (read-only, behind a link, not plain text); Text and At are for Set-EileenSettings.
function Get-PackLine {
    $p = @{ State = 'cannot'; Writable = $false; Text = ''; At = -1; Path = (Get-GamePath "$OwnDirName\SH4Refined.ini") }
    if (-not [System.IO.File]::Exists($p.Path)) { $p.State = 'nofile'; return $p }
    try {
        $p.Text = [System.Text.Encoding]::GetEncoding(28591).GetString([System.IO.File]::ReadAllBytes($p.Path))      # one character per byte
        if ($p.Text.IndexOf([char]0) -ge 0) { return $p }
        $at = -1
        $have = Get-IniLine $p.Text 'Textures' 'Pack' ([ref]$at)
        $p.At = $at
        $p.Writable = (-not ([System.IO.File]::GetAttributes($p.Path) -band [System.IO.FileAttributes]::ReadOnly) -and -not (Get-LinkOnPath $p.Path))
        if ($null -ne $have) { $p.State = $(if ($have -match '^\s*0*[1-9]') { 'on' } else { 'off' }) }
        elseif ($p.Writable) { $p.State = 'none' }
    } catch { }
    return $p
}

# Her sharper skins need [Textures] Pack=1. It is set only in a settings file that is there and had no line of its own for it
# ($Before = Get-PackLine's State before her installer ran). Playable Eileen v1.49.0 and newer has set it itself (-Skins yes);
# for an older one it is written here, and every other byte stays. Windows reads only the first [Textures] section of a file: only
# that one is looked at, and a second one is never made. No file yet = left to the player: SH4 Refined gives a NEW file
# its new-player settings, and one made here with a single line would take them away. Her first-person body in Room 302 needs
# nothing: it is on by default, and SH4 Refined takes her own setting over by itself.
function Set-EileenSettings([string]$Before, [bool]$ByHers) {
    $rel = "$OwnDirName\SH4Refined.ini"
    $how = "or her sharper skins set Pack=1 under [Textures] in $rel (with the game closed)."
    Write-Info 'Her first-person body in Room 302 has its own page: Options > Controls > Room 302 > Eileen''s Body.'
    if ($Before -eq 'nofile') { Write-Info "After the first game start: f$how"; return }
    if ($Before -eq 'on') { Write-Info 'Her sharper skins are switched on in your settings already.'; return }
    if ($Before -eq 'off' -and -not $script:EileenSkins) { Write-Info "Your settings have the texture pack switched off; that stays as it is. F$how"; return }
    try {
        $p = Get-PackLine
        $flip = ($p.State -eq 'off' -and $script:EileenSkins)            # the player said yes
        if (($p.State -eq 'none' -or $flip) -and -not $ByHers) {
            $t = $p.Text
            $nl = "`r`n"
            if ($t.Contains("`n") -and -not $t.Contains("`r`n")) { $nl = "`n" }
            if ($flip) {                                                  # the first Pack line of the section: its number only
                $m = (New-Object regex('^([ \t]*Pack[ \t]*=[ \t]*)\d*', 'IgnoreCase, Multiline')).Match($t, $p.At)
                if ($m.Success) { $t = $t.Remove($m.Index, $m.Length).Insert($m.Index, $m.Groups[1].Value + '1') }
            } elseif ($p.At -ge 0) {
                $line = "Pack=1$nl"
                if ("`r`n".IndexOf($t[$p.At - 1]) -lt 0) { $line = $nl + $line }                 # the section's own line ends the file
                $t = $t.Insert($p.At, $line)
            } else {
                if ($t.Length -and "`r`n".IndexOf($t[$t.Length - 1]) -lt 0) { $t += $nl }
                $t += "$nl[Textures]${nl}Pack=1$nl"
            }
            $tmp = "$($p.Path).sh4r_new"
            try {
                [System.IO.File]::WriteAllBytes($tmp, [System.Text.Encoding]::GetEncoding(28591).GetBytes($t))
                [System.IO.File]::Replace($tmp, $p.Path, [NullString]::Value)
            } finally { if ([System.IO.File]::Exists($tmp)) { [System.IO.File]::Delete($tmp) } }
            $p = Get-PackLine
        }
        if ($p.State -eq 'none') { Write-Info "Her sharper skins are not switched on yet. F$how"; return }
        if ($p.State -ne 'on') { throw 'it is read-only or not a plain settings file' }
        Write-Info "Switched on her sharper skins (Pack=1 under [Textures] in $rel)."
    } catch {
        Write-Warn "your settings file could not be changed ($($_.Exception.Message)). F$how"
    }
}

# -Uninstall: takes Playable Eileen out with its own uninstaller (it moves its files into PlayableEileen_Uninstall\removed_<date>
# and puts the game's own files back). A problem is one warning; SH4 Refined's own uninstall goes on.
function Invoke-EileenUninstall {
    Write-Info 'Removing Playable Eileen with its own uninstaller ...'
    try {
        $r = Invoke-EileenScript (Get-GamePath $EileenUninstRel) @() ''
        if ($r.Code -ne 0 -or $null -ne (Get-GameEileen)) { throw 'its uninstaller stopped; see its lines above' }
        if (@($r.Lines | Where-Object { $_ -like 'MISSING*' }).Count) { Write-Warn 'Playable Eileen is removed, but not every file of the game could be put back (see its lines above): let GOG Galaxy repair the game.' }
        else { Write-Info 'Playable Eileen is removed.' }
        try { if (Test-OwnFile $FirstStartRel) { Remove-ToRecycleBin (Get-GamePath $FirstStartRel) } } catch { }   # v4.0: the wish of the first installation goes with her: it must not decide when she is added again
    } catch {
        Write-Warn "Playable Eileen could not be removed ($($_.Exception.Message)). Try PlayableEileen_Uninstall\Uninstall_PlayableEileen.bat in the game folder."
        $script:EileenState = 'stays'
        Send-Window @('fact', 'eileen', 'stays')
    }
}

# v3.123: -Uninstall -OnlyEileen: her own uninstaller and nothing else.
function Invoke-UninstallEileenOnly {
    if ($null -eq (Get-GameEileen)) { throw 'Playable Eileen is not in this game folder. Nothing changed.' }
    if (-not [System.IO.File]::Exists((Get-GamePath $EileenUninstRel))) { throw "Playable Eileen's own uninstaller is missing ($EileenUninstRel). Nothing changed." }
    if (-not $PSCmdlet.ShouldProcess($script:Game, 'uninstall Playable Eileen')) { Write-Info 'WhatIf: nothing changed.'; return }
    $ConfirmPreference = 'None'
    Invoke-EileenUninstall
}

# ---- the download (switched off while $EileenRepo is empty: then nothing below asks, says or fetches anything)

function Test-HttpsUrl([string]$Url) {
    $u = $null
    return ([Uri]::TryCreate($Url, [UriKind]::Absolute, [ref]$u) -and $u.Scheme -eq 'https')
}

# v3.112: the download of Playable Eileen comes from GitHub's own addresses or not at all, also after a redirect.
function Test-GitHubUrl([string]$Url) {
    return ((Test-HttpsUrl $Url) -and ([Uri]$Url).IsDefaultPort -and
            ([Uri]$Url).Host -match '^(api\.github\.com|github\.com|[a-z0-9-]+\.githubusercontent\.com)$')
}

# GET over https into a file, every redirect checked. With -TestEileenFrom the last part of the address is a file in that folder.
function Save-EileenUrl([string]$Url, [string]$File, [long]$MaxBytes) {
    if (-not (Test-HttpsUrl $Url)) { throw 'an address that is not https' }
    if (-not (Test-GitHubUrl $Url)) { throw 'an address that is not on GitHub' }
    if ($TestEileenFrom) {
        $src = Join-Path $TestEileenFrom ([Uri]$Url).Segments[-1]
        if (-not [System.IO.File]::Exists($src)) { throw 'not found' }
        [System.IO.File]::Copy($src, $File, $false)
        return
    }
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.SecurityProtocolType]::Tls12
    $resp = $null
    try {
        for ($hop = 0; ; $hop++) {
            $req = [System.Net.HttpWebRequest]::Create($Url)
            $req.UserAgent = 'SH4Refined-Installer'
            $req.Timeout = 30000
            $req.ReadWriteTimeout = 30000
            $req.AllowAutoRedirect = $false
            $resp = $req.GetResponse()
            $code = [int]$resp.StatusCode
            if ($code -lt 300 -or $code -ge 400) { break }
            $Url = (New-Object Uri((New-Object Uri($Url)), [string]$resp.Headers['Location'])).AbsoluteUri
            $resp.Close(); $resp = $null
            if ($hop -ge 5 -or -not (Test-GitHubUrl $Url)) { throw 'an address that is not allowed' }
        }
        $len = $resp.ContentLength
        $in = $resp.GetResponseStream()
        $out = [System.IO.File]::Open($File, 'CreateNew', 'Write', 'None')
        try {
            $buf = New-Object byte[] 262144
            $sum = 0L
            while (($k = $in.Read($buf, 0, $buf.Length)) -gt 0) {
                $sum += $k
                if ($sum -gt $MaxBytes) { throw 'more than was announced' }
                $out.Write($buf, 0, $k)
                if ($len -gt 0) { Show-Bar 'downloading Playable Eileen' $sum $len }
            }
        } finally { $out.Dispose() }
        if ($len -ge 0 -and $sum -ne $len) { throw 'the download ended early' }
    } finally { Hide-Bar; if ($resp) { $resp.Close() } }
}

# No package beside the installer: offers the newest release of $EileenRepo (size shown, asked, checked against the release's
# own SHA256SUMS.txt). Returns the checked package or $null.
function Request-EileenDownload {
    if (-not $EileenRepo -and -not $TestEileenFrom) {
        if ($WithEileen) { Write-Info 'No Playable Eileen package lies beside this installer: only SH4 Refined is installed.' }
        return $null
    }
    if ($Update) { return $null }                                    # an update takes it only from a package beside the installer
    if (-not $WithEileen -and -not $TestYes -and (Test-NoConsole)) { return $null }     # nobody to ask: nothing is fetched
    $asked = [bool]$WithEileen                                      # false = the player has not said yet that they want it
    try {
        $work = New-EileenWork
        $json = [System.IO.Path]::Combine($work, 'latest.json')
        Save-EileenUrl "https://api.github.com/repos/$EileenRepo/releases/latest" $json 4MB
        $rel = [System.IO.File]::ReadAllText($json, [System.Text.Encoding]::UTF8) | ConvertFrom-Json
        $zip = @($rel.assets | Where-Object { $_.name -match '^Playable-Eileen-v\d+\.\d+\.\d+\.zip$' })
        $sum = @($rel.assets | Where-Object { $_.name -eq 'SHA256SUMS.txt' })
        if ($zip.Count -ne 1 -or $sum.Count -ne 1) { throw 'its newest release is not complete' }
        foreach ($a in $zip[0], $sum[0]) {                           # v3.112: files of that repository's releases only
            if (-not ([string]$a.browser_download_url).StartsWith("https://github.com/$EileenRepo/releases/download/", [System.StringComparison]::OrdinalIgnoreCase)) { throw 'its newest release names an address that is not its own' }
        }
        $v = [version]([regex]::Match($zip[0].name, '\d+\.\d+\.\d+').Value)
        $size = [long]$zip[0].size
        if ($size -lt 1 -or $size -gt 1GB) { throw 'its newest release has a size that cannot be right' }
        $have = Get-GameEileen
        if ($null -ne $have -and $v -le $have) { Remove-EileenWork; return $null }
        $q = "Playable Eileen v$v can be downloaded ($(Get-SizeText $size))."
        if ($WithEileen) { Write-Info "$q It is downloaded and installed too." }
        elseif (-not (Read-YesNo "$q Download and install it too?")) { Remove-EileenWork; return $null }
        $asked = $true
        $file = [System.IO.Path]::Combine($work, $zip[0].name)
        Save-EileenUrl $sum[0].browser_download_url ([System.IO.Path]::Combine($work, 'SHA256SUMS.txt')) 1MB
        Save-EileenUrl $zip[0].browser_download_url $file $size
        $e = New-EileenItem $file $true $v
        $e.MustSum = $true
        $e = Confirm-Eileen $e
        if ($null -eq $e) { Remove-EileenWork }
        return $e
    } catch {
        Remove-EileenWork
        if (-not $asked) {                                           # v3.112: no connection and nobody asked for it: one quiet line
            Write-Info "Playable Eileen (optional, a separate mod) could not be looked up now. Its page: https://github.com/$EileenRepo"
            return $null
        }
        $script:EileenState = 'failed'
        Write-Warn "Playable Eileen could not be downloaded ($($_.Exception.Message)). SH4 Refined is installed as usual."
        return $null
    }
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
        $langs = @(Get-LangUntouched)                # v4.3.0: these go with SH4 Refined, without a question
        foreach ($f in @(Get-FilesNoLinks $c)) { if (-not (Test-LangFile $f $langs)) { $found[$ownContent] += , @($f, $c) } }
    }
    foreach ($rel in $DumpRels) {
        $d = Get-GamePath $rel
        if ([System.IO.Directory]::Exists($d)) {
            foreach ($f in @(Get-FilesNoLinks $d)) { $found[$dumps] += , @($f, $d) }
        }
    }
    foreach ($rel in $DiagRels) {        # v3.68 MERGE: walked the same way (a junction in it is left out with a warning); v3.76: old + new place
        $dg = Get-GamePath $rel
        if ([System.IO.Directory]::Exists($dg)) {
            foreach ($f in @(Get-FilesNoLinks $dg)) { $found[$diag] += , @($f, $dg) }
        }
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
        # v3.76: the dumps and diag now live inside logs\ and are asked with their own question (not twice)
        $sub = @($DumpRels + $DiagRels | ForEach-Object { (Get-GamePath $_).TrimEnd('\') + '\' })
        foreach ($f in @(Get-FilesNoLinks $logDir)) {
            $in = $false
            foreach ($s in $sub) { if ($f.StartsWith($s, [System.StringComparison]::OrdinalIgnoreCase)) { $in = $true } }
            if (-not $in) { $found['the logs'] += , @($f, $logDir) }
        }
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
    $ours = @($rows | Where-Object { $_.status -eq 'ours' })
    $bn = 0; $bt = $ours.Count
    foreach ($r in $ours) {
        Show-Bar 'checking the installed files' $bn $bt; $bn++
        $cur = Get-Md5 (Get-GamePath $r.path)
        $leaf = [System.IO.Path]::GetFileName($r.path)
        $match = ($cur -ne '' -and ($cur -eq $r.md5.ToUpperInvariant() -or
                  ($KeepIfPresent -contains $leaf -and (Test-KnownMd5 $r.path $cur))))
        if ($cur -eq '') { continue }
        if ($match -and -not (Test-Protected $r.path)) { [void]$remove.Add($r) } else { [void]$keep.Add($r) }
    }
    Hide-Bar
    $restore = @($rows | Where-Object { $_.status -eq 'replaced' })
    $found = @($rows | Where-Object { $_.status -eq 'kept' -and [System.IO.File]::Exists((Get-GamePath $_.path)) })
    Write-Info "Game folder: $script:Game"
    Write-Info ("Uninstall: {0} file(s) to the Recycle Bin, {1} file(s) to put back from {2}\." -f $remove.Count, $restore.Count, (Get-OwnRel 'original'))
    $wide = @($remove | Where-Object { $_.path -like 'SH4Refined\widescreen\*' -or $_.path -like 'SH4Refined\data\widescreen\*' -or $_.path -like 'SH4Refined\data\hdpics\*' })
    foreach ($wg in @($wide | Group-Object { [System.IO.Path]::GetDirectoryName($_.path) })) { Write-Info ("  recycle  {0}\ ({1} picture file(s))" -f $wg.Name, $wg.Count) }
    foreach ($r in $remove) { if ($r.path -notlike 'SH4Refined\widescreen\*' -and $r.path -notlike 'SH4Refined\data\widescreen\*' -and $r.path -notlike 'SH4Refined\data\hdpics\*') { Write-Info "  recycle  $($r.path)" } }
    foreach ($r in $restore) { Write-Info "  restore  $($r.path) (from SH4Refined\$($r.backup))" }
    foreach ($r in $found) { Write-Info "  keep     $($r.path) (it was there before SH4 Refined was installed: yours, left as it is)" }
    foreach ($r in $keep) { Write-Info "  KEEP     $($r.path) (changed since the install or not SH4 Refined's: left as it is)" }
    $langs = @(Get-LangUntouched)                    # v4.3.0: the menu languages nobody changed
    if ($langs.Count) { Write-Info "  recycle  the menu languages in $CustomRel\: $($langs -join ', ')" }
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
    # v3.76 layout 2: the mod's own state in data\ (not player content): recycled without a question
    $ownState = @('SH4Refined\data\SH4Refined.muted', 'SH4Refined\data\presets_undo.ini' | Where-Object { Test-OwnFile $_ })
    foreach ($s in $ownState) { Write-Info "  recycle  $s (the mod's own state)" }
    # v3.102: Playable Eileen in the game: it can stay (it runs without SH4 Refined) or go first, by its own uninstaller
    $peIn = Get-GameEileen
    $peOut = ($null -ne $peIn -and [System.IO.File]::Exists((Get-GamePath $EileenUninstRel)))
    if ($null -ne $peIn) {
        if ($peOut -and $WithEileen) { Write-Info '  remove   Playable Eileen, with its own uninstaller' }
        elseif ($peOut -and -not $NoEileen) { Write-Info '  ask      Playable Eileen (it stays unless you answer yes)' }
        else { $peOut = $false; Write-Info '  keep     Playable Eileen' }
    }
    if (-not $PSCmdlet.ShouldProcess($script:Game, 'uninstall SH4 Refined')) { Write-Info 'WhatIf: nothing changed.'; return }
    $ConfirmPreference = 'None'
    if ($peOut -and ($WithEileen -or (Read-YesNo 'Remove Playable Eileen too?'))) { Invoke-EileenUninstall }
    $dirs = @{}
    foreach ($s in $ownState) {
        try { Remove-ToRecycleBin (Get-GamePath $s); $dirs['SH4Refined\data'] = $true }
        catch { Write-Warn "could not remove ${s}: $($_.Exception.Message)" }
    }
    $bn = 0; $bt = @($remove).Count
    foreach ($r in $remove) {
        Show-Bar 'removing the files' $bn $bt; $bn++
        try {
            Remove-ToRecycleBin (Get-GamePath $r.path)
            $dd = [System.IO.Path]::GetDirectoryName($r.path)
            while ($dd) { $dirs[$dd] = $true; $dd = [System.IO.Path]::GetDirectoryName($dd) }     # every folder up to the game folder, when empty
        }
        catch { Write-Warn "could not remove $($r.path): $($_.Exception.Message)"; [void]$keep.Add($r) }
    }
    Hide-Bar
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
        if (Read-YesNo ("Remove {0} ({1} file(s)) to the Recycle Bin?" -f $k, $user[$k].Count) "own:$k") {
            foreach ($e in $user[$k]) {
                try { Remove-ToRecycleBin $e[0] $e[1] } catch { Write-Warn "could not remove $($e[0]): $($_.Exception.Message)" }
            }
        } else { Write-Info "  kept $k" }
    }
    Invoke-LangUninstall $langs
    Remove-EmptyDirs @($dirs.Keys | Where-Object { $_ })
    if ($trKeys.Count) { Invoke-ToolsUninstall $trec }
    $left = @($keep)
    $mf = Get-OwnPath 'manifest'
    if ($left.Count -eq 0) { Remove-ToRecycleBin $mf } else {
        $text = "# SH4 Refined install manifest: the rows left after an uninstall (files changed since the install).`r`n" +
                (($left | ConvertTo-Csv -NoTypeInformation) -join "`r`n") + "`r`n"
        [System.IO.File]::WriteAllText($mf, $text, [System.Text.Encoding]::ASCII)
    }
    try { if (Test-OwnFile 'SH4Refined\data\install\layout.txt') { Remove-ToRecycleBin (Get-GamePath "$OwnDirName\data\install\layout.txt") } } catch { }   # F3b: the report of the moves goes with the install
    try { if (Test-OwnFile $FirstStartRel) { Remove-ToRecycleBin (Get-GamePath $FirstStartRel) } } catch { }                                    # v4.0
    Remove-EmptyDirs @('SH4Refined\data\install', 'SH4Refined\data', $ToolsHomeNewRel)     # layout 2: nothing of the install is left behind
    Show-SaveWarning
    Write-Info ('SH4 Refined is uninstalled. Backups stay in ' + (Get-OwnRel 'original') + '\ (yours to keep or delete).')
    if ($script:EileenState -eq 'stays') { Write-Info 'Playable Eileen is STILL in the game (see the warning above).' }
}

# v3.76 (I7): the package's version (payload.manifest.csv "# version=").
function Get-PackageVersion {
    $mf = [System.IO.Path]::Combine($script:PkgDir, 'payload.manifest.csv')
    $csv = Read-CommentedCsv $mf
    if ($csv.Meta.ContainsKey('version')) { return [string]$csv.Meta['version'] }
    return '?'
}

# v3.76 (I7): the version SH4 Refined is installed with: the highest version among the manifest's "ours" rows ('' = unknown).
function Get-InstalledVersion($Rows) {
    $best = $null; $bestText = ''
    foreach ($r in $Rows) {
        if ($r.status -ne 'ours' -or -not $r.version) { continue }
        $v = $null
        if ([version]::TryParse([string]$r.version, [ref]$v) -and ($null -eq $best -or $v -gt $best)) { $best = $v; $bestText = [string]$r.version }
    }
    return $bestText
}

# v3.76 (I7): SH4 Refined is installed already and no mode was asked for: a small menu. Returns 'cancel' or 'go' (the
# chosen mode is then set: -Update, -Uninstall or -WhatIf, and the existing code runs). No menu with no console
# (-NonInteractive, redirected input): today's behaviour.
function Invoke-RunAgainMenu {
    if ($Update.IsPresent -or $Uninstall.IsPresent -or $ToolsOnly.IsPresent -or $WhatIfPreference) { return 'go' }
    if ($WindowDir -or (-not $TestMenu -and (Test-NoConsole))) { return 'go' }     # v3.123: the setup window has its own page for it
    $rows = @()
    try { $rows = @(Read-InstallManifest) } catch { return 'go' }                 # a bad manifest: the normal code reports it
    if ($rows.Count -eq 0) { return 'go' }
    $pkg = Get-PackageVersion
    $inst = Get-InstalledVersion $rows
    $cmp = 1                                                                     # package newer (or a version we cannot compare)
    $pv = $null; $iv = $null
    if ([version]::TryParse($pkg, [ref]$pv) -and [version]::TryParse($inst, [ref]$iv)) { $cmp = $pv.CompareTo($iv) }
    $instText = $inst; if (-not $instText) { $instText = 'an unknown version' } else { $instText = "v$inst" }
    Write-Info "SH4 Refined ($instText) is already installed in $script:Game. This package is v$pkg."
    $offer = @{}
    $parts = @()
    if ($cmp -gt 0) { $offer['1'] = 'update'; $parts += "[1] Update to v$pkg" }
    if ($cmp -eq 0) { $offer['1'] = 'update'; $parts += "[1] Update to v$pkg"; $offer['2'] = 'update'; $parts += "[2] Repair (reinstall v$inst)" }
    if ($cmp -lt 0) { Write-Info "This package (v$pkg) is OLDER than the installed SH4 Refined ($instText): no downgrade is offered." }
    $offer['3'] = 'uninstall'; $parts += '[3] Uninstall'
    $offer['4'] = 'check'; $parts += '[4] Check only'
    Write-Info (($parts -join '  ') + '  [Enter] Cancel')
    if ($TestMenu) { $a = [string]$TestMenu }
    else { try { $a = Read-Host 'Your choice' } catch { $a = '' } }
    $a = ([string]$a).Trim()
    if (-not $offer.ContainsKey($a)) { Write-Info 'Cancelled: nothing changed.'; return 'cancel' }
    switch ($offer[$a]) {
        'update'    { $script:Update = [System.Management.Automation.SwitchParameter]::Present }
        'uninstall' { $script:Uninstall = [System.Management.Automation.SwitchParameter]::Present }
        'check'     { $script:WhatIfPreference = $true }
    }
    return 'go'
}

# ---------------------------------------------------------------------------------------------------------------
# v3.123: -Describe (reads only; no file is made in the game folder, nothing is fetched)
# ---------------------------------------------------------------------------------------------------------------

# May this run write into the folder, by the folder's own access list? No test file is made here; Assert-Writable makes the
# real test before an installation. An access list that cannot be read counts as "yes": the real test then decides.
function Test-WritableByRights([string]$Dir) {
    if ($TestNotWritable) { return $false }
    try {
        $me = [System.Security.Principal.WindowsIdentity]::GetCurrent()
        $sids = @{ $me.User.Value = $true }
        foreach ($g in $me.Groups) { $sids[$g.Value] = $true }
        $need = 6                                                    # make files (2) and make folders (4)
        $yes = 0; $no = 0
        $acl = (New-Object System.IO.DirectoryInfo($Dir)).GetAccessControl([System.Security.AccessControl.AccessControlSections]::Access)
        foreach ($r in $acl.GetAccessRules($true, $true, [System.Security.Principal.SecurityIdentifier])) {
            if (($r.PropagationFlags -band [System.Security.AccessControl.PropagationFlags]::InheritOnly) -or -not $sids.ContainsKey($r.IdentityReference.Value)) { continue }
            $m = [long]$r.FileSystemRights
            if ($m -band 0x50000000L) { $m = $m -bor $need }         # "generic all" / "generic write"
            if ($r.AccessControlType -eq 'Deny') { $no = $no -bor ($m -band $need) } else { $yes = $yes -bor ($m -band $need) }
        }
        return (($yes -band (-bnot $no)) -band $need) -eq $need
    } catch { return $true }
}

# What a package offers: sizes from its lists (the files themselves are checked when it is installed).
function Get-PackageDescription {
    $d = [ordered]@{ version = '?'; problem = ''; refinedBytes = 0L; rendererBytes = 0L; toolsBytes = 0L; tools = @(); rows = @{} }
    if (-not [System.IO.File]::Exists([System.IO.Path]::Combine($script:PkgDir, 'payload.manifest.csv'))) { $d.problem = 'The files of SH4 Refined are not beside the installer. Unpack the whole zip first (right-click it, choose Extract All).'; return $d }
    $csv = Read-CommentedCsv ([System.IO.Path]::Combine($script:PkgDir, 'payload.manifest.csv'))
    if ($csv.Meta.ContainsKey('version')) { $d.version = [string]$csv.Meta['version'] }
    foreach ($r in $csv.Rows) {
        if ($r.role -eq 'renderer') { $d.rendererBytes += [long]$r.size } else { $d.refinedBytes += [long]$r.size }
        $d.rows[([string]$r.path).ToLowerInvariant()] = ([string]$r.md5).ToUpperInvariant()
    }
    $mf = [System.IO.Path]::Combine($script:PkgDir, $ToolsManifestName)
    if ([System.IO.File]::Exists($mf)) {
        $csv = Read-CommentedCsv $mf
        $seen = @{}
        foreach ($r in $csv.Rows) { $d.toolsBytes += [long]$r.size; $seen[([string]$r.tool).ToLowerInvariant()] = $true }
        foreach ($k in $ToolDefs.Keys) {
            if ($seen.ContainsKey($k)) { $d.tools += [ordered]@{ key = $k; name = $ToolDefs[$k].Name; version = [string]$csv.Meta["${k}_version"] } }
        }
    }
    return $d
}

# One game folder.
function Get-GameDescription([string]$Dir, $Pkg) {
    $g = [ordered]@{ path = $Dir; ok = $false; why = ''; running = ''; writable = $true; needsAdmin = $false; freeMB = -1; needMB = $MinFreeMB
                     installed = $false; version = ''; compare = 1; manifestProblem = ''; renderer = $false; foreign = @(); tools = @(); toolsRecorded = $false
                     eileen = ''; eileenHalf = $false; eileenCut = $false; eileenOut = $false; own = @() }
    try { $script:Game = [System.IO.Path]::GetFullPath($Dir); $g.path = $script:Game; Assert-GameFolder; $g.ok = $true } catch { $g.why = $_.Exception.Message; return $g }
    try { Assert-GameClosed } catch { $g.running = $_.Exception.Message }
    $own = Get-GamePath $OwnDirName
    $g.writable = ((Test-WritableByRights $script:Game) -and (-not [System.IO.Directory]::Exists($own) -or (Test-WritableByRights $own)))
    $g.needsAdmin = (-not $g.writable -and -not (Test-Elevated))
    $root = [System.IO.Path]::GetPathRoot($script:Game)
    if ($root -match '^[A-Za-z]:\\$') { $g.freeMB = [long][math]::Floor((New-Object System.IO.DriveInfo($root)).AvailableFreeSpace / 1MB) }
    $g.needMB = $MinFreeMB + [long][Math]::Ceiling(2 * $Pkg.toolsBytes / 1MB)
    $rows = @()
    try { $rows = @(Read-InstallManifest) } catch { $g.manifestProblem = $_.Exception.Message }
    if ($rows.Count) {
        $g.installed = $true
        $g.version = Get-InstalledVersion $rows
        $pv = $null; $iv = $null
        if ([version]::TryParse($Pkg.version, [ref]$pv) -and [version]::TryParse($g.version, [ref]$iv)) { $g.compare = [math]::Sign($pv.CompareTo($iv)) }
    }
    foreach ($f in 'winmm.dll', 'd3d9.dll') {
        $md5 = Get-Md5 (Get-GamePath $f)
        if (-not $md5) { continue }
        $ours = ((Test-KnownMd5 $f $md5) -or $Pkg.rows[$f] -eq $md5 -or @($rows | Where-Object { $_.path -eq $f -and $_.status -eq 'ours' -and $_.md5 -eq $md5 }).Count -gt 0)
        if (-not $ours) { $g.foreign += $f }
    }
    $g.renderer = ($g.foreign -notcontains 'd3d9.dll' -and @($rows | Where-Object { $_.path -eq 'd3d9.dll' -and $_.status -eq 'ours' }).Count -gt 0)      # chosen once; also when the file is gone
    foreach ($k in $ToolDefs.Keys) {
        $i = Get-InstalledToolVersion $ToolDefs[$k]
        if ($i.State -ne 'none') { $g.tools += [ordered]@{ key = $k; name = $ToolDefs[$k].Name; version = $(if ($i.Ver) { $i.Ver -join '.' } else { '' }) } }
    }
    $rec = @()
    try { $rec = @(Read-ToolsRecord -ForUninstall); $g.toolsRecorded = ($rec.Count -gt 0) } catch { }
    $e = Get-GameEileen
    if ($null -ne $e) { $g.eileen = $(if ($e -eq [version]'0.0.0') { 'an older version' } else { [string]$e }) }
    $g.eileenHalf = Test-EileenHalf
    $g.eileenCut = [System.IO.File]::Exists((Get-GamePath $EileenJournalRel))
    $g.eileenOut = [System.IO.File]::Exists((Get-GamePath $EileenUninstRel))
    if ($g.installed) {                                              # the player's own files an uninstall asks about, with the questions' keys
        $u = Get-UserFiles
        foreach ($k in $u.Keys) { if ($u[$k].Count) { $g.own += [ordered]@{ key = "own:$k"; name = [string]$k; count = $u[$k].Count } } }
        foreach ($k in @($rec | ForEach-Object { ([string]$_.tool).ToLowerInvariant() } | Sort-Object -Unique)) {
            foreach ($ud in $ToolDefs[$k].UserPaths) {
                $p = [System.IO.Path]::Combine((Get-ToolDir $ToolDefs[$k]), $ud)
                if ([System.IO.Directory]::Exists($p)) { $g.own += [ordered]@{ key = "data:$k\$ud"; name = "$($ToolDefs[$k].Name): your data"; count = @(Get-FilesNoLinks $p).Count } }
                elseif ([System.IO.File]::Exists($p)) { $g.own += [ordered]@{ key = "data:$k\$ud"; name = "$($ToolDefs[$k].Name): $ud"; count = 1 } }
            }
        }
    }
    return $g
}

# -Describe <file>. -GameDir given: that folder only; else every folder found, the one text mode would take first.
function Write-Description {
    $d = [ordered]@{ format = 1; error = ''; elevated = (Test-Elevated); package = $null; eileen = $null; games = @() }
    try {
        $pkg = Get-PackageDescription
        $script:PkgVersion = $pkg.version
        Read-KnownMd5
        $dirs = @()
        if ($GameDir) { $dirs = @(Find-GameDir) }
        else {
            if (-not $TestSearchRoots) { $dirs += @(Get-RegistryGameDirs) + @($GogDefaultDir) }
            $dirs = @(@($dirs | Where-Object { [System.IO.File]::Exists([System.IO.Path]::Combine($_, $ExeName)) }) + @(Find-GameDirsOnDisk))
        }
        $seen = @{}
        foreach ($x in $dirs) {
            $k = $x.TrimEnd('\').ToLowerInvariant()
            if ($seen.ContainsKey($k)) { continue }
            $seen[$k] = $true
            $d.games += (Get-GameDescription $x $pkg)
        }
        $pkg.Remove('rows')
        $d.package = $pkg
        $e = Find-EileenPackage
        if ($null -ne $e) {
            try { Read-EileenPackage $e } catch { } finally { Close-EileenPackage $e }
            $d.eileen = [ordered]@{ from = $(if ($e.Bundled) { 'package' } else { 'beside' }); version = [string]$e.Version; bytes = [long]$e.Size; path = $e.Path }
        } elseif ($EileenRepo) { $d.eileen = [ordered]@{ from = 'download'; version = ''; bytes = 0; path = '' } }
        else { $d.eileen = [ordered]@{ from = 'none'; version = ''; bytes = 0; path = '' } }
    } catch { $d.error = $_.Exception.Message }
    [System.IO.File]::WriteAllText($Describe, ($d | ConvertTo-Json -Depth 8), (New-Object System.Text.UTF8Encoding($false)))
}

# v3.76 (I5): the restarted-as-administrator copy waits for a key at the end, so its window can be read.
function Wait-ChildKey {
    if ($WindowDir -or -not $ElevatedChild -or (Test-NoConsole)) { return }
    Write-Host 'Press any key to close.'
    try { [void][Console]::ReadKey($true) } catch { }
}

# ---------------------------------------------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------------------------------------------
try {
    if ($WindowDir) { Assert-WindowDir }
    if ($Describe) { Write-Description; exit 0 }
    if ($OnlyEileen -and -not $Uninstall) { throw '-OnlyEileen goes with -Uninstall. Nothing changed.' }
    if ($TestYes -and -not $TestExeMd5) { throw '-TestYes is for the tests only (with -TestExeMd5). Nothing changed.' }
    if ($NoTools -and $ToolsOnly) { throw '-NoTools and -ToolsOnly together do nothing. Nothing changed.' }
    if ($WithEileen -and $NoEileen) { throw '-WithEileen and -NoEileen contradict each other: give one of them. Nothing changed.' }
    if ($TestEileenFrom -and -not $TestExeMd5) { throw '-TestEileenFrom is for the tests only (with -TestExeMd5). Nothing changed.' }
    # v3.76: the copy of this installer kept in SH4Refined\ (beside install.manifest.csv, no package beside it) only uninstalls
    # F3a: the copy sits in SH4Refined\ (old places) or in SH4Refined\data\install\ (layout 2, three levels below the game folder)
    $keptDepth = 0
    $keptUp = $PSScriptRoot
    if ((Split-Path -Leaf $keptUp) -eq 'install' -and (Split-Path -Leaf (Split-Path -Parent $keptUp)) -eq 'data' -and
        (Split-Path -Leaf (Split-Path -Parent (Split-Path -Parent $keptUp))) -eq $OwnDirName) { $keptDepth = 3 }
    elseif ((Split-Path -Leaf $keptUp) -eq $OwnDirName) { $keptDepth = 1 }
    $kept = ($keptDepth -gt 0 -and
             -not [System.IO.File]::Exists([System.IO.Path]::Combine($PSScriptRoot, 'payload.manifest.csv')) -and
             [System.IO.File]::Exists([System.IO.Path]::Combine($PSScriptRoot, 'install.manifest.csv')))
    if ($kept) {
        if (-not $Uninstall) { throw 'This copy of the installer only uninstalls (run it with -Uninstall). To install or update, unpack the SH4 Refined zip and run its Install SH4 Refined.cmd. Nothing changed.' }
        if (-not $GameDir) { $g0 = $PSScriptRoot; for ($i = 0; $i -lt $keptDepth; $i++) { $g0 = Split-Path -Parent $g0 }; $GameDir = $g0 }
    } else {
        Assert-PackageBeside                     # v3.76: run from inside the zip: exit 3
        Unblock-PackageFiles                     # v3.76: the "downloaded from the Internet" mark; nothing under -WhatIf
    }
    if ($TestPick -and -not $TestExeMd5) { throw '-TestPick is for the tests only (with -TestExeMd5). Nothing changed.' }
    if ($TestMenu -and -not $TestExeMd5) { throw '-TestMenu is for the tests only (with -TestExeMd5). Nothing changed.' }
    $script:Game = [System.IO.Path]::GetFullPath((Find-GameDir))
    Assert-GameFolder
    Assert-GameClosed
    if ((Invoke-RunAgainMenu) -eq 'cancel') { Wait-ChildKey; exit 0 }    # v3.76 (I7)
    if (-not $Uninstall) { Test-VcRuntime }      # v3.72: warning only
    Assert-Writable                              # a delete-on-close test file; skipped under -WhatIf (nothing created)
    if ($Uninstall -and $OnlyEileen) {
        Invoke-UninstallEileenOnly
    } elseif ($Uninstall) {
        Invoke-Uninstall
    } else {
        Assert-FreeSpace
        try { Invoke-Install } finally { Remove-EileenWork }     # v3.102: the folder for its package, also after an error
    }
    if ($script:Warnings.Count) {
        Write-Host ''
        Write-Host ("{0} warning(s):" -f $script:Warnings.Count) -ForegroundColor Yellow
        foreach ($w in $script:Warnings) { Write-Host "  $w" -ForegroundColor Yellow }
    }
    if ($script:Installed) { Show-InstallEnd }   # v3.76 (I8)
    Send-WindowEnd 0 ''
    Wait-ChildKey
    exit 0
} catch {
    Write-Host ("ERROR: " + $_.Exception.Message) -ForegroundColor Red
    Send-WindowEnd 1 $_.Exception.Message
    Wait-ChildKey
    exit 1
}
