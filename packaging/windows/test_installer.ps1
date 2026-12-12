# Installs Cabinet, updates it and uninstalls it, without Qt or the compiler in reach, as on
# a doctor's PC. Changes the current user's Cabinet: for CI, not for a PC in use.
param([string]$Setup)
$ErrorActionPreference = "Stop"

$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Get-ChildItem Env: | Where-Object Name -match "^(QT|QML)" | ForEach-Object { Remove-Item "Env:$($_.Name)" }
$env:QT_FORCE_STDERR_LOGGING = 1

$folder = "$env:LOCALAPPDATA\Programs\Cabinet"
$app = "$folder\bin\cabinet.exe"
$data = "$env:APPDATA\cabinet\cabinet\cabinet.sqlite"
$desktopIcon = "$([Environment]::GetFolderPath("Desktop"))\Cabinet.lnk"
$silent = "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART"

function Check($ok, $what) {
    if (-not $ok) { throw "Failed: $what" }
    "ok: $what"
}

function Start-Cabinet {
    $p = Start-Process $app -PassThru -RedirectStandardError start.log
    for ($i = 0; $i -lt 30 -and -not $p.HasExited -and -not $p.MainWindowTitle; $i++) {
        Start-Sleep 1
        $p.Refresh()
    }
    Get-Content start.log | Out-Host
    Check (-not $p.HasExited -and $p.MainWindowTitle -eq "Cabinet") "Cabinet opens its window" | Out-Host
    $p
}

function Run-Setup { (Start-Process $Setup $silent -Wait -PassThru).ExitCode }

Check ((Run-Setup) -eq 0) "installs"
Check (Test-Path $desktopIcon) "puts an icon on the desktop"
$cabinet = Start-Cabinet
Check (Test-Path $data) "creates its data"

$second = Start-Process $app -PassThru
Check ($second.WaitForExit(15000) -and -not $cabinet.HasExited) "opens only once"

Check ((Run-Setup) -ne 0) "does not update while Cabinet is open"
Check (-not $cabinet.HasExited) "leaves Cabinet open"
[void]$cabinet.CloseMainWindow()
Check ($cabinet.WaitForExit(30000)) "Cabinet closes"
$log = Get-Content "$env:APPDATA\cabinet\cabinet\cabinet.log"
$log | Out-Host
Check ($log -match "started" -and $log -match "closed") "writes its log"

Set-Content "$folder\bin\old.dll" "from an earlier version"
$before = (Get-FileHash $data).Hash
Check ((Run-Setup) -eq 0) "updates"
Check (-not (Test-Path "$folder\bin\old.dll")) "removes the earlier version's files"
Check ((Get-FileHash $data).Hash -eq $before) "keeps the data on updating"

$cabinet = Start-Cabinet
[void]$cabinet.CloseMainWindow()
Check ($cabinet.WaitForExit(30000)) "Cabinet closes again"

$before = (Get-FileHash $data).Hash
Start-Process "$folder\unins000.exe" $silent -Wait
# (The uninstaller finishes from a copy of itself.)
for ($i = 0; $i -lt 30 -and (Test-Path $folder); $i++) { Start-Sleep 1 }
Check (-not (Test-Path $folder)) "uninstalls"
Check (-not (Test-Path $desktopIcon)) "removes the icon"
Check ((Get-FileHash $data).Hash -eq $before) "keeps the data on uninstalling"
