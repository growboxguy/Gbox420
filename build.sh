#!/usr/bin/env bash
#
# Gbox420 Arduino build script
#
# Uses a bundled CLI in libraries/ when available, otherwise arduino-cli on PATH.
#
# This script uses arduino-cli to:
#   1. Refresh the official Arduino Library Manager index
#      (https://downloads.arduino.cc/libraries/library_index.tar.bz2).
#   2. Install the latest available releases of the libraries listed below into
#      the Arduino user libraries folder (normally ~/Arduino/libraries on Linux).
#   3. Ensure the arduino:avr core is installed, installing it if missing.
#   4. Compile the selected Gbox420 projects for their Arduino boards:
#      Gbox420_Mega_Main_ESPHome -> Mega 2560
#      Gbox420_Nano_Aero         -> Nano ATmega328
#      Gbox420_Nano_Hempy        -> Nano ATmega328
#      Gbox420_Nano_Reservoir    -> Nano ATmega328
#
# Usage: ./build.sh [-VerifyOnly] [-Upload] [sketch ...]
#        SKIP_LIBRARY_UPDATE=1 ./build.sh [-VerifyOnly] [sketch ...]
# Normal builds save firmware under the root build/ folder.
# -VerifyOnly compiles without saving firmware output files to build/.
# -Upload builds all selected sketches first, then selects a port interactively for each upload.
# -VerifyOnly cannot be combined with -Upload.
# Libraries are downloaded from Arduino Library Manager, not from this
# repository's libraries folder.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUTPUT_ROOT="$ROOT/build"
VERIFY_ONLY=0
UPLOAD=0
SKETCHES=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    -VerifyOnly|--verify-only)
      VERIFY_ONLY=1
      shift
      ;;
    -Upload)
      UPLOAD=1
      shift
      ;;
    *)
      SKETCHES+=("$1")
      shift
      ;;
  esac
done

