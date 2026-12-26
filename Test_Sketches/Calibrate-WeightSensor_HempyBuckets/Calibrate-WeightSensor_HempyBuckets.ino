//GrowBoxGuy - https://growboxguy.github.io/Gbox420/
//Sketch for calibrating the weight sensors for the Hempy module - Hempy Bucket 1 and Hempy Bucket 2

#include "HX711.h"

//Pins (match Gbox420_Nano_Hempy/Settings.h)
const byte WeightB1_DT = 4;  //Hempy Bucket 1 - HX711 weight sensor DT pin
const byte WeightB1_SCK = 6; //Hempy Bucket 1 - HX711 weight sensor SCK pin
const byte WeightB2_DT = 7;  //Hempy Bucket 2 - HX711 weight sensor DT pin
const byte WeightB2_SCK = 8; //Hempy Bucket 2 - HX711 weight sensor SCK pin

//Known weights used during the calibration
const float WeightB1_CalibrationWeight = 10; //SET THIS TO the reference weight units (kg or lbs) that will be used during the calibration
const float WeightB2_CalibrationWeight = 10; //SET THIS TO the reference weight units (kg or lbs) that will be used during the calibration

//Initial calibration values, once the calibration is done you can update these values and change CalibrationComplete to true
bool CalibrationComplete = false; //Set this to true to skip the calibration and use the Offset and Scale values defined in the sketch
long WeightB1_Offset = 373099;
float WeightB1_Scale = -22485.43;
long WeightB2_Offset = -173695;
float WeightB2_Scale = -21962.8;

HX711 WeightB1;
HX711 WeightB2;
float WeightB1_Weight = 0;
float WeightB2_Weight = 0;

void setup()
{
  Serial.begin(115200);
  Serial.println(F("Sketch for calibrating the Hempy Module - Bucket 1 and Bucket 2 weight sensors"));
  Serial.println();

  WeightB1.begin(WeightB1_DT, WeightB1_SCK);
  WeightB1.set_offset(WeightB1_Offset);
  WeightB1.set_scale(WeightB1_Scale);
  WeightB2.begin(WeightB2_DT, WeightB2_SCK);
  WeightB2.set_offset(WeightB2_Offset);
  WeightB2.set_scale(WeightB2_Scale);

  if (CalibrationComplete)
  {
    Serial.println(F("Calibration is already complete, reading weight..."));
  }
  else
  {
    Serial.println(F("!!Start the sketch with the weights removed from the scales!!"));
    Serial.println(F("!!Use the reset button to restart the sketch if any weight was left on the scale!!"));
    Serial.println();

    Serial.println(F("Taring Hempy Bucket 1 - WeightB1..."));
    WeightB1.tare(); //Reset the scale to 0
    WeightB1_Offset = WeightB1.get_offset();
    Serial.print(F("  WeightB1 offset: "));
    Serial.println(WeightB1_Offset);

    Serial.println(F("Taring Hempy Bucket 2 - WeightB2..."));
    WeightB2.tare(); //Reset the scale to 0
    WeightB2_Offset = WeightB2.get_offset();
    Serial.print(F("  WeightB2 offset: "));
    Serial.println(WeightB2_Offset);

    Serial.println();
    Serial.println(F("Please place the following calibration weights on the scales:"));
    Serial.print(F("   Hempy Bucket 1 - WeightB1: "));
    Serial.print(WeightB1_CalibrationWeight);
    Serial.println(F(" unit(s)"));
    Serial.print(F("   Hempy Bucket 2 - WeightB2: "));
    Serial.print(WeightB2_CalibrationWeight);
    Serial.println(F(" unit(s)"));
    delay(10000);
    Serial.println();
    Serial.println(F("Calibrating every 10 seconds"));
    Serial.println(F("Wait for the readings to stabilize,"));
    Serial.println(F("send any character on Serial to finish the calibration..."));
    Serial.println();
  }
}

void loop()
{
  if (!CalibrationComplete && Serial.available())
  {
    CalibrationComplete = true;
    Serial.print(F("Serial input received: "));
    Serial.print(Serial.readString());
    Serial.println(F("Stopping calibration..."));
    Serial.println();

    Serial.println(F("Hempy Bucket 1 - WeightB1 calibration complete:"));
    Serial.print(F("  .Offset = "));
    Serial.print(WeightB1_Offset);
    Serial.print(F(", .Scale = "));
    Serial.println(WeightB1_Scale);
    Serial.println();

    Serial.println(F("Hempy Bucket 2 - WeightB2 calibration complete:"));
    Serial.print(F("  .Offset = "));
    Serial.print(WeightB2_Offset);
    Serial.print(F(", .Scale = "));
    Serial.println(WeightB2_Scale);
    Serial.println();

    Serial.println(F("Calibration is complete, reading weight..."));
    Serial.println();
  }

  if (CalibrationComplete)
  {
    WeightB1_Weight = WeightB1.get_units();
    Serial.print(F("WeightB1 weight: "));
    Serial.print(WeightB1_Weight);
    Serial.println(F(" units"));

    WeightB2_Weight = WeightB2.get_units();
    Serial.print(F("WeightB2 weight: "));
    Serial.print(WeightB2_Weight);
    Serial.println(F(" units"));
  }
  else //When sensors are under calibration
  {
    if (WeightB1.wait_ready_timeout(200))
    {
      WeightB1_Scale = WeightB1.get_value() / WeightB1_CalibrationWeight;
      WeightB1.set_scale(WeightB1_Scale);
      WeightB1_Weight = WeightB1.get_units();
      Serial.print(F("WeightB1 Scale: "));
      Serial.print(WeightB1_Scale);
      Serial.print(F(" , Reading: "));
      Serial.println(WeightB1_Weight);
    }

    if (WeightB2.wait_ready_timeout(200))
    {
      WeightB2_Scale = WeightB2.get_value() / WeightB2_CalibrationWeight;
      WeightB2.set_scale(WeightB2_Scale);
      WeightB2_Weight = WeightB2.get_units();
      Serial.print(F("WeightB2 Scale: "));
      Serial.print(WeightB2_Scale);
      Serial.print(F(" , Reading: "));
      Serial.println(WeightB2_Weight);
    }
  }
  Serial.println();
  delay(10000);
}
