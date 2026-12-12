param([string]$EngineRoot)
$ErrorActionPreference = "Stop"

function Get-RainlineEngine([string]$path) {
    if (!$path -or !(Test-Path -LiteralPath (Join-Path $path "Engine\Binaries\Win64\UnrealEditor.exe"))) { return }
    $versionPath = Join-Path $path "Engine\Build\Build.version"
    if (!(Test-Path -LiteralPath $versionPath)) { return }
    try {
        $buildInfo = Get-Content -LiteralPath $versionPath -Raw | ConvertFrom-Json
        if ($buildInfo.MajorVersion -ne 5 -or $buildInfo.MinorVersion -ne 8) { return }
        $version = [version]::new(5, 8, [int]$buildInfo.PatchVersion)
        [pscustomobject]@{ Path = $path; Version = $version }
    } catch {
        Write-Verbose "Could not inspect $versionPath"
    }
}

try {
    $project = Join-Path $PSScriptRoot "Rainline.uproject"
    if ($EngineRoot) {
        $install = Get-RainlineEngine $EngineRoot
        if (!$install) { throw "The specified -EngineRoot must contain a UE 5.8 editor and Engine\Build\Build.version." }
    } else {
        $candidates = @($env:UE_ROOT, "D:\SOFTWARES\UNREAL ENGINE\UE_5.8")
        $launcherDb = Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat"
        if (Test-Path -LiteralPath $launcherDb) {
            try {
                $installs = (Get-Content -LiteralPath $launcherDb -Raw | ConvertFrom-Json).InstallationList
                $candidates += @($installs | Where-Object { $_.AppName -like "UE_*" } | ForEach-Object { $_.InstallLocation })
            } catch {
                Write-Verbose "Could not read the Epic Games Launcher install list."
            }
        }
        $registered = Get-ItemProperty -LiteralPath "HKCU:\Software\Epic Games\Unreal Engine\Builds" -ErrorAction SilentlyContinue
        if ($registered) {
            $candidates += @($registered.PSObject.Properties | Where-Object { $_.Name -notlike "PS*" -and $_.Value -is [string] } | ForEach-Object { $_.Value })
        }
        $epicRoot = Join-Path $env:ProgramFiles "Epic Games"
        $candidates += @((Join-Path $epicRoot "UE_5.8"), (Join-Path $epicRoot "UE_5.8.4"))
        $valid = @($candidates | Where-Object { $_ } | Select-Object -Unique | ForEach-Object { Get-RainlineEngine $_ })
        $install = $valid | Where-Object { $_.Version -eq [version]"5.8.4" } | Select-Object -First 1
        if (!$install) { $install = $valid | Sort-Object Version -Descending | Select-Object -First 1 }
        if (!$install) { throw "Could not find your UE 5.8 installation. Set UE_ROOT to the folder containing Engine, or pass -EngineRoot to Launch.ps1." }
    }
    $engine = $install.Path
    $editor = Join-Path $engine "Engine\Binaries\Win64\UnrealEditor.exe"
    $cmdEditor = Join-Path $engine "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $build = Join-Path $engine "Engine\Build\BatchFiles\Build.bat"
    Write-Host "Building Rainline with Unreal Engine $($install.Version) from $engine"
    $logDirectory = Join-Path $PSScriptRoot "Saved\Logs"
    [void][System.IO.Directory]::CreateDirectory($logDirectory)
    $buildLog = Join-Path $logDirectory "RainlineBuild.txt"
    Write-Host "Build output: $buildLog"
    $previousPreference = $ErrorActionPreference
    try {
        # Windows PowerShell represents native stderr as ErrorRecord objects.
        # Keep both streams and let Build.bat's exit status determine build success.
        $ErrorActionPreference = "Continue"
        & $build RainlineEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE 2>&1 |
            ForEach-Object { $_.ToString() } | Tee-Object -FilePath $buildLog
        $buildExit = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $previousPreference
    }
    if ($buildExit -ne 0) { throw "RainlineEditor build failed (exit $buildExit). The compiler output is in $buildLog" }
    $marker = Join-Path $PSScriptRoot "Saved\RainlineContent-UE58-v1.ready"
    $map = Join-Path $PSScriptRoot "Content\Relay\Maps\NightDispatch.umap"
    $complete = (Test-Path (Join-Path $PSScriptRoot "Content\Relay\Maps\GridBlackout.umap")) -and (Test-Path $marker) -and (Test-Path $map)
    foreach ($type in @("Audio","Textures","Meshes")) {
        Get-ChildItem (Join-Path $PSScriptRoot "SourceArt\$type") -File | ForEach-Object {
            if (!(Test-Path (Join-Path $PSScriptRoot ("Content\Relay\$type\" + $_.BaseName + ".uasset")))) { $complete = $false }
        }
    }
    foreach ($m in @("Roof","Concrete","Metal","Window","Wood","Paint","Figure")) {
        if (!(Test-Path (Join-Path $PSScriptRoot "Content\Relay\Materials\M_$m.uasset"))) { $complete = $false }
    }
    if (!$complete) {
        if (Test-Path $marker) { Remove-Item $marker }
        Write-Host "Preparing the chase level, materials and sound. The first shader compilation can take several minutes."
        $bake = Join-Path $PSScriptRoot "Content\Python\bake_relay.py"
        # Keep explicit inner quotes for FParse on paths that contain spaces.
        $bakeArg = '-ExecutePythonScript="' + $bake + '"'
        $proc = Start-Process $cmdEditor -ArgumentList @(('"' + $project + '"'), $bakeArg, '-RainlineBake', '-unattended', '-nosplash', '-stdout', '-FullStdOutLogOutput') -NoNewWindow -PassThru -Wait
        if ($proc.ExitCode -ne 0 -or !(Test-Path $marker) -or !(Test-Path $map)) {
            throw "Content preparation stopped. See Saved\Logs\Rainline.log and the console output. Run this launcher again after resolving the reported error."
        }
    }
    Write-Host "Launching Night Dispatch. Press E to begin."
    Start-Process $editor -ArgumentList @(('"' + $project + '"'), '/Game/Relay/Maps/NightDispatch', '-game', '-windowed', '-ResX=1440', '-ResY=810')
    exit 0
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
