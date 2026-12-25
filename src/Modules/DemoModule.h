/*! \file
 *  \brief     Demo module for testing and development
 *  \details   A sample module that demonstrates the Gbox420 module architecture.
 *             Contains a demo component and shows how modules are structured.
 *  \author    GrowBoxGuy  - https://growboxguy.github.io/Gbox420/
 *  \version   4.20
 */

#pragma once

#include "../Components/420Common.h"
#include "../Components/420Module.h"

// forward declaration
class DemoComponent;

/**
  \brief Demo module for testing and development
  \details A sample module that demonstrates the Gbox420 module architecture:
  - Contains a demo component
  - Shows module structure and component management
  - Reports module status

  This module is useful for:
  - Testing the Gbox420 architecture
  - Learning how components and modules work
  - Third-party development
*/
class DemoModule : public Module
{
public:
  /** \brief Constructor: creates the components and subscribes to refresh queues
   *  \param Name            Name of the object, stored in flash: F("..")
   *  \param DefaultSettings Pointer to the stored settings of the module, loaded from the EEPROM */
  DemoModule(const __FlashStringHelper *Name, Settings::DemoModuleSettings *DefaultSettings);

  DemoComponent *Demo1 = nullptr; ///< Pointer to the demo component

  void report() override;          ///< Reports the module status
  void refresh_Sec() override;     ///< Called every second
  void refresh_FiveSec() override; ///< Called every five seconds
};
