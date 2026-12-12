<#
Test Live Preview.ps1 - SH4 Refined 3.70: proves SH4 Texture Studio's live preview path ("Preview in game") with the
running game, without Texture Studio. Windows PowerShell 5.1, nothing else needed.

What it does (SH4 Refined's build plan 3.70, P1):
 1. checks the game runs and SH4 Refined's receiver is alive (PokeDir\session.ini, heartbeat under 15 s);
 2. reads [Probe] in session.ini: one texture on screen now that may be poked (size, format, levels);
 3. writes a bright checkerboard DDS of exactly that size / format / levels into PokeDir, then request.ini (poke);
 4. waits for ack.ini (follows pending:busy: a movie or a load may hold it);
 5. tells you to look: one surface is a checkerboard now;
 6. after 10 s sends revert and waits for its ack;
 7. writes SH4Refined\logs\live_preview_test.txt (PASS / FAIL per step and the ack lines).
It writes only inside PokeDir (its <key>.dds, put back as it was afterwards, request.ini and their .tmp files) and that one
log file. It never touches the game's textures folder or any game file. It will not run while Texture Studio has a preview
in flight (its request newer than the last ack and under 130 s old).
v3.70.1: it also holds PokeDir\request.lock (shared with SH4 Texture Studio, agreed 2026-12-03) for the whole test, from before the
first <key>.dds write to the revert's final ack: opened with share mode none and delete-on-close, never deleted by hand. If Texture
Studio holds it (a sharing violation) the test waits up to 5 s, then stops with a clear line and never takes it over.

-LockWaitSeconds (default 5): how long a busy PokeDir\request.lock is waited for. -TsPorts: test hook, the ports where a running Texture Studio is looked for (default 8310..8329).

Usage: double-click "Test Live Preview.cmd" in SH4Refined\tools (the game running, a save loaded).
       -SelfTest proves this script against a stand-in receiver in a temporary folder (no game needed).
#>
param(
    [string]$GameDir = "",
    [string]$PokeDir = "",
    [int]$LookSeconds = 10,
    [int]$FirstAckSeconds = 5,
    [int]$BusyAckSeconds = 125,
    [int]$LockWaitSeconds = 5,
    [string]$ExpectProcess = "SILENT HILL 4",
    [string]$LogPath = "",
    [switch]$SelfTest,
    [int[]]$TsPorts = @(),
    [string]$FixtureDir = ""  # with -SelfTest: also writes <dir>\<format>\request.ini + <key>.dds for SH4 Refined's native test (poke_test.exe <dir>)
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2
$script:LptFailAfterPoke = $false  # self-test hooks (v3.70 Codex PO370-005 / 006): a forced failure after the poke; code run just before request.ini is published
$script:LptBeforePublish = $null
$script:LptDuringLook = $null  # self-test hook (v3.71 R01): code run during the look step
$script:LptTsPorts = $null  # self-test hook (v3.71 Codex PO370-005 pass 2): the ports where a running Texture Studio is looked for (default 8310..8329)

# ---------------------------------------------------------------- small helpers
function Read-IniFile([string]$path) {
    $ini = @{}
    $sec = ""
    foreach ($raw in [IO.File]::ReadAllLines($path)) {
        $line = $raw.Trim()
        if ($line.Length -eq 0 -or $line.StartsWith(";") -or $line.StartsWith("#")) { continue }
        if ($line.StartsWith("[") -and $line.EndsWith("]")) {
            $sec = $line.Substring(1, $line.Length - 2).Trim().ToLowerInvariant()
            if (-not $ini.ContainsKey($sec)) { $ini[$sec] = [ordered]@{} }
            continue
        }
        $eq = $line.IndexOf("=")
        if ($eq -lt 1) { continue }
        if (-not $ini.ContainsKey($sec)) { $ini[$sec] = [ordered]@{} }
        $ini[$sec][$line.Substring(0, $eq).Trim()] = $line.Substring($eq + 1).Trim()
    }
    return $ini
}

function Get-IniValue($ini, [string]$sec, [string]$key) {
    $s = $sec.ToLowerInvariant()
    if (-not $ini.ContainsKey($s)) { return $null }
    # get_Keys(): an ini key named "keys" would hide the .Keys property of the section
    foreach ($k in @($ini[$s].get_Keys())) { if ($k -ieq $key) { return [string]$ini[$s][$k] } }
    return $null
}

function Get-Seq($v) {
    if ($null -eq $v) { return [UInt64]0 }
    $t = ($v -split ";")[0].Trim()
    $r = [UInt64]0
    if ([UInt64]::TryParse($t, [ref]$r)) { return $r }
    return [UInt64]0
}

function Write-Atomic([string]$path, [byte[]]$bytes) {
    $tmp = "$path.tmp"
    [IO.File]::WriteAllBytes($tmp, $bytes)
    for ($i = 0; $i -lt 20; $i++) {
        try {
            if (Test-Path -LiteralPath $path) { [IO.File]::Replace($tmp, $path, [NullString]::Value) } else { [IO.File]::Move($tmp, $path) }
            return
        } catch { Start-Sleep -Milliseconds 50 }
    }
    throw "could not write $path"
}

function Get-Md5Hex([byte[]]$b) {
    $m = [Security.Cryptography.MD5]::Create()
    try { return (($m.ComputeHash($b) | ForEach-Object { $_.ToString("x2") }) -join "") } finally { $m.Dispose() }
}

# ---------------------------------------------------------------- the checkerboard DDS (DXT1 / DXT3 / DXT5 / A8R8G8B8 / X8R8G8B8)
function New-CheckerDds([int]$w, [int]$h, [string]$format, [int]$levels) {
    $fmt = $format.ToUpperInvariant()
    $block = 0
    switch ($fmt) {
        "DXT1" { $block = 8 } "DXT3" { $block = 16 } "DXT5" { $block = 16 }
        "A8R8G8B8" { $block = 0 } "X8R8G8B8" { $block = 0 }
        default { throw "format $format is not one this test writes" }
    }
    if ($levels -lt 1) { $levels = 1 }
    $ms = New-Object IO.MemoryStream
    $bw = New-Object IO.BinaryWriter($ms)
    $flags = 0x1 -bor 0x2 -bor 0x4 -bor 0x1000
    if ($levels -gt 1) { $flags = $flags -bor 0x20000 }
    if ($block) { $flags = $flags -bor 0x80000; $pitch = [int]([Math]::Floor(($w + 3) / 4) * [Math]::Floor(($h + 3) / 4) * $block) }
    else { $flags = $flags -bor 0x8; $pitch = $w * 4 }
    $bw.Write([byte[]][char[]]"DDS ")
    $bw.Write([int]124); $bw.Write([int]$flags); $bw.Write([int]$h); $bw.Write([int]$w); $bw.Write([int]$pitch)
    $bw.Write([int]0); $bw.Write([int]$levels)
    for ($i = 0; $i -lt 11; $i++) { $bw.Write([int]0) }
    $bw.Write([int]32)
    if ($block) {
        $bw.Write([int]0x4); $bw.Write([byte[]][char[]]$fmt); for ($i = 0; $i -lt 5; $i++) { $bw.Write([int]0) }
    } elseif ($fmt -eq "A8R8G8B8") {
        $bw.Write([int]0x41); $bw.Write([int]0); $bw.Write([int]32); $bw.Write([int]0xff0000); $bw.Write([int]0xff00); $bw.Write([int]0xff); $bw.Write([int]-16777216)
    } else {
        $bw.Write([int]0x40); $bw.Write([int]0); $bw.Write([int]32); $bw.Write([int]0xff0000); $bw.Write([int]0xff00); $bw.Write([int]0xff); $bw.Write([int]0)
    }
    $caps = 0x1000
    if ($levels -gt 1) { $caps = $caps -bor 0x8 -bor 0x400000 }
    $bw.Write([int]$caps); $bw.Write([int]0); $bw.Write([int]0); $bw.Write([int]0); $bw.Write([int]0)
    # the two colours: magenta and white (565: F81F / FFFF), 8-pixel squares
    $lw = $w; $lh = $h
    for ($l = 0; $l -lt $levels; $l++) {
        if ($block) {
            $bx = [int][Math]::Floor(($lw + 3) / 4); $by = [int][Math]::Floor(($lh + 3) / 4)
            $cells = @()
            foreach ($c in @(0xF81F, 0xFFFF)) {
                $b = New-Object byte[] $block
                $o = 0
                if ($fmt -eq "DXT3") { for ($i = 0; $i -lt 8; $i++) { $b[$i] = 0xFF }; $o = 8 }
                if ($fmt -eq "DXT5") { $b[0] = 0xFF; $b[1] = 0xFF; $o = 8 }
                $b[$o] = [byte]($c -band 0xFF); $b[$o + 1] = [byte]($c -shr 8); $b[$o + 2] = [byte]($c -band 0xFF); $b[$o + 3] = [byte]($c -shr 8)
                $cells += , $b
            }
            $rows = @()
            foreach ($par in 0, 1) {
                $r = New-Object byte[] ($bx * $block)
                for ($x = 0; $x -lt $bx; $x++) { [Array]::Copy($cells[((($x -shr 1) + $par) -band 1)], 0, $r, $x * $block, $block) }
                $rows += , $r
            }
            for ($y = 0; $y -lt $by; $y++) { $bw.Write($rows[($y -shr 1) -band 1]) }
        } else {
            $rows = @()
            foreach ($par in 0, 1) {
                $r = New-Object byte[] ($lw * 4)
                for ($x = 0; $x -lt $lw; $x++) {
                    $white = ((($x -shr 3) + $par) -band 1) -eq 1
                    $r[$x * 4] = 0xFF; $r[$x * 4 + 2] = 0xFF; $r[$x * 4 + 3] = 0xFF
                    if ($white) { $r[$x * 4 + 1] = 0xFF } else { $r[$x * 4 + 1] = 0 }
                }
                $rows += , $r
            }
            for ($y = 0; $y -lt $lh; $y++) { $bw.Write($rows[($y -shr 3) -band 1]) }
        }
        if ($lw -eq 1 -and $lh -eq 1) { break }
        $lw = [Math]::Max(1, [int][Math]::Floor($lw / 2)); $lh = [Math]::Max(1, [int][Math]::Floor($lh / 2))
    }
    $bw.Flush()
    return , $ms.ToArray()
}

# ---------------------------------------------------------------- Texture Studio coordination (v3.70 Codex PO370-005 / 006)
# request.ini and <key>.dds are shared with Texture Studio and have no lock: the state is read again right before each write.
function Get-TsFlight([string]$reqPath, [string]$ackPath) {
    $r = @{ Seq = [UInt64]0; AckSeq = [UInt64]0; Age = 0.0; InFlight = $false; Stale = $false }
    if (Test-Path -LiteralPath $reqPath) {
        try {
            $r.Seq = Get-Seq (Get-IniValue (Read-IniFile $reqPath) "Request" "seq")
            if (Test-Path -LiteralPath $ackPath) { $r.AckSeq = Get-Seq (Get-IniValue (Read-IniFile $ackPath) "Ack" "seq") }
            $r.Age = ((Get-Date) - (Get-Item -LiteralPath $reqPath).LastWriteTime).TotalSeconds
            if ($r.Seq -gt $r.AckSeq) { if ($r.Age -lt 130) { $r.InFlight = $true } else { $r.Stale = $true } }
        } catch { $r.InFlight = $true }  # being replaced right now: treat as in flight
    }
    return $r
}

# v3.71 R08 (Codex Sol audit): does Texture Studio have a LIVE preview on this key? Its last request is a poke of the key, that request was
# acknowledged as applied for the key, and the acknowledgement is newer than the game process (a restart drops every overlay).
# Returns "" when not, else a short description.
function Get-TsKeyLive([string]$reqPath, [string]$ackPath, [string]$key, $gameProc) {
    try {
        if (-not (Test-Path -LiteralPath $reqPath) -or -not (Test-Path -LiteralPath $ackPath)) { return "" }
        $rq = Read-IniFile $reqPath
        if ((Get-IniValue $rq "Request" "action") -ne "poke") { return "" }
        $keys = @(((Get-IniValue $rq "Request" "keys") -split "[,; ]+") | ForEach-Object { $_.Trim().ToLowerInvariant() })
        if ($keys -notcontains $key) { return "" }
        $seq = Get-Seq (Get-IniValue $rq "Request" "seq")
        $ak = Read-IniFile $ackPath
        if ((Get-Seq (Get-IniValue $ak "Ack" "seq")) -ne $seq) { return "" }
        if ((Get-IniValue $ak "Keys" $key) -ne "applied") { return "" }
        if ($gameProc) {
            try { if ((Get-Item -LiteralPath $ackPath).LastWriteTime -lt $gameProc.StartTime) { return "" } } catch { }
        }
        return "request seq $seq"
    } catch { return "" }
}

# v3.72 ST372 (Codex N01): the protocol keeps only the LATEST request and ack, so Get-TsKeyLive cannot see an older overlay (apply A, apply
# B: A is still resident) or a deferred key that loaded later. SH4 Refined 3.72 lists what its overlay holds in session.ini ([Overlay]
# count= / keys=, up to 24, refreshed every 2 s). Returns "" = the probe key is not in the overlay; else a plain reason to stop:
# the key is held, or the list cannot be trusted (an older SH4 Refined has no [Overlay]; more keys than the list shows).
function Get-OverlayHold($sess, [string]$key) {
    $cnt = Get-IniValue $sess "Overlay" "count"
    if ($null -eq $cnt -or "$cnt" -eq "") { return "this SH4 Refined does not list its overlay keys (session.ini has no [Overlay]), so an older preview on the probe key cannot be ruled out" }
    $n = [int](Get-Seq $cnt)
    $ks = @(((Get-IniValue $sess "Overlay" "keys") -split "[,; ]+") | Where-Object { $_ } | ForEach-Object { $_.Trim().ToLowerInvariant() })
    if ($ks -contains $key) { return "the game's overlay already holds a texture for the probe key (an earlier or deferred preview, $n key(s) in the overlay)" }
    if ($n -gt $ks.Count) { return "the game's overlay holds $n key(s) and session.ini lists only $($ks.Count): the probe key cannot be ruled out" }
    return ""
}

# v3.71 Codex PO370-005 (pass 2): is Texture Studio running? Same identity as Install-SH4Refined.ps1 (Test-ToolAnswering): GET /api/state on
# 127.0.0.1 answers a JSON object with a top-level "version" and "instance". Returns the first port that answers, 0 = none.
# The protocol has no cross-process lock: this is checked before the test starts and right before each write; a Texture Studio started
# during the ~10 s of the test is a documented limit.
function Get-TsRunningPort {
    $ports = 8310..8329
    if ($script:LptTsPorts) { $ports = $script:LptTsPorts }
    # v3.70.1 P4: a closed loopback port takes about 2 s to refuse on Windows, so asking the 20 ports one after the other cost 40 s a scan
    # (Texture Studio's first live run: about 2 minutes before the texture was built, 40 s in the revert). Connect to all of them at once,
    # give them 1 s, and ask only the ports that accepted.
    $pend = @()
    foreach ($p in $ports) {
        $c = New-Object Net.Sockets.TcpClient
        $iar = $null
        try { $iar = $c.BeginConnect([Net.IPAddress]::Loopback, [int]$p, $null, $null) } catch { }
        $pend += , @($p, $c, $iar)
    }
    $until = (Get-Date).AddMilliseconds(1000)
    $open = @()
    foreach ($e in $pend) {
        if ($null -eq $e[2]) { continue }
        $ms = [Math]::Max(0, [int](($until - (Get-Date)).TotalMilliseconds))
        $done = $false
        try { $done = $e[2].AsyncWaitHandle.WaitOne($ms) } catch { }
        if ($done) { try { $e[1].EndConnect($e[2]); $open += $e[0] } catch { } }
    }
    foreach ($e in $pend) { try { $e[1].Close() } catch { } }
    $ports = $open
    foreach ($p in $ports) {
        $resp = $null
        $rd = $null
        try {
            $req = [System.Net.HttpWebRequest]::Create("http://127.0.0.1:$p/api/state")
            $req.Method = "GET"
            $req.Proxy = $null
            $req.Timeout = 2000
            $req.ReadWriteTimeout = 2000
            $req.KeepAlive = $false
            $resp = $req.GetResponse()
            $rd = New-Object System.IO.StreamReader($resp.GetResponseStream())
            $body = $rd.ReadToEnd().TrimStart()
            if ($body.StartsWith("{")) {
                $j = $null
                try { $j = $body | ConvertFrom-Json } catch { $j = $null }
                if ($j) {
                    $names = @($j.PSObject.Properties | ForEach-Object { $_.Name })
                    if (($names -contains "version") -and ($names -contains "instance")) { return $p }
                }
            }
        } catch { } finally {
            if ($rd) { $rd.Dispose() }
            if ($resp) { $resp.Close() }
        }
    }
    return 0
}

# The revert request: only while request.ini is still this test's own poke (else a newer Texture Studio request would be replaced).
# Returns the revert's seq, 0 = not sent.
# v3.71 R01 (Codex Sol audit): while this test holds PokeDir/request.lock (Texture Studio 1.19.0 cannot write meanwhile) the seq check alone
# decides: a Texture Studio started during the look step must not leave the checkerboard on the probe. The port check stays for a run
# without the lock.
function Send-RevertRequest([string]$reqPath, [string]$ackPath, [string]$key, [UInt64]$ourSeq, $log, [bool]$lockHeld = $false) {
    $tsp = 0
    if (-not $lockHeld) { $tsp = Get-TsRunningPort }
    if ($tsp) {
        $log.Add("note: SH4 Texture Studio is running now (127.0.0.1:$tsp): no revert sent, so as not to write into its request.ini; its next request governs the overlay")
        return [UInt64]0
    }
    $cur = Get-TsFlight $reqPath $ackPath
    if ($cur.Seq -ne $ourSeq) {
        $log.Add("note: request.ini is not this test's poke any more (seq $($cur.Seq)): no revert sent; Texture Studio's request governs the overlay now")
        return [UInt64]0
    }
    $unixMs = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
    $seq2 = [UInt64]($ourSeq + [UInt64]1)
    if ($unixMs -gt $seq2) { $seq2 = $unixMs }
    $req = "[Request]`r`nseq=$seq2`r`naction=revert`r`nkeys=$key`r`n"
    Write-Atomic $reqPath ([Text.Encoding]::ASCII.GetBytes($req))
    return $seq2
}

# ---------------------------------------------------------------- the shared request lock (v3.70.1, agreed with SH4 Texture Studio 2026-12-03)
# PokeDir\request.lock: CreateFile GENERIC_WRITE, share 0, OPEN_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE. The enum values are spelled out: the string
# form ('OpenOrCreate', 'Write', 'None', 4096, 'DeleteOnClose') binds in PowerShell to the (..., bufferSize, bool useAsync) overload ('DeleteOnClose' -> $true),
# the file is then NOT deleted on close. The file is never deleted by hand (closing
# the last handle deletes it, also when this process is killed); a leftover file nobody holds does not block. Held from before the first
# <key>.dds write until the revert's final ack, so Texture Studio cannot send between the poke and the revert.
# Returns @{ Stream = <FileStream or $null>; Status = "ok" | "busy" | "error"; Detail = <text> }
function Open-RequestLock([string]$pokeDir, [int]$busySeconds) {
    $p = Join-Path $pokeDir "request.lock"
    $t0 = Get-Date
    $denied = $null
    while ($true) {
        try {
            $fs = [IO.FileStream]::new($p, [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::Write, [IO.FileShare]::None, 4096, [IO.FileOptions]::DeleteOnClose)
            return @{ Stream = $fs; Status = "ok"; Detail = $p }
        } catch [IO.IOException] {
            $code = $_.Exception.HResult -band 0xFFFF
            if ($code -ne 32 -and $code -ne 33) { return @{ Stream = $null; Status = "error"; Detail = "$p could not be opened: $($_.Exception.Message)" } }  # not a sharing / lock violation
            if (((Get-Date) - $t0).TotalSeconds -ge $busySeconds) { return @{ Stream = $null; Status = "busy"; Detail = $p } }
        } catch [UnauthorizedAccessException] {
            # Windows answers "access denied" for a file another process is deleting right now (its handle just closed): wait a moment, then report plainly
            if ($null -eq $denied) { $denied = Get-Date }
            if (((Get-Date) - $denied).TotalSeconds -ge 1.5) { return @{ Stream = $null; Status = "error"; Detail = "$p could not be opened: $($_.Exception.Message)" } }
        } catch {
            return @{ Stream = $null; Status = "error"; Detail = "$p could not be opened: $($_.Exception.Message)" }
        }
        Start-Sleep -Milliseconds 100
    }
}

# ---------------------------------------------------------------- the test
function Invoke-LiveTest([string]$game, [string]$pokeArg, [string]$logFile, [string]$procName, [int]$look, [int]$lockWaitSeconds = 5) {
    $log = New-Object Collections.Generic.List[string]
    $fails = 0
    $stamp = (Get-Date).ToString("yyyy-MM-dd HH:mm:ss")
    $log.Add("SH4 Refined - Test Live Preview, $stamp")
    $log.Add("game folder: $game")
    $log.Add("note: if SH4 Texture Studio had this probe key live, the probe and its revert replace that overlay until you press Send again in Texture Studio. Run this test before Texture Studio's Live.")
    $result = 1
    $restore = $null
    $ddsPath = $null
    $pokeSent = $false      # v3.70 Codex PO370-006: the poke may be live from the moment its request is written
    $revertSent = $false
    $ourSeq = [UInt64]0
    $reqPath = $null
    $ackPath = $null
    $key = $null
    $lockStream = $null     # v3.70.1: PokeDir\request.lock, held from before the first write to the end (the finally block disposes it)
    try {
        if ($look -lt 0 -or $look -gt 600) {  # v3.70 Codex PO370-006: before anything is sent (a negative value made Start-Sleep throw after the poke)
            $log.Add("FAIL step 1: -LookSeconds $look is out of range (0 to 600). Nothing was sent.")
            return 1
        }
        # v3.71 Codex PO370-005 (pass 2): never run beside a running Texture Studio (nothing is written; the protocol has no lock)
        $tsp = Get-TsRunningPort
        if ($tsp) {
            $log.Add("FAIL step 1: SH4 Texture Studio is running (it answers on 127.0.0.1:$tsp). Close SH4 Texture Studio first, then run this test. Nothing was written.")
            Write-Host "Close SH4 Texture Studio first: it shares the poke folder with this test, and the test refuses to run while it is open." -ForegroundColor Yellow
            return 2
        }
        Write-Host "Testing the live preview... (Texture Studio is closed: good)"
        # PokeDir: a -PokeDir argument, else SH4Refined.ini [Textures] PokeDir, else Texture Studio's own folder
        $iniPath = $null
        foreach ($p in @((Join-Path $game "SH4Refined\SH4Refined.ini"), (Join-Path $game "SH4Refined.ini"))) {
            if (Test-Path -LiteralPath $p) { $iniPath = $p; break }
        }
        $pd = $pokeArg
        if ($iniPath) {
            $ini = Read-IniFile $iniPath
            $poke = Get-IniValue $ini "Textures" "Poke"
            if ($null -ne $poke -and (($poke -split ";")[0].Trim()) -eq "0") {
                $log.Add("FAIL step 1: [Textures] Poke=0 in $iniPath. Set Poke=1, restart the game, load a save and run this again.")
                return 1
            }
            if (-not $pd) {
                $v = Get-IniValue $ini "Textures" "PokeDir"
                if ($v) { $pd = ($v -split ";")[0].Trim() }
            }
        }
        if (-not $pd) { $pd = Join-Path $game "SH4Refined\Texture Studio\app\data\poke" }
        elseif (-not [IO.Path]::IsPathRooted($pd)) { $pd = Join-Path $game $pd }
        $log.Add("PokeDir: $pd")
        # 1. the game and the receiver
        $sessPath = Join-Path $pd "session.ini"
        $running = @(Get-Process -Name $procName -ErrorAction SilentlyContinue)
        if ($running.Count -eq 0) {
            $log.Add("FAIL step 1: the game is not running. Start Silent Hill 4 with SH4 Refined 3.70 or later, load a save, then run this again.")
            return 1
        }
        if (-not (Test-Path -LiteralPath $sessPath)) {
            $log.Add("FAIL step 1: no session.ini in PokeDir: SH4 Refined's receiver is not on. Check SH4Refined.log for 'texture poke:' (Poke=1, textures\exclude.txt, Texture Studio installed or PokeDir set), restart the game and load a save.")
            return 1
        }
        $sess = Read-IniFile $sessPath
        $hb = Get-Seq (Get-IniValue $sess "Session" "heartbeat")
        $now = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
        $age = $now - [Int64]$hb
        $spid = Get-Seq (Get-IniValue $sess "Session" "pid")
        $build = Get-IniValue $sess "Session" "build"
        $proc = Get-Process -Id ([int]$spid) -ErrorAction SilentlyContinue
        if ($age -gt 15 -or $age -lt -15) {
            $log.Add("FAIL step 1: session.ini's heartbeat is $age s old: the receiver is not running now. Start the game (or wait until it has loaded), load a save, run this again.")
            return 1
        }
        if (-not $proc -or $proc.ProcessName -ne $procName) {
            $log.Add("FAIL step 1: session.ini names process $spid, which is not '$procName'. Restart the game and run this again.")
            return 1
        }
        $log.Add("PASS step 1: the game runs (pid $spid, SH4 Refined $build), heartbeat $age s old")
        # v3.70.1: the shared lock, before anything is read for the decision to write and held to the end (the finally block)
        $lk = Open-RequestLock $pd $lockWaitSeconds
        if ($lk.Status -eq "busy") {
            $log.Add("FAIL step 1: Texture Studio is sending to the game right now: close its Live view or wait, then run this test again. ($($lk.Detail) is held by another process; nothing was written.)")
            Write-Host "Texture Studio is sending to the game right now: close its Live view or wait, then run this test again." -ForegroundColor Red
            return 3
        }
        if ($lk.Status -ne "ok") {
            $log.Add("FAIL step 1: $($lk.Detail). Nothing was written.")
            Write-Host "FAIL: $($lk.Detail)" -ForegroundColor Red
            return 1
        }
        $lockStream = $lk.Stream
        $log.Add("PASS step 1b: holding $($lk.Detail) (shared with SH4 Texture Studio) for this test")
        # Texture Studio in flight? (its request newer than the last ack and under 130 s old)
        $reqPath = Join-Path $pd "request.ini"
        $ackPath = Join-Path $pd "ack.ini"
        $fl = Get-TsFlight $reqPath $ackPath
        $lastSeq = $fl.Seq
        if ($fl.InFlight) {
            $log.Add("FAIL step 1: SH4 Texture Studio has a preview in flight (request seq $($fl.Seq), last ack $($fl.AckSeq), $([int]$fl.Age) s ago). Wait until it shows its result (or close its Live dialog), then run this again.")
            return 2
        }
        if ($fl.Stale) { $log.Add("note: an old request.ini (seq $($fl.Seq), $([int]$fl.Age) s old, never acknowledged) is stale: ignored") }
        # 2. the probe
        $key = Get-IniValue $sess "Probe" "key"
        if (-not $key) {
            $why = Get-IniValue $sess "Probe" "why"
            $log.Add("FAIL step 2: session.ini has no probe texture ($why). Load a save, walk into a room (Room 302 is best), wait 2 s and run this again.")
            return 1
        }
        $w = [int](Get-Seq (Get-IniValue $sess "Probe" "width")); $h = [int](Get-Seq (Get-IniValue $sess "Probe" "height"))
        $fmt = Get-IniValue $sess "Probe" "format"; $lv = [int](Get-Seq (Get-IniValue $sess "Probe" "levels"))
        if ($key -notmatch '^[0-9a-fA-F]{16}$' -or $w -lt 1 -or $h -lt 1 -or -not $fmt) {
            $log.Add("FAIL step 2: the probe is not readable (key '$key', $w x $h, '$fmt')")
            return 1
        }
        $key = $key.ToLowerInvariant()
        if ($w -gt 2048 -or $h -gt 2048) {  # v3.70.1: a 4096 x 4096 probe is a 22 MB poke: not a quick test
            $log.Add("FAIL step 2: the probe texture is too large for a quick test ($w x $h $fmt). Stand in a lit room (Room 302 is best) so a smaller texture is on screen, wait 2 s and run this again. Nothing was written.")
            Write-Host "The probe texture is too large ($w x $h): stand in a lit room, wait 2 s and run this test again." -ForegroundColor Yellow
            return 1
        }
        $live = Get-TsKeyLive $reqPath $ackPath $key $proc
        if (-not $live) {  # v3.72 ST372 (Codex N01): the older overlay keys too (session.ini [Overlay]); not provable = stop with the reason
            $hold = Get-OverlayHold $sess $key
            if ($hold) {
                $log.Add("FAIL step 2: $hold. Nothing was written (this test would replace that texture, and its revert puts the original back, not the preview). Stop the preview in Texture Studio (revert all), re-enter the room and run this again.")
                Write-Host "Not safe to test: $hold." -ForegroundColor Yellow
                return 2
            }
        }
        if ($live) {
            $log.Add("FAIL step 2: SH4 Texture Studio has a live preview on the probe key $key ($live, acknowledged as applied). This test would replace it (and its revert puts the original back, not Texture Studio's texture). Stop the preview in Texture Studio (or send its revert), then run this again. Nothing was written.")
            Write-Host "Texture Studio has a live preview on the probe texture: stop it there first, then run this test again." -ForegroundColor Yellow
            return 2
        }
        $log.Add("PASS step 2: probe $key, $w x $h $fmt, $lv level(s), pool $(Get-IniValue $sess 'Probe' 'pool'), drawn $(Get-IniValue $sess 'Probe' 'drawn')")
        # 3. the checkerboard and the request
        Write-Host "Building the test texture..."
        $dds = New-CheckerDds $w $h $fmt $lv
        $md5 = Get-Md5Hex $dds
        # v3.70 Codex PO370-005: Texture Studio may have written a request since step 1: look again before the shared <key>.dds is replaced,
        # and once more right before request.ini is (no lock exists in the protocol: the window is this narrow, not closed)
        $fl = Get-TsFlight $reqPath $ackPath
        if ($fl.Seq -ne $lastSeq -or $fl.InFlight) {
            $log.Add("FAIL step 3: SH4 Texture Studio wrote a request (seq $($fl.Seq)) while this test prepared. Nothing was written; run this again when it is done.")
            return 2
        }
        $tsp = Get-TsRunningPort
        if ($tsp) {
            $log.Add("FAIL step 3: SH4 Texture Studio started (127.0.0.1:$tsp) while this test prepared. Nothing was written. Close SH4 Texture Studio first, then run this test.")
            return 2
        }
        $ddsPath = Join-Path $pd "$key.dds"
        if (Test-Path -LiteralPath $ddsPath) { $restore = [IO.File]::ReadAllBytes($ddsPath) }
        Write-Atomic $ddsPath $dds
        if ($script:LptBeforePublish) { & $script:LptBeforePublish }  # self-test hook
        $tsp = Get-TsRunningPort
        if ($tsp) {
            $log.Add("FAIL step 3: SH4 Texture Studio started (127.0.0.1:$tsp) just before this test's poke. request.ini was not written. Close SH4 Texture Studio first, then run this test.")
            return 2
        }
        $fl = Get-TsFlight $reqPath $ackPath
        if ($fl.Seq -ne $lastSeq -or $fl.InFlight) {
            $log.Add("FAIL step 3: SH4 Texture Studio wrote a request (seq $($fl.Seq)) just before this test's poke. Its request.ini was not replaced; run this again when it is done.")
            return 2
        }
        $unixMs = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()
        $seq = $unixMs  # Texture Studio's rule: max(last + 1, unix ms)
        if ($lastSeq + [UInt64]1 -gt $unixMs) { $seq = [UInt64]($lastSeq + [UInt64]1) }
        $req = "[Request]`r`nseq=$seq`r`naction=poke`r`nkeys=$key`r`n[Files]`r`n$key=md5:$md5,bytes:$($dds.Length)`r`n"
        $ourSeq = $seq
        $pokeSent = $true
        Write-Atomic $reqPath ([Text.Encoding]::ASCII.GetBytes($req))
        $log.Add("PASS step 3: wrote $key.dds ($($dds.Length) bytes, md5 $md5) and request.ini (seq $seq, poke)")
        # 4. the ack
        $ack = Wait-Ack $ackPath $seq $FirstAckSeconds $BusyAckSeconds $log
        if (-not $ack) { $log.Add("FAIL step 4: no ack.ini for seq $seq. Is the game paused or minimized? Check SH4Refined.log for 'texture poke:'."); $fails++ }
        else {
            $kr = Get-IniValue $ack "Keys" $key
            if ($kr -eq "applied") {
                $log.Add("PASS step 4: poke applied ($kr)")
                # 5. look
                Write-Host ""
                Write-Host "LOOK AT THE SCREEN NOW: one surface is a magenta and white checkerboard ($look s)." -ForegroundColor Yellow
                Write-Host ""
                $log.Add("step 5: told to look at the screen for $look s (a magenta and white checkerboard on one surface); this script cannot see the screen")
                if ($script:LptDuringLook) { & $script:LptDuringLook }  # self-test hook: something happens while the test shows the checkerboard
                if ($script:LptFailAfterPoke) { throw "self-test: forced failure after the poke" }  # self-test hook
                Start-Sleep -Seconds $look
            } else {
                $msg = "the receiver answered $kr"
                if ($kr -like "pending:size*") { $msg += " (the live texture changed size since the probe: run this again)" }
                if ($kr -like "pending:notloaded*") { $msg += " (the probe texture was unloaded: run this again in the room)" }
                if ($kr -like "refused:*") { $msg += " (see SH4Refined.log, 'texture poke:')" }
                $log.Add("FAIL step 4: $msg"); $fails++
            }
        }
        # 6. revert
        $revertSent = $true
        $seq2 = Send-RevertRequest $reqPath $ackPath $key $ourSeq $log ($null -ne $lockStream)
        if ($seq2 -eq 0) { $log.Add("FAIL step 6: the revert was not sent (see the note above): the probe may still show the checkerboard until Texture Studio's next request"); $fails++ }
        else {
        $ack2 = Wait-Ack $ackPath $seq2 $FirstAckSeconds $BusyAckSeconds $log
        if (-not $ack2) { $log.Add("FAIL step 6: no ack.ini for the revert (seq $seq2)"); $fails++ }
        else {
            $kr2 = Get-IniValue $ack2 "Keys" $key
            if ($kr2 -eq "applied") { $log.Add("PASS step 6: revert applied: the surface is back as it was") }
            else { $log.Add("FAIL step 6: the revert answered $kr2 (it shows as before after re-entering the room)"); $fails++ }
        }
        }
        if ($fails -eq 0) { $result = 0 }
    } catch {
        $log.Add("FAIL: $($_.Exception.Message)")
        $result = 1
    } finally {
        if ($pokeSent -and -not $revertSent) {  # v3.70 Codex PO370-006: an exit after the poke was sent: take the overlay back
            $revertSent = $true
            try {
                $s2 = Send-RevertRequest $reqPath $ackPath $key $ourSeq $log ($null -ne $lockStream)
                if ($s2 -ne 0) {
                    $a2 = Wait-Ack $ackPath $s2 $FirstAckSeconds $BusyAckSeconds $log
                    if ($a2 -and (Get-IniValue $a2 "Keys" $key) -eq "applied") { $log.Add("cleanup: revert applied after the failure above") }
                    else { $log.Add("FAIL cleanup: the revert after the failure above was not confirmed: the probe may still show the checkerboard (re-enter the room)") }
                }
            } catch { $log.Add("FAIL cleanup: could not send the revert ($($_.Exception.Message))") }
            $result = 1
        }
        if ($ddsPath) {
            try {
                if ($null -ne $restore) { Write-Atomic $ddsPath $restore; $log.Add("put back the $([IO.Path]::GetFileName($ddsPath)) that was in PokeDir before") }
                elseif (Test-Path -LiteralPath $ddsPath) { Remove-Item -LiteralPath $ddsPath -Force }
            } catch { $log.Add("note: could not tidy $ddsPath ($($_.Exception.Message))") }
        }
        # v3.70.1: the lock goes last of the shared-folder work (the dds is put back above); DeleteOnClose removes the file, never by hand
        if ($lockStream) { try { $lockStream.Dispose() } catch { } ; $lockStream = $null }
        # v3.70 Codex PO370-007: what was proven is the receiver and the apply path (acks); the screen is the user's to confirm
        if ($result -eq 0) { $log.Add("RESULT: PASS - the receiver applied the poke and the revert (both acknowledged). Whether the checkerboard really showed is not checked by this script: if you did not see it, the preview does not work for you yet.") }
        else { $log.Add("RESULT: FAIL - see the FAIL lines above.") }
        try {
            $dir = Split-Path -Parent $logFile
            if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
            [IO.File]::WriteAllLines($logFile, $log.ToArray())
        } catch { Write-Host "could not write $logFile" }
        foreach ($l in $log) { Write-Host $l }
    }
    return $result
}

function Wait-Ack([string]$ackPath, [UInt64]$seq, [int]$first, [int]$busy, $log) {
    $t0 = Get-Date
    $limit = $first
    $sawBusy = $false
    while (((Get-Date) - $t0).TotalSeconds -lt $limit) {
        Start-Sleep -Milliseconds 100
        if (-not (Test-Path -LiteralPath $ackPath)) { continue }
        try { $a = Read-IniFile $ackPath } catch { continue }
        if ((Get-Seq (Get-IniValue $a "Ack" "seq")) -ne $seq) { continue }
        try { $text = ([IO.File]::ReadAllText($ackPath) -replace "`r", "").Trim() -replace "`n", " | " } catch { continue }  # v3.70.1: the receiver may be replacing ack.ini right now
        $st = Get-IniValue $a "Ack" "status"
        $isBusy = $false
        if ($st -eq "pending" -and $a.ContainsKey("keys")) { foreach ($k in @($a["keys"].get_Keys())) { if ($a["keys"][$k] -eq "pending:busy") { $isBusy = $true } } }
        if ($isBusy) {
            if (-not $sawBusy) { $log.Add("ack (first, busy): $text"); $sawBusy = $true; $limit = $first + $busy }
            continue
        }
        $log.Add("ack: $text")
        return $a
    }
    return $null
}

# ---------------------------------------------------------------- the self-test (a stand-in receiver, no game)
$FakeReceiver = @'
param([string]$PokeDir, [string]$Format, [int]$W, [int]$H, [int]$Levels, [int]$BusyMs, [int]$Seconds, [int]$Heartbeat)
$ErrorActionPreference = "Stop"
$key = "28ae5b01237f3457"
$last = [UInt64]0
$req = Join-Path $PokeDir "request.ini"
if (Test-Path $req) { foreach ($l in [IO.File]::ReadAllLines($req)) { if ($l -match '^\s*seq\s*=\s*(\d+)') { $last = [UInt64]$Matches[1] } } }
function W([string]$name, [string]$text) {
    $p = Join-Path $PokeDir $name; $t = "$p.tmp"
    [IO.File]::WriteAllText($t, $text)
    if (Test-Path $p) { [IO.File]::Replace($t, $p, [NullString]::Value) } else { [IO.File]::Move($t, $p) }
}
# v3.72 ST372 (Codex N01): $env:LPT_FAKE_OVERLAY = the stand-in's [Overlay] keys (comma list; "old" = no [Overlay] section, like SH4 Refined 3.71)
function OverlayText { $o = $env:LPT_FAKE_OVERLAY; if ($o -eq "old") { return "" }; $ks = @($o -split "," | Where-Object { $_ }); return "`r`n[Overlay]`r`ncount=$($ks.Count)`r`nkeys=$($ks -join ',')`r`n" }
function Beat { W "session.ini" ("[Session]`r`nprotocol=1`r`ngame=x`r`npid=$PID`r`nheartbeat=$([DateTimeOffset]::UtcNow.ToUnixTimeSeconds() + $Heartbeat)`r`nbuild=3.70.0`r`n`r`n[Capabilities]`r`nactions=poke,revert,revert_all`r`n`r`n[Probe]`r`nkey=$key`r`nwidth=$W`r`nheight=$H`r`nformat=$Format`r`nlevels=$Levels`r`npool=DEFAULT`r`ndrawn=1`r`n" + (OverlayText)) }
function Expect([string]$fmt, [int]$w, [int]$h, [int]$lv) {
    $blk = 0; if ($fmt -eq "DXT1") { $blk = 8 } elseif ($fmt -eq "DXT3" -or $fmt -eq "DXT5") { $blk = 16 }
    $n = 128
    for ($i = 0; $i -lt $lv; $i++) {
        if ($blk) { $n += [Math]::Max(1, [Math]::Floor(($w + 3) / 4)) * [Math]::Max(1, [Math]::Floor(($h + 3) / 4)) * $blk } else { $n += $w * $h * 4 }
        $w = [Math]::Max(1, [Math]::Floor($w / 2)); $h = [Math]::Max(1, [Math]::Floor($h / 2))
    }
    return $n
}
$t0 = Get-Date
$lastBeat = [DateTime]::MinValue
while (((Get-Date) - $t0).TotalSeconds -lt $Seconds) {
    if (((Get-Date) - $lastBeat).TotalMilliseconds -ge 1000) { Beat; $lastBeat = Get-Date }
    Start-Sleep -Milliseconds 100
    if (-not (Test-Path $req)) { continue }
    $seq = [UInt64]0; $action = ""; $keys = ""; $files = @{}
    try { $lines = [IO.File]::ReadAllLines($req) } catch { continue }
    foreach ($l in $lines) {
        if ($l -match '^\s*seq\s*=\s*(\d+)') { $seq = [UInt64]$Matches[1] }
        elseif ($l -match '^\s*action\s*=\s*(\S+)') { $action = $Matches[1] }
        elseif ($l -match '^\s*keys\s*=\s*(\S+)') { $keys = $Matches[1] }
        elseif ($l -match '^\s*([0-9a-f]{16})\s*=\s*md5:([0-9a-f]{32}),bytes:(\d+)') { $files[$Matches[1]] = @($Matches[2], [int64]$Matches[3]) }
    }
    if ($seq -le $last) { continue }
    $last = $seq
    $res = "applied"
    if ($keys -ne $key) { $res = "refused:key" }
    elseif ($action -eq "poke") {
        $p = Join-Path $PokeDir "$key.dds"
        if (-not $files.ContainsKey($key)) { $res = "refused:md5" }
        elseif (-not (Test-Path $p)) { $res = "refused:bytes" }
        else {
            $b = [IO.File]::ReadAllBytes($p)
            $m = [Security.Cryptography.MD5]::Create()
            $hex = (($m.ComputeHash($b) | ForEach-Object { $_.ToString("x2") }) -join "")
            $hh = [BitConverter]::ToInt32($b, 12); $ww = [BitConverter]::ToInt32($b, 16); $ll = [BitConverter]::ToInt32($b, 28)
            $fcc = [Text.Encoding]::ASCII.GetString($b, 84, 4)
            $pff = [BitConverter]::ToInt32($b, 80); $am = [BitConverter]::ToInt32($b, 104)
            $f = $fcc
            if (($pff -band 0x40) -ne 0) { if (($pff -band 1) -and $am -eq -16777216) { $f = "A8R8G8B8" } else { $f = "X8R8G8B8" } }
            if ($b.Length -ne $files[$key][1]) { $res = "refused:bytes" }
            elseif ($hex -ne $files[$key][0]) { $res = "refused:md5" }
            elseif ([Text.Encoding]::ASCII.GetString($b, 0, 4) -ne "DDS " -or $ww -ne $W -or $hh -ne $H -or $ll -ne $Levels -or $f -ne $Format) { $res = "pending:size" }
            elseif ($b.Length -ne (Expect $Format $W $H $Levels)) { $res = "refused:dds" }
        }
        if ($BusyMs -gt 0 -and $res -eq "applied") {
            W "ack.ini" "[Ack]`r`nseq=$seq`r`nstatus=pending`r`npid=$PID`r`n[Keys]`r`n$key=pending:busy`r`n"
            Start-Sleep -Milliseconds $BusyMs
        }
    } elseif ($action -ne "revert") { $res = "refused:key" }
    $st = "applied"; if ($res -like "pending*") { $st = "pending" } elseif ($res -like "refused*") { $st = "refused" }
    W "ack.ini" "[Ack]`r`nseq=$seq`r`nstatus=$st`r`npid=$PID`r`n[Keys]`r`n$key=$res`r`n"
}
'@

function Invoke-SelfTest {
    $root = Join-Path ([IO.Path]::GetTempPath()) ("sh4r_lpt_selftest_" + [Guid]::NewGuid().ToString("N").Substring(0, 8))
    $game = Join-Path $root "game"
    $pd = Join-Path $game "SH4Refined\Texture Studio\app\data\poke"
    New-Item -ItemType Directory -Path $pd -Force | Out-Null
    New-Item -ItemType Directory -Path (Join-Path $game "textures") -Force | Out-Null
    [IO.File]::WriteAllText((Join-Path $game "textures\keep.txt"), "the game's textures folder: never touched")
    [IO.File]::WriteAllText((Join-Path $game "SH4Refined\SH4Refined.ini"), "[Textures]`r`nPoke=1`r`nPokeDir=`r`n")
    $fr = Join-Path $root "fake_receiver.ps1"
    [IO.File]::WriteAllText($fr, $FakeReceiver)
    $logFile = Join-Path $game "SH4Refined\logs\live_preview_test.txt"
    $me = (Get-Process -Id $PID).ProcessName
    $results = New-Object Collections.Generic.List[string]
    $bad = 0
    function Start-Fake([string]$fmt, [int]$w, [int]$h, [int]$lv, [int]$busyMs, [int]$hbOffset) {
        $a = "-NoProfile -ExecutionPolicy Bypass -File `"$fr`" -PokeDir `"$pd`" -Format $fmt -W $w -H $h -Levels $lv -BusyMs $busyMs -Seconds 40 -Heartbeat $hbOffset"
        $p = Start-Process -FilePath "powershell.exe" -ArgumentList $a -WindowStyle Hidden -PassThru
        for ($i = 0; $i -lt 100 -and -not (Test-Path -LiteralPath (Join-Path $pd "session.ini")); $i++) { Start-Sleep -Milliseconds 100 }
        Start-Sleep -Milliseconds 300
        return $p
    }
    function Stop-Fake($p) {
        try { if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit(3000) | Out-Null } } catch {}
        Remove-Item -LiteralPath (Join-Path $pd "session.ini") -Force -ErrorAction SilentlyContinue
    }
    function Check([string]$name, [bool]$ok, [string]$detail) {
        if ($ok) { $results.Add("PASS $name") } else { $results.Add("FAIL $name :: $detail"); $script:selfBad++ }
    }
    $script:selfBad = 0
    # v3.71 Codex PO370-005 (pass 2): a real Texture Studio on this PC must not disturb the self-test: look on one dead port only
    $dl = New-Object Net.Sockets.TcpListener([Net.IPAddress]::Loopback, 0); $dl.Start(); $deadPort = $dl.LocalEndpoint.Port; $dl.Stop()
    $script:LptTsPorts = @($deadPort)
    function LogText { if (Test-Path -LiteralPath $logFile) { return [IO.File]::ReadAllText($logFile) } return "" }

    # 1. no receiver: says what to do
    Remove-Item -LiteralPath $logFile -Force -ErrorAction SilentlyContinue
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Check "no session.ini -> FAIL step 1 with what to do" (($r -eq 1) -and ((LogText) -match "FAIL step 1: no session.ini")) (LogText)
    # 2. every format, the busy ack followed (DXT1), mipmaps
    foreach ($case in @(@("DXT1", 64, 32, 3, 1500), @("DXT5", 128, 128, 8, 0), @("A8R8G8B8", 40, 24, 2, 0), @("X8R8G8B8", 16, 16, 5, 0), @("DXT3", 8, 8, 4, 0))) {
        $p = Start-Fake $case[0] $case[1] $case[2] $case[3] $case[4] 0
        $r = Invoke-LiveTest $game "" $logFile $me 1
        Stop-Fake $p
        $t = LogText
        $ok = ($r -eq 0) -and ($t -match "PASS step 4: poke applied") -and ($t -match "PASS step 6: revert applied") -and ($t -match "RESULT: PASS") -and ($t -match "not checked by this script") -and ($t -match "note: if SH4 Texture Studio had this probe key live")
        if ($case[4] -gt 0) { $ok = $ok -and ($t -match "ack \(first, busy\):") }
        Check "$($case[0]) $($case[1])x$($case[2]) $($case[3]) level(s)$(if ($case[4]) { ', busy first' })" $ok $t
        Check "$($case[0]): no <key>.dds left in PokeDir" (-not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds"))) "left"
    }
    # 3. Texture Studio in flight (a fresh request newer than the ack): refused, nothing written
    $future = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() + 5000000
    [IO.File]::WriteAllText((Join-Path $pd "request.ini"), "[Request]`r`nseq=$future`r`naction=poke`r`nkeys=e07cef893127f481`r`n")
    [IO.File]::WriteAllText((Join-Path $pd "ack.ini"), "[Ack]`r`nseq=5`r`nstatus=applied`r`n[Keys]`r`n")
    $p = Start-Fake "DXT1" 64 64 1 0 0
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Stop-Fake $p
    $reqNow = [IO.File]::ReadAllText((Join-Path $pd "request.ini"))
    Check "Texture Studio in flight -> refused (rc 2), request.ini untouched" (($r -eq 2) -and ((LogText) -match "preview in flight") -and ($reqNow -match "seq=$future")) (LogText)
    # 4. the same request 200 s old: stale -> runs; the test's seq = that seq + 1 (Texture Studio's rule)
    (Get-Item -LiteralPath (Join-Path $pd "request.ini")).LastWriteTime = (Get-Date).AddSeconds(-200)
    $p = Start-Fake "DXT1" 64 64 1 0 0
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Stop-Fake $p
    $t = LogText
    Check "a stale request.ini (200 s) -> runs, logs it stale" (($r -eq 0) -and ($t -match "is stale: ignored")) $t
    Check "seq = max(last + 1, unix ms)" ($t -match "request.ini \(seq $($future + 1), poke\)") $t
    # 5. a stale heartbeat
    $p = Start-Fake "DXT1" 64 64 1 0 -60
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Stop-Fake $p
    Check "heartbeat 60 s old -> FAIL step 1" (($r -eq 1) -and ((LogText) -match "heartbeat is \d+ s old")) (LogText)
    # 6. Texture Studio's own <key>.dds is put back afterwards
    $ts = [byte[]](1..200 | ForEach-Object { [byte]($_ % 256) })
    [IO.File]::WriteAllBytes((Join-Path $pd "28ae5b01237f3457.dds"), $ts)
    $p = Start-Fake "DXT5" 32 32 1 0 0
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Stop-Fake $p
    $back = [IO.File]::ReadAllBytes((Join-Path $pd "28ae5b01237f3457.dds"))
    Check "Texture Studio's <key>.dds put back" (($r -eq 0) -and ($back.Length -eq 200) -and ($back[5] -eq 6)) (LogText)
    Remove-Item -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds") -Force  # test 6's stand-in Texture Studio file: gone, so the next checks see only what this test leaves
    # 6b. v3.70 Codex PO370-006: -LookSeconds out of range is refused before anything is sent
    $reqBefore = [IO.File]::ReadAllText((Join-Path $pd "request.ini"))
    $p = Start-Fake "DXT5" 32 32 1 0 0
    $r = Invoke-LiveTest $game "" $logFile $me -1
    Stop-Fake $p
    Check "LookSeconds -1 -> FAIL before the poke, request.ini untouched" (($r -eq 1) -and ((LogText) -match "out of range") -and ([IO.File]::ReadAllText((Join-Path $pd "request.ini")) -eq $reqBefore)) (LogText)
    # 6c. v3.70 Codex PO370-006: a failure after the poke was acknowledged still sends the revert
    $script:LptFailAfterPoke = $true
    $p = Start-Fake "DXT5" 32 32 1 0 0
    $r = Invoke-LiveTest $game "" $logFile $me 1
    Stop-Fake $p
    $script:LptFailAfterPoke = $false
    $t = LogText
    Check "a failure after the poke -> cleanup revert sent and applied, RESULT: FAIL" (($r -eq 1) -and ($t -match "forced failure") -and ($t -match "cleanup: revert applied") -and ($t -match "RESULT: FAIL")) $t
    Check "the failed run left no <key>.dds in PokeDir" (-not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds"))) "left"
    # 6d. v3.70 Codex PO370-005: Texture Studio writes a request between this test's check and its publish -> its request.ini is not replaced
    $script:LptBeforePublish = {
        $tsSeq = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() + 7000000
        [IO.File]::WriteAllText((Join-Path $pd "request.ini"), "[Request]`r`nseq=$tsSeq`r`naction=poke`r`nkeys=e07cef893127f481`r`n")
    }
    $p = Start-Fake "DXT5" 32 32 1 0 0
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Stop-Fake $p
    $script:LptBeforePublish = $null
    $t = LogText
    $reqTs = [IO.File]::ReadAllText((Join-Path $pd "request.ini"))
    Check "Texture Studio's request between check and publish -> rc 2, its request.ini kept, no <key>.dds left" (($r -eq 2) -and ($t -match "just before this test's poke") -and ($reqTs -match "keys=e07cef893127f481") -and -not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds"))) $t
    [IO.File]::WriteAllText((Join-Path $pd "ack.ini"), "[Ack]`r`nseq=99999999999999999`r`nstatus=applied`r`n[Keys]`r`n")  # the stand-in TS is done
    # 6e. v3.71 Codex PO370-005 (pass 2): Texture Studio running (a fake service answering its identity on a free port in 8320..8329, never 8310)
    #     -> refused before anything is written; and started between the checks (hook) -> nothing written either
    $tsPort = 0
    foreach ($cand in 8320..8329) {
        try { $tl = New-Object Net.Sockets.TcpListener([Net.IPAddress]::Loopback, $cand); $tl.Start(); $tl.Stop(); $tsPort = $cand; break } catch { }
    }
    if (-not $tsPort) { Check "a free test port in 8320..8329 for the fake Texture Studio" $false "none free" }
    else {
        $fakeTs = Join-Path $root "fake_ts.ps1"
        [IO.File]::WriteAllText($fakeTs, @"
`$l = New-Object System.Net.HttpListener
`$l.Prefixes.Add('http://127.0.0.1:$tsPort/')
`$l.Start()
`$end = (Get-Date).AddSeconds(60)
`$t = `$null
while ((Get-Date) -lt `$end) {
    if (-not `$t) { `$t = `$l.GetContextAsync() }
    if (-not `$t.Wait(500)) { continue }
    `$c = `$t.Result
    `$t = `$null
    `$b = [Text.Encoding]::UTF8.GetBytes('{"version":"1.18.2","instance":"selftest"}')
    `$c.Response.ContentType = 'application/json'
    `$c.Response.OutputStream.Write(`$b, 0, `$b.Length)
    `$c.Response.Close()
}
"@)
        function Start-FakeTs {
            $fp = Start-Process -FilePath "powershell.exe" -ArgumentList "-NoProfile -ExecutionPolicy Bypass -File `"$fakeTs`"" -WindowStyle Hidden -PassThru
            for ($i = 0; $i -lt 100 -and -not (Get-TsRunningPortOn $tsPort); $i++) { Start-Sleep -Milliseconds 150 }
            return $fp
        }
        function Get-TsRunningPortOn([int]$port) { $keep = $script:LptTsPorts; $script:LptTsPorts = @($port); $x = Get-TsRunningPort; $script:LptTsPorts = $keep; return $x }
        function Snap-Poke { (Get-ChildItem -LiteralPath $pd -File | Sort-Object Name | ForEach-Object { "$($_.Name):$($_.Length):$(Get-Md5Hex ([IO.File]::ReadAllBytes($_.FullName)))" }) -join "|" }
        $script:LptTsPorts = @($tsPort)
        $fp = Start-FakeTs
        $snapBefore = Snap-Poke
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $beforeBeat = Snap-Poke
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        $t = LogText
        # session.ini is the stand-in receiver's own heartbeat file: compare the files the test could have written
        $tsNames = @("request.ini", "ack.ini", "28ae5b01237f3457.dds")
        $touched = @(Get-ChildItem -LiteralPath $pd -File | Where-Object { $tsNames -contains $_.Name -and $_.LastWriteTime -gt (Get-Date).AddSeconds(-3) })
        Check "Texture Studio running -> refused (rc 2) with 'Close SH4 Texture Studio first', nothing written in PokeDir" (($r -eq 2) -and ($t -match "Close SH4 Texture Studio first, then run this test") -and ($t -match "Nothing was written") -and -not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds")) -and ($t -notmatch "step 3: wrote")) $t
        $req0 = [IO.File]::ReadAllText((Join-Path $pd "request.ini"))
        try { if (-not $fp.HasExited) { $fp.Kill(); $fp.WaitForExit(3000) | Out-Null } } catch { }
        # started between the first check and the writes: the hook starts the fake service, the pre-write recheck must refuse
        $script:LptBeforePublish = { $script:hookFp = Start-FakeTs }
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        $script:LptBeforePublish = $null
        $t = LogText
        try { if ($script:hookFp -and -not $script:hookFp.HasExited) { $script:hookFp.Kill(); $script:hookFp.WaitForExit(3000) | Out-Null } } catch { }
        Check "Texture Studio started just before the poke -> rc 2, request.ini not replaced, no <key>.dds left" (($r -eq 2) -and ($t -match "started \(127.0.0.1:$tsPort\) just before") -and ([IO.File]::ReadAllText((Join-Path $pd "request.ini")) -eq $req0) -and -not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds"))) $t
        # 6f. v3.71 R01: Texture Studio starts DURING the look step (the test holds request.lock): the seq check alone decides -> ONE revert, applied
        $script:LptTsPorts = @($tsPort)
        $script:LptDuringLook = { $script:hookFp = Start-FakeTs }
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $r = Invoke-LiveTest $game "" $logFile $me 1
        Stop-Fake $p
        $script:LptDuringLook = $null
        $t = LogText
        try { if ($script:hookFp -and -not $script:hookFp.HasExited) { $script:hookFp.Kill(); $script:hookFp.WaitForExit(3000) | Out-Null } } catch { }
        $nRev = ([regex]::Matches($t, "PASS step 6: revert applied")).Count
        Check "Texture Studio started during the look step (lock held) -> one revert sent and applied, rc 0, no 'no revert sent'" (($r -eq 0) -and ($nRev -eq 1) -and ($t -notmatch "no revert sent") -and ($t -match "RESULT: PASS") -and -not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds"))) $t
        # 6g. v3.71 R01: a NEWER request.ini appears during the look step (Texture Studio wrote one) -> no revert, its request.ini kept
        $newSeq = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() + 9000000
        $script:LptDuringLook = { [IO.File]::WriteAllText((Join-Path $pd "request.ini"), "[Request]`r`nseq=$newSeq`r`naction=poke`r`nkeys=e07cef893127f481`r`n") }
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $r = Invoke-LiveTest $game "" $logFile $me 1
        Stop-Fake $p
        $script:LptDuringLook = $null
        $t = LogText
        Check "a newer request.ini during the look step -> no revert sent (note), its request.ini kept, rc 1" (($r -eq 1) -and ($t -match "is not this test's poke any more") -and ($t -match "FAIL step 6: the revert was not sent") -and ([IO.File]::ReadAllText((Join-Path $pd "request.ini")) -match "seq=$newSeq")) $t
        # 6h. v3.71 R08: Texture Studio has a live preview on the probe key (poke applied, acknowledged, newer than the game) -> refused in step 2, nothing written
        $liveSeq = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() + 11000000
        $reqLive = "[Request]`r`nseq=$liveSeq`r`naction=poke`r`nkeys=28ae5b01237f3457`r`n"
        [IO.File]::WriteAllText((Join-Path $pd "request.ini"), $reqLive)
        [IO.File]::WriteAllText((Join-Path $pd "ack.ini"), "[Ack]`r`nseq=$liveSeq`r`nstatus=applied`r`n[Keys]`r`n28ae5b01237f3457=applied`r`n")
        $p = Start-Fake "DXT5" 32 32 1 0 0
        [IO.File]::WriteAllText((Join-Path $pd "ack.ini"), "[Ack]`r`nseq=$liveSeq`r`nstatus=applied`r`n[Keys]`r`n28ae5b01237f3457=applied`r`n")  # newer than the game process
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        $t = LogText
        Check "a live Texture Studio preview on the probe key -> FAIL step 2 (rc 2), request.ini untouched, no <key>.dds" (($r -eq 2) -and ($t -match "FAIL step 2: SH4 Texture Studio has a live preview on the probe key") -and ([IO.File]::ReadAllText((Join-Path $pd "request.ini")) -eq $reqLive) -and -not (Test-Path -LiteralPath (Join-Path $pd "28ae5b01237f3457.dds")) -and ($t -notmatch "step 3: wrote")) $t
        # 6i. the same ack older than the game process (a game restart dropped the overlay) -> runs
        $p = Start-Fake "DXT5" 32 32 1 0 0
        (Get-Item -LiteralPath (Join-Path $pd "ack.ini")).LastWriteTime = (Get-Date).AddHours(-1)
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        Check "the acknowledgement is older than the game process -> not live, the test runs (rc 0)" (($r -eq 0) -and ((LogText) -match "PASS step 6: revert applied")) (LogText)
        # 6i2. v3.72 ST372 (Codex N01): an OLDER overlay (A applied, then B: the latest request names only B) holds the probe key -> refused, nothing written;
        # an overlay without the probe key -> runs; a receiver that does not list its overlay (3.71) -> refused with that reason
        $reqBefore = [IO.File]::ReadAllText((Join-Path $pd "request.ini"))
        $env:LPT_FAKE_OVERLAY = "e07cef893127f481,28ae5b01237f3457"
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        $t = LogText
        Check "an older overlay holds the probe key -> FAIL step 2 (rc 2), request.ini untouched" (($r -eq 2) -and ($t -match "overlay already holds a texture for the probe key") -and ([IO.File]::ReadAllText((Join-Path $pd "request.ini")) -eq $reqBefore)) $t
        $env:LPT_FAKE_OVERLAY = "old"
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        $t = LogText
        Check "no [Overlay] in session.ini (older Refined) -> FAIL step 2 (rc 2) with the reason" (($r -eq 2) -and ($t -match "does not list its overlay keys")) $t
        $env:LPT_FAKE_OVERLAY = "e07cef893127f481"
        $p = Start-Fake "DXT5" 32 32 1 0 0
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        Check "an overlay without the probe key -> the test runs (rc 0)" (($r -eq 0) -and ((LogText) -match "PASS step 6: revert applied")) (LogText)
        $env:LPT_FAKE_OVERLAY = $null
        # 6j. the last request is Texture Studio's revert of the key (or another key's poke) -> not live
        $revSeq = [UInt64][DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() + 13000000
        [IO.File]::WriteAllText((Join-Path $pd "request.ini"), "[Request]`r`nseq=$revSeq`r`naction=revert`r`nkeys=28ae5b01237f3457`r`n")
        $p = Start-Fake "DXT5" 32 32 1 0 0
        [IO.File]::WriteAllText((Join-Path $pd "ack.ini"), "[Ack]`r`nseq=$revSeq`r`nstatus=applied`r`n[Keys]`r`n28ae5b01237f3457=applied`r`n")
        $r = Invoke-LiveTest $game "" $logFile $me 0
        Stop-Fake $p
        Check "the last request is a revert of the key -> not live, the test runs (rc 0)" (($r -eq 0) -and ((LogText) -match "PASS step 6: revert applied")) (LogText)
        $script:LptTsPorts = @($deadPort)
    }
    # 7. Poke=0 in the ini
    [IO.File]::WriteAllText((Join-Path $game "SH4Refined\SH4Refined.ini"), "[Textures]`r`nPoke=0`r`n")
    $r = Invoke-LiveTest $game "" $logFile $me 0
    Check "Poke=0 -> FAIL step 1, set Poke=1" (($r -eq 1) -and ((LogText) -match "Poke=0")) (LogText)
    # 8. only PokeDir and the log were written; the textures folder is as it was
    $files = @(Get-ChildItem -LiteralPath $game -Recurse -File | ForEach-Object { $_.FullName.Substring($game.Length + 1) })
    $other = @($files | Where-Object { -not ($_ -like "SH4Refined\Texture Studio\app\data\poke\*") -and $_ -ne "SH4Refined\logs\live_preview_test.txt" -and $_ -ne "SH4Refined\SH4Refined.ini" -and $_ -ne "textures\keep.txt" })
    $leftTmp = @($files | Where-Object { $_ -like "*.tmp" })
    Check "writes only inside PokeDir and the one log file" (($other.Count -eq 0) -and ($leftTmp.Count -eq 0)) ($other + $leftTmp -join ", ")
    Check "the textures folder untouched" (@(Get-ChildItem -LiteralPath (Join-Path $game "textures")).Count -eq 1) "changed"
    if ($FixtureDir) {  # the same writer's files, for the receiver's own parser (test\poke_test.c)
        foreach ($case in @(@("DXT1", 64, 32, 3), @("DXT3", 8, 8, 4), @("DXT5", 128, 128, 8), @("A8R8G8B8", 40, 24, 2), @("X8R8G8B8", 16, 16, 5))) {
            $fd = Join-Path $FixtureDir $case[0]
            New-Item -ItemType Directory -Path $fd -Force | Out-Null
            $dds = New-CheckerDds $case[1] $case[2] $case[0] $case[3]
            $k = "28ae5b01237f3457"
            Write-Atomic (Join-Path $fd "$k.dds") $dds
            $req = "[Request]`r`nseq=$([DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds())`r`naction=poke`r`nkeys=$k`r`n[Files]`r`n$k=md5:$(Get-Md5Hex $dds),bytes:$($dds.Length)`r`n"
            Write-Atomic (Join-Path $fd "request.ini") ([Text.Encoding]::ASCII.GetBytes($req))
            [IO.File]::WriteAllText((Join-Path $fd "expect.txt"), "$($case[1]) $($case[2]) $($case[3])")
        }
        $results.Add("PASS fixtures written to $FixtureDir")
    }
    foreach ($l in $results) { Write-Host $l }
    Write-Host ("self-test: {0} check(s), {1} failed" -f $results.Count, $script:selfBad)
    Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
    if ($script:selfBad) { return 1 }
    return 0
}

# ---------------------------------------------------------------- main
if ($TsPorts.Count -gt 0) { $script:LptTsPorts = $TsPorts }  # test hook (v3.70.1 lock harness)
if ($SelfTest) { exit (Invoke-SelfTest) }
if (-not $GameDir) { $GameDir = Split-Path -Parent (Split-Path -Parent $PSScriptRoot) }  # <game>\SH4Refined\tools -> <game>
if (-not $LogPath) { $LogPath = Join-Path $GameDir "SH4Refined\logs\live_preview_test.txt" }
$rc = Invoke-LiveTest $GameDir $PokeDir $LogPath $ExpectProcess $LookSeconds $LockWaitSeconds
Write-Host ""
Write-Host "The result is in $LogPath"
exit $rc
