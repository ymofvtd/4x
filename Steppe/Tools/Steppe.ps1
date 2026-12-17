[CmdletBinding()]
param(
    [ValidateSet('Play','Editor','Build','Package','Check','Tour','PassTour','CityTour','BagTour','MilestoneTour','City','Workers','CityFloor','CityHUD','UpgradeHUD','Nodes','Import','Materials')]
    [string]$Action='Play'
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$project=Join-Path $root 'Steppe.uproject'
$registered=(Get-ItemProperty -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).'5.9'
$locations=@($env:UE_ROOT,$registered,"$env:USERPROFILE\Epic Games\UE_5.9","$env:ProgramFiles\Epic Games\UE_5.9")
$ue=$locations | Where-Object { $_ -and (Test-Path -LiteralPath "$_\Engine\Binaries\Win64\UnrealEditor.exe") } | Select-Object -First 1
if (!$ue) { throw 'Set UE_ROOT to the UE 5.9 installation folder.' }
$editor=Join-Path $ue 'Engine\Binaries\Win64\UnrealEditor.exe'
$batch=Join-Path $ue 'Engine\Build\BatchFiles'
$needsBuild=!(Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-Steppe.dll")
if ($needsBuild -or $Action -in 'Build','Package','City','Workers','CityFloor','CityHUD','UpgradeHUD','Nodes','Import','Materials') {
    & "$batch\Build.bat" SteppeEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE) { throw 'The editor build failed. See the UnrealBuildTool log above.' }
}
switch ($Action) {
    'Editor' {
        Start-Process -FilePath $editor -ArgumentList ('"'+$project+'"')
    }
    'Play' {
        Start-Process -FilePath $editor -ArgumentList ('"'+$project+'" -game -windowed -ResX=1440 -ResY=900 -nosplash')
    }
    { $_ -in 'Check','Tour','PassTour','CityTour','BagTour','MilestoneTour' } {
        $check=if ($Action -eq 'Tour') { '-SiteTour -log=SiteTour.log' }
               elseif ($Action -eq 'PassTour') { '-PassTour -log=PassTour.log' }
               elseif ($Action -eq 'CityTour') { '-CityTour -log=CityTour.log' }
               elseif ($Action -eq 'MilestoneTour') { '-MilestoneTour -SteppeMN -UseFixedTimeStep -FPS=30 -log=MilestoneTour.log' }
               elseif ($Action -eq 'BagTour') { '-BagTour -log=BagTour.log' }
               else { '-log=SteppeCheck.log' }
        $log=Join-Path $root ('Saved\Logs\'+($check -split '=')[-1])
        $app=Start-Process -FilePath $editor -ArgumentList ('"'+$project+'" -game -RenderOffscreen -windowed -ResX=1440 -ResY=900 -nosplash -unattended -nosound -SteppeCheck '+$check) -WindowStyle Hidden -PassThru
        if (!$app.WaitForExit(180000)) { throw "Check did not finish in 180 seconds. See $log" }
        if ($app.ExitCode -or !(Select-String -LiteralPath $log -Pattern 'Steppe checks complete' -Quiet) -or
            (Select-String -LiteralPath $log -Pattern 'Steppe check failed|Log\w+: Error:|Failed to compile Material' -Quiet)) { throw "Check failed. See $log" }
        Select-String -LiteralPath $log -Pattern 'Steppe ready|Steppe check' | ForEach-Object { $_.Line }
    }
    'Package' {
        & "$batch\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$root\Builds" -unattended -NoCompileEditor -utf8output -NoDebugInfo -map=/Game/SteppeWorld
        if ($LASTEXITCODE) { throw 'Windows packaging failed.' }
    }
    { $_ -in 'Workers','CityFloor','CityHUD','UpgradeHUD' } {
        if ($Action -eq 'Workers') {
            & uv run "$PSScriptRoot\Sites\workers.py"
            if ($LASTEXITCODE) { throw 'Worker mesh bake failed.' }
        }
        & "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=BuildSteppe "-${Action}Only" -nullrhi -unattended -nop4 -nosplash
        if ($LASTEXITCODE) { throw "$Action import failed." }
    }
    'City' {
        & uv run "$PSScriptRoot\Sites\city.py"
        if ($LASTEXITCODE) { throw 'City mesh bake failed.' }
        & "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=BuildSteppe -CityOnly -nullrhi -unattended -nop4 -nosplash -NoAssetRegistryDiscoveryCache
        if ($LASTEXITCODE) { throw 'City import failed.' }
    }
    'Nodes' {
        & uv run "$PSScriptRoot\Sites\bake.py" --nodes-only
        if ($LASTEXITCODE) { throw 'Worksite mesh bake failed.' }
        & "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=BuildSteppe -NodesOnly -nullrhi -unattended -nop4 -nosplash
        if ($LASTEXITCODE) { throw 'Worksite import failed.' }
    }
    { $_ -in 'Import','Materials' } {
        # The generated packages appear after the importer's initial scan.
        # Let the next editor/cook discover the completed content tree.
        $options=@('-NoAssetRegistryDiscoveryCache')
        if ($Action -eq 'Materials') { $options+='-MaterialsOnly' }
        if ($Action -eq 'Import' -and (Test-Path -LiteralPath "$root\Content\SteppeWorld.umap")) {
            throw 'Use an empty copy of the project for a full import. Existing levels may contain edits.'
        }
        if (!(Test-Path -LiteralPath "$root\Saved\Exchange\Summary.txt")) { & "$PSScriptRoot\Export.ps1" }
        if ($Action -eq 'Import' -or !(Test-Path -LiteralPath "$root\Saved\Exchange\Sites\Shadows.raw") -or
            !(Test-Path -LiteralPath "$root\Saved\Exchange\Sites\Divides.raw")) {
            & uv run "$PSScriptRoot\Sites\bake.py"
            if ($LASTEXITCODE) { throw 'Site mesh bake failed.' }
        }
        & "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=BuildSteppe -nullrhi -unattended -nop4 -nosplash @options
        if ($LASTEXITCODE) { throw 'Steppe asset import failed.' }
    }
}
