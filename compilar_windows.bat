@echo off
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] No se encuentra CMake. Instala CMake 3.22 o superior desde https://cmake.org/download/
    echo         y marca la opcion "Add CMake to the system PATH".
    goto :fail
)

echo Configurando ^(la primera vez descarga JUCE, necesita Internet^)...
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
    echo [ERROR] Fallo la configuracion. Comprueba que tienes Visual Studio 2022
    echo         con la carga de trabajo "Desarrollo para el escritorio con C++".
    goto :fail
)

echo Compilando en Release x64...
cmake --build build --config Release --target CyberReverb_VST3 --parallel
if errorlevel 1 goto :fail

if not exist "build\CyberReverb_artefacts\Release\VST3\CYBER REVERB.vst3\Contents\x86_64-win\CYBER REVERB.vst3" (
    echo [ERROR] La compilacion termino pero no existe el VST3.
    goto :fail
)

echo.
echo CORRECTO. Plugin generado en:
echo   %~dp0build\CyberReverb_artefacts\Release\VST3\CYBER REVERB.vst3
pause
exit /b 0

:fail
pause
exit /b 1
