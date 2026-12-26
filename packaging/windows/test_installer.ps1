# Installs NotaMed, updates it and uninstalls it, without Qt or the compiler in reach, as on
# a doctor's PC. Changes the current user's NotaMed: for CI, not for a PC in use.
param([string]$Setup)
$ErrorActionPreference = "Stop"

$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Get-ChildItem Env: | Where-Object Name -match "^(QT|QML)" | ForEach-Object { Remove-Item "Env:$($_.Name)" }
$env:QT_FORCE_STDERR_LOGGING = 1

$folder = "$env:LOCALAPPDATA\Programs\NotaMed"
$app = "$folder\bin\notamed.exe"
$data = "$env:APPDATA\notamed\notamed\notamed.sqlite"
$desktopIcon = "$([Environment]::GetFolderPath("Desktop"))\NotaMed.lnk"
$silent = "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART"

function Check($ok, $what) {
    if (-not $ok) { throw "Failed: $what" }
    "ok: $what"
}

function Start-NotaMed {
    $p = Start-Process $app -PassThru -RedirectStandardError start.log
    for ($i = 0; $i -lt 30 -and -not $p.HasExited -and -not $p.MainWindowTitle; $i++) {
        Start-Sleep 1
        $p.Refresh()
    }
    Get-Content start.log | Out-Host
    Check (-not $p.HasExited -and $p.MainWindowTitle -eq "NotaMed") "NotaMed opens its window" | Out-Host
    $p
}

function Run-Setup { (Start-Process $Setup $silent -Wait -PassThru).ExitCode }

Check ((Run-Setup) -eq 0) "installs"
Check (Test-Path $desktopIcon) "puts an icon on the desktop"
Check (Test-Path "$folder\bin\notamed_import.exe") "installs the CSV import tool"
Check ((Start-Process "$folder\bin\notamed_import.exe" "--help" -Wait -PassThru -NoNewWindow -RedirectStandardOutput import.log).ExitCode -eq 0) "runs the CSV import tool"
$notices = "LISEZ-MOI.txt", "Qt\LGPL-3.0-only.txt", "Qt\third-party.txt", "Mesa\MIT.txt",
    "DirectXShaderCompiler\LICENSE.txt", "SQLiteCpp\LICENSE.txt",
    "SQLite3MultipleCiphers\LICENSE.txt", "Monocypher\LICENCE.txt",
    "fonts\amiri\OFL.txt", "fonts\fraunces\OFL.txt", "fonts\ibm-plex-sans-arabic\OFL.txt",
    "fonts\inter\OFL.txt"
Check (-not ($notices | Where-Object { -not (Test-Path "$folder\licenses\$_") })) "has the legal notices"
Check (-not (Test-Path "$folder\bin\Qt6Pdf.dll")) "leaves out what it does not use"
$notamed = Start-NotaMed
Check (Test-Path $data) "creates its data"

$second = Start-Process $app -PassThru
Check ($second.WaitForExit(15000) -and -not $notamed.HasExited) "opens only once"

Check ((Run-Setup) -ne 0) "does not update while NotaMed is open"
Check (-not $notamed.HasExited) "leaves NotaMed open"
[void]$notamed.CloseMainWindow()
Check ($notamed.WaitForExit(30000)) "NotaMed closes"
$log = Get-Content "$env:APPDATA\notamed\notamed\notamed.log"
$log | Out-Host
Check ($log -match "started" -and $log -match "closed") "writes its log"

Set-Content "$folder\bin\old.dll" "from an earlier version"
$before = (Get-FileHash $data).Hash
Check ((Run-Setup) -eq 0) "updates"
Check (-not (Test-Path "$folder\bin\old.dll")) "removes the earlier version's files"
Check ((Get-FileHash $data).Hash -eq $before) "keeps the data on updating"

$notamed = Start-NotaMed
[void]$notamed.CloseMainWindow()
Check ($notamed.WaitForExit(30000)) "NotaMed closes again"

$before = (Get-FileHash $data).Hash
Start-Process "$folder\unins000.exe" $silent -Wait
# (The uninstaller finishes from a copy of itself.)
for ($i = 0; $i -lt 30 -and (Test-Path $folder); $i++) { Start-Sleep 1 }
Check (-not (Test-Path $folder)) "uninstalls"
Check (-not (Test-Path $desktopIcon)) "removes the icon"
Check ((Get-FileHash $data).Hash -eq $before) "keeps the data on uninstalling"
