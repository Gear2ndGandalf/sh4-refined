<#
.SYNOPSIS
    The setup window of SH4 Refined (v4.0). "Install SH4 Refined.cmd" opens it.
.DESCRIPTION
    This window only shows, asks and starts Install-SH4Refined.ps1, which does all the work. The window itself changes, copies,
    downloads and removes nothing in the game folder.
      Install-SH4Refined.ps1 -Describe <file>      says what is there (reads only)
      Update-SH4Refined.ps1 -Check -Report <file>  looks up the newest versions, only after "Check for updates" (v4.9.0)
      Install-SH4Refined.ps1 ... -WindowDir <dir>  works; its events come in <dir>\events.txt, answers go back as files there
    Exit code 77 = no window could be shown: the .cmd then goes on in text mode. 0 = the window was there.
#>
param(
    # TEST ONLY: draw every page with made-up data into this folder and end (-Scale 1.5 = as at 150 % display scaling).
    [string]$Shot, [double]$Scale = 1.0,
    # TEST ONLY: a file with steps that click through the window, and the file for what came out (see Step-SelfTest).
    [string]$SelfTest, [string]$SelfTestLog,
    # TEST ONLY: a file with more arguments for the installer, one a line; the game / the guide are written there, not started.
    [string]$TestArgs, [string]$TestStart,
    # TEST ONLY: 'nopicture', 'nocodec', 'nofont', 'fail' (no window can be shown)
    [string]$TestMode
)
# the test switches work only beside the tests' own mark, which no package holds (the packer checks what lies here)
if (($Shot -or $SelfTest -or $SelfTestLog -or $TestArgs -or $TestStart -or $TestMode) -and -not [System.IO.File]::Exists([System.IO.Path]::Combine($PSScriptRoot, 'window_tests.on'))) { exit 78 }
Set-StrictMode -Version 2.0
$ErrorActionPreference = 'Stop'
$script:Shown = $false
$script:St = @{ Page = ''; Desc = $null; Game = $null; Found = @(); Mode = 'new'; Runs = @(); Kind = ''; Proc = $null; Job = ''; Dir = ''; Lock = $null; Pos = 0L; Rest = (New-Object byte[] 0)
               End = $null; EndWarn = @(); Warn = @(); Facts = @{}; Answers = @{}; AdminSaid = $false; Ask = $null; Asked = ''; Steps = @(); DescFile = ''; Esc = $null; OverEsc = $null; Leave = $false
               Bar = $null; BarText = $null; StepBox = $null; Parts = @{}; Own = @{}; Note = $null; Picked = ''; Now = ''; Did = @()
               CheckFile = ''; StopButton = $null; RendererWas = $true }

