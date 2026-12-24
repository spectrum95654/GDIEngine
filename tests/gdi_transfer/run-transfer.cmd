@echo off
setlocal
cd /d "%~dp0"
if not exist "gdi_engine_transfer.exe" (
  echo No se encuentra gdi_engine_transfer.exe en esta carpeta.
  pause
  exit /b 1
)
set "OUT=gdi-transfer-local-%RANDOM%-%RANDOM%.csv"
if /i "%~1"=="--quick" (
  gdi_engine_transfer.exe "%OUT%" --quick
) else (
  gdi_engine_transfer.exe "%OUT%"
)
set "RC=%ERRORLEVEL%"
if "%RC%"=="0" (echo CSV generado: %OUT%) else (echo ERROR: CSV incompleto, no usar para decidir.)
pause
exit /b %RC%
