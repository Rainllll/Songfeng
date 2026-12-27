# Use a separate save directory for each test. Desktop checks leave UE's display choice intact.
[CmdletBinding()]
param(
    [string]$Build = (Join-Path $PSScriptRoot '..\Saved\StagedBuilds\Windows'),
    [string]$Output = (Join-Path $PSScriptRoot '..\Saved\LocalQA'),
    [int[]]$Cases = @(0,3,12,4,14,15,16,17,18,19,24,20,23,6,7,21,22,25,2,9,10,13,27,28,29,30,31,1),
    [int]$Width = 1280,
    [int]$Height = 720,
    [int]$ExpectedQuality = -1,
    [switch]$Audio,
    [switch]$Desktop,
    [ValidateRange(1,2)][int]$MixedChapter
)
$ErrorActionPreference = 'Stop'
if ($Desktop) {
    if (!$PSBoundParameters.ContainsKey('Cases')) { $Cases = @(0,10) }
    if (!$PSBoundParameters.ContainsKey('Output')) { $Output = Join-Path $PSScriptRoot '..\Saved\DisplayQA' }
    if (!$PSBoundParameters.ContainsKey('Width') -or !$PSBoundParameters.ContainsKey('Height')) {
        throw 'For -Desktop, specify the expected display size with -Width and -Height.'
    }
}
function Read-SongfengPngSize([string]$Path) {
    $file = [IO.File]::OpenRead($Path)
    try {
        $header = New-Object byte[] 24
        if ($file.Read($header,0,24) -ne 24 -or
            [BitConverter]::ToString($header,0,8) -ne '89-50-4E-47-0D-0A-1A-0A' -or
            [Text.Encoding]::ASCII.GetString($header,12,4) -ne 'IHDR') { return 'InvalidPNG' }
        $x = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,16))
        $y = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,20))
        return ('{0}x{1}' -f $x,$y)
    } finally { $file.Dispose() }
}
$Build = (Resolve-Path -LiteralPath $Build).Path
$exe = Join-Path $Build 'Songfeng.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {throw "Missing $exe"}
[void][IO.Directory]::CreateDirectory($Output)
$Output = (Resolve-Path -LiteralPath $Output).Path
$summary = @()
foreach ($case in $Cases) {
    if ($case -notin 0,1,2,3,4,6,7,9,10,12,13,14,15,16,17,18,19,20,21,22,23,24,25,27,28,29,30,31) {throw "No case $case"}
    $id = $case
    $name = 'Case' + $case
    $folder = if ($id -in 6,7,21,22,25) { 'SavedPair' } elseif ($id -in 30,31) { 'ArsenalPair' } else { $name }
    $dir = Join-Path $Output $folder
    [void][IO.Directory]::CreateDirectory($dir)
    $options = '-UserDir="' + $dir + '" -NoSplash -NoCrashDialog -NoAnalytics'
    $options += " -corelimit=5 -culture=zh-Hans -SFTest=$id -SFShots"
    if (!$Desktop) {
        $options += " -RenderOffscreen -unattended -windowed -ForceRes -ResX=$Width -ResY=$Height"
        # UE disables the audio device in benchmark mode. The device test
        # runs on wall time and silences the signal after counting frames.
        if (!($Audio -and $case -eq 15)) { $options += ' -benchmark -fps=30' }
    }
    if ($case -in 6,7,21,22,25,30,31) { $options += ' -SFSaveTest' }
    if ($case -eq 25) { $options += ' -SFSelect' }
    if ($case -in 20,23) { $options += ' -SFChapter=2' }
    $mixed = $case -eq 1 -and $PSBoundParameters.ContainsKey('MixedChapter')
    if ($mixed) { $options += " -SFStyle=14 -SFChapter=$MixedChapter" }
    if ($case -eq 6) { $options += ' -SFQuality=1' }
    if ($case -eq 7) {
        if ($Cases -contains 6) { $options += ' -SFCheckQuality=1' }
        elseif ($ExpectedQuality -ge 0) { $options += " -SFCheckQuality=$ExpectedQuality" }
    }
    if ($Audio -and $case -eq 15) { $options += ' -SFSoundDevice' }
    elseif ($Audio) { $options += ' -nosound -SFAudioPrint' }
    else { $options += ' -nosound' }
    Write-Output ("Starting " + $name)
    $start = Get-Date
    $proc = Start-Process -FilePath $exe -WorkingDirectory $Build -ArgumentList $options -PassThru -WindowStyle Hidden
    if (!$proc.WaitForExit(280000)) { throw "$name timed out after 280 s" }
    $end = Get-Date
    $shots = @(Get-ChildItem -LiteralPath $dir -Recurse -File -Filter '*.png' | Where-Object { $_.LastWriteTime -ge $start.AddMilliseconds(-500) })
    $tag = "g" + $id + "_"
    $pass = @($shots | Where-Object { $_.Name -eq ($tag + 'pass.png') -and $_.Length -gt 20000 })
    $fail = @($shots | Where-Object { $_.Name -eq ($tag + 'fail.png') })
    $valid = $proc.ExitCode -eq 0 -and $pass.Count -eq 1 -and $fail.Count -eq 0
    $sizes = @($shots | ForEach-Object { Read-SongfengPngSize $_.FullName } | Sort-Object -Unique)
    if ($sizes.Count -ne 1 -or $sizes[0] -ne ('{0}x{1}' -f $Width,$Height)) {
        Write-Warning ("Expected {0}x{1}. Captured {2}." -f $Width,$Height,($sizes -join ', '))
        $valid = $false
    }
    if ($mixed) {
        foreach ($scene in 'coverage','march','defense5','report') {
            if ($shots.Name -notcontains ($tag + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -ge 27) {
        $expected = switch ($case) {
            27 { foreach ($n in 0..4) { foreach ($t in 9,92,171) { "walk${n}_$t" } } }
            28 { 'picker','pair','chainPath','bladePath','chainGuide','bladeGuide','bladeHover','chain','blade','chainAim','bladeAim','compare' }
            29 { foreach ($n in 0..2) { foreach ($t in 5,19,32,52,124,176,238,279) { "take${n}_$t" } } }
            30 { 'writePass','writeFord' }
            31 { 'readPass','readFord' }
        }
        foreach ($scene in $expected) {
            if ($shots.Name -notcontains ($tag + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 3) {
        foreach ($mode in 'low','mid','high'){
            if ($shots.Name -notcontains ('g3_quality_' + $mode + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 4) {
        foreach ($scene in 'level1','branch','special') {
            if ($shots.Name -notcontains ('g4_' + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 14) {
        foreach ($scene in 'select','wheel','raise','glow','branches','choose','max','orders','full','pad0','pad4','pad7','pad9','top','missing','crowd_hover','switched','crowd','paths0','paths1','paths2','edge') {
            if ($shots.Name -notcontains ('g14_' + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -in 16,17,18) {
        $expected = if ($case -eq 16) {
            'intel','pinned','soldier','lost','opening','after','locate','focus','won','victorymap'
        } elseif ($case -eq 17) {
            'preview','impact','assist','frost','mixed','benefit'
        } else {
            'empty','build','changed','original','replacement','restore'
        }
        foreach ($scene in $expected) {
            if ($shots.Name -notcontains ($tag + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -in 19,20,21,22,23,24,25) {
        $expected = switch ($case) {
            19 { 'select','winter','board','routes','roster','crossfire','resume' }
            20 { 'fork','flank','rush','giant','bossintel','won','field','record','best' }
            21 { 'legacy','both' }
            22 { 'restored','dual','advance','continued' }
            23 { 'lost','retrymap','retry' }
            24 { 'chapters','bridges','pause','leave','checkpoint','restart','continue' }
            25 { 'complete','stars' }
        }
        foreach ($scene in $expected) {
            if ($shots.Name -notcontains ($tag + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 15) {
        foreach ($scene in 'sound','muted'){
            if ($shots.Name -notcontains ('g15_' + $scene + '.png')) { $valid = $false }
        }
    }
    if ($Audio -and $case -ne 15) {
        $track=Get-Item -LiteralPath "$dir\Saved\SoundQA\Session.pcm" -ErrorAction SilentlyContinue
        if (!$track -or $track.Length -lt 32000 -or $track.LastWriteTime -lt $start.AddMilliseconds(-500)) { $valid=$false }
        if ($mixed -or $case -in 28,29) {
            $events=Get-Item -LiteralPath "$dir\Saved\SoundQA\Events.csv" -ErrorAction SilentlyContinue
            if (!$events -or $events.LastWriteTime -lt $start.AddMilliseconds(-500)) { $valid=$false }
            else {
                $lines=Get-Content -LiteralPath $events.FullName
                foreach ($effect in 'ArcStrike','BladeCast','BladeTurn') {
                    if (!($lines -match ('^'+$effect+',[1-9][0-9]*$'))) {
                        Write-Warning "Missing $effect in $name"
                        $valid=$false
                    }
                }
            }
        }
    }
    if ($case -eq 12) {
        foreach ($scene in 'settings','guide_ice','enemy','controls','picker','short','upgrade','armed','selling','aim','exit','resume','edge') {
            if ($shots.Name -notcontains ('g12_' + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 13) {
        foreach ($mark in 32,172,259,321,429,470,591,688,712,820,894) {
            if ($shots.Name -notcontains ('g13_step' + $mark + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 10) {
        foreach ($scene in 'title','start','field','brook','gate','towers'){
            if ($shots.Name -notcontains ('g10_' + $scene + '.png')) { $valid = $false }
        }
    }
    if ($case -eq 9) {
        foreach ($step in 'approach','hit','fall','impact','down','fade'){
            foreach ($take in 0..4){
                if ($shots.Name -notcontains ('g9_' + $step + $take + '.png')) { $valid = $false }
            }
        }
    }
    $record = [PSCustomObject]@{ Case=$name; Passed=$valid; ExitCode=$proc.ExitCode; Seconds=[math]::Round(($end-$start).TotalSeconds,2); Images=$shots.Count; Viewport=($sizes -join ',') }
    $summary += $record
    $record | Format-Table -AutoSize
    $summary | Export-Csv -LiteralPath (Join-Path $Output 'summary.csv') -Encoding UTF8
    if (!$valid) { $shots | Select-Object -ExpandProperty Name }
}
if (@($summary | Where-Object { !$_.Passed }).Count -gt 0) { throw "Failed checks, see $Output" }
Write-Output "All $($summary.Count) checks passed in $Output"
