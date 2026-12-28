# Gbox420 Arduino build script
#
# Uses libraries\arduino-cli.exe when present, otherwise arduino-cli on PATH.
#
# This script uses arduino-cli to:
#   1. Refresh the official Arduino Library Manager index
#      (https://downloads.arduino.cc/libraries/library_index.tar.bz2).
#   2. Install the latest available releases of the libraries listed below into
#      the Arduino user libraries folder (normally Documents\Arduino\libraries).
#   3. Ensure the arduino:avr core is installed, installing it if missing.
#   4. Compile the selected Gbox420 projects for their Arduino boards:
#      Gbox420_Mega_Main_ESPHome -> Mega 2560
#      Gbox420_Nano_Aero         -> Nano ATmega328
#      Gbox420_Nano_Hempy        -> Nano ATmega328
#      Gbox420_Nano_Reservoir    -> Nano ATmega328
#
# Use -Sketch <name> to build one project and -SkipLibraryUpdate to reuse
# already installed libraries. Libraries are downloaded from Arduino Library
# Manager, not from this repository's libraries folder.
# Normal builds save firmware under the root build/ folder.
# -VerifyOnly compiles without saving firmware output files to build/.
# -Upload builds all selected sketches first, then selects a port interactively for each upload.
# -VerifyOnly cannot be combined with -Upload.

[CmdletBinding()]
param(
    [string[]]$Sketch = @(
        "Gbox420_Mega_Main_ESPHome",
        "Gbox420_Nano_Aero",
        "Gbox420_Nano_Hempy",
        "Gbox420_Nano_Reservoir"
    ),
    [switch]$SkipLibraryUpdate,
    [switch]$VerifyOnly,
    [switch]$Upload
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$outputRoot = Join-Path $root "build"

if ($Upload -and $VerifyOnly) {
    throw "Cannot use -VerifyOnly with -Upload; upload requires saved firmware."
}

$bundledArduinoCli = Join-Path $root "libraries\arduino-cli.exe"
if (Test-Path $bundledArduinoCli -PathType Leaf) {
    $arduinoCli = $bundledArduinoCli
} elseif (Get-Command arduino-cli -ErrorAction SilentlyContinue) {
    $arduinoCli = "arduino-cli"
} else {
    throw "arduino-cli was not found at '$bundledArduinoCli' or on PATH. Place arduino-cli.exe in the libraries folder or install it."
}

# No @version suffix: arduino-cli installs the latest available release.
$libraries = @(
    "RF24",
    "ArduinoThread",
    "Time",
    "DHT sensor library",
    "Adafruit Unified Sensor",
    "Bonezegei_PZEM004T",
    "HX711",
    "movingAvg",
    "OneWire",
    "DallasTemperature"
)

$boards = @{
    "Gbox420_Mega_Main_ESPHome" = "arduino:avr:mega:cpu=atmega2560"
    "Gbox420_Nano_Aero"         = "arduino:avr:nano:cpu=atmega328"
    "Gbox420_Nano_Hempy"        = "arduino:avr:nano:cpu=atmega328"
    "Gbox420_Nano_Reservoir"    = "arduino:avr:nano:cpu=atmega328"
}

function Get-ArduinoUserLibraryDirectory {
    $libraryJson = & $arduinoCli lib list --json 2>$null
    if ($LASTEXITCODE -eq 0 -and $libraryJson) {
        $libraryData = $libraryJson | ConvertFrom-Json
        if ($libraryData.installed_libraries -and $libraryData.installed_libraries.Count -gt 0) {
            $installDir = $libraryData.installed_libraries[0].library.install_dir
            if ($installDir) {
                return (Split-Path -Parent $installDir)
            }
        }
    }

    if ($env:ARDUINO_DIRECTORIES_USER) {
        return (Join-Path $env:ARDUINO_DIRECTORIES_USER "libraries")
    }
    if ($env:HOME) {
        return (Join-Path $env:HOME "Arduino/libraries")
    }
    if ($env:USERPROFILE) {
        return (Join-Path $env:USERPROFILE "Documents/Arduino/libraries")
    }
    return "unknown (set ARDUINO_DIRECTORIES_USER or install a library)"
}

$libraryDir = Get-ArduinoUserLibraryDirectory

Write-Host "Gbox420 Arduino build"
Write-Host "Arduino CLI: $arduinoCli"
Write-Host "Library source: Arduino Library Manager (https://downloads.arduino.cc/libraries/library_index.tar.bz2)"
Write-Host "Libraries are installed in: $libraryDir"
if ($VerifyOnly) {
    Write-Host "VERIFY ONLY (-VerifyOnly): no firmware output files will be saved to $outputRoot."
} else {
    Write-Host "Firmware output: $outputRoot"
}
Write-Host "Script parameters:"
Write-Host "  -Sketch <name>       Project(s) to build; default: all four."
Write-Host "  -SkipLibraryUpdate   Skip library index/update and use installed libraries."
Write-Host "  -VerifyOnly          Compile without saving firmware to build/."
Write-Host "  -Upload              Build all sketches first, then select ports for uploads."
Write-Host "  -VerifyOnly cannot be combined with -Upload."

function Invoke-ArduinoCli {
    param([string[]]$Arguments)

    & $arduinoCli @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "arduino-cli failed: $($Arguments -join ' ')"
    }
}

function Ensure-ArduinoAvrCore {
    $coreList = & $arduinoCli core list 2>$null
    if ($LASTEXITCODE -eq 0 -and ($coreList -match '(?m)^arduino:avr\s+')) {
        return
    }

    Write-Host "Arduino AVR core is not installed; installing arduino:avr."
    Invoke-ArduinoCli -Arguments @("core", "update-index")
    Invoke-ArduinoCli -Arguments @("core", "install", "arduino:avr")
}

