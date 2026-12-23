# Packages the game as a numbered build to playtest: Builds\<Version>\KnightFling.exe.
# Every build is kept, with its own save, so versions can be played side by side. An existing one is never
# overwritten. Close the editor first; it takes several minutes. From the project folder:
#
#   .\Tools\package_build.ps1 v4 "What is new in this version"
param(
	[Parameter(Mandatory)][ValidatePattern('^v\d+$')][string]$Version,
	[Parameter(Mandatory)][string]$Notes,
	[string]$Engine = "D:\UE_5.9",
	# Editor that cooks the content. Only worth changing when the normal one is busy.
	[string]$Cooker = "UnrealEditor-Cmd.exe",
	[string]$BuildsFolder = (Join-Path $PSScriptRoot "..\Builds")
)
$ErrorActionPreference = "Stop"

$project = (Resolve-Path (Join-Path $PSScriptRoot "..\KnightFling.uproject")).Path
New-Item -ItemType Directory -Force $BuildsFolder | Out-Null
$builds = (Resolve-Path $BuildsFolder).Path
$target = Join-Path $builds $Version
if (Test-Path $target) { throw "$target already exists. Use the next number." }

# Packed into a side folder and renamed at the end, so a failed build never looks like a finished one.
$packing = Join-Path $builds "_packing"
if (Test-Path $packing) { Remove-Item -Recurse -Force $packing }
& "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development `
	-build -cook -stage -pak -archive "-archivedirectory=$packing" "-unrealexe=$Cooker" -nocompileeditor -nodebuginfo -unattended -utf8output
if ($LASTEXITCODE -ne 0) { throw "Packaging failed; see the messages above." }

Move-Item (Join-Path $packing "Windows") $target
Remove-Item -Recurse -Force $packing
Add-Content -Encoding utf8 (Join-Path $builds "README.md") "| ``$Version`` | $(Get-Date -Format yyyy-MM-dd) | $Notes |"
Write-Host "Ready: $target\KnightFling.exe"
