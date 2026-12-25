/*! \file
 *  \brief     Implementation of the DemoModule class, documented in DemoModule.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#include "DemoModule.h"
#include "../Components/DemoComponent.h"
#include "../Components/Sound.h"

DemoModule::DemoModule(const __FlashStringHelper *Name, Settings::DemoModuleSettings *DefaultSettings)
    : Common(Name), Module(Name)
{
  SerialReportDate = &DefaultSettings->SerialReportDate;
  SerialReportMemory = &DefaultSettings->SerialReportMemory;
  SerialReportJSONFriendly = &DefaultSettings->SerialReportJSONFriendly;
  SerialReportJSON = &DefaultSettings->SerialReportJSON;
  SerialReportWireless = &DefaultSettings->SerialReportWireless;

  logToSerials(F(""), true, 0); // Line break

  // Create the demo component with a unique name
  Demo1 = new DemoComponent(F("DemoComp1"), this, &ModuleSettings->DemoComponent1);

  addToRefreshQueue_Sec(this);
  addToRefreshQueue_FiveSec(this);

  logToSerials(Name, false, 0);
  logToSerials(F("DemoModule initialized"), true, 0);
}

void DemoModule::report()
{
  // Report module status
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"M\":\"%d\",\"D\":\"%d\"}}"),
             (PGM_P)Name, Metric, Debug);
  logToSerials(LongMessage, true, 0);
}

void DemoModule::refresh_Sec()
{
  // Called every second
  if (Debug)
  {
    logToSerials(getName(F("module tick")), true, 1);
  }
}

void DemoModule::refresh_FiveSec()
{
  // Called every five seconds - report all components
  runReport();
}
