@echo off
rem Burgut loyihasini qayta yig`adi (build), keyin muharrirni ochadi.
set "UE=E:\Unreal Engine\UE_5.8\UE_5.8\Engine"
set "PROJ=E:\Unreal Engine\Burgut\Burgut\Burgut.uproject"
echo Burgut yig`ilmoqda, kuting... (bir necha daqiqa)
call "%UE%\Build\BatchFiles\Build.bat" BurgutEditor Win64 Development -Project="%PROJ%" -WaitMutex
if errorlevel 1 (
  echo.
  echo XATO! Yuqoridagi qizil/error qatorlarni nusxalab Claudega yuboring.
  pause
  exit /b 1
)
echo.
echo Muvaffaqiyatli yig`ildi! Muharrir ochilmoqda...
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJ%"
timeout /t 5