function Get-ArduinoPorts {
    $json = & $arduinoCli board list --json --discovery-timeout 3s 2>$null
    if ($LASTEXITCODE -ne 0 -or -not $json) {
        return
    }

    try {
        $data = $json | ConvertFrom-Json
    } catch {
        return
    }

    $ports = @()
    if ($data.detected_ports) {
        foreach ($entry in $data.detected_ports) {
            $address = $entry.port.address
            if (-not $address) {
                $address = $entry.port.label
            }
            if ($address -and $ports -notcontains $address) {
                $ports += $address
            }
        }
    }
    return $ports
}

function Select-UploadPort {
    param([string]$ProjectName)

    $rescan = $true
    $ports = @()
    while ($true) {
        if ($rescan) {
            $ports = @(Get-ArduinoPorts)
            $rescan = $false
        }

        if ($ports.Count -eq 0) {
            Write-Host "No Arduino ports available for $ProjectName."
            Write-Host "R=Rescan, S=Skip upload, C=Cancel all uploads: " -NoNewline
            $choice = [Console]::ReadLine()
            if ($null -eq $choice) {
                return [pscustomobject]@{ Action = "Skip" }
            }
            $choice = [string]$choice
            $upperChoice = $choice.ToUpperInvariant()
            if ($upperChoice -eq "R") {
                $rescan = $true
                continue
            }
            if ($upperChoice -eq "S") {
                return [pscustomobject]@{ Action = "Skip" }
            }
            if ($upperChoice -eq "C") {
                return [pscustomobject]@{ Action = "CancelAll" }
            }
            Write-Host "Enter R, S, or C."
            continue
        }

        Write-Host "Available ports for ${ProjectName}:"
        for ($i = 0; $i -lt $ports.Count; $i++) {
            Write-Host ("  {0}) {1}" -f ($i + 1), $ports[$i])
        }
        Write-Host "  R) Rescan ports"
        Write-Host "  S) Skip upload for this project"
        Write-Host "  C) Cancel all uploads"
        Write-Host "Select a port number, R, S, or C: " -NoNewline
        $choice = [Console]::ReadLine()
        if ($null -eq $choice) {
            return [pscustomobject]@{ Action = "Skip" }
        }
        $choice = [string]$choice
        $number = 0
        if ([int]::TryParse($choice, [ref]$number) -and $number -ge 1 -and $number -le $ports.Count) {
            return [pscustomobject]@{ Action = "Upload"; Port = $ports[$number - 1] }
        }

        $upperChoice = $choice.ToUpperInvariant()
        if ($upperChoice -eq "R") {
            $rescan = $true
            continue
        }
        if ($upperChoice -eq "S") {
            return [pscustomobject]@{ Action = "Skip" }
        }
        if ($upperChoice -eq "C") {
            return [pscustomobject]@{ Action = "CancelAll" }
        }
        if ($ports -contains $choice) {
            return [pscustomobject]@{ Action = "Upload"; Port = $choice }
        }
        Write-Host "Invalid selection."
    }
}

Push-Location $root
try {
    Ensure-ArduinoAvrCore

    if (-not $SkipLibraryUpdate) {
        Write-Host "`n=== Updating libraries ==="
        Invoke-ArduinoCli -Arguments @("lib", "update-index")
        Invoke-ArduinoCli -Arguments (@("lib", "install") + $libraries)
    }

    $cancelUpload = $false

    Write-Host "`n=== Building ==="

    # Build every selected sketch before asking to upload any firmware.
    foreach ($name in $Sketch) {
        if (-not $boards.ContainsKey($name)) {
            throw "Unknown sketch '$name'. Expected one of: $($boards.Keys -join ', ')"
        }

        $path = Join-Path $root $name
        if (-not (Test-Path $path)) {
            throw "Sketch folder not found: $path"
        }

        # A classic FQBN build uses the globally installed latest libraries.
        # The optional sketch.yaml profiles remain pinned for reproducible builds.
        $outputPath = Join-Path $outputRoot $name
        $compileArguments = @("compile", "--clean", "--fqbn", $boards[$name])
        if (-not $VerifyOnly) {
            New-Item -ItemType Directory -Path $outputPath -Force | Out-Null
            $compileArguments += @("--output-dir", $outputPath)
        }
        $compileArguments += $path

        Write-Host "`n=== Building $name for $($boards[$name]) ==="
        Invoke-ArduinoCli -Arguments $compileArguments
    }

    if ($Upload) {
        Write-Host "`n=== Uploading ==="

        # Upload only after all selected sketches have compiled successfully.
        $uploadProjectIndex = 0
        foreach ($name in $Sketch) {
            $uploadProjectIndex = $uploadProjectIndex + 1

            $outputPath = Join-Path $outputRoot $name
            $hexPath = Join-Path $outputPath "$name.ino.hex"
            if (-not (Test-Path $hexPath)) {
                throw "Firmware file not found: $hexPath"
            }

            $selection = Select-UploadPort -ProjectName $name
            if ($selection.Action -eq "CancelAll") {
                $cancelUpload = $true
                break
            }
            if ($selection.Action -eq "Skip") {
                Write-Host "Skipping upload for $name."
            } else {
                $selectedPort = $selection.Port

                Write-Host "`n=== Uploading $name to $selectedPort ==="
                Invoke-ArduinoCli -Arguments @("upload", "--fqbn", $boards[$name], "--port", $selectedPort, "--input-file", $hexPath)
            }

            if ($uploadProjectIndex -lt $Sketch.Count) {
                [Console]::WriteLine()
            }
        }
    }

    if ($cancelUpload) {
        Write-Host "All uploads cancelled by user."
    }
}
finally {
    Pop-Location
}
