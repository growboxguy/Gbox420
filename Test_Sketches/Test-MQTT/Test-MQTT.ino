//GrowBoxGuy - http://sites.google.com/site/growboxguy/
//Sketch for testing MQTT sending and receiving

//Libraries
#include "ELClient.h"
#include "ELClientMqtt.h"

//Global constants
const char *MqttTopic = "GrowBoxGuy/Gbox420/";  //UPDATE THIS - Topic of every MQTT message. Ends with a forward slash
const char *MqttLwtTopic = "GrowBoxGuy/LWT/";   //When the connection is lost the MQTT broker will publish a final message to this topic. Ends with a forward slash
const char *MqttLwtMessage = "Gbox420 Offline"; //this is the message subscribers will get under the topic specified by MqttLwtTopic variable

const char *MqttInternalFan = "InternalFan";         //MQTT command the code responds to
const char *MqttBrightness = "Brightness";           //MQTT command the code responds to
const char *MqttLightOn = "LightOn";                 //MQTT command the code responds to
const char *MqttAeroMaxPressure = "AeroMaxPressure"; //MQTT command the code responds to
const char *MqttString = "MqttString";               //MQTT command the code responds to

//Global variables
char MqttPath[64];
unsigned long LastPublish;
int PublishedCounter = 0;

//fake variables to report and update
int InternalFan = 0;
int LightBrightness = 50;
bool LightOn = false;
float AeroMaxPressure = 7.1;
char TestString[30] = "Gbox420";

//Component initialization
ELClient ESPLink(&Serial3);
ELClientMqtt Mqtt(&ESPLink);

void setup()
{
  Serial.begin(115200);
  Serial3.begin(115200);
  Serial.print(F("WebServer starting.."));
  while (!ESPLink.Sync())
  {
    Serial.print(F("."));
    Serial3.print(F("."));
    delay(500);
  };
  Serial.println(F("ready"));

  Mqtt.connectedCb.attach(mqttConnected);
  Mqtt.disconnectedCb.attach(mqttDisconnected);
  Mqtt.publishedCb.attach(mqttPublished);
  Mqtt.dataCb.attach(mqttReceived);
  memset(&MqttPath[0], 0, sizeof(MqttPath)); //reset variable to store the Publish to path
  strcat(MqttPath, MqttLwtTopic);
  Mqtt.lwt(MqttPath, MqttLwtMessage, 0, 1); //(topic,message,QoS[only 0 supported],retain)
  Mqtt.setup();
  Serial.println(F("MQTT initializing.."));
  delay(5000); //give 5 seconds for MQTT to connect
}

void loop()
{
  ESPLink.Process();
  if (PublishedCounter == 0 || (millis() - LastPublish) > 10000)
  {
    PublishedCounter++;
    mqttPublish();
    LastPublish = millis();
  }
}

void mqttPublish()
{
  char WebMessage[512];                          //buffer for MQTT API messages (oversized)
  memset(&WebMessage[0], 0, sizeof(WebMessage)); //clear variable
  strcat(WebMessage, "{\"Counter\":\"");
  strcat(WebMessage, intToChar(PublishedCounter));
  strcat(WebMessage, "\",\"InternalFan\":\"");
  strcat(WebMessage, intToChar(InternalFan));
  strcat(WebMessage, "\",\"Brightness\":\"");
  strcat(WebMessage, intToChar(LightBrightness));
  strcat(WebMessage, "\",\"LightOn\":\"");
  strcat(WebMessage, intToChar(LightOn)); //bool is int (0 or 1)
  strcat(WebMessage, "\",\"AeroMaxPressure\":\"");
  strcat(WebMessage, floatToChar(AeroMaxPressure));
  strcat(WebMessage, "\",\"MqttString\":\"");
  strcat(WebMessage, TestString);
  strcat(WebMessage, "\"}"); //closing the JSON

  memset(&MqttPath[0], 0, sizeof(MqttPath)); //reset variable to store the Publish to path
  strcat(MqttPath, MqttTopic);
  Serial.print(PublishedCounter);
  Serial.print(F(". publish to: "));
  Serial.print(MqttPath);
  Serial.print(" - ");
  Serial.println(WebMessage);
  Mqtt.publish(MqttPath, WebMessage, 0, 1); //(topic,message,QoS[only 0 supported],retain)
}

