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
    [Parameter(DontShow = $true)][string]$Source = 'https://api.github.com/repos/Gear2ndGandalf/sh4-refined',
    # TEST ONLY (hidden): the process name looked for instead of 'SILENT HILL 4', and the tool ports probed.
    [Parameter(DontShow = $true)][string]$TestRunningName,
    [Parameter(DontShow = $true)][int[]]$TestPorts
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
$script:NonInteractive = ([Console]::IsInputRedirected -or ([Environment]::GetCommandLineArgs() | Where-Object { $_ -ieq '-NonInteractive' }))

# ---------------------------------------------------------------- output and log
function Write-Log([string]$Text) {
    if ($script:LogFile) {
        try { [System.IO.File]::AppendAllText($script:LogFile, ((Get-Date).ToString('HH:mm:ss') + ' ' + $Text + "`r`n")) } catch { }
    }
}
# Status line: always to the log, to the console while fewer than 15 lines were shown.
function Say([string]$Text) {
    Write-Log $Text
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
    if (@(Get-Process -Name $name -ErrorAction SilentlyContinue).Count -gt 0) {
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
    if ($u.Scheme -eq 'https') { return $true }
    return ($u.Scheme -eq 'http' -and ($u.Host -eq '127.0.0.1' -or $u.Host -eq 'localhost'))
}
# GET $Url; returns the bytes (to a file when $ToFile). A connection problem = exit 2, a short or too big body = exit 4.
function Get-Url([string]$Url, [string]$ToFile) {
    if (-not (Test-UrlAllowed $Url)) { Fail 2 "refused an address that is not https: $Url" }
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
                if (-not (Test-UrlAllowed $next)) { throw "redirected to an address that is not https: refused ($next)" }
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
        $buf = New-Object byte[] 65536; $total = 0L
        try {
            while ($true) {
                $n = $in.Read($buf, 0, $buf.Length)
                if ($n -le 0) { break }
                $total += $n
                if ($total -gt $MaxBytes) { Fail 4 'the download is larger than 600 MB: refused.' }
                $out.Write($buf, 0, $n)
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
        if ($m -and $m.Success -and (Compare-Ver $m.Value $Installed) -eq 0) { $zip = $cz; $name = $coreName; Write-Log "using the core zip (requires $($m.Value))" }
        else { Remove-Item -LiteralPath $cz -Force -ErrorAction SilentlyContinue; Write-Log 'the core zip does not apply to the installed version: using the full zip' }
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

function Invoke-PackageInstaller([string]$InstallerPath) {
    Say 'Running the new package''s installer ...'
    Write-Log "running installer $InstallerPath"
    $argv = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $InstallerPath, '-GameDir', $script:Game, '-Update')
    if ($script:NonInteractive) { $argv = @('-NonInteractive') + $argv }
    # v3.102.0: a Playable Eileen package may lie where the updater was started. An older package's installer (-Repair) has
    # no -AlsoLookIn and is not given it.
    if ($script:StartDir -and (Select-String -LiteralPath $InstallerPath -SimpleMatch '[string]$AlsoLookIn' -Quiet)) {
        $argv += @('-AlsoLookIn', $script:StartDir)
        $lies = @(Get-ChildItem -LiteralPath $script:StartDir -Filter 'Playable*Eileen*' -ErrorAction SilentlyContinue)
        if ($lies.Count -and -not $script:NonInteractive) {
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

function Invoke-Updater {
    $script:Game = Find-Game
    if (-not [System.IO.File]::Exists((Get-GamePath $ExeName))) { Fail 1 "$ExeName is not in '$script:Game': is this the Silent Hill 4 folder?" }
    $logDir = Get-GamePath "$OwnDirName\logs"
    if (-not $script:WhatIfMode) {
        [void][System.IO.Directory]::CreateDirectory($logDir)
        $script:LogFile = [System.IO.Path]::Combine($logDir, 'update-' + (Get-Date).ToString('yyyy-MM-dd') + '.txt')
    }
    $mode = 'Check'; if ($Update) { $mode = 'Update' }; if ($Repair) { $mode = 'Repair' }
    $explicit = [bool]($Update -or $Repair)
    if ($Update -and $Repair) { Fail 1 'give -Update or -Repair, not both.' }
    Write-Log "---- run: mode $mode, game $script:Game, source $Source, whatif $script:WhatIfMode"

    # [System.Net.ServicePointManager]::SecurityProtocol is forced to TLS 1.2 at the top level of the run (below)
    $installed = Get-InstalledVersion
    if (-not $installed) { Say 'SH4 Refined is not installed here.'; return 3 }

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
            if (-not [System.IO.File]::Exists($mf)) { Say 'There is no install manifest to repair from: run the installer.'; return 3 }
            $differs = New-Object System.Collections.ArrayList
            foreach ($r in (Read-CommentedCsv $mf)) {
                if ([string]$r.status -ne 'ours') { continue }
                $rel = [string]$r.path
                if (-not $rel -or $rel.Contains(':') -or $rel.StartsWith('\') -or $rel.StartsWith('/') -or (($rel -split '[\\/]') -contains '..')) {
                    Write-Log "skipped a manifest row with an unusable path: $rel"; continue
                }
                $f = Get-GamePath $rel
                if (-not [System.IO.File]::Exists($f)) { [void]$differs.Add("$rel (missing)"); continue }
                if ((Get-FileHash -LiteralPath $f -Algorithm MD5).Hash -ne ([string]$r.md5).ToUpperInvariant()) { [void]$differs.Add("$rel (changed)") }
            }
            if ($differs.Count -eq 0) { Say 'Checked every installed file: nothing to repair.'; return 0 }
            Say ("$($differs.Count) file(s) differ from the install: " + (($differs | Select-Object -First 3) -join ', '))
            if ($script:WhatIfMode) {
                Say "WhatIf: would download SH4Refined-v$installed.zip and SHA256SUMS.txt from $Source, verify, and run its installer with -GameDir and -Update."
                return 0
            }
            Assert-NothingRunning
            $rel = Get-Release ("/releases/tags/v$installed")
            $newest = Format-Ver ([string]$rel.tag_name)
            if ((Compare-Ver $newest $installed) -ne 0) { Fail 2 "the release for v$installed answered with v$newest." }
            $useInstalled = ''
        } else {
            $rel = Get-Release '/releases/latest'
            $newest = Format-Ver ([string]$rel.tag_name)
            $cmp = Compare-Ver $newest $installed
            Say "installed v$installed, newest v$newest"
            if ($cmp -lt 0) { Say 'You are ahead of the newest release: nothing to do.'; return 0 }
            if ($cmp -eq 0) { Say 'SH4 Refined is up to date.'; return 0 }
            if ($mode -eq 'Check') {
                Show-Notes $rel
                Say 'An update is available. Run this again with -Update to install it.'
                if (-not ($Check -or $Update -or $Repair) -and (Read-YesNo "Install v$newest now?")) { $mode = 'Update' }
                else { return 10 }
            }
            if ($script:WhatIfMode) {
                Say "WhatIf: would download SH4Refined-v$newest.zip (or the core zip when it applies) and SHA256SUMS.txt from $Source, verify, and run its installer with -GameDir '$script:Game' -Update."
                return 0
            }
            Assert-NothingRunning
            $useInstalled = $installed
        }

        if ([System.IO.Directory]::Exists($workDir) -and @(Get-ChildItem -LiteralPath $workDir -Force).Count -gt 0) {
            if ($workDir -ieq $defaultWork) { Remove-Item -LiteralPath $workDir -Recurse -Force }
            else { Fail 1 "the work folder '$workDir' is not empty." }
        }
        [void][System.IO.Directory]::CreateDirectory($workDir); $workMade = $true
        $ver = $newest
        $inst = Get-Package $rel $ver $workDir $useInstalled
        return (Invoke-PackageInstaller $inst)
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
    if ($exitCode -eq 2) { $msg = "Could not check for an update: $msg" }
    Say $msg
}
Write-Log "exit code $exitCode"
exit $exitCode