try {
    if ($TestMode -eq 'fail') { throw 'test mode' }
    if (-not [Environment]::UserInteractive -or [System.Diagnostics.Process]::GetCurrentProcess().SessionId -eq 0 -or $env:SSH_CONNECTION) { exit 77 }
    if ([System.Threading.Thread]::CurrentThread.GetApartmentState() -ne 'STA') { exit 77 }
    $script:Engine = [System.IO.Path]::Combine($PSScriptRoot, 'Install-SH4Refined.ps1')
    if (-not [System.IO.File]::Exists($Engine)) { exit 77 }
    Add-Type -AssemblyName PresentationFramework, PresentationCore, WindowsBase

    # ---- colours, letters, the picture -------------------------------------------------------------------------
    $script:Col = @{ text = '#FFE6E0D6'; dim = '#FFB0A79C'; head = '#FFB9D8C4'; sel = '#FFEE7A72'; line = '#FF5A4A42'; btn = '#FF231B18'; main = '#FF5C1A17'
                   btnText = '#FFF2ECE2'; bar = '#FF9E2B25'; barBg = '#FF1B1513'; note = '#FFE0C078'; edge = '#FF9A9187' }
    $script:Conv = New-Object System.Windows.Media.BrushConverter
    function Br([string]$Color) { return $Conv.ConvertFromString($Color) }
    # EB Garamond when its file lies in fonts\ beside this script, else a book face that Windows has
    $face = 'Palatino Linotype, Georgia'
    $fontDir = [System.IO.Path]::Combine($PSScriptRoot, 'fonts')
    if ($TestMode -ne 'nofont' -and [System.IO.Directory]::Exists($fontDir)) { $face = (New-Object Uri($fontDir + '\')).AbsoluteUri.Replace(',', ',,') + '#EB Garamond, ' + $face }

    # The Options menu's own picture out of the package: the part with the door. Windows reads the .dds itself (Windows 8.1 and
    # newer); else a small one is made from the file's colour blocks; else there is none and the ground stays dark.
    function Get-Picture {
        if ($TestMode -eq 'nopicture') { return $null }
        $file = ''
        foreach ($top in 'Game folder files', 'game') {
            $p = [System.IO.Path]::Combine($PSScriptRoot, "$top\SH4Refined\data\widescreen\options_door.dds")
            if ([System.IO.File]::Exists($p)) { $file = $p; break }
        }
        if (-not $file) { return $null }
        try {
            if ($TestMode -eq 'nocodec') { throw 'test mode' }
            $fs = [System.IO.File]::OpenRead($file)
            try {
                $dec = [System.Windows.Media.Imaging.BitmapDecoder]::Create($fs, 'DelayCreation', 'None')
                $fr = $dec.Frames[0]
                foreach ($f in $dec.Frames) { if ($f.PixelHeight -ge 1000 -and $f.PixelHeight -lt $fr.PixelHeight) { $fr = $f } }
                $cut = New-Object System.Windows.Int32Rect([int]($fr.PixelWidth * 0.4076), 0, [int]($fr.PixelWidth * 0.4396), $fr.PixelHeight)
                $b = New-Object System.Windows.Media.Imaging.WriteableBitmap((New-Object System.Windows.Media.Imaging.CroppedBitmap($fr, $cut)))
            } finally { $fs.Dispose() }
            $b.Freeze()
            return $b
        } catch { }
        try { return (Get-SmallPicture $file) } catch { return $null }
    }

    # Without a codec: one dot for each 4 x 4 block of a small copy inside the file (DXT1 only), the middle of its two colours.
    function Get-SmallPicture([string]$File) {
        $fs = [System.IO.File]::OpenRead($File)
        try {
            $h = New-Object byte[] 128
            if ($fs.Read($h, 0, 128) -ne 128 -or [System.Text.Encoding]::ASCII.GetString($h, 84, 4) -ne 'DXT1') { return $null }
            $hh = [BitConverter]::ToInt32($h, 12); $ww = [BitConverter]::ToInt32($h, 16); $n = [math]::Max(1, [BitConverter]::ToInt32($h, 28))
            $at = 128L
            while ($n -gt 1 -and $hh -gt 600) { $at += [long][math]::Ceiling($ww / 4) * [long][math]::Ceiling($hh / 4) * 8; $ww = $ww -shr 1; $hh = $hh -shr 1; $n-- }
            if ($hh -gt 1200) { return $null }
            $bw = [int][math]::Ceiling($ww / 4); $bh = [int][math]::Ceiling($hh / 4)
            $x0 = [int]($bw * 0.4076); $cw = [int]($bw * 0.4396)
            $row = New-Object byte[] ($cw * 8)
            $px = New-Object byte[] ($cw * $bh * 3)
            $o = 0
            for ($y = 0; $y -lt $bh; $y++) {
                [void]$fs.Seek($at + ([long]$y * $bw + $x0) * 8, 'Begin')
                if ($fs.Read($row, 0, $row.Length) -ne $row.Length) { return $null }
                for ($i = 0; $i -lt $row.Length; $i += 8) {
                    $a = $row[$i] + 256 * $row[$i + 1]; $b = $row[$i + 2] + 256 * $row[$i + 3]
                    $px[$o] = (($a -band 31) + ($b -band 31)) * 4
                    $px[$o + 1] = ((($a -shr 5) -band 63) + (($b -shr 5) -band 63)) * 2
                    $px[$o + 2] = (($a -shr 11) + ($b -shr 11)) * 4
                    $o += 3
                }
            }
        } finally { $fs.Dispose() }
        $b = [System.Windows.Media.Imaging.BitmapSource]::Create($cw, $bh, 96, 96, [System.Windows.Media.PixelFormats]::Bgr24, $null, $px, $cw * 3)
        $b.Freeze()
        return $b
    }

    # ---- the window --------------------------------------------------------------------------------------------
    $xaml = @"
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
  Title="SH4 Refined" Width="876" Height="599" MinWidth="480" MinHeight="340" WindowStartupLocation="CenterScreen" UseLayoutRounding="True" Background="#FF0D0D0F">
 <Window.Resources>
  <Style TargetType="TextBlock"><Setter Property="FontFamily" Value="$face"/><Setter Property="FontSize" Value="18"/><Setter Property="Foreground" Value="$($Col.text)"/><Setter Property="TextWrapping" Value="Wrap"/></Style>
  <Style TargetType="CheckBox"><Setter Property="FocusVisualStyle" Value="{x:Null}"/><Setter Property="Margin" Value="0,0,0,8"/>
   <Setter Property="Template"><Setter.Value><ControlTemplate TargetType="CheckBox"><DockPanel Background="Transparent">
     <Border x:Name="b" DockPanel.Dock="Left" Width="22" Height="22" BorderBrush="$($Col.edge)" BorderThickness="1.5" Background="#66000000" VerticalAlignment="Top" Margin="0,3,12,0"><Path x:Name="m" Data="M 3 10 L 8 16 L 17 3" Stroke="$($Col.sel)" StrokeThickness="2.6" Visibility="Hidden"/></Border>
     <ContentPresenter/></DockPanel>
     <ControlTemplate.Triggers><Trigger Property="IsChecked" Value="True"><Setter TargetName="m" Property="Visibility" Value="Visible"/></Trigger><Trigger Property="IsEnabled" Value="False"><Setter TargetName="b" Property="Opacity" Value="0.55"/></Trigger>
      <Trigger Property="IsMouseOver" Value="True"><Setter TargetName="b" Property="BorderBrush" Value="$($Col.sel)"/></Trigger><Trigger Property="IsKeyboardFocused" Value="True"><Setter TargetName="b" Property="BorderBrush" Value="$($Col.btnText)"/><Setter TargetName="b" Property="BorderThickness" Value="3"/></Trigger></ControlTemplate.Triggers></ControlTemplate></Setter.Value></Setter></Style>
  <Style TargetType="Button"><Setter Property="Foreground" Value="$($Col.btnText)"/><Setter Property="Background" Value="$($Col.btn)"/><Setter Property="FontFamily" Value="$face"/><Setter Property="FontSize" Value="19"/><Setter Property="FocusVisualStyle" Value="{x:Null}"/>
   <Setter Property="Template"><Setter.Value><ControlTemplate TargetType="Button"><Border x:Name="b" Background="{TemplateBinding Background}" BorderBrush="$($Col.edge)" BorderThickness="1"><ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center" Margin="{TemplateBinding Padding}"/></Border>
     <ControlTemplate.Triggers><Trigger Property="IsEnabled" Value="False"><Setter TargetName="b" Property="Opacity" Value="0.5"/></Trigger><Trigger Property="IsMouseOver" Value="True"><Setter TargetName="b" Property="BorderBrush" Value="$($Col.sel)"/></Trigger><Trigger Property="IsKeyboardFocused" Value="True"><Setter TargetName="b" Property="BorderBrush" Value="$($Col.btnText)"/><Setter TargetName="b" Property="BorderThickness" Value="2.5"/></Trigger></ControlTemplate.Triggers></ControlTemplate></Setter.Value></Setter></Style>
  <Style x:Key="Link" TargetType="Button"><Setter Property="FontFamily" Value="$face"/><Setter Property="FontSize" Value="16"/><Setter Property="Foreground" Value="$($Col.head)"/><Setter Property="Cursor" Value="Hand"/><Setter Property="FocusVisualStyle" Value="{x:Null}"/>
   <Setter Property="Template"><Setter.Value><ControlTemplate TargetType="Button"><Border x:Name="b" Background="Transparent" BorderBrush="$($Col.head)" BorderThickness="0,0,0,1"><ContentPresenter/></Border>
     <ControlTemplate.Triggers><Trigger Property="IsMouseOver" Value="True"><Setter TargetName="b" Property="BorderBrush" Value="$($Col.sel)"/></Trigger><Trigger Property="IsKeyboardFocused" Value="True"><Setter TargetName="b" Property="BorderBrush" Value="$($Col.btnText)"/><Setter TargetName="b" Property="BorderThickness" Value="2"/></Trigger></ControlTemplate.Triggers></ControlTemplate></Setter.Value></Setter></Style>
  <Style TargetType="ScrollBar"><Setter Property="Width" Value="10"/><Setter Property="MinWidth" Value="10"/><Setter Property="Template"><Setter.Value><ControlTemplate TargetType="ScrollBar"><Border Background="#40000000"><Track x:Name="PART_Track" IsDirectionReversed="True"><Track.Thumb><Thumb><Thumb.Template><ControlTemplate TargetType="Thumb"><Border Background="$($Col.edge)" Margin="2,0"/></ControlTemplate></Thumb.Template></Thumb></Track.Thumb></Track></Border></ControlTemplate></Setter.Value></Setter></Style>
 </Window.Resources>
 <Grid x:Name="Back"><Viewbox Stretch="Uniform"><Grid x:Name="Root" Width="860" Height="560">
  <Grid x:Name="Main"><Grid.ColumnDefinitions><ColumnDefinition Width="290"/><ColumnDefinition/></Grid.ColumnDefinitions>
   <Grid Grid.Column="1" Margin="10,22,26,22"><Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition/><RowDefinition Height="Auto"/></Grid.RowDefinitions>
    <StackPanel><TextBlock x:Name="Head" FontSize="32" Foreground="$($Col.head)"/>
     <DockPanel Margin="0,2,0,12"><Button x:Name="Change" DockPanel.Dock="Right" Style="{StaticResource Link}" Content="Change ..." VerticalAlignment="Bottom" Margin="10,0,0,0"/><TextBlock x:Name="Sub" FontSize="16" Foreground="$($Col.dim)"/></DockPanel><Border Height="1" Background="$($Col.line)"/></StackPanel>
    <ScrollViewer x:Name="BodyView" Grid.Row="1" Margin="0,16,0,8" VerticalScrollBarVisibility="Auto" Focusable="False"><StackPanel x:Name="Body" Margin="0,0,6,0"/></ScrollViewer>
    <TextBox x:Name="Details" Grid.Row="1" Margin="0,16,0,12" IsReadOnly="True" TextWrapping="Wrap" VerticalScrollBarVisibility="Auto" FontFamily="Consolas" FontSize="13" Foreground="$($Col.text)" Background="#E0080606" BorderBrush="$($Col.line)" Padding="6" Visibility="Collapsed" AutomationProperties.Name="Details"/>
    <DockPanel Grid.Row="2" LastChildFill="False"><Button x:Name="More" DockPanel.Dock="Left" Style="{StaticResource Link}" Content="Details" VerticalAlignment="Center"/><StackPanel x:Name="Buttons" Orientation="Horizontal" DockPanel.Dock="Right"/></DockPanel>
   </Grid></Grid>
  <Border x:Name="Over" Background="#B0000000" Visibility="Collapsed"><Border Background="#FF17100E" BorderBrush="$($Col.edge)" BorderThickness="1" VerticalAlignment="Center" HorizontalAlignment="Center" Width="600" MaxHeight="500" Padding="26,22">
   <DockPanel><StackPanel x:Name="OverButtons" DockPanel.Dock="Bottom" HorizontalAlignment="Right" Orientation="Horizontal" Margin="0,20,0,0"/><ScrollViewer VerticalScrollBarVisibility="Auto" Focusable="False"><StackPanel><TextBlock x:Name="OverText" FontSize="19"/><StackPanel x:Name="OverList" Margin="0,8,0,0"/></StackPanel></ScrollViewer></DockPanel></Border></Border>
 </Grid></Viewbox></Grid></Window>
"@
    $script:Win = [System.Windows.Markup.XamlReader]::Parse($xaml)
    $script:Ui = @{}
    foreach ($k in 'Back', 'Root', 'Main', 'Head', 'Sub', 'Change', 'BodyView', 'Body', 'Details', 'More', 'Buttons', 'Over', 'OverText', 'OverList', 'OverButtons') { $Ui[$k] = $Win.FindName($k) }
    $pic = Get-Picture
    if ($pic) {
        $ib = New-Object System.Windows.Media.ImageBrush $pic; $ib.Stretch = 'UniformToFill'; $Ui.Back.Background = $ib
        $gb = New-Object System.Windows.Media.LinearGradientBrush; $gb.StartPoint = '0,0'; $gb.EndPoint = '1,0'
        foreach ($g in @(@('#00000000', 0.20), @('#C0060303', 0.38), @('#D2060303', 1))) { $gb.GradientStops.Add((New-Object System.Windows.Media.GradientStop((Br $g[0]).Color, $g[1]))) }
        $sh = New-Object System.Windows.Controls.Border; $sh.Background = $gb; $sh.IsHitTestVisible = $false
        $Ui.Back.Children.Insert(0, $sh)
        $q = [int]($pic.PixelHeight * 0.3)
        $Win.Icon = New-Object System.Windows.Media.Imaging.CroppedBitmap($pic, (New-Object System.Windows.Int32Rect([int]($pic.PixelWidth * 0.12), [int]($pic.PixelHeight * 0.1), $q, $q)))
    }
    # never larger than the screen: everything inside gets smaller together, nothing is cut
    $area = [System.Windows.SystemParameters]::WorkArea
    $fit = [math]::Min(1.0, [math]::Min(($area.Width - 16) / 876, ($area.Height - 8) / 599))
    $Win.Width = 16 + 860 * $fit; $Win.Height = 39 + 560 * $fit

    # ---- small pieces ------------------------------------------------------------------------------------------
    function Get-Thick([string]$Tst) { return (New-Object System.Windows.ThicknessConverter).ConvertFromString($Tst) }
    function New-Text([string]$Text, [double]$Size = 18, [string]$Color = $Col.text, [string]$Margin = '0,0,0,0') {
        $b = New-Object System.Windows.Controls.TextBlock
        $b.Text = $Text; $b.FontSize = $Size; $b.Foreground = (Br $Color); $b.Margin = (Get-Thick $Margin)
        return $b
    }
    function Add-Body($Thing) { [void]$Ui.Body.Children.Add($Thing) }
    function Set-Name($Thing, [string]$Name) { [System.Windows.Automation.AutomationProperties]::SetName($Thing, $Name) }
    function New-Button([string]$Text, [scriptblock]$Do, [bool]$Main = $false, [bool]$On = $true) {
        $b = New-Object System.Windows.Controls.Button
        $b.Content = $Text; $b.Tag = $Do; $b.IsEnabled = $On; $b.MinWidth = 124; $b.Height = 44; $b.Padding = (Get-Thick '16,0,16,2'); $b.Margin = (Get-Thick '12,0,0,0')
        if ($Main) { $b.Background = (Br $Col.main) }
        $b.Add_Click({ param($Sender, $E) & $Sender.Tag })
        return $b
    }
    function Get-MB([long]$Bytes) {
        if ($Bytes -lt 1MB) { return 'under 1 MB' }
        if ($Bytes -ge 1000MB) { return ([math]::Round($Bytes / 1GB, 1)).ToString('0.0', [System.Globalization.CultureInfo]::InvariantCulture) + ' GB' }
        return ([math]::Round($Bytes / 1MB)).ToString('N0', [System.Globalization.CultureInfo]::InvariantCulture) + ' MB'
    }
    function Get-ShortPath([string]$Path, [int]$Max = 52) {
        if ($Path.Length -le $Max) { return $Path }
        $p = $Path.Split('\'); $tail = $p[$p.Count - 1]              # the drive, " ... ", and as many of the last folders as fit
        for ($i = $p.Count - 2; $i -gt 0 -and ($tail.Length + $p[$i].Length + 9) -le $Max; $i--) { $tail = $p[$i] + '\' + $tail }
        return $p[0] + '\ ... \' + $tail
    }
    # the installer's messages name its switches; in the window the button does that
    function Get-PlainWords([string]$Tst) { return ($Tst -replace ', or give the right folder with -GameDir', '' -replace 'or choose the right folder with -GameDir', '' -replace ' {2,}', ' ') }

    # A page: its name, head, line below it, buttons (@{T;Do;Main;On}), what Esc does.
    function Set-Page([string]$Name, [string]$Head, [string]$Sub, $Buttons, [scriptblock]$Esc, [bool]$Change = $false, [bool]$More = $false) {
        $St.Page = $Name; $St.Esc = $Esc
        $Ui.Body.Children.Clear(); $Ui.Buttons.Children.Clear(); $Ui.BodyView.ScrollToTop()
        $Ui.Head.Text = $Head; $Ui.Sub.Text = $Sub; $Ui.Sub.ToolTip = $null
        $Ui.Change.Visibility = $(if ($Change) { 'Visible' } else { 'Collapsed' })
        $Ui.More.Visibility = $(if ($More) { 'Visible' } else { 'Collapsed' })
        Show-Details $false
        $focus = $null
        foreach ($b in $Buttons) {
            $main = ($b.ContainsKey('Main') -and $b.Main); $on = (-not $b.ContainsKey('On') -or $b.On)
            $x = New-Button $b.T $b.Do $main $on
            if ($main -and -not ($b.ContainsKey('Careful') -and $b.Careful)) { $x.IsDefault = $true; $focus = $x } elseif (-not $focus) { $focus = $x }
            [void]$Ui.Buttons.Children.Add($x)
        }
        if ($focus) { [void]$focus.Focus() }
    }
    function Get-Main { return $Ui.Buttons.Children[$Ui.Buttons.Children.Count - 1] }
    function Show-Details([bool]$On) {
        $Ui.Details.Visibility = $(if ($On) { 'Visible' } else { 'Collapsed' })
        $Ui.BodyView.Visibility = $(if ($On) { 'Collapsed' } else { 'Visible' })
        $Ui.More.Content = $(if ($On) { 'Back' } else { 'Details' })
        if ($On) { $Ui.Details.ScrollToEnd() }
    }
    # A question over the page. $Buttons: the last one with Safe gets the focus; Esc = $Esc.
    function Show-Over([string]$Text, $Buttons, [scriptblock]$Esc, $List = @()) {
        $Ui.OverText.Text = $Text; $Ui.OverList.Children.Clear(); $Ui.OverButtons.Children.Clear()
        $Ui.Main.IsEnabled = $false; $Ui.Over.Visibility = 'Visible'; $St.OverEsc = $Esc
        foreach ($l in $List) {
            $b = New-Button $l.T $l.Do; $b.Margin = (Get-Thick '0,8,0,0'); $b.FontSize = 16; $b.Height = 38
            if ($l.ContainsKey('Data')) { $b.DataContext = $l.Data }
            $b.ToolTip = $l.T; [void]$Ui.OverList.Children.Add($b)
        }
        $f = $null
        foreach ($x in $Buttons) {
            $b = New-Button $x.T $x.Do ($x.ContainsKey('Main') -and $x.Main)
            if (-not $f -or ($x.ContainsKey('Safe') -and $x.Safe)) { $f = $b }
            [void]$Ui.OverButtons.Children.Add($b)
        }
        $Ui.Over.UpdateLayout()
        if ($f) { $f.IsDefault = $true; [void]$f.Focus() }
    }
    function Hide-Over { $Ui.Over.Visibility = 'Collapsed'; $Ui.OverButtons.Children.Clear(); $Ui.Main.IsEnabled = $true; $St.OverEsc = $null }
    function Close-Window { $St.Leave = $true; $Win.Close() }

    # ---- the installer behind it --------------------------------------------------------------------------------
    function ConvertTo-ArgText([string]$Text) {
        if ($Text -eq '' -or $Text -match '[\s"]') { return ('"' + ($Text -replace '(\\+)$', '$1$1') + '"') }
        return $Text
    }
    # The folder for the events: new, in Windows' folder for temporary files. window.open goes away with this process.
    function New-TalkDir {
        if ($St.Dir) { return }
        $d = [System.IO.Path]::Combine([System.IO.Path]::GetTempPath(), 'sh4r_window_' + [Guid]::NewGuid().ToString('N'))
        [void][System.IO.Directory]::CreateDirectory($d)
        $St.Dir = $d
        [System.IO.File]::WriteAllText([System.IO.Path]::Combine($d, 'events.txt'), '')
        $St.Lock = New-Object System.IO.FileStream([System.IO.Path]::Combine($d, 'window.open'), [System.IO.FileMode]::CreateNew, [System.IO.FileAccess]::ReadWrite, [System.IO.FileShare]'ReadWrite, Delete', 8, [System.IO.FileOptions]::DeleteOnClose)
    }
    function Remove-TalkDir {
        if ($St.Lock) { $St.Lock.Dispose(); $St.Lock = $null }
        if ($St.Proc -and $St.Job -in 'look', 'check' -and -not $St.Proc.HasExited) { $St.Proc.Kill(); [void]$St.Proc.WaitForExit(3000) }      # it only reads
        if (-not $St.Dir -or ($St.Proc -and -not $St.Proc.HasExited)) { return }      # still at work: it takes its files away itself
        try {
            foreach ($f in [System.IO.Directory]::GetFiles($St.Dir)) { [System.IO.File]::Delete($f) }
            [System.IO.Directory]::Delete($St.Dir, $false)
        } catch { }
    }
    function Start-Installer([string]$Job, [string[]]$Arguments, [string]$Script = $Engine) {
        New-TalkDir
        $stop = [System.IO.Path]::Combine($St.Dir, 'stop.txt'); if ([System.IO.File]::Exists($stop)) { [System.IO.File]::Delete($stop) }
        $a = @('-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', $Script) + $Arguments
        if ($TestArgs) {
            $ta = @([System.IO.File]::ReadAllLines($TestArgs) | Where-Object { $_ })
            if ($Script -eq $Engine) { $a += $ta } else { $a += @('-TestArgs', ($ta -join '|')); $i = [Array]::IndexOf($ta, '-TestPartsFrom'); if ($i -ge 0) { $a += @('-Source', $ta[$i + 1]) } }
        }
        $i = New-Object System.Diagnostics.ProcessStartInfo
        $i.FileName = [System.IO.Path]::Combine($PSHOME, 'powershell.exe')
        $i.Arguments = (@($a | ForEach-Object { ConvertTo-ArgText $_ }) -join ' ')
        $i.UseShellExecute = $false; $i.CreateNoWindow = $true
        $i.WorkingDirectory = $PSScriptRoot
        $St.Job = $Job
        $St.Proc = [System.Diagnostics.Process]::Start($i)
    }
    function Start-Look([string]$Dir) {
        Set-Page 'look' 'SH4 Refined' 'Looking for the game ...' @(@{ T = 'Cancel'; Do = { Close-Window } }) { Close-Window }
        New-TalkDir
        $St.DescFile = [System.IO.Path]::Combine($St.Dir, 'describe.json')
        $a = @('-Describe', $St.DescFile)
        if ($Dir) { $a += @('-GameDir', $Dir) }
        Start-Installer 'look' $a
    }
    function Add-Detail([string]$Line) {
        $Ui.Details.AppendText($Line + "`r`n")
        if ($Ui.Details.Visibility -eq 'Visible') { $Ui.Details.ScrollToEnd() }
    }

    # What the installer wrote since the last look, line by line.
    function Read-Events {
        if (-not $St.Dir) { return }
        $fs = [System.IO.File]::Open([System.IO.Path]::Combine($St.Dir, 'events.txt'), 'Open', 'Read', ([System.IO.FileShare]'ReadWrite, Delete'))
        try {
            if ($fs.Length -le $St.Pos) { return }
            [void]$fs.Seek($St.Pos, 'Begin')
            $buf = New-Object byte[] ($fs.Length - $St.Pos)
            $got = $fs.Read($buf, 0, $buf.Length)
        } finally { $fs.Dispose() }
        $cut = -1
        if ($got -gt 0) { $cut = [Array]::LastIndexOf($buf, [byte]10, $got - 1) }
        if ($cut -lt 0) { return }                                    # half a line: next time
        $St.Pos += $cut + 1
        foreach ($l in [System.Text.Encoding]::UTF8.GetString($buf, 0, $cut).Split("`n")) {
            $f = @($l.Split("`t") | ForEach-Object { $_.Replace('\\', [string][char]1).Replace('\t', "`t").Replace('\n', "`r`n").Replace([string][char]1, '\') })
            try { Use-Event $f } catch {                              # one bad event must not stop the rest; a question that cannot be shown is a "no"
                Add-Detail "(window) $($_.Exception.Message)"
                if ($f[0] -eq 'ask' -and $f.Count -gt 1) { $St.Ask = $null; try { Send-Answer $f[1] $false } catch { } }
            }
        }
    }
    function Use-Event([string[]]$F) {
        switch ($F[0]) {
            'info'    { Add-Detail $F[1] }
            'error'   { Add-Detail $F[1] }
            'warn'    { }                                             # comes as an info line too, and at the end if it still stands
            'endwarn' { $St.EndWarn += $F[1] }
            'fact'    { $St.Facts[$F[1]] = $F[2] }
            'bar'     { Show-Progress $F[1] ([long]$F[2]) ([long]$F[3]) }
            'ask'     { Show-Question $F[1] $F[2] $F[3] }
            'end'     { $St.End = @{ Code = [int]$F[1]; Problem = $F[2]; Last = $F[3] } }
        }
    }
    function Send-Answer([string]$Id, [bool]$Yes) {
        $f = [System.IO.Path]::Combine($St.Dir, "answer-$Id.txt")
        [System.IO.File]::WriteAllText("$f.new", $(if ($Yes) { 'y' } else { 'n' }))
        [System.IO.File]::Move("$f.new", $f)                          # it appears complete or not at all
    }
    # A question of the installer, in its own words. What the player has said on a page before is not asked again.
    function Show-Question([string]$Id, [string]$Key, [string]$Text) {
        if ($Key -eq 'admin' -and $St.AdminSaid) { Send-Answer $Id $true; return }
        if ($Key -and $St.Answers.ContainsKey($Key)) { Send-Answer $Id $St.Answers[$Key]; return }
        $St.Asked = ''
        $St.Ask = @{ Id = $Id; Text = $Text }
        Show-Asked
    }
    function Show-Asked {
        Show-Over ($St.Ask.Text -replace ' \(Pack=1\)', '') @(@{ T = 'Yes'; Do = { Close-Asked $true } }, @{ T = 'No'; Safe = $true; Do = { Close-Asked $false } }) { Close-Asked $false }
        if (-not $Win.IsActive -and -not $Quiet) { [void]$Win.Activate() }
    }
    function Close-Asked([bool]$Yes) { Send-Answer $St.Ask.Id $Yes; $St.Ask = $null; Hide-Over }      # answered first: when that fails the question is still there

    # ---- pages -------------------------------------------------------------------------------------------------
    function Show-Message([string]$Head, [string]$Text, $Buttons, [string]$Sub = '') {
        Set-Page 'message' $Head $Sub $Buttons { Close-Window } $false $false
        Add-Body (New-Text (Get-PlainWords $Text) 18)
    }

    # After -Describe: the page that fits.
    function Show-Start {
        $d = $St.Desc
        $close = @{ T = 'Close'; Do = { Close-Window } }
        $pick = @{ T = 'Choose the game ...'; Main = $true; Do = { Select-Game } }
        $again = @{ T = 'Try again'; Main = $true; Do = { Start-Look $St.Picked } }
        if (-not $d) { Show-Message 'Something went wrong' 'The installer gave no answer. Unpack the whole zip again and start it once more.' @($close, $again); return }
        if ($d.package -and $d.package.problem) { Show-Message 'The package is not complete' $d.package.problem @($close); return }
        if ($d.error) { Show-Message 'Something went wrong' $d.error @($close, $again); return }
        $games = @($d.games)
        if (-not $St.Found.Count) { $St.Found = @($games | Where-Object { $_.ok } | ForEach-Object { $_.path }) }
        if (-not $games.Count) { Show-Message 'Where is the game?' "Silent Hill 4 was not found on this PC by itself. Show the installer where SILENT HILL 4.exe is.`n`nSH4 Refined needs the GOG version of the game." @($close, $pick); return }
        $g = @($games | Where-Object { $_.ok }) | Select-Object -First 1
        if (-not $g) { $g = $games[0] }
        $St.Game = $g
        if (-not $g.ok) { Show-Message 'This game cannot be used' $g.why @($close, $pick) $g.path; return }
        if ($g.running) { Show-Message 'The game is running' 'Close Silent Hill 4, then press Try again. Nothing has been changed.' @($close, $again) $g.path; return }
        if ($g.manifestProblem) { Show-Message 'The record of SH4 Refined is damaged' $g.manifestProblem @($close, $pick) $g.path; return }
        if ($g.installed) { Show-Have } else { Show-Choose 'new' }               # parts without Base: that page shows them too
    }
    function Select-Game {
        if ($St.Found.Count -gt 1) {
            $l = @()
            foreach ($p in $St.Found) { $l += @{ T = (Get-ShortPath $p 66); Data = $p; Do = { $p = $Sender.DataContext; Hide-Over; Set-Game $p } } }
            Show-Over 'Silent Hill 4 was found in more than one place. Which one?' @(@{ T = 'Another place ...'; Do = { Hide-Over; Select-GameFile } }, @{ T = 'Cancel'; Safe = $true; Do = { Hide-Over } }) { Hide-Over } $l
        } else { Select-GameFile }
    }
    function Select-GameFile {
        $o = New-Object Microsoft.Win32.OpenFileDialog
        $o.Title = 'Show where SILENT HILL 4.exe is'; $o.Filter = 'Silent Hill 4|SILENT HILL 4.exe'; $o.CheckFileExists = $true
        if ($o.ShowDialog($Win)) { Set-Game ([System.IO.Path]::GetDirectoryName($o.FileName)) }
    }
    function Set-Game([string]$Dir) { $St.Picked = $Dir; Start-Look $Dir }

    # One part with its tick.
    function Add-Part([string]$Key, [string]$Name, [string]$What, [string]$Size, [bool]$On, [bool]$Free = $true) {
        $c = New-Object System.Windows.Controls.CheckBox
        $c.IsChecked = $On; $c.IsEnabled = $Free
        $p = New-Object System.Windows.Controls.StackPanel
        $d = New-Object System.Windows.Controls.DockPanel
        $z = New-Text $Size 16 $Col.dim '10,3,0,0'; [System.Windows.Controls.DockPanel]::SetDock($z, 'Right')
        [void]$d.Children.Add($z); [void]$d.Children.Add((New-Text $Name 20)); [void]$p.Children.Add($d); [void]$p.Children.Add((New-Text $What 16 $Col.dim))
        $c.Content = $p
        Set-Name $c "$Name, $Size. $What"
        $c.Add_Click({ Update-Choose })
        $St.Parts[$Key] = $c
        Add-Body $c
    }
    function Test-Part([string]$Key) { return ($St.Parts.ContainsKey($Key) -and [bool]$St.Parts[$Key].IsChecked) }

    # $Mode 'new' = not installed yet, 'parts' = add or remove parts
    function Show-Choose([string]$Mode) {
        $St.Mode = $Mode; $St.Parts = @{}
        $g = $St.Game; $p = $St.Desc.package; $e = $St.Desc.eileen
        $new = ($Mode -eq 'new')
        $St.RendererWas = $new
        if ($new) {
            Set-Page 'choose' "SH4 Refined $($p.version)" ('Silent Hill 4 found:  ' + (Get-ShortPath $g.path)) @(@{ T = 'Cancel'; Do = { Close-Window } }, @{ T = 'Install'; Main = $true; Do = { Start-Install } }) { Close-Window } $true
        } else {
            Set-Page 'choose' 'Add or remove parts' (Get-ShortPath $g.path 66) @(@{ T = 'Back'; Do = { Show-Have } }, @{ T = 'Apply'; Main = $true; Do = { Start-Parts } }) { Show-Have }
        }
        $Ui.Sub.ToolTip = $g.path
        Add-Part 'refined' 'Base' 'SH4 Refined itself: wide screen, effects, comfort, randomizer, the editor' (Get-MB $p.refinedBytes) $true
        $whole = ($g.eileen -and -not $g.eileenHalf -and -not $g.eileenCut)
        if ($whole) {
            Add-Part 'eileen' 'Playable Eileen' $(if ($g.eileenOut) { 'In the game now. Untick to take her out' } else { 'In the game now. Her own uninstaller is missing, so she stays' }) $(if ($g.eileen -match '^\d') { "v$($g.eileen)" } else { '' }) $true ([bool]$g.eileenOut)
        } else {
            $size = $(if ($e.from -in 'beside', 'package') { Get-MB $e.bytes } elseif ($e.from -eq 'download') { 'download, about 80 MB' } else { '' })
            $what = 'Play the whole game as Eileen Galvin. Can be added or taken out later'
            if ($e.from -eq 'none') { $what = 'Not in this package. Put her zip beside this installer to add her' }
            Add-Part 'eileen' 'Playable Eileen' $what $size ($new -and $e.from -eq 'package') ($e.from -ne 'none')      # part of the package: ticked, as the other parts
        }
        if ($p.rendererBytes -gt 0) {
            if ($g.renderer) { Add-Part 'renderer' 'Direct3D 11 and 12' 'In the game now. Switch it there: Options > Display > Renderer' (Get-MB $p.rendererBytes) $true $false }
            else { Add-Part 'renderer' 'Direct3D 11 and 12' 'A newer way to draw the game (dgVoodoo2). Best left on' (Get-MB $p.rendererBytes) $new }
        }
        $has = Test-HasTools; $from = [string]$p.toolsFrom
        if ($has -or $from -ne 'none') {
            $size = $(if ($has -or $from -ne 'download') { if ($p.toolsBytes -gt 0) { Get-MB $p.toolsBytes } else { '' } } elseif ($p.toolsDownload -gt 0) { "download, $(Get-MB $p.toolsDownload)" } else { 'download' })
            $what = 'Content Manager and Texture Studio, for your own pictures and packs'
            if ($has -and -not ($new -and $from -eq 'package')) { Add-Part 'tools' 'Tools' $(if ($g.toolsRecorded) { 'In the game now. Untick to take them out' } else { 'In the game now, but not put there by this installer: they stay' }) $size $true ([bool]$g.toolsRecorded) }
            else { Add-Part 'tools' 'Tools' $what $size ($new -and $from -ne 'download') }      # a download only when the player ticks it
        }
        $h = $p.hdtex
        if ($g.hdtex -and -not $g.hdtexCut) { Add-Part 'hdtex' 'HD Textures' 'In the game now. Untick to take them out' (Get-MB $g.hdtexDisk) $true }
        elseif ($g.hdtex -or $h.from -ne 'none') {
            $size = $(if ($h.from -eq 'beside') { Get-MB $(if ($h.disk -gt 0) { $h.disk } else { 1 }) } elseif ($h.download -gt 0) { "download, $(Get-MB $h.download)" } else { 'download, several GB' })
            $what = 'The rooms redrawn in high resolution, Room 302 first'
            if ($h.disk -gt 0) { $what += ". Takes $(Get-MB $h.disk) in the game folder" }
            Add-Part 'hdtex' 'HD Textures' $what $size $false
        }
        $St.Note = New-Text '' 16 $Col.note '0,4,0,0'
        Add-Body $St.Note
        Update-Choose
    }
    function Test-HasTools { return (@($St.Game.tools).Count -gt 0 -or [bool]$St.Game.toolsRecorded) }

    # What "Install" / "Apply" would do: the runs of the installer, in order: first what comes in (it can fail), then what goes
    # out. HD Textures have a run of their own after the others (they can be a long download), Base goes out last.
    function Get-PartRuns {
        $g = $St.Game; $runs = @(); $out = @()
        $whole = ($g.eileen -and -not $g.eileenHalf -and -not $g.eileenCut)
        $hasT = Test-HasTools; $hasH = ($g.hdtex -and -not $g.hdtexCut)
        $base = [bool]$g.installed; $wantB = Test-Part 'refined'
        $bundled = ([string]$St.Desc.package.toolsFrom -eq 'package')
        if ($whole -and $St.Parts['eileen'].IsEnabled -and -not (Test-Part 'eileen')) { $out += @{ What = 'Playable Eileen out'; Args = @('-Uninstall', '-OnlyEileen') } }
        if ($hasT -and $St.Parts.ContainsKey('tools') -and $St.Parts['tools'].IsEnabled -and $g.toolsRecorded -and -not (Test-Part 'tools')) { $out += @{ What = 'the tools out'; Args = @('-Uninstall', '-ToolsOnly') } }
        if ($hasH -and $St.Parts.ContainsKey('hdtex') -and -not (Test-Part 'hdtex')) { $out += @{ What = 'HD Textures out'; Args = @('-Uninstall', '-OnlyHdTextures') } }
        if ($base -and -not $wantB) { $out += @{ What = 'Base out'; Args = @('-Uninstall', '-NoEileen', '-NoTools', '-NoHdTextures') } }
        $addE = (-not $whole -and $St.Parts['eileen'].IsEnabled -and (Test-Part 'eileen')); $addT = (-not $hasT -and (Test-Part 'tools')); $addR = ($wantB -and -not $g.renderer -and (Test-Part 'renderer'))
        $a = @($(if ($addE) { '-WithEileen' } else { '-NoEileen' }), '-NoHdTextures')
        if ($wantB) {
            if (-not $base -or $addE -or $addT -or $addR) {
                if (-not (Test-Part 'renderer')) { $a += '-NoRenderer' }
                if (-not (Test-Part 'tools') -or ($hasT -and -not $bundled)) { $a += '-NoTools' } elseif (-not $bundled) { $a += '-WithTools' }
                $runs += @{ What = $(if ($base) { 'the new parts in' } else { 'Base in' }); Args = $a }
            }
        } elseif ($addE -or $addT) {
            $a += @('-NoBase', $(if ($addT) { '-WithTools' } else { '-NoTools' }))
            $runs += @{ What = 'the new parts in'; Args = $a }
        }
        if (-not $hasH -and (Test-Part 'hdtex')) { $runs += @{ What = 'HD Textures in'; Args = @('-OnlyHdTextures') } }
        return ($runs + $out)
    }
    function Update-Choose {
        if ($St.Mode -eq 'updates') { (Get-Main).IsEnabled = [bool]@($St.Parts.Values | Where-Object { $_.IsChecked }).Count; return }      # "Check for updates": only the button
        $g = $St.Game; $note = @(); $b = Get-Main
        $new = ($St.Mode -eq 'new')
        $baseOn = Test-Part 'refined'
        if ($St.Parts.ContainsKey('renderer')) {                      # Direct3D 11 and 12 is a part of Base
            $r = $St.Parts['renderer']
            if (-not $baseOn -and $r.Tag -ne 'off') { $St.RendererWas = [bool]$r.IsChecked; $r.Tag = 'off'; $r.IsChecked = $false; $r.IsEnabled = $false }
            elseif ($baseOn -and $r.Tag -eq 'off') { $r.Tag = ''; $r.IsChecked = $St.RendererWas; $r.IsEnabled = -not $g.renderer }
        }
        $runs = @(Get-PartRuns)
        if (-not $baseOn) {
            $idle = @(); if (Test-Part 'tools') { $idle += 'Tools' }; if (Test-Part 'hdtex') { $idle += 'HD Textures' }
            $t = $(if ($g.installed) { 'Base goes: the game then starts as GOG made it.' } else { 'Without Base the game starts as GOG made it.' })
            if (Test-Part 'eileen') { $t += ' Playable Eileen works without it, with the game''s own menus and health bar.' }
            if ($idle.Count) { $t += " $($idle -join ' and ') do nothing in the game without Base." }
            $note += $t
        }
        if ($g.hdtexCut) { $note += 'The last installation of HD Textures was cut off. Tick them to finish it.' }
        if ($St.Desc.package.hdtex.problem -and (Test-Part 'hdtex')) { $note += $St.Desc.package.hdtex.problem }
        if ($g.eileenHalf) { $note += 'Only half of Playable Eileen is in the game, and it will crash later like this. Tick her to put her right.' }
        elseif ($g.eileenCut) { $note += 'The last installation of Playable Eileen was cut off. Tick her to finish it.' }
        $f = @($g.foreign)
        if ($new -and $f -contains 'winmm.dll') { $note += 'Another mod''s winmm.dll is in the game folder. It is kept safe and stops working until you remove SH4 Refined.' }
        if ($f -contains 'd3d9.dll' -and (Test-Part 'renderer')) {
            if ($new) { $note += 'Another d3d9.dll (ReShade, DXVK or another mod) is in the game folder. Untick Direct3D 11 and 12 to go on using it.' }
            else { $note += 'Another d3d9.dll (ReShade, DXVK or another mod) is in the game folder and stays in use.' }
        }
        $need = [long]$g.needMB; if (-not (Test-Part 'tools')) { $need = 250 }
        $h = $St.Desc.package.hdtex
        if ((-not $g.hdtex -or $g.hdtexCut) -and (Test-Part 'hdtex') -and $h.disk -gt 0) { $need += [long][math]::Ceiling(([math]::Max(0L, [long]$h.download - [long]$g.hdtexPart) + $h.disk) / 1MB) + 500 }      # while they are put in
        if ($g.freeMB -ge 0 -and $g.freeMB -lt $need) { $note += "Only $(Get-MB ($g.freeMB * 1MB)) are free on this drive; $(Get-MB ($need * 1MB)) are needed." }
        if ($g.needsAdmin) { $note += $(if ($runs.Count -gt 1) { 'This folder needs administrator rights: Windows asks you once for each step.' } else { 'This folder needs administrator rights: Windows will ask you.' }) }
        $St.Note.Text = ($note -join "`n")
        $t = $(if ($new) { 'Install' } else { 'Apply' })
        $b.Content = $(if ($g.needsAdmin) { "$t as administrator" } else { $t })
        $b.IsEnabled = ($runs.Count -gt 0)
    }
    function Start-Install { if (Test-Part 'refined') { Start-Parts 'install' } else { Start-Parts 'parts' } }
    function Start-Parts([string]$Kind = 'parts') {
        $runs = @(Get-PartRuns)
        if (-not $runs.Count) { return }
        $out = @($runs | Where-Object { $_.Args -contains '-Uninstall' })
        if (-not $out.Count) { Start-Work $Kind $runs; return }
        $St.Kind = $Kind
        $t = @(); foreach ($r in $out) { if ($r.Args -contains '-OnlyEileen') { $t += 'Playable Eileen' } elseif ($r.Args -contains '-ToolsOnly') { $t += 'the tools (Content Manager and Texture Studio)' } elseif ($r.Args -contains '-OnlyHdTextures') { $t += 'HD Textures' } else { $t += 'Base' } }
        if ($t.Count -gt 1) { $t = @((@($t | Select-Object -First ($t.Count - 1)) -join ', '), $t[$t.Count - 1]) }
        Show-Over ("Take " + ($t -join ' and ') + " out of the game?`n`nYour saves and settings stay. You are asked before anything you made yourself is removed.") @(@{ T = 'Take out'; Do = { Hide-Over; Start-Work $St.Kind @(Get-PartRuns) } }, @{ T = 'Cancel'; Safe = $true; Do = { Hide-Over } }) { Hide-Over }
    }

    function Show-Have {
        $g = $St.Game; $p = $St.Desc.package
        $v = $(if ($g.version) { "SH4 Refined $($g.version)" } else { 'SH4 Refined' })
        $what = "$v is in"
        if ($g.eileen) { $what = "$v and Playable Eileen$(if ($g.eileen -match '^\d') { ' ' + $g.eileen }) are in" }
        if ($g.hdtex) { $what = ($what -replace ' (is|are) in$', '' -replace ' and Playable', ', Playable') + ' and HD Textures are in' }
        Set-Page 'have' 'Already installed' "$what`n$(Get-ShortPath $g.path)" @(@{ T = 'Close'; Do = { Close-Window } }) { Close-Window } $true
        $Ui.Sub.ToolTip = $g.path
        $adm = $(if ($g.needsAdmin) { '. Windows will ask for administrator rights' } else { '' })
        if ($g.compare -gt 0) { Add-Choice "Update to $($p.version)" "Keeps your settings, saves and packs$adm" $true { Start-Update 'update' } }
        elseif ($g.compare -eq 0) { Add-Choice 'Repair' "Checks every file and puts back what is missing$adm" $true { Start-Update 'repair' } }
        if ($g.compare -ge 0) { Add-Choice 'Add or remove parts' 'For example take Playable Eileen out, or put her in' $false { Show-Choose 'parts' } }
        if (Get-Updater) { Add-Choice 'Check for updates' 'Looks on GitHub for newer versions of what is in the game' $false { Start-Check } }
        Add-Choice 'Remove everything' $(if ($g.eileen) { 'SH4 Refined goes; your saves stay, Playable Eileen if you like' } else { 'The game is as GOG installed it; your saves stay' }) $false { Show-Remove }
        if ($g.compare -lt 0) { Add-Body (New-Text "This package ($($p.version)) is older than what is in the game. It can remove SH4 Refined, but it does not put an older one in." 16 $Col.note '0,6,0,0') }
        if ($g.hdtexCut) { Add-Body (New-Text 'HD Textures are not completely in the game. Choose "Add or remove parts" and tick them to finish.' 16 $Col.note '0,6,0,0') }
        if ($g.eileenHalf -or $g.eileenCut) { Add-Body (New-Text 'Playable Eileen is not completely in the game. Choose "Add or remove parts" and tick her to put her right.' 16 $Col.note '0,6,0,0') }
        [void]$Ui.Body.Children[0].Focus()
    }
    function Add-Choice([string]$Name, [string]$What, [bool]$Main, [scriptblock]$Do) {
        $b = New-Button '' $Do $Main
        $b.Height = 62; $b.Margin = (Get-Thick '0,0,0,10'); $b.HorizontalContentAlignment = 'Left'; $b.Padding = (Get-Thick '0,0,0,2')
        $p = New-Object System.Windows.Controls.StackPanel; $p.Width = 474
        [void]$p.Children.Add((New-Text $Name 20 $Col.btnText)); [void]$p.Children.Add((New-Text $What 16 $(if ($Main) { $Col.btnText } else { $Col.dim })))
        $b.Content = $p; Set-Name $b "$Name. $What"
        Add-Body $b
    }
    # Update / repair: what is in stays in, what was left out stays out.
    function Start-Update([string]$Kind) {
        # -Update never looks for a newer Playable Eileen on the net; with her in the game the installer may look and then asks
        $a = @(); if (-not $St.Game.eileen -or $St.Desc.eileen.from -ne 'download') { $a = @('-Update') }
        if ($St.Game.eileen -and $St.Desc.eileen.from -eq 'package') { $a += '-WithEileen' }
        if (-not $St.Game.renderer) { $a += '-NoRenderer' }
        if (-not (Test-HasTools)) { $a += '-NoTools' } elseif ($Kind -eq 'repair' -and $St.Game.toolsBroken -and $St.Desc.package.toolsFrom -ne 'package') { $a += '-WithTools' }
        if (-not $St.Game.hdtex) { $a += '-NoHdTextures' }      # an update does not offer parts that are not in the game
        $runs = @(@{ What = $(if ($Kind -eq 'repair') { 'Base repaired' } else { 'Base updated' }); Args = $a })
        $h = $St.Desc.package.hdtex
        if ($St.Game.hdtex -and $h.from -ne 'none' -and ($Kind -eq 'repair') -and ($St.Game.hdtexMissing -gt 0 -or $St.Game.hdtexCut)) { $runs[0].Args += '-NoHdTextures'; $runs +=  @{ What = 'HD Textures repaired'; Args = @('-OnlyHdTextures') } }
        Start-Work $Kind $runs
    }

    # ---- check for updates (v4.9.0): Update-SH4Refined.ps1 looks, and does the update when the player wants it
    function Get-Updater {
        foreach ($f in @([System.IO.Path]::Combine($PSScriptRoot, 'Update-SH4Refined.ps1'), [System.IO.Path]::Combine($PSScriptRoot, 'Game folder files\SH4Refined\Tools\Update-SH4Refined.ps1'))) { if ([System.IO.File]::Exists($f)) { return $f } }
        return ''
    }
    function Start-Check {
        Set-Page 'check' 'Check for updates' 'Looking up the newest versions ...' @(@{ T = 'Back'; Do = { Stop-Check; Show-Have } }) { Stop-Check; Show-Have }
        New-TalkDir
        $St.CheckFile = [System.IO.Path]::Combine($St.Dir, 'report.json')
        Start-Installer 'check' @('-GameDir', $St.Game.path, '-Check', '-WhatIf', '-Report', $St.CheckFile) (Get-Updater)      # -WhatIf: it writes nothing, no log either
    }
    function Stop-Check { if ($St.Proc -and $St.Job -eq 'check') { if (-not $St.Proc.HasExited) { $St.Proc.Kill() }; $St.Proc.Dispose(); $St.Proc = $null } }      # it only reads
    function Show-Updates($Found) {
        $back = @{ T = 'Back'; Do = { Show-Have } }
        if (-not $Found -or $Found.error) {
            $t = $(if ($Found) { $Found.error } else { 'The updater gave no answer.' })
            if ($t -match 'could not reach') {
                Show-Message 'Could not look it up' 'GitHub could not be reached. Is this PC online? Nothing was changed.' @($back, @{ T = 'Try again'; Main = $true; Do = { Start-Check } }); $St.Esc = { Show-Have }
                Add-Body (New-Text ($t -replace '^Could not check for an update: ', '') 14 $Col.dim '0,14,0,0'); return
            }
            Show-Message 'Could not look it up' ($t -replace '^Could not check for an update: ', '') @($back, @{ T = 'Try again'; Main = $true; Do = { Start-Check } }); $St.Esc = { Show-Have }; return
        }
        $new = @(@($Found.parts) | Where-Object { $_.isNew })
        $sub = $(if ($new.Count) { 'Tick what you want to update.' } else { 'Everything is up to date.' })
        if ($new.Count) { Set-Page 'updates' 'Check for updates' $sub @($back, @{ T = 'Update'; Main = $true; Do = { Start-PartUpdates } }) { Show-Have } }
        else { Set-Page 'updates' 'Check for updates' $sub @($back, @{ T = 'Close'; Main = $true; Do = { Close-Window } }) { Show-Have } }
        $St.Mode = 'updates'; $St.Parts = @{}
        foreach ($p in @($Found.parts)) {
            $v = { param($T) return ($T -replace '^(?=\d)', 'v') }
            if ($p.isNew) {
                $what = "In the game: $(& $v $p.have).  New: $(& $v $p.newest)"
                if ($p.note) { $what = "In the game, but $($p.note).  Newest: $(& $v $p.newest)" }
                Add-Part $p.key $p.name $what $(if ($p.key -eq 'hdtex') { 'new, only what changed' } elseif ($p.bytes -gt 0) { "new, $(Get-MB $p.bytes)" } else { 'new' }) $true
            } else {
                $d = New-Object System.Windows.Controls.DockPanel; $d.Margin = (Get-Thick '34,0,0,0')
                $z = New-Text $(if ($p.newest) { 'up to date' } else { 'newest not known' }) 16 $Col.dim '10,3,0,0'; [System.Windows.Controls.DockPanel]::SetDock($z, 'Right')
                [void]$d.Children.Add($z); [void]$d.Children.Add((New-Text $p.name 20)); Add-Body $d
                Add-Body (New-Text "In the game: $(& $v $p.have)" 16 $Col.dim '34,0,0,8')
            }
        }
        if ($new.Count) { Add-Body (New-Text "Your settings, saves and packs stay as they are.$(if ($St.Game.needsAdmin) { ' Windows will ask for administrator rights.' })" 16 $Col.note '0,4,0,0') }
    }
    function Start-PartUpdates {
        $k = @($St.Parts.Keys | Where-Object { Test-Part $_ } | Sort-Object)
        if (-not $k.Count) { return }
        $a = @('-Update', '-Parts', ($k -join ','), '-Engine', $Engine)
        if ($St.Game.needsAdmin) { $a += @('-Work', [System.IO.Path]::Combine($PSScriptRoot, 'update-work')) }      # the game folder cannot be written to without administrator rights
        Start-Work 'update' @(@{ What = ''; Args = $a; Script = (Get-Updater) })
    }

    function Show-Remove {
        $g = $St.Game; $St.Own = @{}
        $t = $(if ($g.needsAdmin) { 'Remove as administrator' } else { 'Remove' })
        Set-Page 'remove' 'Remove everything' 'SH4 Refined and its tools go to the Recycle Bin.' @(@{ T = 'Back'; Do = { Show-Have } }, @{ T = $t; Main = $true; Careful = $true; Do = { Start-Remove } }) { Show-Have }
        Add-Body (New-Text 'Your saves stay: they are never touched. Files that SH4 Refined replaced are put back.' 18 $Col.text '0,0,0,12')
        if ($g.eileen -and -not $g.eileenOut) { Add-Body (New-Text 'Playable Eileen stays: her own uninstaller is missing.' 16 $Col.note '0,0,0,10') }
        $any = ([bool]$g.eileen -and [bool]$g.eileenOut) -or [bool]$g.hdtex -or @($g.own).Count
        if ($any) { Add-Body (New-Text 'These stay too. Tick what should go as well:' 18 $Col.text '0,0,0,10') }
        if ($g.eileen -and $g.eileenOut) { Add-Own 'eileen' 'Playable Eileen'; $St.Own['eileen'].IsChecked = ($St.Desc.eileen.from -eq 'package') }
        if ($g.hdtex) { Add-Own 'hdtex' "HD Textures, $(Get-MB $g.hdtexDisk)"; $St.Own['hdtex'].IsChecked = $true }
        foreach ($o in @($g.own)) { Add-Own $o.key ("$($o.name.Substring(0, 1).ToUpperInvariant())$($o.name.Substring(1)), $($o.count) " + $(if ([int]$o.count -eq 1) { 'file' } else { 'files' })) }
    }
    function Add-Own([string]$Key, [string]$Text) {
        $c = New-Object System.Windows.Controls.CheckBox
        $c.IsChecked = $false; $c.Content = (New-Text $Text 17 $Col.text '0,1,0,0'); $c.Margin = (Get-Thick '0,0,0,6'); Set-Name $c $Text
        $St.Own[$Key] = $c
        Add-Body $c
    }
    function Start-Remove {
        $St.Answers = @{}
        foreach ($k in $St.Own.Keys) { $St.Answers[$k] = [bool]$St.Own[$k].IsChecked }
        $e = ($St.Answers.ContainsKey('eileen') -and $St.Answers['eileen'])
        Start-Work 'remove' @(@{ What = ''; Args = @('-Uninstall', $(if ($e) { '-WithEileen' } else { '-NoEileen' })) + $(if ($St.Game.hdtex) { if ($St.Answers['hdtex']) { '-WithHdTextures' } else { '-NoHdTextures' } } else { @() }) })
    }

    # ---- at work -----------------------------------------------------------------------------------------------
    function Show-Work([string]$Kind) {
        $h = 'Installing ...'; $t = 'Your saves and settings are not touched.'
        if ($Kind -eq 'remove') { $h = 'Removing ...'; $t = 'Your saves are not touched.' } elseif ($Kind -eq 'parts') { $h = 'Changing the parts ...' }
        Set-Page 'work' $h $t @(@{ T = 'Stop the download'; Do = { Stop-Download } }) { Request-Close } $false $true
        $St.StopButton = Get-Main; $St.StopButton.Visibility = 'Hidden'
        $g = New-Object System.Windows.Controls.Grid; $g.Height = 20; $g.Background = (Br $Col.barBg); $g.Width = 518; $g.HorizontalAlignment = 'Left'
        $St.Bar = New-Object System.Windows.Controls.Border; $St.Bar.Background = (Br $Col.bar); $St.Bar.HorizontalAlignment = 'Left'; $St.Bar.Width = 0
        [void]$g.Children.Add($St.Bar); Add-Body $g
        $St.BarText = New-Text 'Starting ...' 16 $Col.dim '0,8,0,18'; Add-Body $St.BarText
        $St.StepBox = New-Object System.Windows.Controls.StackPanel; Add-Body $St.StepBox
        $St.Steps = @()
        [void]$Ui.More.Focus()
    }
    function Start-Work([string]$Kind, $Runs) {
        $St.Kind = $Kind; $St.Runs = @($Runs); $St.Now = ''; $St.Did = @(); $St.Warn = @(); $St.Facts = @{}; $St.AdminSaid = [bool]$St.Game.needsAdmin
        if ($Kind -ne 'remove') { $St.Answers = @{} }
        $Ui.Details.Clear()
        Show-Work $Kind
        Start-NextRun
    }
    function Start-NextRun {
        $r = $St.Runs[0]; $St.Now = $r.What; $St.Runs = @($St.Runs | Select-Object -Skip 1)
        $St.End = $null; $St.EndWarn = @()
        Start-Installer 'run' (@('-GameDir', $St.Game.path, '-WindowDir', $St.Dir) + $r.Args) $(if ($r.ContainsKey('Script')) { $r.Script } else { $Engine })
    }
    # The installer looks for this file while it downloads; what came so far is kept or thrown away by it.
    function Stop-Download { $St.StopButton.IsEnabled = $false; [System.IO.File]::WriteAllText([System.IO.Path]::Combine($St.Dir, 'stop.txt'), '') }
    # The installer's own numbers: what it does and how far it is; 0 of 0 = it does not know how long it takes.
    function Show-Progress([string]$What, [long]$Done, [long]$Total) {
        if (-not $St.Bar -or $St.Page -ne 'work') { return }
        $name = $What.Substring(0, 1).ToUpperInvariant() + $What.Substring(1)
        $St.StopButton.Visibility = $(if ($What -like 'downloading*') { 'Visible' } else { 'Hidden' })
        if ($Total -gt 0) {
            $St.Bar.Width = [math]::Max(0, [math]::Min(518, 518.0 * $Done / $Total))
            if ($What -like 'downloading*' -or $What -like 'checking the download*') { $St.BarText.Text = "$name   $([math]::Floor($Done / 1MB)) of $([math]::Ceiling($Total / 1MB)) MB" }
            else { $St.BarText.Text = "$name   $([math]::Min($Done + 1, $Total)) of $Total files" }
        } else { $St.Bar.Width = 0; $St.BarText.Text = "$name. This can take a minute ..." }
        if ($St.Steps.Count -and $St.Steps[$St.Steps.Count - 1] -eq $name) { return }
        $St.Steps = @($St.Steps | Where-Object { $_ -ne $name }) + $name      # a step that comes back (the second tool) moves down
        Update-Steps $false
    }
    function Update-Steps([bool]$All) {
        $St.StepBox.Children.Clear()
        for ($i = 0; $i -lt $St.Steps.Count; $i++) {
            $now = ($i -eq $St.Steps.Count - 1 -and -not $All)
            $t = New-Text ([string][char]$(if ($now) { 0x2022 } else { 0x2713 }) + '  ' + $St.Steps[$i]) 18 $(if ($now) { $Col.sel } else { $Col.text }) '0,0,0,5'
            $t.FontFamily = New-Object System.Windows.Media.FontFamily("$face, Segoe UI Symbol")
            [void]$St.StepBox.Children.Add($t)
        }
    }

    function Complete-Run {
        if ($St.Ask) { $St.Ask = $null; Hide-Over }
        elseif ($St.Asked -eq 'close') { $St.Asked = ''; Hide-Over }
        $e = $St.End
        if (-not $e) { $e = @{ Code = -1; Problem = 'The installer stopped without a last word. Start it again: it checks everything first.'; Last = '' } }
        foreach ($x in $St.EndWarn) { if ($St.Warn -notcontains $x) { $St.Warn += $x } }
        if ($e.Code -eq 0 -and $St.Now) { $St.Did += $St.Now }
        if ($e.Code -eq 0 -and $St.Runs.Count) { Start-NextRun; return }
        if ($e.Code -eq 0) { Show-Ready } else { Show-Failed $e.Problem }
    }
    function Add-Warnings {
        if (-not $St.Warn.Count) { Add-Body (New-Text 'Nothing needs your attention.' 18 $Col.note); return }
        Add-Body (New-Text $(if ($St.Warn.Count -eq 1) { 'Please read this:' } else { 'Please read these:' }) 18 $Col.note '0,0,0,6')
        foreach ($x in $St.Warn) { Add-Body (New-Text (Get-PlainWords $x) 16 $Col.note '0,0,0,8') }
    }
    function Show-Ready {
        $close = @{ T = 'Close'; Main = $true; Do = { Close-Window } }
        if ($St.Kind -eq 'remove') {
            if ($St.Facts.ContainsKey('eileen') -and $St.Facts['eileen'] -eq 'stays') { Set-Page 'end' 'Not everything is removed' 'SH4 Refined is out of the game, but Playable Eileen is still in it.' @($close) { Close-Window } $false $true }
            else { Set-Page 'end' 'Removed' 'SH4 Refined is out of the game.' @($close) { Close-Window } $false $true }
            Add-Body (New-Text 'Your saves are where they were, and everything you wanted to keep is still in the game folder. To put SH4 Refined back, start this installer again.' 18 $Col.text '0,0,0,16')
            Add-Warnings; return
        }
        $v = $(if ($St.Facts.ContainsKey('version')) { $St.Facts['version'] } else { $St.Game.version })
        $e = $(if ($St.Facts.ContainsKey('eileen')) { $St.Facts['eileen'] } else { '' })
        $t = "SH4 Refined $v is installed and checked."
        $hd = $(if ($St.Facts.ContainsKey('hdtex')) { $St.Facts['hdtex'] } else { '' })
        $names = @("SH4 Refined $v"); if ($e -eq 'done') { $names += 'Playable Eileen' }; if ($hd -eq 'done') { $names += 'HD Textures' }
        if ($names.Count -gt 1) { $t = "$(@($names | Select-Object -First ($names.Count - 1)) -join ', ') and $($names[$names.Count - 1]) are installed and checked." }
        if ($e -eq 'failed') { $t = "SH4 Refined $v is installed. Playable Eileen was not put in." }
        if ($St.Kind -eq 'parts' -and -not $St.Facts.ContainsKey('version')) { $t = $(if ($St.Warn.Count) { 'Finished, with something to read below.' } else { 'The parts you unticked are out of the game.' }) }
        if ($St.Kind -ne 'install' -and -not $St.Facts.ContainsKey('version') -and ($St.Kind -eq 'update' -or -not $St.Warn.Count)) {
            $in = @($St.Did | Where-Object { $_ -notmatch ' out$' })
            if ($in.Count) { $t = "Done: $($St.Did -join ', ')." }
            if ($St.Kind -eq 'update') { $t = 'The parts you chose are updated and checked.' }
        }
        $baseIn = (($St.Facts.ContainsKey('version') -or [bool]$St.Game.installed) -and $St.Did -notcontains 'Base out')
        $h = 'Ready to play'
        if (@($St.Warn | Where-Object { $_ -match 'SH4 Refined is NOT active' }).Count) { $h = 'Not ready yet'; $t = 'The files are in, but SH4 Refined does not start like this.' }
        Set-Page 'end' $h $t @(@{ T = 'Open the guide'; Do = { Open-Guide } }, @{ T = 'Start the game'; Do = { Open-Game } }, $close) { Close-Window } $false $true
        if ($St.Warn.Count) { Add-Warnings; Add-Body (New-Text '' 6) }
        if ($e -eq 'left') { Add-Body (New-Text 'Playable Eileen is part of SH4 Refined now. To play as her, start this installer again and choose "Add or remove parts".' 18 $Col.text '0,0,0,16') }
        if ($e -eq 'done' -and $St.Facts.ContainsKey('start')) { Add-Body (New-Text 'You start as Henry. To play as Eileen, go to "Henry" in the title menu and press left or right.' 18 $Col.text '0,0,0,16') }
        if ($St.Facts.ContainsKey('hdtexText') -and $hd -eq 'done') { Add-Body (New-Text $St.Facts['hdtexText'] 18 $Col.text '0,0,0,16') }
        if (-not $baseIn) { Add-Body (New-Text 'Base is not in the game: it has its own menus and looks as GOG made it. To put Base in, start this installer again.' 18 $Col.text '0,0,0,16') }
        else { Add-Body (New-Text 'In the game, pause and open Options. The six pages hold everything SH4 Refined adds. Who you play is under Gameplay > Player.' 18 $Col.text '0,0,0,16') }
        if ($St.Facts.ContainsKey('languages')) { Add-Body (New-Text 'The menus also come in Dutch, French, German, Italian, Portuguese, Russian and Spanish: Options > Interface > Menu Words.' 18 $Col.text '0,0,0,16') }
        Add-Body (New-Text 'To update, repair or remove it later, start this installer again.' 18 $Col.text '0,0,0,16')
        if (-not $St.Warn.Count) { Add-Warnings }
    }
    function Show-Failed([string]$Problem) {
        $h = $(if ($St.Kind -eq 'remove') { 'Not removed' } elseif ($St.Kind -eq 'install' -and -not $St.Did.Count) { 'Not installed' } else { 'Not finished' })
        Set-Page 'failed' $h 'The installer stopped and said why:' @(@{ T = 'Close'; Do = { Close-Window } }, @{ T = 'Try again'; Main = $true; Do = { Start-Look $St.Game.path } }) { Close-Window } $false $true
        Add-Body (New-Text (Get-PlainWords $Problem) 18 $Col.text '0,0,0,14')
        if ($St.Did.Count) { Add-Body (New-Text ('Done before that: ' + ($St.Did -join ', ') + '.') 18 $Col.text '0,0,0,14') }
        if ($St.Runs.Count) { Add-Body (New-Text ('Not done: ' + (@($St.Runs | ForEach-Object { $_.What }) -join ', ') + '.') 18 $Col.text '0,0,0,14') }
        if ($St.Warn.Count) { Add-Warnings }
    }
    function Open-Thing([string]$Kind, [string]$File, [string]$Dir) {
        if ($TestStart) { [System.IO.File]::AppendAllText($TestStart, "$Kind`t$File`r`n"); return $true }
        try { Start-Process -FilePath $File -WorkingDirectory $Dir; return $true }
        catch { Show-Over "It could not be started: $($_.Exception.Message)" @(@{ T = 'OK'; Safe = $true; Do = { Hide-Over } }) { Hide-Over }; return $false }
    }
    function Open-Game { if (Open-Thing 'game' ([System.IO.Path]::Combine($St.Game.path, 'SILENT HILL 4.exe')) $St.Game.path) { Close-Window } }
    function Open-Guide {
        foreach ($d in @((Split-Path -Parent $PSScriptRoot), $PSScriptRoot)) {
            $f = [System.IO.Path]::Combine($d, 'README.txt')
            if ([System.IO.File]::Exists($f)) { [void](Open-Thing 'guide' $f $d); return }
        }
        Show-Over 'README.txt is not in this package.' @(@{ T = 'OK'; Safe = $true; Do = { Hide-Over } }) { Hide-Over }
    }

    # The window is to be closed while the installer works: it is never stopped in the middle.
    function Request-Close {
        $St.Asked = 'close'
        $t = "The installer is still at work.`n`nIf you close this window, it finishes what it is doing by itself and takes `"no`" for every question."
        if ($St.StopButton -and $St.StopButton.Visibility -eq 'Visible') { $t += ' The download stops.' }
        if ($St.Runs.Count) { $t += ' The steps after this one are not done.' }
        Show-Over $t @(@{ T = 'Close the window'; Do = { $St.Asked = ''; Close-Window } }, @{ T = 'Keep it open'; Safe = $true; Do = { Stop-Close } }) { Stop-Close }
    }
    function Stop-Close { $St.Asked = ''; Hide-Over; if ($St.Ask) { Show-Asked } }

    # Ten times a second: the installer's events, and whether it has ended.
    function Step-Window {
        if (-not $St.Proc) { return }
        $gone = $St.Proc.HasExited                                     # looked at first: what it wrote before is then read below
        Read-Events
        if (-not $gone) { return }
        $St.Proc.Dispose(); $St.Proc = $null
        if ($St.Job -eq 'look') {
            $St.Desc = $null
            try { $St.Desc = [System.IO.File]::ReadAllText($St.DescFile) | ConvertFrom-Json; [System.IO.File]::Delete($St.DescFile) } catch { }
            Show-Start
        } elseif ($St.Job -eq 'check') {
            $r = $null
            try { $r = [System.IO.File]::ReadAllText($St.CheckFile) | ConvertFrom-Json; [System.IO.File]::Delete($St.CheckFile) } catch { }
            Show-Updates $r
        } else { Complete-Run }
    }

    # ---- for the tests only --------------------------------------------------------------------------------------
    function Save-Picture([string]$File, [double]$By) {
        $Win.UpdateLayout(); $Win.Dispatcher.Invoke([action] {}, 'ApplicationIdle')
        $rt = New-Object System.Windows.Media.Imaging.RenderTargetBitmap([int]($Ui.Back.ActualWidth * $By), [int]($Ui.Back.ActualHeight * $By), (96 * $By), (96 * $By), [System.Windows.Media.PixelFormats]::Pbgra32)
        $rt.Render($Ui.Back)
        $e = New-Object System.Windows.Media.Imaging.PngBitmapEncoder
        $e.Frames.Add([System.Windows.Media.Imaging.BitmapFrame]::Create($rt))
        $f = [System.IO.File]::Create($File); try { $e.Save($f) } finally { $f.Dispose() }
    }
    function Write-Shots {
        $Win.Show()
        $snap = { param($Name) Save-Picture ([System.IO.Path]::Combine($Shot, "$Name.png")) $Scale }
        $game = [ordered]@{ path = 'C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4'; ok = $true; why = ''; running = ''; needsAdmin = $false; freeMB = 90000; needMB = 604; installed = $false; version = ''; compare = 1
                  manifestProblem = ''; renderer = $false; foreign = @(); tools = @(); toolsRecorded = $false; eileen = ''; eileenHalf = $false; eileenCut = $false; eileenOut = $false; own = @()
                  hdtex = ''; hdtexCut = $false; hdtexCount = 0; hdtexDisk = 0; hdtexPart = 0; hdtexMissing = 0; toolsBroken = $false }
        $desc = [ordered]@{ error = ''; package = @{ version = '4.0.0'; problem = ''; refinedBytes = 157836934; rendererBytes = 592065; toolsBytes = 185290552; toolsFrom = 'download'; toolsVersion = '4.9.0'; toolsDownload = 82837504
                              hdtex = @{ from = 'download'; version = '1.0.0'; download = 2147483648; disk = 1825361100; full = 6871947673; problem = '' } }
                  eileen = @{ from = 'download'; version = ''; bytes = 0 }; games = @($game) }
        $show = { param($Change)
            $g = [ordered]@{}; foreach ($k in $game.Keys) { $g[$k] = $game[$k] }; foreach ($k in $Change.Keys) { $g[$k] = $Change[$k] }
            $desc.games = @($g); $St.Found = @(); $St.Desc = ($desc | ConvertTo-Json -Depth 8) | ConvertFrom-Json; Show-Start }
        $in = @{ installed = $true; version = '3.121.0'; renderer = $true; tools = @(@{ key = 'cm' }); toolsRecorded = $true; eileen = '1.61.0'; eileenOut = $true
                 own = @(@{ key = 'a'; name = 'your settings (SH4Refined.ini)'; count = 1 }, @{ key = 'b'; name = 'the logs'; count = 81 }, @{ key = 'c'; name = 'your preview pictures (F7)'; count = 4 },
                         @{ key = 'd'; name = 'your own content (SH4Refined\custom\)'; count = 17 }, @{ key = 'e'; name = 'SH4 Content Manager: your data'; count = 93 }, @{ key = 'f'; name = 'SH4 Content Manager: settings.json'; count = 1 }, @{ key = 'g'; name = 'SH4 Texture Studio: your data'; count = 8402 }) }
        & $show @{}; & $snap '1_choose'
        & $show @{ needsAdmin = $true; foreign = @('winmm.dll', 'd3d9.dll'); freeMB = 300 }; & $snap '1b_choose_notes'
        & $show @{ freeMB = 2900 }; $St.Parts['hdtex'].IsChecked = $true; $St.Parts['tools'].IsChecked = $true; Update-Choose; & $snap '1c_choose_hd'
        & $show @{}; $St.Parts['hdtex'].IsChecked = $true; $St.Parts['eileen'].IsChecked = $true; $St.Parts['refined'].IsChecked = $false; Update-Choose; & $snap '1d_choose_no_base'
        & $show @{}; $St.Kind = 'install'; Show-Work 'install'
        Show-Progress 'checking the package' 74 75; Show-Progress 'checking the tools' 5000 5090; Show-Progress 'installing the files' 74 75; Show-Progress 'copying the tools' 3100 5090
        & $snap '2_installing'
        Show-Progress 'downloading HD Textures (1 of 2)' 734003200 1073741824; & $snap '2e_download'
        $St.Ask = @{ Id = 'x'; Text = "Show Playable Eileen's sharper skins? This switches texture replacement on (Pack=1)." }; Show-Asked; & $snap '2b_question'
        $St.Ask = $null; Hide-Over
        foreach ($l in 'Package v4.0.0: 75 file(s) checked (md5).', 'Tools: 5090 file(s) of 2 tool(s) checked (size, md5).', "Game folder: $($game.path)", 'Mode: fresh install', '  copy             75 file(s)', '  copy     winmm.dll') { Add-Detail $l }
        Show-Details $true; & $snap '2c_details'
        Request-Close; & $snap '2d_close'; Hide-Over
        $St.Kind = 'install'; $St.Warn = @(); $St.Facts = @{ version = '4.0.0'; eileen = 'done'; start = '1'; languages = '7' }; Show-Ready; & $snap '3_ready'
        $St.Facts['hdtex'] = 'done'; $St.Facts['hdtexText'] = 'HD Textures v1.0.0 are in: 535 pictures, 1.7 GB in the game folder (Windows keeps them squeezed; plain they would take 6.4 GB).'; Show-Ready; & $snap '3d_ready_hd'
        $St.Facts = @{ version = '4.0.0'; start = '1'; languages = '7' }
        $St.Facts['eileen'] = 'failed'
        $St.Warn = @('The Microsoft Visual C++ 2015-2022 Redistributable (x86) looks missing (msvcp140.dll not found in C:\Windows\SysWOW64). GOG''s d3d8.dll needs it (the 32-bit one, even on 64-bit Windows); without it the game may not start. Get it from https://aka.ms/vs/17/release/vc_redist.x86.exe . The install goes on.',
                    'Playable Eileen could not be downloaded (The remote name could not be resolved: ''api.github.com''). SH4 Refined is installed as usual.')
        Show-Ready; & $snap '3b_ready_warnings'
        $St.Warn = @(); Show-Failed 'SH4 Content Manager is running (it answers on 127.0.0.1:8790): close it (its console window) first. Nothing changed.'; & $snap '3c_failed'
        & $show $in; & $snap '4_installed'
        $x = $in.Clone(); $x.compare = -1; $x.version = '4.1.0'; & $show $x; & $snap '4b_installed_newer'
        Show-Updates (('{"error":"","parts":[{"key":"base","name":"Base","have":"4.8.0","newest":"4.9.0","isNew":true,"bytes":82837504,"note":""},{"key":"tools","name":"Tools","have":"Content Manager 0.16.1, Texture Studio 1.27.1","newest":"Content Manager 0.16.2, Texture Studio 1.27.1","isNew":true,"bytes":80837504,"note":""},{"key":"eileen","name":"Playable Eileen","have":"1.61.0","newest":"1.61.0","isNew":false,"bytes":0,"note":""},{"key":"hdtex","name":"HD Textures","have":"1.0.0","newest":"1.1.0","isNew":true,"bytes":2147483648,"note":""}]}') | ConvertFrom-Json); & $snap '4c_updates'
        Show-Updates (('{"error":"Could not check for an update: could not reach https://api.github.com/repos/Gear2ndGandalf/sh4-refined/releases/latest : The remote name could not be resolved: ''api.github.com''","parts":[]}') | ConvertFrom-Json); & $snap '4d_updates_no_net'
        $in.hdtex = '1.0.0'; $in.hdtexDisk = 1825361100; $in.hdtexCount = 535
        & $show $in; & $snap '4e_installed_hd'
        & $show $in; Show-Choose 'parts'; $St.Parts['eileen'].IsChecked = $false; Update-Choose; & $snap '5_parts'
        & $show $in; Show-Choose 'parts'; $St.Parts['refined'].IsChecked = $false; Update-Choose; & $snap '5b_parts_no_base'
        Show-Remove; & $snap '6_remove'
        $St.Kind = 'remove'; $St.Warn = @('2 save bank file(s) (Save Banks 2 and up) and 5 quick save(s) are only reachable with SH4 Refined; they stay in save\.'); Show-Ready; & $snap '6b_removed'
        $desc.games = @(); $St.Desc = ($desc | ConvertTo-Json -Depth 8) | ConvertFrom-Json; Show-Start; & $snap '7_no_game'
        & $show @{ ok = $false; why = "This is an older GOG build of Silent Hill 4 (before version 7). SH4 Refined needs the GOG release, version 7 (2.0.0.7).  It is not GOG v7 (md5 15A85581ECA3D0664089C440B0ACADA1).  What to do: install Silent Hill 4 from GOG (version 7; GOG Galaxy updates it) and run this again with that game folder, or give the right folder with -GameDir. Nothing changed." }; & $snap '7b_wrong_game'
        & $show @{}; $St.Found = @($game.path, 'D:\GOG Games\Silent Hill 4'); Select-Game; & $snap '7c_two_games'; Hide-Over
        $Win.Width = 683; $Win.Height = 344; & $show $in; Show-Choose 'parts'; & $snap '8_small_screen'
        $St.Leave = $true; $Win.Close()
    }
    # One step of -SelfTest each time when its page is there: "wait <page>", "over" (a question is there), "click <button>",
    # "tick <part> on|off", "own <text in the key> on|off", "press <button in the question>", "expect <head|sub|body|over|details|main> <regex>",
    # "game <folder>", "shot <file>", "close", "esc".
    $script:Tst = @{ Lines = @(); At = 0; Since = [System.Diagnostics.Stopwatch]::StartNew() }
    if ($SelfTest) { $Tst.Lines = @([System.IO.File]::ReadAllLines($SelfTest) | Where-Object { $_ }) }
    function Write-Test([string]$Line) { [System.IO.File]::AppendAllText($SelfTestLog, $Line + "`r`n") }
    function Get-AllText($Thing) {
        $o = @()
        foreach ($x in [System.Windows.LogicalTreeHelper]::GetChildren($Thing)) {
            if ($x -is [System.Windows.Controls.TextBlock]) { $o += $x.Text } elseif ($x -is [string]) { $o += $x } elseif ($x -is [System.Windows.DependencyObject]) { $o += @(Get-AllText $x) }
        }
        return $o
    }
    function Push-Button($Where, [string]$Name) {
        $all = @($Where.Children | Where-Object { $_ -is [System.Windows.Controls.Button] })
        $b = @($all | Where-Object { ((@($_.Content | Where-Object { $_ -is [string] }) + @(Get-AllText $_)) -join ' ') -like "$Name*" }) | Select-Object -First 1
        if (-not $b -or -not $b.IsEnabled) { return $false }
        $b.RaiseEvent((New-Object System.Windows.RoutedEventArgs([System.Windows.Controls.Primitives.ButtonBase]::ClickEvent)))
        return $true
    }
    function Step-SelfTest {
        if ($Tst.At -ge $Tst.Lines.Count) { Write-Test 'END'; $St.Leave = $true; $Win.Close(); return }
        $l = $Tst.Lines[$Tst.At]; $c, $a = $l.Split(' ', 2)
        $ok = $null
        switch ($c) {
            'wait'   { if ($St.Page -eq $a -and $Ui.Over.Visibility -ne 'Visible') { $ok = $true } }
            'over'   { if ($Ui.Over.Visibility -eq 'Visible') { $ok = $true } }
            'click'  { $ok = ((Push-Button $Ui.Buttons $a) -or (Push-Button $Ui.Body $a)) }
            'press'  { $ok = ((Push-Button $Ui.OverButtons $a) -or (Push-Button $Ui.OverList $a)) }
            'tick'   { $k, $v = $a.Split(' '); $St.Parts[$k].IsChecked = ($v -eq 'on'); Update-Choose; $ok = $true }
            'own'    { $k, $v = $a.Split(' '); $x = @($St.Own.Keys | Where-Object { $_ -like "*$k*" }); $ok = ($x.Count -eq 1); if ($ok) { $St.Own[$x[0]].IsChecked = ($v -eq 'on') } }
            'expect' {
                $k, $v = $a.Split(' ', 2)
                $have = switch ($k) { 'head' { $Ui.Head.Text } 'sub' { $Ui.Sub.Text } 'body' { @(Get-AllText $Ui.Body) -join ' ' } 'over' { $Ui.OverText.Text } 'details' { $Ui.Details.Text } 'main' { $m = Get-Main; "$($m.Content) $($m.IsEnabled)" } }
                $ok = ($have -match $v)
                if (-not $ok) { Write-Test "     $k = $have" }
            }
            'game'   { Set-Game $a; $ok = $true }
            'shot'   { Save-Picture $a 1.0; $ok = $true }
            'close'  { $Tst.At++; $Tst.Since.Restart(); Write-Test "PASS $l"; $Win.Close(); return }
            'esc'    { if ($St.OverEsc) { & $St.OverEsc } else { & $St.Esc }; $ok = $true }
            default  { $ok = $false }
        }
        if ($null -eq $ok) {
            if ($Tst.Since.Elapsed.TotalSeconds -lt 180) { return }
            Write-Test "     page $($St.Page), $($Ui.Head.Text), $(@(Get-AllText $Ui.Body) -join ' ')"
            $ok = $false
        }
        Write-Test $(if ($ok) { "PASS $l" } else { "FAIL $l" })
        $Tst.At++; $Tst.Since.Restart()
        if (-not $ok) { $Tst.At = $Tst.Lines.Count }
    }

    $script:Quiet = [bool]($Shot -or $SelfTest)
    $Ui.Change.Add_Click({ Select-Game })
    $Ui.More.Add_Click({ Show-Details ($Ui.Details.Visibility -ne 'Visible') })
    $Win.Add_PreviewKeyDown({ param($Sender, $E)
        if ($Ui.BodyView.Visibility -eq 'Visible' -and $E.Key -eq 'PageDown') { $Ui.BodyView.PageDown(); $E.Handled = $true }
        if ($Ui.BodyView.Visibility -eq 'Visible' -and $E.Key -eq 'PageUp') { $Ui.BodyView.PageUp(); $E.Handled = $true }
        if ($E.Key -ne 'Escape') { return }
        $E.Handled = $true
        if ($St.OverEsc) { & $St.OverEsc } elseif ($St.Esc) { & $St.Esc }
    })
    $Win.Add_Closing({ param($Sender, $E)
        if ($St.Leave -or $St.Job -ne 'run' -or -not $St.Proc -or $St.Proc.HasExited) { return }
        $E.Cancel = $true
        Request-Close
    })
    $Win.Add_ContentRendered({ $script:Shown = $true; if (-not $Quiet) { [void]$Win.Activate() } })
    # after the first page an error is told in the window, which stays; before it, the text mode takes over
    $Win.Dispatcher.add_UnhandledException({ param($Sender, $E)
        if (-not $script:Shown) { return }
        $E.Handled = $true
        Add-Detail "(window) $($E.Exception.Message)"
        if ($SelfTestLog) { [System.IO.File]::AppendAllText($SelfTestLog, "FAIL window error: $($E.Exception)`r`n") }
    })
    if ($Quiet) {                                                     # tests: beside the screen, never in front, not in the task bar
        $Win.WindowStartupLocation = 'Manual'; $Win.Left = [System.Windows.SystemParameters]::VirtualScreenLeft - 3000; $Win.Top = 0; $Win.ShowActivated = $false; $Win.ShowInTaskbar = $false
        $Win.Width = 876; $Win.Height = 599
    }
    if ($Shot) { Write-Shots; exit 0 }
    $timer = New-Object System.Windows.Threading.DispatcherTimer
    $timer.Interval = [TimeSpan]::FromMilliseconds(100)
    $timer.Add_Tick({ Step-Window; if ($SelfTest) { Step-SelfTest } })
    Start-Look ''
    $timer.Start()
    [void]$Win.ShowDialog()
    $timer.Stop()
    Remove-TalkDir
    exit 0
} catch {
    if ($Shot -or $SelfTest -or $TestMode) { [Console]::Error.WriteLine("window: $($_.Exception.Message) $($_.InvocationInfo.PositionMessage)") }
    try { Remove-TalkDir } catch { }
    if ($script:Shown) { exit 0 }
    exit 77
}
