@echo off
cd /d "%~dp0"
cmake -B build -A x64 || goto error
cmake --build build --config Release --target GuitarraRD_VST3 || goto error
echo.
echo LISTO. Copia la carpeta "Guitarra RD.vst3" desde
echo   build\GuitarraRD_artefacts\Release\VST3\
echo a  C:\Program Files\Common Files\VST3\
pause
exit /b 0
:error
echo.
echo FALLO la compilacion. Copia el primer mensaje de error que aparezca arriba.
pause
exit /b 1
