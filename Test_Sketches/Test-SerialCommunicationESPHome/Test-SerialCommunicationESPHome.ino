//GrowBoxGuy - http://sites.google.com/site/growboxguy/
//Sketch for testing: Arduino and ESPHome firmware communication
//This sketch assumes you already have the ESP8266 chip flashed with the ESPHome firmware

void setup()
{
  Serial.begin(115200); // wifi / ESP8266 output
}

void loop()
{
  Serial.println("Polo2");
  delay(5000);
}
