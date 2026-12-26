/*! \file
 *  \brief     Implementation of the DemoModule_Web class, documented in DemoModule_Web.h
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#include "DemoModule_Web.h"
#include "../Components_Web/DemoComponent_Web.h"
#include "../Components/Sound.h"

DemoModule_Web::DemoModule_Web(const __FlashStringHelper *Name, MainModule *Parent, Settings::DemoModuleSettings *DefaultSettings)
    : Common(Name), Common_Web(Name), Module(Name), Module_Web(Name), Parent(Parent)
{
  // Create the demo component with a unique name
  Demo1 = new DemoComponent_Web(F("DemoComp1"), this, &ModuleSettings->DemoComponent1);

  // Subscribe to the Main module's queues
  Parent->addToReportQueue(this);
  Parent->addToRefreshQueue_FiveSec(this);
  Parent->addToCommandQueue(this);

  // Subscribe to our own queues
  addToReportQueue(this);
  addToRefreshQueue_FiveSec(this);
  addToCommandQueue(this);

  logToSerials(F("DemoModule_Web initialized"), true, 0);
}

void DemoModule_Web::runAll()
{
  run1min();
  run1sec();
  run5sec();
}

void DemoModule_Web::report()
{
  snprintf_P(LongMessage, LongMessageLength,
             PSTR("{\"%S\":{\"M\":\"%d\",\"D\":\"%d\"}}"),
             (PGM_P)Name, Metric, Debug);
  logToSerials(LongMessage, true, 0);
}

bool DemoModule_Web::commandEvent(char *Command, char *Data)
{
  if (!isThisMine(Command))
    return false;

  // Try to handle module commands first
  if (isCmd(PSTR("D")))
  {
    setDebug(!Debug);
    return true;
  }
  else if (isCmd(PSTR("U")))
  {
    setMetric(!Metric);
    runAll(); // Refresh all components and send their status to the Serial output
    return true;
  }
  else if (isCmd(PSTR("R")))
  {
    runAll();
    logToSerials(getName(F("reporting")), true, 1);
    return true;
  }

  // Forward to components (DemoComp1_B, DemoComp1_I, etc.)
  return commandEventTrigger(Command, Data);
}
