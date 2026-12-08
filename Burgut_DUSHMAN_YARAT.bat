@echo off
rem Burgut: BurgutAI ni yig'adi va birinchi dushman turini (DA_Soqchi, BP_Dushman_Soqchi) yaratadi.
rem Unreal Editor YOPIQ bo'lishi kerak.
set "UE=E:\Unreal Engine\UE_5.8\UE_5.8\Engine"
set "PROJ=E:\Unreal Engine\Burgut\Burgut\Burgut.uproject"
set "SCRIPT=E:/Unreal Engine/Burgut/Burgut/Tools/create_enemy_agent.py"

echo 1/2 Yig'ilmoqda, kuting...
call "%UE%\Build\BatchFiles\Build.bat" BurgutEditor Win64 Development -Project="%PROJ%" -WaitMutex
if errorlevel 1 goto xato

echo.
echo 2/2 Dushman assetlari yaratilmoqda...
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJ%" -run=pythonscript -script="%SCRIPT%" -unattended -nosplash -log="BurgutAI_dushman.log"
if errorlevel 1 goto xato

echo.
echo TAYYOR! Muharrir ochilmoqda...
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJ%"
timeout /t 5
exit /b 0

:xato
echo.
echo XATO! Yuqoridagi qizil/error qatorlarni nusxalab Claudega yuboring.
pause
exit /b 1
