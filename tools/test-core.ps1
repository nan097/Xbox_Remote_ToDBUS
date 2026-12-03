param([string]$Compiler = '')
$ErrorActionPreference = 'Stop'
Set-Location (Split-Path $PSScriptRoot -Parent)
if (!$Compiler) {
    if (Get-Command gcc -ErrorAction SilentlyContinue) { $Compiler = (Get-Command gcc).Source }
    elseif (Test-Path 'tests\.tools\tcc\tcc.exe') { $Compiler = "$PWD\tests\.tools\tcc\tcc.exe" }
    else { throw 'Pass a host C compiler: .\tools\test-core.ps1 -Compiler C:\path\to\gcc.exe' }
}
New-Item -ItemType Directory -Force tests\build | Out-Null
# 主机测试只编译纯 C 模块，不引入 ESP-IDF 或 UART/USB 硬件驱动。
$includeArgs = @('-Icomponents/protocol/include', '-Icomponents/control/include', '-Icomponents/xusb/include', '-Itests/include')
$sources = @('tests/core_tests.c', 'components/protocol/src/xbox_parser.c', 'components/control/src/gamepad_mapper.c', 'components/protocol/src/dbus_protocol.c', 'components/control/src/rc_failsafe.c', 'components/xusb/src/xusb_descriptors.c')
# 逐个检查纯 C 公开头文件，避免靠其他头文件的包含顺序补齐类型。
$headers = @('protocol/xbox_types.h', 'protocol/dbus_types.h', 'protocol/xbox_parser.h', 'protocol/dbus_protocol.h', 'control/gamepad_mapper.h', 'control/rc_types.h', 'control/rc_failsafe.h', 'xusb/xusb_descriptors.h', 'test_case.h')
foreach ($header in $headers) {
    Set-Content -LiteralPath 'tests/build/header_check.c' -Value "#include `"$header`"`nint header_probe;" -Encoding ASCII
    & $Compiler -std=c99 -Wall -Werror @includeArgs -c tests/build/header_check.c -o tests/build/header_check.o
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
Write-Output 'PASS: public C headers compile independently'
& $Compiler -std=c99 -Wall -Werror @includeArgs @sources -o tests/build/core_tests.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& .\tests\build\core_tests.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
# 通过独立的 GPIO 模拟接口核对新板引脚、电平和灯闪烁时序。
& $Compiler -std=c99 -Wall -Werror -Itests/mocks -Itests/include -Icomponents/board/include tests/board_tests.c components/board/src/board.c -o tests/build/board_tests.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& .\tests\build\board_tests.exe
exit $LASTEXITCODE
