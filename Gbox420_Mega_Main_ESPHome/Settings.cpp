#include <avr/eeprom.h>
#include <stddef.h>
#include "Settings.h"
#include "SerialLog.h"
 
void saveSettings(Settings *ToSave)
{
  eeprom_update_block(ToSave, (void *)0, sizeof(Settings)); // Only writes the bytes that changed
}
 
Settings *loadSettings(bool ResetEEPROM)
{
  Settings *LoadedSettings = new Settings(); // Starts with the sketch defaults from Settings.h
  uint8_t StoredVersion = eeprom_read_byte((const uint8_t *)offsetof(Settings, CompatibilityVersion));
  bool UseDefaults = ResetEEPROM || StoredVersion != Version;
 
  if (UseDefaults)
    saveSettings(LoadedSettings); // Overwrite EEPROM with the defaults
  else
    eeprom_read_block(LoadedSettings, (const void *)0, sizeof(Settings)); // Apply the stored settings
 
  snprintf_P(ShortMessage, ShortMessageLength, PSTR("%S EEPROM Version %d"),
             UseDefaults ? PSTR("Updating") : PSTR("Applying"),
             LoadedSettings->CompatibilityVersion);
  logToSerials(ShortMessage, true, 0);
  return LoadedSettings;
}
 
void restoreDefaults()
{
  logToSerials(F("Restoring default settings"), true, 0);
  Settings DefaultSettings;
  saveSettings(&DefaultSettings);
  logToSerials(F("Restarting the sketch"), true, 1);
  ArduinoSerial.flush(); // Let the log finish sending
  __asm__ __volatile__("jmp 0x0000");
}
 