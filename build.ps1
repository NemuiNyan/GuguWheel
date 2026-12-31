param(
    [string]$GameDir = $env:GUGUWHEEL_GAME_DIR,
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (!$GameDir -or !(Test-Path -LiteralPath "$GameDir\Draw&Guess_Data\Managed\Assembly-CSharp.dll")) {
    throw 'Set -GameDir to the Draw & Guess beta directory.'
}
$env:GameDir = (Resolve-Path -LiteralPath $GameDir).Path
$env:DOTNET_CLI_HOME = Join-Path $PSScriptRoot '.dotnet-home'
New-Item -ItemType Directory -Force -Path release,build | Out-Null

$zip = "$PSScriptRoot\build\BepInEx-Mono-793-x64.zip"
if (!(Test-Path -LiteralPath $zip)) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $zip) | Out-Null
    $url = (Get-Content res/Sources.txt)[1]
    Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile "$zip.part"
    Move-Item -LiteralPath "$zip.part" -Destination $zip
}
if ((Get-FileHash -LiteralPath $zip).Hash -ne '22D06F2D74B5ED6949B8D591406BC91B4A3CF0D8C347D548316ECE0095E08B43') {
    throw 'BepInEx hash mismatch. Remove the cached ZIP and retry.'
}
Expand-Archive -LiteralPath $zip -DestinationPath build/runtime -Force
foreach ($line in Get-Content items.inc) {
    if ($line -match '^\{L"([^"]+)",(3[01]\d|32[01])\},$') {
        Copy-Item -LiteralPath "build/runtime/$($Matches[1])" -Destination res -Force
    }
}
dotnet build plugin/GuguWheel.csproj -c Release -v:q -p:NuGetAudit=false "-p:GameDir=$env:GameDir"
if ($LASTEXITCODE) { throw 'Plugin build failed' }

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install Visual Studio C++ desktop tools with Windows SDK.' }
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
rc.exe /nologo /fo build/wheel.res wheel.rc
if ($LASTEXITCODE) { throw 'Resource build failed' }
$flags = '/nologo','/std:c++17','/utf-8','/O2','/EHsc','/MT','/DUNICODE','/D_UNICODE','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/Fobuild\'
$libs = 'user32.lib','gdi32.lib','shell32.lib','ole32.lib','advapi32.lib','shlwapi.lib','crypt32.lib'
cl.exe @flags main.cpp ui/launcher_window.cpp build/wheel.res /Fe:release/GuguWheel.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:res/app.manifest @libs
if ($LASTEXITCODE) { throw 'Installer build failed' }
if ($Test) {
    $env:GW_TEST_MODE = '1'
    cl.exe @flags /DGW_TEST main.cpp ui/launcher_window.cpp build/wheel.res /Fe:build/Check.exe /link /SUBSYSTEM:CONSOLE @libs
    if ($LASTEXITCODE) { throw 'Test build failed' }
    & .\build\Check.exe
    if ($LASTEXITCODE) { throw "Test failed ($LASTEXITCODE)" }
}
