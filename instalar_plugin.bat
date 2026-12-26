@echo off
setlocal
rem Copia "CYBER REVERB.vst3" (junto a este archivo) a la carpeta VST3 de Windows.
net session >nul 2>nul
if errorlevel 1 (
    echo Ejecuta este archivo con clic derecho ^> "Ejecutar como administrador".
    pause
    exit /b 1
)
set "ORIGEN=%~dp0CYBER REVERB.vst3"
set "DESTINO=%CommonProgramFiles%\VST3\CYBER REVERB.vst3"
if not exist "%ORIGEN%\Contents\x86_64-win\CYBER REVERB.vst3" (
    echo No se encuentra el plugin junto a este archivo. Extrae primero TODO el ZIP del Artifact.
    pause
    exit /b 1
)
xcopy "%ORIGEN%" "%DESTINO%\" /E /I /Y >nul
if errorlevel 1 (
    echo No se pudo copiar. Cierra REAPER y vuelve a intentarlo.
    pause
    exit /b 1
)
echo Instalado en "%DESTINO%"
pause
