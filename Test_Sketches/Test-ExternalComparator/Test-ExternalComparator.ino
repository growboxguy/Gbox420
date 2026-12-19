//GrowBoxGuy - http://sites.google.com/site/growboxguy/
//Sketch for testing: external comparator interrupts

const byte InterruptPin = 3;             ///< Nano supports external interrupts on port D2 and D3 (https://www.arduino.cc/reference/en/language/functions/external-interrupts/attachinterrupt/)
const byte TachoPulsesPerRevolution = 1; //Number of pulses sent for each full rotation (used to calculate the Motor RPM)
volatile bool Triggered = false;         //used to check if the interrupt has been raised
volatile uint16_t TriggerCounter = 0;    //Count the total number of interrupts
uint16_t LastTriggerCounter = 0;         //for calculating pulses / second
uint32_t LastCalculationTimer = millis(); //for calculating pulses / second

void setup()
{
  Serial.begin(115200);
  Serial.println(F("Sketch for testing: external comparator interrupts"));
  pinMode(InterruptPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(InterruptPin), trigger, RISING);
}

void loop()
{
  delay(1000); //every second
  checkTrigger();
}

void checkTrigger()
{
  uint32_t ElapsedTime = millis() - LastCalculationTimer;
  noInterrupts(); //16-bit reads are not atomic on AVR, copy the shared variables with interrupts disabled
  bool WasTriggered = Triggered;
  uint16_t CounterCopy = TriggerCounter;
  Triggered = false;
  interrupts();

  if (WasTriggered)
  {
    Serial.print(F("Comparator triggered. Counter: "));
    Serial.print(CounterCopy);
    double TriggersPerSec = (double)(uint16_t)(CounterCopy - LastTriggerCounter) / ElapsedTime * 1000;
    if (TriggersPerSec > 1)
    {
      Serial.print(F(" ["));
      Serial.print(TriggersPerSec);
      Serial.print(F(" trigger/sec, "));
      Serial.print(TriggersPerSec / TachoPulsesPerRevolution * 60);
      Serial.print(F(" RPM]"));
    }
    Serial.println();
  }
  LastTriggerCounter = CounterCopy;
  LastCalculationTimer = millis();
}

void trigger()
{
  Triggered = true;
  TriggerCounter++;
}
