param(
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$IdfArgs
)
$ErrorActionPreference = 'Stop'
$activation = 'C:\Espressif\tools\Microsoft.v6.0.2.PowerShell_profile.ps1'
if (!(Test-Path -LiteralPath $activation)) { throw "Missing ESP-IDF activation script: $activation" }
# 读取 EIM 导出的环境变量，仅对本次进程生效，不修改系统全局配置。
foreach ($line in (& $activation -e 6>&1)) {
    $line = [string]$line
    if ($line -match '^([^=]+)=(.*)$') {
        $key = $matches[1]
        $value = $matches[2]
        if ($key -eq 'PATH') { $env:PATH = "$value;$env:PATH" }
        elseif ($key -ne 'SYSTEM_PATH') { Set-Item "Env:$key" $value }
    }
}
Set-Location (Split-Path $PSScriptRoot -Parent)
& "$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe" "$env:IDF_PATH\tools\idf.py" @IdfArgs
exit $LASTEXITCODE
