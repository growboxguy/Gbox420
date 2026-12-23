//GrowBoxGuy - https://growboxguy.github.io/Gbox420/
//Sketch for testing: Reporting to Google Sheets using ESP-Link REST API
//Historical ESP-link test; this integration is no longer used by the current project.
//The old setup is retained at https://growboxguy.github.io/Gbox420/esp-link/logging.html
//Update the PushingBoxLogRelayID constant before uploading!

//Libraries
#include "ELClientRest.h" // ESP-link - REST API

//Global constants
const char PushingBoxLogRelayID[] = "YOUR_PUSHINGBOX_DEVICE_ID"; //UPDATE THIS to your PushingBox logging scenario`s DeviceID

//Global variables - fake data to report
char WebMessage[512]; //buffer for GoogleSheets report

// Component initialization
ELClient ESPLink(&Serial3);     //ESP-link. Both SLIP and debug messages are sent to ESP over Serial3
ELClientRest RestAPI(&ESPLink); // ESP-link REST API

void setup()
{
  // put your setup code here, to run once:
  Serial.begin(115200);             //2560mega console output
  Serial3.begin(115200);            //WiFi console output
  ESPLink.resetCb = ResetWebServer; //Callback subscription: When WiFi is reset, restart the webServer
  ResetWebServer();
}

void loop()
{ // put your main code here, to run repeatedly:
  reportToGoogleSheets();
  delay(60000);
}

void ResetWebServer(void)
{
  Serial.println(F("Sketch for testing: Reporting to Google Sheets using ESP-Link REST API"));
  Serial.println();
  Serial.println(F("WebServer (re)starting"));
  while (!ESPLink.Sync())
  {
    Serial.print(F("."));
    Serial3.print(F("."));
    delay(500);
  };
  RestAPI.begin("api.pushingbox.com"); //Connect to the PushingBox API
  Serial.println(F("WebServer started"));
}

void reportToGoogleSheets()
{
  Serial.println(F("Reporting to Google Sheets"));
  memset(&WebMessage[0], 0, sizeof(WebMessage)); //clear variable
  strcat(WebMessage, "/pushingbox?devid=");
  strcat(WebMessage, PushingBoxLogRelayID);
  strcat_P(WebMessage, (PGM_P)F("&BoxData="));
  strcat_P(WebMessage, (PGM_P)F("{\"Log\":{\"IFan\":{\"S\":\"1\"},\"EFan\":{\"S\":\"1\"},\"Lt1\":{\"S\":\"1\",\"B\":\"15\",\"T\":\"1\",\"On\":\"04:20\",\"Of\":\"16:20\"}}}"));
  Serial.println(WebMessage);
  RestAPI.get(WebMessage);
}

//URL called by the script: http://api.pushingbox.com/pushingbox?devid=YOUR_PUSHINGBOX_DEVICE_ID&BoxData={"Log":{"IFan":{"S":"1"},"EFan":{"S":"2"},"Lt1":{"S":"1","B":"42","T":"1","On":"04:20","Of":"16:20"}}}
