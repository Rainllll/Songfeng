# Local builder for the UE 5.8 Songfeng project. Defaults to compiling the editor module.
[CmdletBinding()]
param(
    [ValidateSet('Editor','Play','Package')][string]$Mode = 'Editor',
    [string]$EngineRoot = 'E:\UnrealEngine\UE_5.8',
    [string]$CacheRoot = 'E:\UnrealCache\Songfeng',
    [ValidateRange(1,32)][int]$Jobs = 3,
    [ValidateRange(1,2)][int]$Chapter = 1
)
$ErrorActionPreference = 'Stop'
$projectDir = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$project = Join-Path $projectDir 'Songfeng.uproject'
$engine = Join-Path $EngineRoot 'Engine'
$buildFile = Join-Path $engine 'Build\BatchFiles\Build.bat'
$uat = Join-Path $engine 'Build\BatchFiles\RunUAT.bat'
$editor = Join-Path $engine 'Binaries\Win64\UnrealEditor.exe'
$python = Join-Path $engine 'Binaries\ThirdParty\Python3\Win64\python.exe'
foreach ($item in @($project,$buildFile,$uat,$editor,$python)) {
    if (!(Test-Path -LiteralPath $item -PathType Leaf)) {throw "Missing $item. Check -EngineRoot."}
}
foreach ($dir in 'Temp','Logs','DotNet','Nuget','DesignTests') {
    [void][System.IO.Directory]::CreateDirectory((Join-Path $CacheRoot $dir))
}
$CacheRoot = (Resolve-Path -LiteralPath $CacheRoot).Path
$envMap = @{
    'TEMP' = "$CacheRoot\Temp"
    'TMP' = "$CacheRoot\Temp"
    'DOTNET_CLI_HOME' = "$CacheRoot\DotNet"
    'NUGET_PACKAGES' = "$CacheRoot\Nuget"
    'DOTNET_CLI_TELEMETRY_OPTOUT' = '1'
    'PYTHONUTF8' = '1'
}
$previous = @{}
Push-Location -LiteralPath $projectDir
try {
    foreach ($key in $envMap.Keys) {
        $previous[$key] = [Environment]::GetEnvironmentVariable($key, 'Process')
        [Environment]::SetEnvironmentVariable($key,$envMap[$key],'Process')
    }
    & $python -B "$PSScriptRoot\CheckDesign.py"
    if ($LASTEXITCODE -ne 0) {throw 'Design check failed. Fix the named JSON before building.'}
    & $buildFile SongfengEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE "-MaxParallelActions=$Jobs" "-Log=$CacheRoot\Logs\EditorBuild.log"
    if ($LASTEXITCODE -ne 0) {throw 'Editor module build failed'}
    if ($Mode -eq 'Play') {
        $options = '"' + $project + '" -game -NoSplash -NoLiveCoding -NoAnalytics -culture=zh-Hans'
        $options += ' -UserDir="' + $CacheRoot + '\DesignTests"'
        if ($PSBoundParameters.ContainsKey('Chapter')) { $options += " -SFChapter=$Chapter -SFFastStart" }
        # This is the interactive play window explicitly requested with -Mode Play.
        Start-Process -FilePath $editor -ArgumentList $options -WorkingDirectory $projectDir -WindowStyle Normal
    } elseif ($Mode -eq 'Package') {
        & $uat BuildCookRun "-project=$project" -installed -nop4 -unattended -nocompileeditor -skipbuildeditor -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -package -map=/Game/Maps/PinePass -utf8output -NoDebugInfo "-ubtargs=-MaxParallelActions=$Jobs" '-AdditionalCookerOptions=-corelimit=6 -culture=en -noanalytics'
        if ($LASTEXITCODE -ne 0) {throw 'Win64 package failed'}
        $staged = Join-Path $projectDir 'Saved\StagedBuilds\Windows'
        foreach ($item in 'Songfeng.exe','Engine','Songfeng','NOTICES.txt') {
            if (!(Test-Path -LiteralPath (Join-Path $staged $item))) {throw "Missing packaged item $item"}
        }
        Write-Output "Packaged game: $staged\Songfeng.exe"
    }
} finally {
    foreach ($key in $previous.Keys) {[Environment]::SetEnvironmentVariable($key,$previous[$key],'Process')}
    Pop-Location
}