void mqttConnected(void *response)
{
  memset(&MqttPath[0], 0, sizeof(MqttPath)); //reset variable
  strcat(MqttPath, MqttTopic);
  strcat(MqttPath, "#"); //subscribe to all sub-topics
  Mqtt.subscribe(MqttPath);
  Serial.println(F("MQTT connected!"));
  Serial.print(F("Listening to: "));
  Serial.println(MqttPath);
}

void mqttReceived(void *response)
{
  ELClientResponse *res = (ELClientResponse *)response;
  char topic[64];
  char data[16];
  ((*res).popString()).toCharArray(topic, 64);
  ((*res).popString()).toCharArray(data, 16);

  Serial.print(F("Received: "));
  Serial.print(topic);
  Serial.print(F(" - "));
  Serial.println(data);

  //Checking what keyword the topic contains
  if (strstr(topic, MqttBrightness) != NULL)
  {
    setBrightness(atoi(data));
  } //expects int parameter
  else if (strstr(topic, MqttLightOn) != NULL)
  {
    setLightOnOff(atoi(data));
  } //expects bool parameter
  else if (strstr(topic, MqttInternalFan) != NULL)
  {
    setFanSpeed(atoi(data));
  } //expects int parameter, 3 options: 0-Off,1-Low,2-High
  else if (strstr(topic, MqttAeroMaxPressure) != NULL)
  {
    setAeroMaxPressure(atof(data));
  } //expects float parameter
  else if (strstr(topic, MqttString) != NULL)
  {
    setMqttString(data);
  } //expects char array parameter
}

void mqttDisconnected(void *response)
{
  Serial.println(F("MQTT disconnected"));
}

void mqttPublished(void *response)
{
  Serial.println(F("MQTT published"));
}

//Methods for converting to char
char *intToChar(int Number)
{
  static char ReturnChar[8] = ""; //7 digits + null terminator max
  itoa(Number, ReturnChar, 10);
  return ReturnChar;
}

char *floatToChar(float Number)
{
  static char ReturnFloatChar[8] = ""; //4 digits + decimal sign + 2 decimals + null terminator
  dtostrf(Number, 4, 2, ReturnFloatChar);
  return ReturnFloatChar;
}

//Fake methods getting triggered by MQTT messages

void setAeroMaxPressure(float MaxPressure)
{
  AeroMaxPressure = MaxPressure;
  Serial.print(F("Max pressure: "));
  Serial.println(MaxPressure);
}

void setBrightness(int brightness)
{
  LightBrightness = brightness;
  Serial.print(F("Brightness: "));
  Serial.println(brightness);
}

void setLightOnOff(bool isLightOn)
{
  LightOn = isLightOn;
  if (isLightOn)
    Serial.println(F("Fake light turned ON"));
  else
    Serial.println(F("Fake light turned OFF"));
}

void setMqttString(char *StringToSet)
{
  memset(&TestString[0], 0, sizeof(TestString));
  strcpy(TestString, StringToSet);
  Serial.print(F("Word of the day is: "));
  Serial.println(StringToSet);
}

void setFanSpeed(int FanSpeed)
{
  InternalFan = FanSpeed;
  if (FanSpeed == 2)
  {
    Serial.println(F("Fake Internal fan High"));
  }
  else if (FanSpeed == 1)
  {
    Serial.println(F("Fake Internal fan Low"));
  }
  else if (FanSpeed == 0)
  {
    Serial.println(F("Fake Internal fan Off"));
  }
}
