#include <SoftwareSerial.h>
#include <Bonezegei_PZEM004T.h>

// Pins for Arduino Uno/Nano (Rx = Pin 10, Tx = Pin 11)
SoftwareSerial pzemSerial(10, 11);
Bonezegei_PZEM004T pzem(pzemSerial);

void setup() {
  Serial.begin(115200);
  pzemSerial.begin(9600); // PZEM-004T requires 9600 baud rate

  Serial.println("Bonezegei PZEM-004T Test");
}

void loop() {
  if (pzem.read()) {
    Serial.print("Voltage:      "); Serial.print(pzem.getVoltage()); Serial.println(" V");
    Serial.print("Current:      "); Serial.print(pzem.getCurrent()); Serial.println(" A");
    Serial.print("Power:        "); Serial.print(pzem.getPower()); Serial.println(" W");
    Serial.print("Energy:       "); Serial.print(pzem.getEnergy()); Serial.println(" kWh");
    Serial.print("Frequency:    "); Serial.print(pzem.getFrequency()); Serial.println(" Hz");
    Serial.print("Power Factor: "); Serial.println(pzem.getPowerFactor());
    Serial.println("---------------------------------");
  } else {
    Serial.println("Error reading PZEM-004T sensor!");
  }

  delay(2000);
}