if [[ ${#SKETCHES[@]} -eq 0 ]]; then
  SKETCHES=(
    Gbox420_Mega_Main_ESPHome
    Gbox420_Nano_Aero
    Gbox420_Nano_Hempy
    Gbox420_Nano_Reservoir
  )
fi

if [[ "$UPLOAD" == "1" && "$VERIFY_ONLY" == "1" ]]; then
  echo "Cannot use -VerifyOnly with -Upload; upload requires saved firmware." >&2
  exit 1
fi

# No @version suffix: arduino-cli installs the latest available release.
LIBRARIES=(
  RF24
  ArduinoThread
  Time
  "DHT sensor library"
  "Adafruit Unified Sensor"
  Bonezegei_PZEM004T
  HX711
  movingAvg
  OneWire
  DallasTemperature
)

ARDUINO_CLI=""
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    if [[ -f "$ROOT/libraries/arduino-cli.exe" ]]; then
      ARDUINO_CLI="$ROOT/libraries/arduino-cli.exe"
    fi
    ;;
  *)
    if [[ -f "$ROOT/libraries/arduino-cli" && -x "$ROOT/libraries/arduino-cli" ]]; then
      ARDUINO_CLI="$ROOT/libraries/arduino-cli"
    fi
    ;;
esac
if [[ -z "$ARDUINO_CLI" ]]; then
  if command -v arduino-cli >/dev/null 2>&1; then
    ARDUINO_CLI="arduino-cli"
  else
    echo "arduino-cli was not found in $ROOT/libraries or on PATH. Place a compatible arduino-cli executable in the libraries folder or install it." >&2
    exit 1
  fi
fi

get_arduino_library_dir() {
  local install_dir
  install_dir="$(
    "$ARDUINO_CLI" lib list --json </dev/null 2>/dev/null |
      sed -n 's/.*install_dir.*: "\([^"]*\)".*/\1/p' |
      head -n 1 || true
  )"
  if [[ -n "$install_dir" ]]; then
    install_dir="$(printf '%s' "$install_dir" | sed 's#\\#/#g; s#//*#/#g')"
    dirname "$install_dir"
    return
  fi
  if [[ -n "${ARDUINO_DIRECTORIES_USER:-}" ]]; then
    printf '%s/libraries\n' "${ARDUINO_DIRECTORIES_USER%/}"
  elif [[ -n "${HOME:-}" ]]; then
    printf '%s/Arduino/libraries\n' "${HOME%/}"
  else
    printf '%s\n' "unknown (set ARDUINO_DIRECTORIES_USER or install a library)"
  fi
}

ensure_arduino_avr_core() {
  if "$ARDUINO_CLI" core list </dev/null 2>/dev/null |
    grep -Eq '^arduino:avr[[:space:]]+'; then
    return 0
  fi

  echo "Arduino AVR core is not installed; installing arduino:avr."
  "$ARDUINO_CLI" core update-index </dev/null
  "$ARDUINO_CLI" core install arduino:avr </dev/null
}

library_dir="$(get_arduino_library_dir)"

get_arduino_ports() {
  "$ARDUINO_CLI" board list --json --discovery-timeout 3s </dev/null 2>/dev/null |
    sed -n 's/.*"address": "\([^"]*\)".*/\1/p' |
    awk '!seen[$0]++' || true
}

select_upload_port() {
  local project="$1"
  local rescan=1
  local ports choice upper_choice port
  local -a port_list=()
  local i number
  SELECTION_ACTION=""
  SELECTED_PORT=""

  while true; do
    if [[ "$rescan" == "1" ]]; then
      ports="$(get_arduino_ports)"
      rescan=0
    fi

    if [[ -z "$ports" ]]; then
      echo "No Arduino ports available for $project."
      while true; do
        printf 'R=Rescan, S=Skip upload, C=Cancel all uploads: '
        if ! read -r choice; then
          SELECTION_ACTION="Skip"
          return 0
        fi
        choice="${choice%$'\r'}"
        upper_choice="${choice^^}"
        if [[ "$upper_choice" == "R" ]]; then
          rescan=1
          break
        fi
        if [[ "$upper_choice" == "S" ]]; then
          SELECTION_ACTION="Skip"
          return 0
        fi
        if [[ "$upper_choice" == "C" ]]; then
          SELECTION_ACTION="CancelAll"
          return 0
        fi
        echo "Enter R, S, or C."
      done
      continue
    fi

    port_list=()
    while IFS= read -r port; do
      if [[ -n "$port" ]]; then
        port_list+=("$port")
      fi
    done <<< "$ports"

    if [[ ${#port_list[@]} -eq 0 ]]; then
      rescan=1
      continue
    fi

    echo "Available ports for $project:"
    for i in "${!port_list[@]}"; do
      printf '  %d) %s\n' "$((i + 1))" "${port_list[$i]}"
    done
    echo "  R) Rescan ports"
    echo "  S) Skip upload for this project"
    echo "  C) Cancel all uploads"
    printf 'Select a port number, R, S, or C: '
    if ! read -r choice; then
      SELECTION_ACTION="Skip"
      return 0
    fi
    choice="${choice%$'\r'}"

    if [[ "$choice" =~ ^[0-9]+$ ]]; then
      number=$((10#$choice))
      if (( number >= 1 && number <= ${#port_list[@]} )); then
        SELECTED_PORT="${port_list[$((number - 1))]}"
        SELECTION_ACTION="Upload"
        return 0
      fi
    fi

    upper_choice="${choice^^}"
    if [[ "$upper_choice" == "R" ]]; then
      rescan=1
      continue
    fi
    if [[ "$upper_choice" == "S" ]]; then
      SELECTION_ACTION="Skip"
      return 0
    fi
    if [[ "$upper_choice" == "C" ]]; then
      SELECTION_ACTION="CancelAll"
      return 0
    fi
    for port in "${port_list[@]}"; do
      if [[ "$choice" == "$port" ]]; then
        SELECTED_PORT="$port"
        SELECTION_ACTION="Upload"
        return 0
      fi
    done
    echo "Invalid selection."
  done
}

echo "Gbox420 Arduino build"
echo "Arduino CLI: $ARDUINO_CLI"
echo "Library source: Arduino Library Manager (https://downloads.arduino.cc/libraries/library_index.tar.bz2)"
echo "Libraries are installed in: $library_dir"
if [[ "$VERIFY_ONLY" == "1" ]]; then
  echo "VERIFY ONLY (-VerifyOnly): no firmware output files will be saved to $OUTPUT_ROOT."
else
  echo "Firmware output: $OUTPUT_ROOT"
fi
echo "Script parameters:"
echo "  Sketch names         Project(s) to build; default: all four."
echo "  -VerifyOnly, --verify-only"
echo "                       Compile without saving firmware to build/."
echo "  -Upload              Build all sketches first, then select ports for uploads."
echo "  -VerifyOnly cannot be combined with -Upload."
echo "  SKIP_LIBRARY_UPDATE=1"
echo "                       Skip library index/update and use installed libraries."

ensure_arduino_avr_core

if [[ "${SKIP_LIBRARY_UPDATE:-0}" != "1" ]]; then
  printf '\n=== Updating libraries ===\n'
  "$ARDUINO_CLI" lib update-index
  "$ARDUINO_CLI" lib install "${LIBRARIES[@]}"
fi

cancel_upload=0

printf '\n=== Building ===\n'

# Build every selected sketch before asking to upload any firmware.
for sketch in "${SKETCHES[@]}"; do
  case "$sketch" in
    Gbox420_Mega_Main_ESPHome) fqbn="arduino:avr:mega:cpu=atmega2560" ;;
    Gbox420_Nano_Aero|Gbox420_Nano_Hempy|Gbox420_Nano_Reservoir)
      fqbn="arduino:avr:nano:cpu=atmega328"
      ;;
    *)
      echo "Unknown sketch '$sketch'." >&2
      exit 1
      ;;
  esac

  if [[ ! -d "$ROOT/$sketch" ]]; then
    echo "Sketch folder not found: $ROOT/$sketch" >&2
    exit 1
  fi

  # A classic FQBN build uses the globally installed latest libraries.
  # The optional sketch.yaml profiles remain pinned for reproducible builds.
  output_dir="$OUTPUT_ROOT/$sketch"
  compile_args=(compile --clean --fqbn "$fqbn")
  if [[ "$VERIFY_ONLY" != "1" ]]; then
    mkdir -p "$output_dir"
    compile_args+=(--output-dir "$output_dir")
  fi
  compile_args+=("$ROOT/$sketch")

  printf '\n=== Building %s for %s ===\n' "$sketch" "$fqbn"
  "$ARDUINO_CLI" "${compile_args[@]}" </dev/null
done

if [[ "$UPLOAD" == "1" ]]; then
  printf '\n=== Uploading ===\n'

  # Upload only after all selected sketches have compiled successfully.
  upload_project_index=0
  for sketch in "${SKETCHES[@]}"; do
    upload_project_index=$((upload_project_index + 1))

    case "$sketch" in
      Gbox420_Mega_Main_ESPHome) fqbn="arduino:avr:mega:cpu=atmega2560" ;;
      Gbox420_Nano_Aero|Gbox420_Nano_Hempy|Gbox420_Nano_Reservoir)
        fqbn="arduino:avr:nano:cpu=atmega328"
        ;;
      *)
        echo "Unknown sketch '$sketch'." >&2
        exit 1
        ;;
    esac

    output_dir="$OUTPUT_ROOT/$sketch"
    hex_file="$output_dir/$sketch.ino.hex"
    if [[ ! -f "$hex_file" ]]; then
      echo "Firmware file not found: $hex_file" >&2
      exit 1
    fi

    select_upload_port "$sketch"
    case "$SELECTION_ACTION" in
      CancelAll)
        cancel_upload=1
        break
        ;;
      Skip)
        echo "Skipping upload for $sketch"
        ;;
      Upload)
        selected_port="$SELECTED_PORT"
        ;;
      *)
        echo "Port selection failed for $sketch." >&2
        exit 1
        ;;
    esac

    if [[ "$SELECTION_ACTION" == "Upload" ]]; then
      printf '\n=== Uploading %s to %s ===\n' "$sketch" "$selected_port"
      "$ARDUINO_CLI" upload --fqbn "$fqbn" --port "$selected_port" --input-file "$hex_file"
    fi

    if [[ "$upload_project_index" -lt "${#SKETCHES[@]}" ]]; then
      echo
    fi
  done
fi

if [[ "$cancel_upload" == "1" ]]; then
  echo "All uploads cancelled by user."
fi
