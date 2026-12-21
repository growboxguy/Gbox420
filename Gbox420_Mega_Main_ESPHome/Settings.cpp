/*! \file
 *  \brief     Saving and loading the settings to/from the EEPROM
 *  \details   The functions are documented in Settings.h
 *  \author    GrowBoxGuy  - https://sites.google.com/site/growboxguy/
 *  \version   4.20
 */

#include <avr/eeprom.h>
#include <stddef.h>
#include "Settings.h"
#include "SerialLog.h"

/**
 * \brief Store settings in EEPROM - Only updates changed bytes
 * \param ToSave The settings to store
 * \attention Use cautiously, EEPROM has a write limit of 100,000 cycles
 */
void saveSettings(Settings *ToSave)
{
  eeprom_update_block(ToSave, (void *)0, sizeof(Settings)); // Only writes the bytes that changed
}

/**
 * \brief Load settings from EEPROM
 * \details Implementation note: The stored version is read from the position where CompatibilityVersion is located in the current Settings struct.
 *          Since it is the last member, a change in the size of the struct moves it, so the check fails and the defaults are loaded.
 *          A change that keeps the size the same (reordered members, a different type of the same size) is only detected by increasing Version.
 * \param ResetEEPROM Force loading the defaults from the sketch and overwriting the EEPROM with it
 * \return Pointer to the Settings object
 */
Settings *loadSettings(bool ResetEEPROM)
{
  Settings *LoadedSettings = new Settings(); // Starts with the sketch defaults from Settings.h
  uint8_t StoredVersion = eeprom_read_byte((const uint8_t *)offsetof(Settings, CompatibilityVersion));
  bool UseDefaults = ResetEEPROM || StoredVersion != Version;

  if (UseDefaults)
    saveSettings(LoadedSettings); // Overwrite EEPROM with the defaults
  else
    eeprom_read_block(LoadedSettings, (const void *)0, sizeof(Settings)); // Apply the stored settings
  return LoadedSettings;
}

/**
 * \brief Writes the sketch defaults to the EEPROM and restarts the Arduino
 * \details Does not return: jumps to address 0x0000 after flushing the serial output
 */
void restoreDefaults()
{
  logToSerials(F("Restoring default settings"), true, 0);
  Settings DefaultSettings;
  saveSettings(&DefaultSettings);
  logToSerials(F("Restarting the sketch"), true, 1);
  ArduinoSerial.flush(); // Let the log finish sending
  __asm__ __volatile__("jmp 0x0000");
}