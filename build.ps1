param([switch]$Test)
$ErrorActionPreference = 'Stop'
$taskQt = 'D:\Qt\Qt5.12.11'
$taskDrive = 'Q:'
$taskParent = Split-Path -Parent $PSScriptRoot
$taskProject = Split-Path -Leaf $PSScriptRoot
$taskSource = "Q:\$taskProject"
$taskPreviousEncoding = [Console]::OutputEncoding
try {
    [Console]::OutputEncoding = [Text.Encoding]::GetEncoding(936)
    $taskMapping = subst | Where-Object { $_ -match '^Q:' }
} finally {
    [Console]::OutputEncoding = $taskPreviousEncoding
}
if ($taskMapping -and $taskMapping.Trim() -ne "Q:\: => $taskParent") {
    throw 'Q: is already mapped to another directory. Choose an unused drive in build.ps1.'
}
if (-not $taskMapping) {
    if (Test-Path 'Q:\') { throw 'Q: is already in use.' }
    subst $taskDrive $taskParent
    if ($LASTEXITCODE -ne 0) { throw 'Cannot map the source directory.' }
}
$env:Path = "$taskQt\Tools\mingw730_64\bin;$taskQt\5.12.11\mingw73_64\bin;" + $env:Path
New-Item -ItemType Directory -Path "$taskSource\build-qt" -Force | Out-Null
Push-Location "$taskSource\build-qt"
try {
    & qmake.exe -r ..\ChatRoom.pro
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed.' }
    & mingw32-make.exe -j4
    if ($LASTEXITCODE -ne 0) { throw 'Build failed. Close running ChatServer and ChatClient windows before rebuilding.' }
    if ($Test) {
        & .\tests\release\ChatTests.exe -o test-results.txt,txt
        if ($LASTEXITCODE -ne 0) { throw 'Tests failed.' }
        Get-Content test-results.txt
    }
} finally {
    Pop-Location
}
