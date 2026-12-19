@echo off
rem ============================================================================
rem  HardLinkSRC_Manager_Win.bat  -  for development only
rem
rem  Creates / removes hard links from each project folder to the shared
rem  source files in .\src (this script lives next to the project folders).
rem  Hard links need the project and src folders on the same NTFS drive.
rem
rem  HOW TO EDIT
rem    - Add/remove a project:  edit PROJECTS below + add a :links_<Name> block.
rem    - Add/remove a file:     add/remove a line inside that project's block.
rem    The same list is used for ON and OFF, so they can never get out of sync.
rem
rem  Helper commands (paths are relative to .\src, use backslashes):
rem    call :link_hcpp Components\AirPump     links AirPump.h AND AirPump.cpp
rem    call :link_same Helpers.h              links to <project>\src\Helpers.h
rem    call :link_as SerialLog_Nano.h SerialLog.h   custom path inside project
rem ============================================================================
setlocal
set "ROOT=%~dp0"
set "SRC=%ROOT%src"

set PROJECTS=Gbox420_Mega_Main_ESPHome Gbox420_Nano_Aero Gbox420_Nano_Hempy Gbox420_Nano_Reservoir

rem ------------------------------------------------------------------ menu ---
echo Hard link manager (development only)
echo   1) Resync   (remove + recreate links)
echo   2) Turn OFF (remove links)
echo   3) Turn ON  (create links)
echo   Q) Quit
choice /c 123Q /n /m "Choose: "
if errorlevel 4 goto :end
if errorlevel 3 ( call :run_all ON & goto :end )
if errorlevel 2 ( call :run_all OFF & goto :end )
if errorlevel 1 ( call :run_all OFF & call :run_all ON & goto :end )

:end
echo Done
pause
exit /b 0

rem ------------------------------------------------------------ the engine ---
:run_all
set "MODE=%~1"
echo ------------------------------------
for %%P in (%PROJECTS%) do call :process_project %%P
echo ------------------------------------
exit /b 0

:process_project
set "PROJ=%ROOT%%~1"
if not exist "%PROJ%\" (
  echo [skip] %~1 ^(folder not found^)
  exit /b 0
)
echo [%MODE%] %~1
call :links_%~1
if "%MODE%"=="OFF" call :remove_empty_dirs
exit /b 0

rem Removes folders left empty (rd only works on empty folders, others stay)
:remove_empty_dirs
for /f "delims=" %%d in ('dir /s /b /ad "%PROJ%\src" 2^>nul ^| sort /r') do rd "%%d" >nul 2>&1
rd "%PROJ%\src" >nul 2>&1
rd "%PROJ%\Webpages" >nul 2>&1
exit /b 0

rem ---------------------------------------------------------------- helpers ---
rem %1 = file under .\src     %2 = destination path inside the project
:link_as
set "DEST=%PROJ%\%~2"
del "%DEST%" >nul 2>&1
if "%MODE%"=="OFF" exit /b 0
for %%F in ("%DEST%") do if not exist "%%~dpF" mkdir "%%~dpF"
mklink /h "%DEST%" "%SRC%\%~1" >nul
exit /b 0

:link_same
call :link_as "%~1" "src\%~1"
exit /b 0

:link_hcpp
call :link_same "%~1.h"
call :link_same "%~1.cpp"
exit /b 0

rem --------------------------------------------------------- project lists ---
:links_Gbox420_Mega_Dev
rem TODO: add links (no ON script was provided for this project)
exit /b 0

:links_Gbox420_Mega_Main_ESPHome
call :link_as SerialLog_Mega.cpp SerialLog.cpp
call :link_as SerialLog_Mega.h   SerialLog.h
call :link_as Settings_Mega.cpp  Settings.cpp

call :link_same Helpers.h
call :link_same Helpers.cpp
call :link_same WirelessCommands_Aero.h
call :link_same WirelessCommands_Hempy.h
call :link_same WirelessCommands_Reservoir.h

call :link_hcpp Modules_Web\420Module_Web
call :link_hcpp Modules_Web\MainModule_Web
call :link_hcpp Modules_Web\AeroModule_Web
call :link_hcpp Modules_Web\HempyModule_Web
call :link_hcpp Modules_Web\ReservoirModule_Web

call :link_same Components_Web\420Common_Web.h
call :link_hcpp Components_Web\AirPump_Web
call :link_hcpp Components_Web\DHTSensor_Web
call :link_hcpp Components_Web\Fan_Web
rem call :link_hcpp Components_Web\Fan_PWM_Web
call :link_hcpp Components_Web\Lights_Web
rem call :link_hcpp Components_Web\PowerSensor_Web
call :link_hcpp Components_Web\PowerSensorV3_Web
call :link_hcpp Components_Web\Sound_Web

call :link_hcpp Components\420Common
call :link_hcpp Components\420Module
call :link_hcpp Components\AirPump
call :link_hcpp Components\DHTSensor
call :link_hcpp Components\Fan
call :link_hcpp Components\Lights
call :link_hcpp Components\LightSensor
rem call :link_hcpp Components\PowerSensor
call :link_hcpp Components\PowerSensorV3
call :link_hcpp Components\Sound
exit /b 0

:links_Gbox420_Nano_Aero
call :link_as SerialLog_Nano.cpp SerialLog.cpp
call :link_as SerialLog_Nano.h   SerialLog.h
call :link_as Settings_Nano.cpp  Settings.cpp
call :link_hcpp Modules\AeroModule

call :link_same Helpers.h
call :link_same Helpers.cpp
call :link_same WirelessCommands_Aero.h

call :link_hcpp Components\420Common
call :link_hcpp Components\420Module
call :link_hcpp Components\Aeroponics
call :link_hcpp Components\PressurePump
call :link_hcpp Components\PressureSensor
call :link_hcpp Components\Sound
call :link_hcpp Components\Switch
call :link_hcpp Components\Switch_PWM
call :link_hcpp Components\WeightSensor
exit /b 0

:links_Gbox420_Nano_Hempy
call :link_as SerialLog_Nano.cpp SerialLog.cpp
call :link_as SerialLog_Nano.h   SerialLog.h
call :link_as Settings_Nano.cpp  Settings.cpp
call :link_hcpp Modules\HempyModule

call :link_same Helpers.h
call :link_same Helpers.cpp
call :link_same WirelessCommands_Hempy.h

call :link_hcpp Components\420Common
call :link_hcpp Components\420Module
call :link_hcpp Components\HempyBucket
call :link_hcpp Components\Sound
call :link_hcpp Components\Switch
call :link_hcpp Components\Switch_PWM
call :link_hcpp Components\WaterPump
call :link_hcpp Components\WeightSensor
exit /b 0

:links_Gbox420_Nano_Reservoir
call :link_as SerialLog_Nano.cpp SerialLog.cpp
call :link_as SerialLog_Nano.h   SerialLog.h
call :link_as Settings_Nano.cpp  Settings.cpp
call :link_hcpp Modules\ReservoirModule

call :link_same Helpers.h
call :link_same Helpers.cpp
call :link_same WirelessCommands_Reservoir.h

call :link_hcpp Components\420Common
call :link_hcpp Components\420Module
call :link_hcpp Components\Sound
call :link_hcpp Components\DHTSensor
call :link_hcpp Components\PHSensor
call :link_hcpp Components\TDSSensor
call :link_hcpp Components\WaterTempSensor
call :link_hcpp Components\WeightSensor
exit /b 0