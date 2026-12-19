//GrowBoxGuy - http://sites.google.com/site/growboxguy/
//Sketch for testing: AHT20 + BMP280 sensor (Two chips on a single board with I2C)
//Based on: https://forum.arduino.cc/index.php?topic=421081.0

#include <Adafruit_AHTX0.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>

Adafruit_AHTX0 aht;  // Temp and Humidity sensor over I2C
Adafruit_BMP280 bmp; // BMP280 barometric sensor over I2C
Adafruit_Sensor *aht_humidity, *aht_temp;
const byte BMP280Address = 0x77; //Some boards use 0x76, change it if the sensor is not found

/*
// I2C Ports for Arduino Nano or RF-Nano (Pre-defined)
//const byte SDA = A4;
//const byte SCL = A5;

// I2C Ports for Arduino Mega (Pre-defined)
//const byte SDA = 20;
//const byte SCL = 21;
*/

void setup() {  // put your setup code here, to run once:
  Serial.begin(115200);

  if (!bmp.begin(BMP280Address)) {
    Serial.println(F("Could not find a valid BMP280 sensor, check wiring and I2C address!"));
    while (true)
      delay(10); //Halt
  }

  if (!aht.begin()) {
    Serial.println(F("Failed to find AHT10/AHT20 chip, check wiring!"));
    while (true)
      delay(10); //Halt
  }
  aht_temp = aht.getTemperatureSensor();
  aht_humidity = aht.getHumiditySensor();
}

void loop() {
  // put your main code here, to run repeatedly:

  /* BMP280 reading */
  Serial.println(F("BMP280:"));

  Serial.print("  Temp: ");
  Serial.print(bmp.readTemperature());
  Serial.println(" °C");

  Serial.print("  Pressure:");
  Serial.print(bmp.readPressure());
  Serial.println(" Pa");

  Serial.print("  Altitude:");
  Serial.print(bmp.readAltitude(1022)); // this should be adjusted to your local Sea level pressure (hPa)
  Serial.println(" m");

  /* AHT20 reading */
  sensors_event_t humidity;
  sensors_event_t temp;
  aht_humidity->getEvent(&humidity);
  aht_temp->getEvent(&temp);

  Serial.println(F("AHT20:"));

  Serial.print("  Temp: ");
  Serial.print(temp.temperature);
  Serial.println(" °C");

  Serial.print("  Humidity: ");
  Serial.print(humidity.relative_humidity);
  Serial.println(" % rH");

  delay(1000);
}
