# Actual native Windows runner installation/software tests, not physical devices.
param([Parameter(Mandatory=$true)][string]$Artifact,[string]$ReportDir="$PWD\windows-results")
$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Force $ReportDir | Out-Null
$Artifact=(Resolve-Path $Artifact).Path
$setup=Get-ChildItem $Artifact -Filter '*-Setup.exe' | Select-Object -First 1
if (!$setup) { throw 'Installer missing' }
$expected=((Get-Content (Join-Path $Artifact 'SHA256SUMS-Original-v1.1.0.txt')) -split '  ')[0].Trim()
$hash=(Get-FileHash $setup.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
if ($hash -ne $expected) { throw 'Installer checksum failed' }
# Unicode and spaces; a new location, not an existing user installation.
$app=Join-Path $env:RUNNER_TEMP "LATCHI test espace عربي\Original 1.1"
New-Item -ItemType Directory -Force $app | Out-Null
$p=Start-Process -FilePath $setup.FullName -ArgumentList @('/S',"/D=$app") -Wait -PassThru
if ($p.ExitCode -ne 0) { throw "Installer failed: $($p.ExitCode)" }
$results=[System.Collections.Generic.List[object]]::new()
function Run-Check([string]$Exe,[string[]]$Arguments,[string]$Name,[int]$ExpectedExit=0) {
    $stdout=Join-Path $ReportDir ($Name+'.out.log');$stderr=Join-Path $ReportDir ($Name+'.err.log')
    # These fixed test arguments contain no embedded quote/trailing slash.
    $quoted=@($Arguments | ForEach-Object { '"'+$_+'"' })
    $parameters=@{FilePath=$Exe;Wait=$true;PassThru=$true;RedirectStandardOutput=$stdout;RedirectStandardError=$stderr}
    if ($quoted.Count -gt 0) {$parameters.ArgumentList=$quoted}
    $p=Start-Process @parameters
    if ($p.ExitCode -ne $ExpectedExit) { Get-Content $stdout,$stderr;throw "$Name failed: $($p.ExitCode)" }
    $text=(Get-Content $stdout -Raw -ErrorAction SilentlyContinue)+(Get-Content $stderr -Raw -ErrorAction SilentlyContinue)
    if ($text -match 'Unhandled (exception|page fault)|backtrace:') { throw "$Name crashed" }
    $results.Add(@{name=$Name;exit_code=$p.ExitCode;result='PASS'})
    if($text){Write-Host $text}
}
python verify-installed.py "$app" --report "$ReportDir\installed-integrity.json"
if ($LASTEXITCODE) {throw 'Installed integrity failed'}
$manifest=Get-Content "$app\MANIFEST.json" -Raw | ConvertFrom-Json
if ($manifest.source_commit -ne $env:GITHUB_SHA) {throw 'Installer source does not match tested workflow commit'}
Run-Check "$app\scrcpy.exe" @('--version') 'real-client-version'
Run-Check "$app\scrcpy.exe" @('--help') 'real-client-help'
Run-Check "$app\scrcpy.exe" @('--latchi-does-not-exist') 'unknown-option' 1
Run-Check "$app\adb.exe" @('version') 'official-adb-version'
Run-Check "$app\LATCHI Mirror.exe" @("--self-test=$ReportDir\launcher.json") 'launcher-self-test'
$l=Get-Content "$ReportDir\launcher.json" -Raw | ConvertFrom-Json
if ($l.failures -ne 0 -or !$l.explicit_serial_stock_media) {throw 'Launcher self-test failed'}
Run-Check "$app\LATCHI Mirror.exe" @("--test-child=$ReportDir\adjacent-child.log") 'real-adjacent-child'
if ((Get-Content "$ReportDir\adjacent-child.log" -Raw) -notmatch 'scrcpy 5.0.1') {throw 'Child version mismatch'}
Run-Check "$app\LATCHI Mirror.exe" @("--ui-smoke=$ReportDir\ui-smoke.json") 'native-launcher-ui'
if (!(Test-Path "$ReportDir\ui-smoke.json")) {throw 'UI never created'}
Run-Check "$app\controller-check.exe" @('--self-test') 'virtual-controller-diagnostic'
$tools=Join-Path $Artifact 'test-tools'
Get-ChildItem $app -Filter '*.dll' | Copy-Item -Destination $tools
@('scrcpy.png','disconnected.png','latchi-icon.png','gamecontrollerdb.txt') | ForEach-Object {Copy-Item (Join-Path $app $_) $tools}
$env:SCRCPY_ICON_DIR=$tools
foreach ($name in @('test_latchi_panel.exe','test_latchi_effects.exe','test_latchi_screen_gamepad.exe','test_connection.exe')) {
    Run-Check (Join-Path $tools $name) @() ($name -replace '\.exe$','')
}
$scenario=Join-Path $tools 'scenario';New-Item -ItemType Directory -Force $scenario | Out-Null
Copy-Item "$tools\fake_backend.exe" "$scenario\adb.exe"
Copy-Item "$tools\fake_backend.exe" "$scenario\scrcpy.exe"
Run-Check "$tools\test_launcher_flow.exe" @($scenario) 'synthetic-transport-process-flow'
# Start-menu/desktop/uninstall registration and safe removal are actually tested.
$start=Join-Path ([Environment]::GetFolderPath('Programs')) 'LATCHI Mirror Original\LATCHI Mirror.lnk'
$desktop=Join-Path ([Environment]::GetFolderPath('Desktop')) 'LATCHI Mirror Original.lnk'
if (!(Test-Path $start) -or !(Test-Path $desktop)) {throw 'Shortcuts missing'}
$key='HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\LATCHIMirrorOriginal'
if ((Get-ItemProperty $key).DisplayVersion -ne '1.1.0') {throw 'Uninstall registration missing'}
# Verify no test changed any delivered application bytes.
python verify-installed.py "$app" --report "$ReportDir\after-tests-integrity.json"
if ($LASTEXITCODE) {throw 'Tests changed delivered files'}
$local=Join-Path $env:LOCALAPPDATA 'LATCHI\MirrorOriginal';New-Item -ItemType Directory -Force $local | Out-Null
Set-Content "$local\preserve-user-test.txt" 'test sentinel, local settings must survive'
Set-Content "$app\preserve-user-test.txt" 'test sentinel, unknown files must survive'
# _?= makes NSIS run the uninstaller in place and synchronously, no temp copy.
$uninstall=Start-Process -FilePath "$app\Uninstall.exe" -ArgumentList "/S _?=$app" -Wait -PassThru
if ($uninstall.ExitCode -ne 0) {throw 'Native uninstall failed'}
if(Test-Path "$app\scrcpy.exe") {throw 'Uninstall failed to remove owned client'}
if(!(Test-Path "$app\preserve-user-test.txt") -or !(Test-Path "$local\preserve-user-test.txt")) {throw 'Uninstall removed unknown/user data'}
if((Test-Path $start) -or (Test-Path $desktop) -or (Test-Path $key)) {throw 'Uninstall left shortcuts/registration'}
$results.Add(@{name='shortcuts-registration-uninstall-preservation';result='PASS'})
$report=@{version='1.1.0';source_commit=$manifest.source_commit;installer=$setup.Name;installer_sha256=$hash;installer_bytes=$setup.Length;native_windows=$true;windows_build=[Environment]::OSVersion.VersionString;architecture=$env:PROCESSOR_ARCHITECTURE;fresh_unicode_spaces_install=$true;tests=$results;result='PASS';physical_hardware_tested=$false;GameHub_tested=$false;latency_measured=$false;limits=@('standard hosted Windows runner, not owner hardware','virtual controller and synthetic video','FAKE adjacent ADB/client only for transport flow; no physical Wi-Fi/USB/HDMI/phone test','unsigned installer, no AV certification')}
$report | ConvertTo-Json -Depth 12 | Set-Content "$ReportDir\native-windows-verification.json" -Encoding utf8
Write-Host 'Native Windows installer/software/uninstaller checks PASS.'
