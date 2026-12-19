//GrowBoxGuy - http://sites.google.com/site/growboxguy/
//Sketch for testing: built in comparator
//Library for the comparator: https://github.com/leomil72/analogComp
/*
To choose the analog comparator inputs use the method setOn():

analogComparator.setOn([AIN+, AIN-]);

For the AIN+ you can choose between the following:
AIN0: set the AIN0 pin as input
INTERNAL_REFERENCE: set the internal voltage reference as input

For the AIN- you can choose between the following:
AIN1: set the AIN1 pin as input
A0..Ax: set the Analog Input Channel (max number depends of the MCU)

AIN+ and AIN- are optionals, if not set, AIN0 and AIN1 will be used.
*/

#include "analogComp.h"

volatile bool triggered = false;      //used to check if the interrupt has been raised
volatile uint16_t triggerCounter = 0; //Count the total number of interrupts

void setup()
{
  Serial.begin(115200);
  Serial.println(F("Sketch for testing: built in comparator"));
  analogComparator.setOn(INTERNAL_REFERENCE, AIN1); //AIN0 (D6) is replaced by the internal 1.1V reference, the external signal is connected to AIN1 (D7)
  analogComparator.enableInterrupt(trigger, RISING); //Calls the trigger function when an interrupt is raised by the comparator
}

void loop()
{
  delay(1000); //every second
  noInterrupts(); //16-bit reads are not atomic on AVR, copy the shared variables with interrupts disabled
  bool wasTriggered = triggered;
  uint16_t counterCopy = triggerCounter;
  triggered = false;
  interrupts();

  if (wasTriggered)
  {
    Serial.print(F("Comparator triggered. Counter: "));
    Serial.println(counterCopy);
  }
}

void trigger()
{
  triggered = true;
  triggerCounter++;
}
