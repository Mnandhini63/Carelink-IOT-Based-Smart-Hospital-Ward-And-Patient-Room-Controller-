#include "thingProperties.h"

String rxLine;
bool synced = false;
unsigned long lastBeat = 0;

void sendR(int n, bool on)
{
  if(n==1)
    Serial.print("B");
  else if(n==2)
    Serial.print("F");
  else if(n==3)
    Serial.print("N");
   else if(n==4)
    Serial.print("R");
  else
     return;
  Serial.println(on?"1":"0");
}

void sendNet()
{
  Serial.print(ArduinoCloud.connected() ? "NET=1\n" : "NET=0\n");
}

void sendAll()
{
  sendR(1, bedLight);
  sendR(2, fan);
  sendR(3, nightLamp);
  sendR(4, nurseCall);
}

void onCloudConnect() { sendNet(); }
void onCloudDisconnect() { sendNet(); }
void onCloudSync() { synced = true; sendAll(); sendNet(); }

void handleLine(const String &s)
{
  if (s == "HELLO")
  {
    sendNet();
    if (synced) sendAll();
    return;
  }
  if (s.length() == 6 && s.startsWith("S="))
  {
    bedLight = (s[2] == '1');
    fan = (s[3] == '1');
    nightLamp = (s[4] == '1');
    nurseCall = (s[5] == '1');
  }
}

void setup()
{
  Serial.begin(9600);
  delay(1500);
  setDebugMessageLevel(DBG_NONE);
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  ArduinoCloud.addCallback(ArduinoIoTCloudEvent::CONNECT, onCloudConnect);
  ArduinoCloud.addCallback(ArduinoIoTCloudEvent::SYNC, onCloudSync);
  ArduinoCloud.addCallback(ArduinoIoTCloudEvent::DISCONNECT, onCloudDisconnect);
}

void loop()
{
  ArduinoCloud.update();
  while (Serial.available())
  {
    char c = Serial.read();
    if (c == '\n') { handleLine(rxLine); rxLine = ""; }
    else if (c != '\r' && rxLine.length() < 20) rxLine += c;
  }
  if (millis() - lastBeat > 10000)
  {
    lastBeat = millis();
    sendNet();
  }
}

void onBedLightChange() { sendR(1, bedLight); }
void onFanChange() { sendR(2, fan); }
void onNightLampChange() { sendR(3, nightLamp); }
void onNurseCallChange() { sendR(4, nurseCall); }
