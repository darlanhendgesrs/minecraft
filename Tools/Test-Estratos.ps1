param(
    [string]$UnrealRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [switch]$SkipBuild,
    [switch]$DebugEvents
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'Estratos.uproject'
$editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$build = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\Build.bat'
if (!(Test-Path -LiteralPath $editor)) { throw "Unreal Editor nao encontrado: $editor" }
if (!$SkipBuild) {
    & $build EstratosEditor Win64 Development "-Project=$project" -WaitMutex
    if ($LASTEXITCODE -ne 0) { throw "Build do EstratosEditor falhou: $LASTEXITCODE." }
}

$logs = Join-Path $root 'Saved\Logs'
New-Item -ItemType Directory -Force -Path $logs | Out-Null
$stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
$revision = 'unknown'
if (Get-Command git -ErrorAction SilentlyContinue) {
    $revision = & git -C $root rev-parse --short HEAD
}
$log = Join-Path $logs "EstratosAudit-frontier-$revision-$stamp.log"
$argsLine = '"{0}" -game -unattended -nullrhi -nosound -EstratosAuditFrontier -abslog="{1}"' -f $project, $log
if ($DebugEvents) { $argsLine += ' -EstratosDebug' }
$process = Start-Process -FilePath $editor -ArgumentList $argsLine -PassThru
if (!$process.WaitForExit(180000)) {
    Stop-Process -Id $process.Id -ErrorAction SilentlyContinue
    throw "Timeout aguardando o teste. Log: $log"
}
if (!(Test-Path -LiteralPath $log)) { throw "O Unreal nao escreveu o log: $log" }

$events = @(Select-String -LiteralPath $log -Pattern 'ESTRATOS_AUDIT ')
$events | ForEach-Object { $_.Line }
Write-Host "Log completo: $log"
$results = @($events | Where-Object { $_.Line -match 'ESTRATOS_AUDIT RESULT ' })
if ($process.ExitCode -ne 0 -or $results.Count -ne 1 -or $results[0].Line -notmatch 'ESTRATOS_AUDIT RESULT PASS ') {
    throw 'Auditoria sem PASS. Confira o log completo.'
}
