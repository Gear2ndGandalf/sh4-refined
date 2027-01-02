<#
.SYNOPSIS
    SH4 Refined updater (spec U1): checks for a newer release, downloads it, verifies it and runs its installer.
.DESCRIPTION
    -Check (default): prints "installed vA, newest vB" and the first 20 lines of the release notes.
        Exit 0 = up to date (or ahead), 10 = update available, 2 = could not check, 3 = not installed here.
    -Update: Check; when newer: downloads the release zip and SHA256SUMS.txt, verifies the zip, refuses a zip entry that
        would leave the work folder, unpacks it and runs THAT package's Install-SH4Refined.ps1 -GameDir <dir> -Update.
        Returns the installer's exit code. 4 = the download failed verification, 5 = the game or a tool is running.
    -Repair: checks every "ours" row of SH4Refined\install.manifest.csv against the file's md5; when one differs, fetches
        the SAME version's zip and runs its installer with -Update.
    v4.9.0 PARTS: a release may hold parts.json (Base, Tools, HD Textures, Playable Eileen, each with its version). Then each part
        that is in the game is looked at and only those are updated; a part that is not in the game is never added.
        -Parts base,tools,hdtex,eileen chooses. -Repair looks at the files of the Tools and of HD Textures too. Releases without
        parts.json (4.8.0 and older) work as before. When the release of the installed version is gone, -Repair says so
        and offers the newest one (without a keyboard: exit 10).
    -WhatIf (with any mode): prints what would be downloaded and run; changes nothing.
    Network: plain GET requests, User-Agent SH4Refined-Updater, no other header, no query string, nothing about the
    player or the PC. The work folder (default SH4Refined\logs\update-work) is removed at the end, also on failure.
    The game is never started. Every run appends to SH4Refined\logs\update-<yyyy-MM-dd>.txt.
#>
[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [string]$GameDir,
    [switch]$Check,
    [switch]$Update,
    [switch]$Repair,
    [string]$Work,
    [string[]]$Parts,
    [Parameter(DontShow = $true)][string]$Source = 'https://api.github.com/repos/Gear2ndGandalf/sh4-refined',
    # TEST ONLY (hidden): the process name looked for instead of 'SILENT HILL 4', and the tool ports probed.
    [Parameter(DontShow = $true)][string]$TestRunningName,
    [Parameter(DontShow = $true)][int[]]$TestPorts,
    # v4.9.0, for the installer and its window: an installer that knows the parts, a file for what was found (JSON), the
    # window's folder (see Install-SH4Refined.ps1, Send-Window), Playable Eileen's repository.
    [Parameter(DontShow = $true)][string]$Engine,
    [Parameter(DontShow = $true)][string]$Report,
    [Parameter(DontShow = $true)][string]$WindowDir,
    [Parameter(DontShow = $true)][string]$EileenSource,
    # TEST ONLY: more arguments for the installer, between | ; only with a -Source on this PC
    [Parameter(DontShow = $true)][string]$TestArgs
)
$ErrorActionPreference = 'Stop'
$ExeName = 'SILENT HILL 4.exe'
$OwnDirName = 'SH4Refined'
$UserAgent = 'SH4Refined-Updater'
$MaxBytes = 600MB
$GogRegKey = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1141086411'
$GogDefaultDir = 'C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4'
$script:Game = $null
$script:StartDir = $PSScriptRoot      # v3.102.0: the folder the updater was started from
$script:LogFile = $null
$script:ConsoleLines = 0
$script:WhatIfMode = [bool]$WhatIfPreference
$script:Ran = $false                  # v4.9.0: an installer was started (it sends the window's last event)
$script:Problem = ''
$script:NonInteractive = ([bool]$WindowDir -or [Console]::IsInputRedirected -or ([Environment]::GetCommandLineArgs() | Where-Object { $_ -ieq '-NonInteractive' }))

