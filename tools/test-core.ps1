param([string]$Compiler = '')
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if (!$Compiler) {
    if (Get-Command gcc -ErrorAction SilentlyContinue) { $Compiler = (Get-Command gcc).Source }
    elseif (Test-Path 'tests\.tools\tcc\tcc.exe') { $Compiler = "$PWD\tests\.tools\tcc\tcc.exe" }
    else { throw 'Pass a host C compiler: .\tools\test-core.ps1 -Compiler C:\path\to\gcc.exe' }
}
New-Item -ItemType Directory -Force tests\build | Out-Null
& $Compiler -std=c99 -Wall -Werror -I main tests/core_tests.c main/xbox_parser.c main/gamepad_mapper.c main/dbus_protocol.c main/rc_failsafe.c main/xusb_descriptors.c -o tests/build/core_tests.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& .\tests\build\core_tests.exe
exit $LASTEXITCODE
