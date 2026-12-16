# Dot-source de them toolchain vao PATH cua phien PowerShell hien tai:  . .\tools\env.ps1
# Khong sua PATH he thong. Uu tien cong cu da co trong PATH; neu thieu thi tim trong
# STM32CubeIDE (C:\ST), Visual Studio va MSYS2.
function Add-ToolDir([string]$Exe, [string[]]$Patterns) {
    if (Get-Command $Exe -ErrorAction SilentlyContinue) { return }
    $hit = Get-Item $Patterns -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1
    if ($hit) { $env:PATH = $env:PATH + ';' + $hit.DirectoryName }
}

$plugins = 'C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins'
Add-ToolDir 'arm-none-eabi-gcc.exe' "$plugins\com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*\tools\bin\arm-none-eabi-gcc.exe"
Add-ToolDir 'STM32_Programmer_CLI.exe' "$plugins\com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.*\tools\bin\STM32_Programmer_CLI.exe"
Add-ToolDir 'openocd.exe' "$plugins\com.st.stm32cube.ide.mcu.externaltools.openocd.*\tools\bin\openocd.exe"
Add-ToolDir 'ninja.exe' 'C:\Program Files\Microsoft Visual Studio\*\*\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'

# GCC cho PC phai dung DAU PATH: cac phan mem khac (Git, driver camera...) co DLL trung ten
# (libgmp, zlib1, libwinpthread), nap nham thi gcc that bai ma khong in loi nao.
# Dat lai thu muc Python hien co len truoc de python cua MSYS2 khong che mat.
if (-not (Get-Command gcc.exe -ErrorAction SilentlyContinue)) {
    $py = Get-Command python.exe -ErrorAction SilentlyContinue
    $g = Get-Item 'C:\msys64\ucrt64\bin\gcc.exe', 'C:\msys64\mingw64\bin\gcc.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($g) {
        $env:PATH = $g.DirectoryName + ';' + $env:PATH
        if ($py) { $env:PATH = (Split-Path $py.Source) + ';' + $env:PATH }
    }
}

# OpenOCD cua CubeIDE de script o plugin khac.
$openocd = Get-Command openocd.exe -ErrorAction SilentlyContinue
if (-not $env:OPENOCD_SCRIPTS -and $openocd -and $openocd.Source -like '*stm32cube*') {
    $s = Get-Item "$plugins\com.st.stm32cube.ide.mcu.debug.openocd_*\resources\openocd\st_scripts" -ErrorAction SilentlyContinue | Select-Object -Last 1
    if ($s) { $env:OPENOCD_SCRIPTS = $s.FullName }
}

foreach ($t in 'git', 'cmake', 'ninja', 'gcc', 'python', 'arm-none-eabi-gcc', 'arm-none-eabi-gdb', 'openocd', 'STM32_Programmer_CLI') {
    $c = Get-Command "$t.exe" -ErrorAction SilentlyContinue
    if ($c) { '{0,-22} {1}' -f $t, $c.Source } else { '{0,-22} THIEU' -f $t }
}