# ---------------------------------------------------------------- output and log
function Write-Log([string]$Text) {
    if ($script:LogFile) {
        try { [System.IO.File]::AppendAllText($script:LogFile, ((Get-Date).ToString('HH:mm:ss') + ' ' + $Text + "`r`n")) } catch { }
    }
}
# v4.9.0: one line for the setup window (as in Install-SH4Refined.ps1); it never makes a file and never throws.
function Send-Window([string[]]$Fields) {
    if (-not $WindowDir) { return }
    try {
        $l = (@($Fields | ForEach-Object { ([string]$_).Replace('\', '\\').Replace("`t", '\t').Replace("`r", '').Replace("`n", '\n') }) -join "`t") + "`n"
        $b = [System.Text.Encoding]::UTF8.GetBytes($l)
        $fs = [System.IO.File]::Open([System.IO.Path]::Combine($WindowDir, 'events.txt'), 'Open', 'Write', 'ReadWrite')
        try { [void]$fs.Seek(0, 'End'); $fs.Write($b, 0, $b.Length) } finally { $fs.Dispose() }
    } catch { }
}
function Test-Stopped { return ([bool]$WindowDir -and ([System.IO.File]::Exists([System.IO.Path]::Combine($WindowDir, 'stop.txt')) -or -not [System.IO.File]::Exists([System.IO.Path]::Combine($WindowDir, 'window.open')))) }
# Status line: always to the log, to the console while fewer than 15 lines were shown.
function Say([string]$Text) {
    Write-Log $Text
    Send-Window @('info', $Text)
    if ($script:ConsoleLines -lt 15) { Write-Host $Text; $script:ConsoleLines++ }
}
function Fail([int]$Code, [string]$Msg) { throw "SH4RFAIL|$Code|$Msg" }

# ---------------------------------------------------------------- versions
function ConvertTo-VerParts([string]$V) {
    $m = [regex]::Match(([string]$V).Trim(), '^[vV]?(\d+(?:\.\d+)*)')
    if (-not $m.Success) { throw "not a version: '$V'" }
    return [long[]]($m.Groups[1].Value -split '\.')
}
function Format-Ver([string]$V) { return (ConvertTo-VerParts $V) -join '.' }
function Compare-Ver([string]$A, [string]$B) {
    $x = ConvertTo-VerParts $A; $y = ConvertTo-VerParts $B
    $n = [Math]::Max($x.Count, $y.Count)
    for ($i = 0; $i -lt $n; $i++) {
        $p = 0; if ($i -lt $x.Count) { $p = $x[$i] }
        $q = 0; if ($i -lt $y.Count) { $q = $y[$i] }
        if ($p -lt $q) { return -1 }
        if ($p -gt $q) { return 1 }
    }
    return 0
}

# ---------------------------------------------------------------- game folder
function Find-Game {
    if ($GameDir) {
        if ($GameDir.Contains('"')) { Fail 1 'The -GameDir folder has a " in it (a backslash before the closing quote hides it): leave out the last backslash.' }
        return $GameDir.TrimEnd('\')
    }
    $own = $PSScriptRoot
    if ($own) {
        $up = [System.IO.Path]::GetFullPath([System.IO.Path]::Combine($own, '..\..'))
        if ([System.IO.File]::Exists([System.IO.Path]::Combine($up, $ExeName))) { return $up.TrimEnd('\') }
    }
    $reg = Get-ItemProperty -LiteralPath $GogRegKey -Name 'path' -ErrorAction SilentlyContinue
    if ($reg -and $reg.path -and (Test-Path -LiteralPath (Join-Path $reg.path $ExeName))) { return $reg.path.TrimEnd('\') }
    if (Test-Path -LiteralPath (Join-Path $GogDefaultDir $ExeName)) { return $GogDefaultDir }
    Fail 1 'Silent Hill 4 was not found: give its folder with -GameDir "<folder>".'
}
function Get-GamePath([string]$Rel) { return [System.IO.Path]::Combine($script:Game, $Rel) }

# Reads a commented CSV ('#' lines skipped); returns the rows.
function Read-CommentedCsv([string]$Path) {
    $lines = @([System.IO.File]::ReadAllLines($Path) | Where-Object { $_.Trim() -and -not $_.TrimStart().StartsWith('#') })
    if ($lines.Count -eq 0) { return @() }
    return @($lines | ConvertFrom-Csv)
}

# v3.76 layout 2: the install manifest is in SH4Refined\data\install\; an install made before v3.76.0 has it in SH4Refined\.
function Get-ManifestPath {
    $new = Get-GamePath "$OwnDirName\data\install\install.manifest.csv"
    if ([System.IO.File]::Exists($new)) { return $new }
    return (Get-GamePath "$OwnDirName\install.manifest.csv")
}

# Installed version: the highest version in the manifest's rows, else winmm.dll's file version, else $null.
function Get-InstalledVersion {
    $mf = Get-ManifestPath
    if ([System.IO.File]::Exists($mf)) {
        $best = $null
        foreach ($r in (Read-CommentedCsv $mf)) {
            $v = [string]$r.version
            if (-not $v -or $v -notmatch '^[vV]?\d+(\.\d+)*$') { continue }
            if ($null -eq $best -or (Compare-Ver $v $best) -gt 0) { $best = $v }
        }
        if ($best) { return (Format-Ver $best) }
    }
    $dll = Get-GamePath 'winmm.dll'
    if ([System.IO.File]::Exists($dll)) {
        $fv = [System.Diagnostics.FileVersionInfo]::GetVersionInfo($dll)
        $s = $fv.FileVersion
        if (-not $s) { $s = '{0}.{1}.{2}' -f $fv.FileMajorPart, $fv.FileMinorPart, $fv.FileBuildPart }
        $m = [regex]::Match([string]$s, '^\s*(\d+(?:\.\d+)*)')
        if ($m.Success -and $m.Groups[1].Value -ne '0.0.0') { return (Format-Ver $m.Groups[1].Value) }
    }
    return $null
}

# ---------------------------------------------------------------- game / tool running
function Assert-NothingRunning {
    $name = 'SILENT HILL 4'; if ($TestRunningName) { $name = $TestRunningName }
    $here = @(Get-Process -Name $name -ErrorAction SilentlyContinue | Where-Object {
        $p = ''; try { $p = [string]$_.Path } catch { }                # v4.9.0: as the installer does: a game from another folder is not in the way
        $TestRunningName -or -not $p -or $p -ieq (Get-GamePath $ExeName)
    })
    if ($here.Count -gt 0) {
        Fail 5 'Silent Hill 4 is running: close it first. Nothing changed.'
    }
    $ports = @(8790..8810) + @(8310..8329)
    if ($TestPorts) { $ports = $TestPorts }
    foreach ($p in $ports) {
        $c = New-Object System.Net.Sockets.TcpClient
        try {
            $ar = $c.BeginConnect('127.0.0.1', [int]$p, $null, $null)
            if ($ar.AsyncWaitHandle.WaitOne(300) -and $c.Connected) {
                Fail 5 "A SH4 Refined tool is running (it answers on 127.0.0.1:$p): close it (its console window) first. Nothing changed."
            }
        } catch [System.Net.Sockets.SocketException] { } finally { $c.Close() }
    }
}

# ---------------------------------------------------------------- network (GET only)
function Test-UrlAllowed([string]$Url) {
    $u = $null
    if (-not [Uri]::TryCreate($Url, [UriKind]::Absolute, [ref]$u)) { return $false }
    # v4.9.0: only GitHub's own addresses (as in Install-SH4Refined.ps1, Test-GitHubUrl); a server on this PC only when -Source is one
    if ($u.Scheme -eq 'https') { return ($u.IsDefaultPort -and $u.Host -match '^(api\.github\.com|github\.com|[a-z0-9-]+\.githubusercontent\.com)$') }
    return ($u.Scheme -eq 'http' -and $u.Host -in '127.0.0.1', 'localhost' -and $Source -match '^http://(127\.0\.0\.1|localhost)[:/]')
}
# GET $Url; returns the bytes (to a file when $ToFile). A connection problem = exit 2, a short or too big body = exit 4.
function Get-Url([string]$Url, [string]$ToFile) {
    if (-not (Test-UrlAllowed $Url)) { Fail 2 "refused an address that is not on GitHub: $Url" }
    $req = $null; $resp = $null
    try {
        # REV376 UPD-376-01: redirects are followed by hand so that every hop is checked (https only; an https address
        # that sends the download to http is refused). GitHub answers a release asset with one or two https redirects.
        $cur = $Url
        for ($hop = 0; ; $hop++) {
            $req = [System.Net.HttpWebRequest]::Create($cur)
            $req.Method = 'GET'
            $req.UserAgent = $UserAgent
            $req.Timeout = 30000
            $req.ReadWriteTimeout = 30000
            $req.AllowAutoRedirect = $false
            try { $resp = $req.GetResponse() } catch {
                # an HTTP error status arrives as a WebException (wrapped by PowerShell) that carries the response; no response = no connection
                $we = $_.Exception
                while ($we -and -not ($we -is [System.Net.WebException])) { $we = $we.InnerException }
                if (-not $we -or -not $we.Response) { throw }
                $resp = $we.Response
            }
            $code = [int]$resp.StatusCode
            if ($code -ge 300 -and $code -lt 400) {
                $loc = [string]$resp.Headers['Location']
                $resp.Close(); $resp = $null
                if (-not $loc) { throw "a redirect without an address (HTTP $code)" }
                $next = (New-Object Uri((New-Object Uri($cur)), $loc)).AbsoluteUri
                if ($hop -ge 5) { throw 'too many redirects' }
                if (-not (Test-UrlAllowed $next)) { throw "redirected to an address that is not on GitHub: refused ($next)" }
                $cur = $next
                continue
            }
            if ($code -ne 200) { $resp.Close(); $resp = $null; throw "HTTP $code" }
            break
        }
    } catch {
        if ($resp) { $resp.Close() }
        Fail 2 ("could not reach $Url : " + $_.Exception.Message)
    }
    try {
        $len = $resp.ContentLength
        if ($len -gt $MaxBytes) { Fail 4 "the download is larger than 600 MB: refused." }
        $in = $resp.GetResponseStream()
        $ms = $null; $fs = $null
        if ($ToFile) { $fs = [System.IO.File]::Create($ToFile) } else { $ms = New-Object System.IO.MemoryStream }
        $out = $fs; if (-not $out) { $out = $ms }
        $buf = New-Object byte[] 65536; $total = 0L; $clock = [System.Diagnostics.Stopwatch]::StartNew()
        try {
            while ($true) {
                $n = $in.Read($buf, 0, $buf.Length)
                if ($n -le 0) { break }
                $total += $n
                if ($total -gt $MaxBytes) { Fail 4 'the download is larger than 600 MB: refused.' }
                $out.Write($buf, 0, $n)
                if ($ToFile -and $WindowDir -and $clock.ElapsedMilliseconds -gt 150) {
                    $clock.Restart()
                    if (Test-Stopped) { Fail 2 'you stopped the download.' }
                    Send-Window @('bar', 'downloading the new version', [string]$total, [string]$len)
                }
            }
        } catch {
            if ($_.Exception.Message -like 'SH4RFAIL*') { throw }
            Fail 4 ('the download ended early: ' + $_.Exception.Message)
        } finally { if ($fs) { $fs.Dispose() } }
        if ($len -ge 0 -and $total -ne $len) { Fail 4 "the download ended short ($total of $len bytes)." }
        if ($ms) { return $ms.ToArray() }
        return $null
    } finally { $resp.Close() }
}
function Get-Release([string]$Path) {
    $bytes = Get-Url ($Source.TrimEnd('/') + $Path) $null
    try { return ([System.Text.Encoding]::UTF8.GetString($bytes) | ConvertFrom-Json) }
    catch { Fail 2 'the release information could not be read.' }
}
function Get-Asset($Release, [string]$Name) {
    foreach ($a in @($Release.assets)) { if ([string]$a.name -ieq $Name) { return $a } }
    return $null
}

# ---------------------------------------------------------------- verify and unpack
function Get-ExpectedSha([string]$SumsText, [string]$Name) {
    foreach ($line in ($SumsText -split "`r?`n")) {
        $m = [regex]::Match($line, '^\s*([0-9A-Fa-f]{64})\s+\*?(.+?)\s*$')
        if ($m.Success -and $m.Groups[2].Value -ieq $Name) { return $m.Groups[1].Value.ToLowerInvariant() }
    }
    return $null
}
function Assert-Verified([string]$Zip, [string]$Name, [string]$SumsText) {
    $want = Get-ExpectedSha $SumsText $Name
    if (-not $want) { Remove-Item -LiteralPath $Zip -Force -ErrorAction SilentlyContinue; Fail 4 "SHA256SUMS.txt has no line for ${Name}: the download is deleted, nothing was run." }
    $have = (Get-FileHash -LiteralPath $Zip -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($have -ne $want) { Remove-Item -LiteralPath $Zip -Force -ErrorAction SilentlyContinue; Fail 4 "checksum mismatch for ${Name}: the download is deleted, nothing was run." }
    Write-Log "verified sha256 of $Name"
}
function Assert-ZipEntriesSafe([string]$Zip) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $za = [System.IO.Compression.ZipFile]::OpenRead($Zip)
    try {
        foreach ($e in $za.Entries) {
            $n = $e.FullName
            $bad = ($n.Contains(':') -or $n.StartsWith('/') -or $n.StartsWith('\') -or (($n -split '[\\/]') -contains '..'))
            if ($bad) { Fail 4 "refused: the zip has an entry that would leave the work folder ('$n'). Nothing was unpacked." }
        }
    } finally { $za.Dispose() }
    Write-Log 'entry listing checked'
}
function Get-ZipText([string]$Zip, [string]$EntryName) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $za = [System.IO.Compression.ZipFile]::OpenRead($Zip)
    try {
        foreach ($e in $za.Entries) {
            if ($e.FullName -ieq $EntryName) {
                $sr = New-Object System.IO.StreamReader($e.Open())
                try { return $sr.ReadToEnd() } finally { $sr.Dispose() }
            }
        }
    } finally { $za.Dispose() }
    return $null
}

# Downloads, verifies and unpacks the package for $Release into <work>\pkg; returns the installer path.
# $Installed: when set, the core zip is considered (only if its core.requires names that version).
function Get-Package($Release, [string]$Ver, [string]$WorkDir, [string]$Installed) {
    $sumsAsset = Get-Asset $Release 'SHA256SUMS.txt'
    if (-not $sumsAsset) { Fail 4 'the release has no SHA256SUMS.txt: nothing was downloaded or run.' }
    $sums = [System.Text.Encoding]::UTF8.GetString((Get-Url ([string]$sumsAsset.browser_download_url) $null))
    $fullName = "SH4Refined-v$Ver.zip"; $coreName = "SH4Refined-v$Ver-core.zip"
    $zip = $null; $name = $null
    $coreAsset = $null; if ($Installed) { $coreAsset = Get-Asset $Release $coreName }
    if ($coreAsset) {
        $cz = Join-Path $WorkDir $coreName
        Get-Url ([string]$coreAsset.browser_download_url) $cz | Out-Null
        Assert-Verified $cz $coreName $sums
        $req = Get-ZipText $cz 'core.requires'
        $m = $null; if ($req) { $m = [regex]::Match($req, '\d+(?:\.\d+)*') }
        if ($m -and $m.Success -and (Compare-Ver $m.Value $Installed) -eq 0) { $zip = $cz; $name = $coreName; Write-Log "using the smaller zip (requires $($m.Value))" }
        else { Remove-Item -LiteralPath $cz -Force -ErrorAction SilentlyContinue; Write-Log 'the smaller zip does not apply to the installed version: using the full zip' }
    }
    if (-not $zip) {
        $fa = Get-Asset $Release $fullName
        if (-not $fa) { Fail 4 "the release has no $fullName." }
        $zip = Join-Path $WorkDir $fullName; $name = $fullName
        Get-Url ([string]$fa.browser_download_url) $zip | Out-Null
        Assert-Verified $zip $name $sums
    }
    Assert-ZipEntriesSafe $zip
    $pkg = Join-Path $WorkDir 'pkg'
    Write-Log "unpacking $name"
    Expand-Archive -LiteralPath $zip -DestinationPath $pkg -Force
    $inst = Get-ChildItem -LiteralPath $pkg -Recurse -File -Filter 'Install-SH4Refined.ps1' | Sort-Object { $_.FullName.Length } | Select-Object -First 1
    if (-not $inst) { Fail 4 'the package has no Install-SH4Refined.ps1.' }
    return $inst.FullName
}

# $Flags: the switches for the parts (v4.9.0). $PartsOnly: -NoBase instead of -Update.
function Invoke-PackageInstaller([string]$InstallerPath, [string[]]$Flags = @(), [switch]$PartsOnly) {
    Say $(if ($PartsOnly) { 'Running the installer for the parts ...' } else { 'Running the new package''s installer ...' })
    Write-Log "running installer $InstallerPath $Flags"
    $argv = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $InstallerPath, '-GameDir', $script:Game, $(if ($PartsOnly) { '-NoBase' } else { '-Update' })) + $Flags
    if ($script:NonInteractive) { $argv = @('-NonInteractive') + $argv }
    $script:Ran = $true
    # v3.102.0: a Playable Eileen package may lie where the updater was started. An older package's installer (-Repair) has
    # no -AlsoLookIn and is not given it.
    if ($script:StartDir -and (Select-String -LiteralPath $InstallerPath -SimpleMatch '[string]$AlsoLookIn' -Quiet)) {
        $argv += @('-AlsoLookIn', $script:StartDir)
        $lies = @(Get-ChildItem -LiteralPath $script:StartDir -Filter 'Playable*Eileen*' -ErrorAction SilentlyContinue)
        if (($lies.Count -or @($Flags | Where-Object { $_ -like '-With*' }).Count) -and -not $script:NonInteractive) {
            # its questions must be seen: the installer writes to this window itself (its own report is its log)
            $line = ($argv | ForEach-Object { if ($_ -match '\s') { '"' + ($_ -replace '(\\+)$', '$1$1') + '"' } else { $_ } }) -join ' '
            $p = Start-Process -FilePath 'powershell.exe' -ArgumentList $line -NoNewWindow -PassThru
            $null = $p.Handle
            $p.WaitForExit()
            Write-Log "installer exit code $($p.ExitCode)"
            return $p.ExitCode
        }
    }
    $out = @(& powershell.exe @argv 2>&1 | ForEach-Object { [string]$_ })
    $code = $LASTEXITCODE
    foreach ($l in $out) { Write-Log ("  installer: " + $l) }
    $tail = @($out | Where-Object { $_.Trim() } | Select-Object -Last 8)
    foreach ($l in $tail) { Write-Host ("  " + $l) }
    Write-Log "installer exit code $code"
    return $code
}

# ---------------------------------------------------------------- the parts (v4.9.0)
$PartNames = [ordered]@{ base = 'Base'; tools = 'Tools'; eileen = 'Playable Eileen'; hdtex = 'HD Textures' }

# parts.json of a release, checked against its SHA256SUMS.txt: key -> @{ Ver; Bytes; Cm; Ts }; $null = the release has none.
function Get-ReleaseParts($Release) {
    $a = Get-Asset $Release 'parts.json'
    if (-not $a) { return $null }
    $s = Get-Asset $Release 'SHA256SUMS.txt'
    if (-not $s) { Fail 4 'the release has no SHA256SUMS.txt: nothing was downloaded or run.' }
    $sums = [System.Text.Encoding]::UTF8.GetString((Get-Url ([string]$s.browser_download_url) $null))
    $b = Get-Url ([string]$a.browser_download_url) $null
    $alg = [System.Security.Cryptography.SHA256]::Create()
    try { $sha = ([System.BitConverter]::ToString($alg.ComputeHash($b))).Replace('-', '').ToLowerInvariant() } finally { $alg.Dispose() }
    if ((Get-ExpectedSha $sums 'parts.json') -ne $sha) { Fail 4 'the checksum of the release''s list of parts (parts.json) is wrong. Nothing changed.' }
    try { $j = [System.Text.Encoding]::UTF8.GetString($b).TrimStart([char]0xFEFF) | ConvertFrom-Json } catch { Fail 2 'the release''s list of parts (parts.json) could not be read.' }
    $has = { param($o, $n) return ($null -ne $o -and $null -ne $o.PSObject.Properties[$n] -and $null -ne $o.$n) }
    if (-not (& $has $j 'format') -or [string]$j.format -ne '1' -or -not (& $has $j 'parts')) { Write-Log 'parts.json has a format this updater does not know: only Base is looked at'; return $null }
    $r = @{}
    foreach ($p in @($j.parts)) {
        if (-not (& $has $p 'key') -or -not $PartNames.Contains([string]$p.key) -or -not (& $has $p 'version') -or [string]$p.version -notmatch '^\d+(\.\d+){1,3}$') { continue }
        $x = @{ Ver = [string]$p.version; Bytes = 0L; Cm = ''; Ts = '' }
        if (& $has $p 'files') { foreach ($f in @($p.files)) { if ((& $has $f 'size') -and [string]$f.size -match '^\d{1,12}$') { $x.Bytes += [long]$f.size } } }
        if (& $has $p 'tools') { foreach ($n in 'cm', 'ts') { if ((& $has $p.tools $n) -and [string]$p.tools.$n -match '^\d+(\.\d+){1,3}$') { $x[$n] = [string]$p.tools.$n } } }
        $r[[string]$p.key] = $x
    }
    return $r
}

# The Tools that the installer put there: key -> @{ Name; Dir; Ver } ('' = the version cannot be read).
function Get-InstalledTools {
    $r = [ordered]@{}
    $rec = Get-GamePath "$OwnDirName\data\install\tools.install.csv"
    if (-not [System.IO.File]::Exists($rec)) { $rec = Get-GamePath "$OwnDirName\tools.install.csv" }
    if (-not [System.IO.File]::Exists($rec)) { return $r }
    foreach ($d in @('cm', 'Content Manager', 'app\server.py', '(?m)^APP_VERSION = ''(\d+\.\d+\.\d+)'''), @('ts', 'Texture Studio', 'app\painter\server.py', '(?m)^VERSION = ''(\d+\.\d+\.\d+)''')) {
        if (-not @(Read-CommentedCsv $rec | Where-Object { [string]$_.tool -ieq $d[0] }).Count) { continue }
        $dir = Get-GamePath "$OwnDirName\Tools\$($d[1])"
        if (-not [System.IO.Directory]::Exists($dir)) { $dir = Get-GamePath "$OwnDirName\$($d[1])" }
        $v = ''
        try { $m = [regex]::Match([System.IO.File]::ReadAllText([System.IO.Path]::Combine($dir, $d[2])), $d[3]); if ($m.Success) { $v = $m.Groups[1].Value } } catch { }
        $r[$d[0]] = @{ Name = $d[1]; Dir = $dir; Ver = $v }
    }
    return $r
}
function Get-HdRecordPath { return (Get-GamePath "$OwnDirName\data\install\hdtextures.install.csv") }
# @{ Ver; Cut } of HD Textures, $null = not there
function Get-InstalledHd {
    $p = Get-HdRecordPath
    if (-not [System.IO.File]::Exists($p)) { return $null }
    $t = [System.IO.File]::ReadAllText($p)
    $m = [regex]::Match($t, '(?m)^# version=(\d+(?:\.\d+){1,3})\r?$')
    return @{ Ver = $(if ($m.Success) { $m.Groups[1].Value } else { '0.0' }); Cut = ($t -notmatch '(?m)^# state=done\r?$') }
}
function Get-InstalledEileen {
    $dll = Get-GamePath 'dsound.dll'
    if (-not [System.IO.File]::Exists($dll)) { return '' }
    try { $t = [System.Text.Encoding]::GetEncoding(28591).GetString([System.IO.File]::ReadAllBytes($dll)) } catch { return '' }
    if ($t.IndexOf('SH4EileenWeapons', [System.StringComparison]::Ordinal) -lt 0) { return '' }
    $i = $t.IndexOf(([string][char]0xBD + [char]4 + [char]0xEF + [char]0xFE), [System.StringComparison]::Ordinal)      # Windows' fixed version record
    if ($i -lt 0 -or $i + 16 -gt $t.Length) { return '0.0.0' }
    return ('{0}.{1}.{2}' -f ([int]$t[$i + 10] + 256 * [int]$t[$i + 11]), ([int]$t[$i + 8] + 256 * [int]$t[$i + 9]), ([int]$t[$i + 14] + 256 * [int]$t[$i + 15]))
}
# The newest Playable Eileen of her own repository ('' = not known): a release of hers can be newer than the list of parts.
function Get-NewestEileen {
    $s = $EileenSource
    if (-not $s) { if ($Source -notlike 'https://api.github.com/*') { return '' }; $s = 'https://api.github.com/repos/Gear2ndGandalf/sh4-playable-eileen' }
    try { return (Format-Ver ([string]([System.Text.Encoding]::UTF8.GetString((Get-Url ($s.TrimEnd('/') + '/releases/latest') $null)) | ConvertFrom-Json).tag_name)) } catch { Write-Log "her newest release could not be looked up: $($_.Exception.Message)"; return '' }
}

# One row for each part in the game: @{ Key; Name; Have; Newest; New; Bytes; Note }.
function Get-PartRows([string]$BaseVer, $Newest) {
    $rows = @()
    foreach ($k in $PartNames.Keys) {
        $r = @{ Key = $k; Name = $PartNames[$k]; Have = ''; Newest = ''; New = $false; Bytes = 0L; Note = '' }
        $n = $(if ($Newest.ContainsKey($k)) { $Newest[$k] } else { $null })
        if ($n) { $r.Newest = $n.Ver; $r.Bytes = $n.Bytes }
        if ($k -eq 'base') { if (-not $BaseVer) { continue }; $r.Have = $BaseVer }
        elseif ($k -eq 'eileen') {
            $r.Have = Get-InstalledEileen
            if (-not $r.Have) { continue }
            $v = Get-NewestEileen
            if ($v -and (-not $r.Newest -or (Compare-Ver $v $r.Newest) -gt 0)) { $r.Newest = $v }
        } elseif ($k -eq 'hdtex') {
            $h = Get-InstalledHd
            if (-not $h) { continue }
            $r.Have = $h.Ver
            if ($h.Cut -and $n) { $r.New = $true; $r.Note = 'not completely installed' }
        } else {
            $it = Get-InstalledTools
            if (-not $it.Count) { continue }
            $r.Have = (@($it.Values | ForEach-Object { "$($_.Name) $(if ($_.Ver) { $_.Ver } else { '(version not known)' })" }) -join ', ')
            if ($n) {
                $o = @()
                foreach ($x in $it.Keys) { if ($n[$x]) { $o += "$($it[$x].Name) $($n[$x])"; if ($it[$x].Ver -and (Compare-Ver $n[$x] $it[$x].Ver) -gt 0) { $r.New = $true } } }
                $r.Newest = ($o -join ', ')
            }
            $rows += $r
            continue
        }
        if ($r.Newest -and (Compare-Ver $r.Newest $r.Have) -gt 0) { $r.New = $true }
        $rows += $r
    }
    return $rows
}
function Write-Report($Rows, [string]$Problem) {
    if (-not $Report) { return }
    $o = @{ error = $Problem; parts = @($Rows | ForEach-Object { @{ key = $_.Key; name = $_.Name; have = $_.Have; newest = $_.Newest; isNew = [bool]$_.New; bytes = [long]$_.Bytes; note = $_.Note } }) }
    [System.IO.File]::WriteAllText($Report, ($o | ConvertTo-Json -Depth 5))
}
# The installer that can put in single parts: the one that started this updater, one beside it, the kept copy in the game folder.
function Find-Engine {
    foreach ($f in @($Engine, $(if ($script:StartDir) { [System.IO.Path]::Combine($script:StartDir, 'Install-SH4Refined.ps1') }), (Get-GamePath "$OwnDirName\data\install\Install-SH4Refined.ps1"))) {
        if ($f -and [System.IO.File]::Exists($f) -and (Select-String -LiteralPath $f -SimpleMatch '[switch]$NoBase' -Quiet)) { return $f }
    }
    return ''
}
# The switches for an installer's run, and the window's folder when there is a window.
function Get-RunArgs([string[]]$Flags = @()) {
    $a = @($Flags)
    if ($WindowDir) { $a += @('-WindowDir', $WindowDir) }
    if ($TestArgs -and $Source -like 'http://127.0.0.1:*') { $a += @($TestArgs.Split('|')) }
    return $a
}
# -With... for the parts in $Keys, -No... for the others.
function Get-PartFlags([string[]]$Keys) {
    return @($(if ($Keys -contains 'tools') { '-WithTools' } else { '-NoTools' }), $(if ($Keys -contains 'eileen') { '-WithEileen' } else { '-NoEileen' }), $(if ($Keys -contains 'hdtex') { '-WithHdTextures' } else { '-NoHdTextures' }))
}
# The files of the Tools and of HD Textures: what is missing or (Tools) changed.
function Get-ToolsDamage {
    $bad = @()
    foreach ($x in (Get-InstalledTools).Values) {
        $mf = [System.IO.Path]::Combine($x.Dir, 'install.manifest.csv')
        if (-not [System.IO.File]::Exists($mf)) { $bad += "$($x.Name)\install.manifest.csv (missing)"; continue }
        foreach ($l in [System.IO.File]::ReadAllLines($mf)) {
            $m = [regex]::Match($l.Trim(), '^"?(.+?)"?,(\d+),([0-9A-Fa-f]{32})$')
            if (-not $m.Success -or $l.StartsWith('#')) { continue }
            $rel = $m.Groups[1].Value.Replace('/', '\')
            if ($rel.Contains(':') -or $rel.StartsWith('\') -or ($rel.Split('\') -contains '..')) { continue }
            $f = [System.IO.Path]::Combine($x.Dir, $rel)
            if (-not [System.IO.File]::Exists($f)) { $bad += "$($x.Name)\$rel (missing)" }
            elseif ((New-Object System.IO.FileInfo($f)).Length -ne [long]$m.Groups[2].Value -or (Get-FileHash -LiteralPath $f -Algorithm MD5).Hash -ne $m.Groups[3].Value.ToUpperInvariant()) { $bad += "$($x.Name)\$rel (changed)" }
        }
    }
    return $bad
}
function Get-HdDamage {
    $d = @{ Missing = @(); Changed = @(); Cut = $false }
    $h = Get-InstalledHd
    if (-not $h) { return $d }
    $d.Cut = $h.Cut
    foreach ($r in (Read-CommentedCsv (Get-HdRecordPath))) {
        if ([string]$r.name -cnotmatch '^[0-9a-f]{16}\.dds$') { continue }
        $f = Get-GamePath "textures\$($r.name)"
        if (-not [System.IO.File]::Exists($f)) { $d.Missing += [string]$r.name }
        elseif ((Get-FileHash -LiteralPath $f -Algorithm MD5).Hash -ne [string]$r.md5) { $d.Changed += [string]$r.name }
    }
    return $d
}

# ---------------------------------------------------------------- the run
function Read-YesNo([string]$Q) {
    if ($script:NonInteractive) { return $false }
    $a = Read-Host "$Q (y/N)"
    return ($a -match '^[yY]')
}
function Test-Under([string]$Path, [string]$Root) {
    $r = [System.IO.Path]::GetFullPath($Root).TrimEnd('\') + '\'
    return [System.IO.Path]::GetFullPath($Path).StartsWith($r, [System.StringComparison]::OrdinalIgnoreCase)
}
function Show-Notes($Release) {
    $body = [string]$Release.body
    if (-not $body) { return }
    Write-Host 'Release notes:'
    $i = 0
    foreach ($l in ($body -split "`r?`n")) { if ($i -ge 20) { break }; Write-Host ('  ' + $l); $i++ }
    Write-Log ('release notes: ' + (($body -split "`r?`n" | Select-Object -First 20) -join ' / '))
}

function New-Work([string]$Dir, [string]$Default) {
    if ([System.IO.Directory]::Exists($Dir) -and @(Get-ChildItem -LiteralPath $Dir -Force).Count -gt 0) {
        if ($Dir -ieq $Default) { Remove-Item -LiteralPath $Dir -Recurse -Force }
        else { Fail 1 "the work folder '$Dir' is not empty." }
    }
    [void][System.IO.Directory]::CreateDirectory($Dir)
}

# v4.9.0: check / update with a release that has parts.json. Base comes from its package, whose installer does the other chosen
# parts too; without a new Base an installer that is here already does them.
function Invoke-PartsUpdate($Rel, $Newest, [string]$Installed, [string]$Mode, $Wants, [string]$WorkDir, [string]$DefaultWork) {
    $rows = @(Get-PartRows $Installed $Newest)
    Write-Report $rows ''
    foreach ($r in $rows) {
        $s = $(if ($r.Note) { "$($r.Note), v$($r.Newest) is out" } elseif ($r.New) { "new: $($r.Newest)" } elseif (-not $r.Newest) { 'the newest version is not known' } else { 'up to date' })
        Say "  $($r.Name): $($r.Have) - $s"
    }
    $new = @($rows | Where-Object { $_.New -and (& $Wants $_.Key) })
    if (-not $new.Count) { Say 'Everything is up to date.'; return 0 }
    if ($Mode -eq 'Check') {
        if (@($new | Where-Object { $_.Key -eq 'base' }).Count) { Show-Notes $Rel }
        Say 'An update is available. Run this again with -Update to install it.'
        if ($Check -or $script:NonInteractive -or $script:WhatIfMode) { return 10 }
        if (-not (Read-YesNo $(if ($new.Count -eq 1) { "Update $($new[0].Name) now?" } else { 'Update all of them now?' }))) {
            if ($new.Count -eq 1) { return 10 }
            $new = @($new | Where-Object { Read-YesNo "  Only $($_.Name)?" })
            if (-not $new.Count) { return 10 }
        }
    }
    $keys = @($new | ForEach-Object { $_.Key })
    if ($script:WhatIfMode) { Say "WhatIf: would update $((@($new | ForEach-Object { $_.Name })) -join ', ')."; return 0 }
    Assert-NothingRunning
    $flags = Get-PartFlags $keys
    $e = ''
    if ($keys -notcontains 'base') { $e = Find-Engine; if ($e) { return (Invoke-PackageInstaller $e (Get-RunArgs $flags) -PartsOnly) } }
    New-Work $WorkDir $DefaultWork
    try {
        $inst = Get-Package $Rel (Format-Ver ([string]$Rel.tag_name)) $WorkDir $(if ($keys -contains 'base') { $Installed } else { '' })
        if (-not (Select-String -LiteralPath $inst -SimpleMatch '[switch]$NoBase' -Quiet)) { $flags = @() }
        return (Invoke-PackageInstaller $inst (Get-RunArgs $flags) -PartsOnly:($keys -notcontains 'base'))
    } finally {
        try { if ([System.IO.Directory]::Exists($WorkDir)) { Remove-Item -LiteralPath $WorkDir -Recurse -Force } } catch { Write-Log "could not remove the work folder: $($_.Exception.Message)" }
    }
}

function Invoke-Updater {
    $script:Game = Find-Game
    if (-not [System.IO.File]::Exists((Get-GamePath $ExeName))) { Fail 1 "$ExeName is not in '$script:Game': is this the Silent Hill 4 folder?" }
    $logDir = Get-GamePath "$OwnDirName\logs"
    if (-not $script:WhatIfMode) {
        try { [void][System.IO.Directory]::CreateDirectory($logDir) } catch { if (-not $WindowDir) { throw } }      # the window: the installer asks for administrator rights itself
        $script:LogFile = [System.IO.Path]::Combine($logDir, 'update-' + (Get-Date).ToString('yyyy-MM-dd') + '.txt')
    }
    $mode = 'Check'; if ($Update) { $mode = 'Update' }; if ($Repair) { $mode = 'Repair' }
    $explicit = [bool]($Update -or $Repair)
    if ($Update -and $Repair) { Fail 1 'give -Update or -Repair, not both.' }
    Write-Log "---- run: mode $mode, game $script:Game, source $Source, whatif $script:WhatIfMode"

    # [System.Net.ServicePointManager]::SecurityProtocol is forced to TLS 1.2 at the top level of the run (below)
    $installed = Get-InstalledVersion
    $chosen = @($Parts | Where-Object { $_ } | ForEach-Object { $_.Split(',') } | ForEach-Object { $_.Trim().ToLowerInvariant() } | Where-Object { $_ })
    foreach ($c in $chosen) { if (-not $PartNames.Contains($c)) { Fail 1 "-Parts: '$c' is not a part. The parts are base, tools, hdtex and eileen." } }
    $wants = { param($k) return (-not $chosen.Count -or $chosen -contains $k) }
    $others = ((Get-InstalledTools).Count -gt 0 -or [bool](Get-InstalledHd))      # Base is out, but other parts of ours are there
    if (-not $installed -and -not $others) { Say 'SH4 Refined is not installed here.'; return 3 }

    $workDir = $Work
    $defaultWork = Get-GamePath "$OwnDirName\logs\update-work"
    if (-not $workDir) { $workDir = $defaultWork }
    $workDir = [System.IO.Path]::GetFullPath($workDir).TrimEnd('\')
    $tmp = [System.IO.Path]::GetTempPath()
    if (Test-Under $workDir $tmp) { Fail 1 'the work folder may not be in the system temp folder.' }
    $workMade = $false
    try {
        if ($mode -eq 'Repair') {
            $mf = Get-ManifestPath
            if (-not [System.IO.File]::Exists($mf) -and -not $others) { Say 'There is no install manifest to repair from: run the installer.'; return 3 }
            $differs = New-Object System.Collections.ArrayList
            foreach ($r in @($(if ((& $wants 'base') -and [System.IO.File]::Exists($mf)) { Read-CommentedCsv $mf }))) {
                if ([string]$r.status -ne 'ours') { continue }
                $rel = [string]$r.path
                if (-not $rel -or $rel.Contains(':') -or $rel.StartsWith('\') -or $rel.StartsWith('/') -or (($rel -split '[\\/]') -contains '..')) {
                    Write-Log "skipped a manifest row with an unusable path: $rel"; continue
                }
                $f = Get-GamePath $rel
                if (-not [System.IO.File]::Exists($f)) { [void]$differs.Add("$rel (missing)"); continue }
                if ((Get-FileHash -LiteralPath $f -Algorithm MD5).Hash -ne ([string]$r.md5).ToUpperInvariant()) { [void]$differs.Add("$rel (changed)") }
            }
            # v4.9.0: the files of the other parts
            $fix = @(); $tb = @(); $hb = @{ Missing = @(); Changed = @(); Cut = $false }
            if (& $wants 'tools') { $tb = @(Get-ToolsDamage) }
            if (& $wants 'hdtex') { $hb = Get-HdDamage }
            if ($tb.Count) { $fix += 'tools'; Say ("Tools: $($tb.Count) file(s) are missing or changed: " + (($tb | Select-Object -First 3) -join ', ')) }
            if ($hb.Missing.Count -or $hb.Cut) { $fix += 'hdtex'; Say "HD Textures: $(if ($hb.Missing.Count) { "$($hb.Missing.Count) picture(s) are missing" } else { 'their installation was not finished' })." }
            if ($hb.Changed.Count) { Say ("HD Textures: $($hb.Changed.Count) picture(s) were changed since and are left alone: " + (($hb.Changed | Select-Object -First 3) -join ', ')) }
            if ($differs.Count -eq 0 -and $fix.Count) {
                if ($script:WhatIfMode) { Say 'WhatIf: would put them back with the installer.'; return 0 }
                Assert-NothingRunning
                $e = Find-Engine
                if (-not $e) { Say 'No installer that can put back single parts was found: start the installer of the newest release.'; return 1 }
                return (Invoke-PackageInstaller $e (Get-RunArgs (@(Get-PartFlags $fix) + @($(if ($fix -contains 'tools') { '-ReplaceTools' })))) -PartsOnly)
            }
            if ($differs.Count -eq 0) { Say 'Checked every installed file: nothing to repair.'; return 0 }
            Say ("$($differs.Count) file(s) differ from the install: " + (($differs | Select-Object -First 3) -join ', '))
            if ($script:WhatIfMode) {
                Say "WhatIf: would download SH4Refined-v$installed.zip and SHA256SUMS.txt from $Source, verify, and run its installer with -GameDir and -Update."
                return 0
            }
            Assert-NothingRunning
            try { $rel = Get-Release ("/releases/tags/v$installed") } catch {
                if ($_.Exception.Message -notmatch 'HTTP 404') { throw }
                # v4.9.0: old releases are not kept for ever
                $rel = Get-Release '/releases/latest'
                $n = Format-Ver ([string]$rel.tag_name)
                if ((Compare-Ver $n $installed) -le 0) { Fail 2 "the release of your version (v$installed) is no longer there, and no newer one is out." }
                Say "The release of your version (v$installed) is no longer there, so its files cannot be fetched. The newest one (v$n) repairs them too."
                if (-not (Read-YesNo "Update to v$n now?")) { Say 'Nothing changed. Run this again with -Update to install the newest version.'; return 10 }
                $installed = $n
            }
            $newest = Format-Ver ([string]$rel.tag_name)
            if ((Compare-Ver $newest $installed) -ne 0) { Fail 2 "the release for v$installed answered with v$newest." }
            $useInstalled = ''
        } else {
            $rel = Get-Release '/releases/latest'
            $newest = Format-Ver ([string]$rel.tag_name)
            $cmp = $(if ($installed) { Compare-Ver $newest $installed } else { 0 })
            if ($installed) { Say "installed v$installed, newest v$newest" } else { Say "Base is not installed here; the newest is v$newest" }
            $np = Get-ReleaseParts $rel
            if ($null -ne $np) { return (Invoke-PartsUpdate $rel $np $installed $mode $wants $workDir $defaultWork) }
            if ($Report) { Write-Report @(@{ Key = 'base'; Name = 'Base'; Have = $installed; Newest = $newest; New = ($cmp -gt 0); Bytes = 0L; Note = '' }) '' }
            if ($cmp -lt 0) { Say 'You are ahead of the newest release: nothing to do.'; return 0 }
            if ($cmp -eq 0) { Say 'SH4 Refined is up to date.'; return 0 }
            if ($mode -eq 'Check') {
                Show-Notes $rel
                Say 'An update is available. Run this again with -Update to install it.'
                if (-not ($Check -or $Update -or $Repair) -and (Read-YesNo "Install v$newest now?")) { $mode = 'Update' }
                else { return 10 }
            }
            if ($script:WhatIfMode) {
                Say "WhatIf: would download SH4Refined-v$newest.zip (or a smaller one when it applies) and SHA256SUMS.txt from $Source, verify, and run its installer with -GameDir '$script:Game' -Update."
                return 0
            }
            Assert-NothingRunning
            $useInstalled = $installed
        }

        New-Work $workDir $defaultWork; $workMade = $true
        $ver = $newest
        $inst = Get-Package $rel $ver $workDir $useInstalled
        $flags = @()                                                 # v4.9.0: a repair puts back the other parts in the same run
        if ($mode -eq 'Repair' -and $fix.Count -and (Select-String -LiteralPath $inst -SimpleMatch '[switch]$NoBase' -Quiet)) { $flags = @(@(Get-PartFlags $fix) + @($(if ($fix -contains 'tools') { '-ReplaceTools' }))) }
        return (Invoke-PackageInstaller $inst (Get-RunArgs $flags))
    } finally {
        if ($workMade -and [System.IO.Directory]::Exists($workDir)) {
            try { Remove-Item -LiteralPath $workDir -Recurse -Force } catch { Write-Log "could not remove the work folder: $($_.Exception.Message)" }
        }
    }
}

$exitCode = 1
try {
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.SecurityProtocolType]::Tls12
    $exitCode = Invoke-Updater
} catch {
    $msg = $_.Exception.Message
    $m = [regex]::Match($msg, '^SH4RFAIL\|(\d+)\|(.*)$', 'Singleline')
    if ($m.Success) { $exitCode = [int]$m.Groups[1].Value; $msg = $m.Groups[2].Value } else { $exitCode = 1 }
    if ($exitCode -eq 2 -and $msg -notlike 'you stopped*') { $msg = "Could not check for an update: $msg" }
    Say $msg
    try { Write-Report @() $msg } catch { }
    $script:Problem = $msg
}
if ($WindowDir -and -not $script:Ran) { Send-Window @('end', [string]$exitCode, $script:Problem, '') }      # else the installer has said its last word
Write-Log "exit code $exitCode"
exit $exitCode
