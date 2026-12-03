@echo off
rem Installa VELVET nella cartella dei plugin VST3 (chiede i permessi di amministratore).
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
if not exist "VELVET.vst3" (
  echo Non trovo VELVET.vst3 accanto a questo file. Estrai prima tutto lo zip.
  pause
  exit /b 1
)
echo Chiudi FL Studio prima di continuare.
pause
if exist "%CommonProgramFiles%\VST3\VELVET.vst3" rmdir /s /q "%CommonProgramFiles%\VST3\VELVET.vst3"
xcopy /E /I /Y /Q "VELVET.vst3" "%CommonProgramFiles%\VST3\VELVET.vst3" >nul
if errorlevel 1 (
  echo Copia non riuscita. FL Studio e' ancora aperto?
) else (
  echo Fatto: VELVET installato in %CommonProgramFiles%\VST3
  echo In FL: Options, Manage plugins, Find installed plugins.
)
pause
