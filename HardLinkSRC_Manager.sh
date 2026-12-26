#!/bin/bash
# ============================================================================
#  HardLinkSRC_Manager.sh  -  for development only
#
#  Creates / removes hard links from each project folder to the shared
#  source files in ./src (this script lives next to the project folders).
#
#  Usage:  ./HardLinkSRC_Manager.sh            (shows a menu)
#          ./HardLinkSRC_Manager.sh resync|off|on
#
#  HOW TO EDIT
#    - Add/remove a project:  edit PROJECTS below + its links_<Name> function.
#    - Add/remove a file:     add/remove a line inside that project's function.
#    The lists only control what gets CREATED. OFF removes every hard link
#    it finds in the project, so stale links from older lists get cleaned up.
#
#  Helper commands (paths are relative to ./src):
#    link_hcpp  Components/AirPump        links AirPump.h AND AirPump.cpp
#    link_same  Helpers.h                 links one file to <project>/src/Helpers.h
#    link_as    SerialLog_Nano.h SerialLog.h     links src file to a custom
#                                               path inside the project
# ============================================================================

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$ROOT/src"

PROJECTS=(
  Gbox420_Mega_Main_ESPHome
  Gbox420_Nano_Aero
  Gbox420_Nano_Hempy
  Gbox420_Nano_Reservoir
)

# ---------------------------------------------------------------- helpers ---
link_as() {   # $1 = file under ./src   $2 = destination path inside project
  local dest="$PROJ/$2"
  rm -f "$dest"                              # always clear old link first
  if [ "$MODE" = "OFF" ]; then return; fi
  mkdir -p "$(dirname "$dest")"
  ln -v "$SRC/$1" "$dest"
}
link_same() { link_as "$1" "src/$1"; }                       # same relative path
link_hcpp() { link_same "$1.h"; link_same "$1.cpp"; }        # header + source

# --------------------------------------------------------- project lists ---

links_Gbox420_Mega_Main_ESPHome() {
  link_as SerialLog.cpp SerialLog.cpp
  link_as SerialLog.h   SerialLog.h
  link_as Settings.cpp  Settings.cpp

  link_same Helpers.h
  link_same Helpers.cpp
  link_same WirelessCommands_Aero.h
  link_same WirelessCommands_Hempy.h
  link_same WirelessCommands_Reservoir.h

  link_hcpp Modules_Web/420Module_Web
  link_hcpp Modules_Web/MainModule_Web
  link_hcpp Modules_Web/AeroModule_Web
  link_hcpp Modules_Web/HempyModule_Web
  link_hcpp Modules_Web/ReservoirModule_Web
  link_hcpp Modules_Web/DemoModule_Web

  link_same Components_Web/420Common_Web.h
  link_hcpp Components_Web/AirPump_Web
  link_hcpp Components_Web/Fan_Web
  #link_hcpp Components_Web/Fan_PWM_Web
  link_hcpp Components_Web/Lights_Web
  link_hcpp Components_Web/Sound_Web
  link_hcpp Components_Web/DemoComponent_Web

  link_hcpp Components/420Common
  link_hcpp Components/420Module
  link_hcpp Components/AirPump
  link_hcpp Components/DHTSensor
  link_hcpp Components/DemoComponent
  link_hcpp Components/Fan
  link_hcpp Components/Lights
  link_hcpp Components/LightSensor
  #link_hcpp Components/PowerSensor
  link_hcpp Components/PowerSensorV3
  link_hcpp Components/Sound
}

links_Gbox420_Nano_Aero() {
  link_as SerialLog.cpp SerialLog.cpp
  link_as SerialLog.h   SerialLog.h
  link_as Settings.cpp  Settings.cpp
  link_hcpp Modules/AeroModule

  link_same Helpers.h
  link_same Helpers.cpp
  link_same WirelessCommands_Aero.h

  link_hcpp Components/420Common
  link_hcpp Components/420Module
  link_hcpp Components/Aeroponics
  link_hcpp Components/PressurePump
  link_hcpp Components/PressureSensor
  link_hcpp Components/Sound
  link_hcpp Components/Switch
  link_hcpp Components/Switch_PWM
  link_hcpp Components/WeightSensor
}

links_Gbox420_Nano_Hempy() {
  link_as SerialLog.h   SerialLog.h
  link_as SerialLog.cpp SerialLog.cpp
  link_as Settings.cpp  Settings.cpp
  link_hcpp Modules/HempyModule

  link_same Helpers.h
  link_same Helpers.cpp
  link_same WirelessCommands_Hempy.h

  link_hcpp Components/420Common
  link_hcpp Components/420Module
  link_hcpp Components/HempyBucket
  link_hcpp Components/Sound
  link_hcpp Components/Switch
  link_hcpp Components/Switch_PWM
  link_hcpp Components/WaterPump
  link_hcpp Components/WeightSensor
}

links_Gbox420_Nano_Reservoir() {
  link_as SerialLog.cpp SerialLog.cpp
  link_as SerialLog.h   SerialLog.h
  link_as Settings.cpp  Settings.cpp
  link_hcpp Modules/ReservoirModule

  link_same Helpers.h
  link_same Helpers.cpp
  link_same WirelessCommands_Reservoir.h

  link_hcpp Components/420Common
  link_hcpp Components/420Module
  link_hcpp Components/Sound
  link_hcpp Components/DHTSensor
  link_hcpp Components/PHSensor
  link_hcpp Components/TDSSensor
  link_hcpp Components/WaterTempSensor
  link_hcpp Components/WeightSensor
}

# ------------------------------------------------------------ the engine ---
run_all() {   # $1 = ON or OFF
  MODE="$1"
  echo "------------------------------------"
  for name in "${PROJECTS[@]}"; do
    PROJ="$ROOT/$name"
    if [ ! -d "$PROJ" ]; then echo "[skip] $name (folder not found)"; continue; fi
    echo "[$MODE] $name"
    if [ "$MODE" = "OFF" ]; then   # remove ANY hard-linked file, not just the listed ones
      find "$PROJ/src" "$PROJ/Webpages" -type f -links +1 -print -delete 2>/dev/null
      find "$PROJ" -maxdepth 1 -type f -links +1 -print -delete
    fi
    "links_$name"
    if [ "$MODE" = "OFF" ]; then   # remove folders left empty (non-empty ones stay)
      find "$PROJ/src" "$PROJ/Webpages" -type d -empty -delete 2>/dev/null
    fi
  done
  echo "------------------------------------"
}

do_resync() { run_all OFF; run_all ON; }

# ------------------------------------------------------------------ menu ---
choice="$1"
if [ -z "$choice" ]; then
  echo "Hard link manager (development only)"
  echo "  1) Resync  (remove + recreate links)"
  echo "  2) Turn OFF (remove links)"
  echo "  3) Turn ON  (create links)"
  echo "  q) Quit"
  read -r -p "Choose: " choice
fi

case "$choice" in
  1|resync) do_resync ;;
  2|off)    run_all OFF ;;
  3|on)     run_all ON ;;
  *)        echo "Nothing done." ;;
esac
echo "Done"