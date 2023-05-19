#include <Arduino.h>
#include <ESP32Servo.h>
#include <map>
#include <stdlib.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <ESPRandom.h>

// UGV drawing for information on Mesh placement
/*
    @@@@@@/   @@@@@@@@@@@@@@@@@@@@@@&   *@@@@@@
 .@@@@@@@@@@@ @.       FRONT       @@ @@@@@@@@@@@,
 @@@@    /@@@/@.                   @@@@@@/    @@@@
 @@@%     @@@@@.                   @@@@@@     %@@@
 @@@%     @@@@@.                   @@@@@@     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.                   @@@@@#     %@@@
@@@@      @@@@@.        @@/        @@@@@#     %@@@
@@@@      @@@@@.      ,@( @@       @@@@@#     %@@@
@@@@      @@@@@.     *@    /@      @@@@@#     %@@@
@@@@      @@@@@.    @@&,   %@@/    @@@@@#     %@@@
 @@@%     @@@@@.      @#   @*      @@@@@@     %@@@
 @@@%     @@@@@.      @#   @*      @@@@@@     %@@@
 @@@%     @@@@@.      @#   @*      @@@@@@     %@@@
 @@@@@@@@@@@@,@.      ,,,,,,.      @@.@@@@@@@@@@@@
  @@@@@@@@@@* @.       BACK        @@ *@@@@@@@@@@
              @@@@@@@@@@@@@@@@@@@@@@@
               @@@@@           @@@@@
              @. L .@         @. R  @
               @@@@@           @@@@@

*/

// All pin numbers are allowed, but only pins 2,4,12-19,21-23,25-27,32-33 are recommended.
#define SERVO_L_PIN 13
#define SERVO_R_PIN 12

// max nad min pulse width in microseconds
#define SERVO_L_MIN 1400
#define SERVO_L_MAX 2500

#define SERVO_R_MIN 500
#define SERVO_R_MAX 2500

// angles in degrees for rack open/closed
#define SERVO_L_OPEN 1400
#define SERVO_L_CLOSED 2500

#define SERVO_R_OPEN 500
#define SERVO_R_CLOSED 2500

// #define BTSERIAL;

#ifdef BTSERIAL
HardwareSerial Remote = BTSerial;
#else
HardwareSerial Remote = Serial;
#endif

Servo servoLeft;
Servo servoRight;

std::string command;

std::map<std::string, void (*)()> commandToCallbackMap;

const char terminator = '\n';

Preferences flash;

const char *flash_L_Pos = "L_POS";
const char *flash_R_Pos = "R_POS";

String uuidS;

// Generally, you should use "unsigned long" for variables that hold time
// The value will quickly become too large for an int to store
unsigned long previousMillis = 0; // will store last time LED was updated

// constants won't change:
const long interval = 1000; // interval at which to blink (milliseconds)

void servoLSetCallback()
{
  std::string command;
  char terminator = 'm';
  command.assign((Remote.readStringUntil(terminator)).c_str());

  uint16_t value = std::stoi(command);
  Remote.print("Setting servo L to: ");
  Remote.println(command.c_str());
  servoLeft.write(value);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_L_Pos, value);
  flash.end();
}

void servoRSetCallback()
{
  std::string command;
  char terminator = 'm';
  command.assign((Remote.readStringUntil(terminator)).c_str());

  uint16_t value = std::stoi(command);
  Remote.print("Setting servo R to: ");
  Remote.println(command.c_str());
  servoRight.write(value);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_R_Pos, value);
  flash.end();
}

void servoLSetCallback(int value)
{

  Remote.print("Setting servo L to: ");
  Remote.println(value);
  servoLeft.write(value);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_L_Pos, value);
  flash.end();
}

void servoRSetCallback(int value)
{

  Remote.print("Setting servo R to: ");
  Remote.println(value);
  servoRight.write(value);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_R_Pos, value);
  flash.end();
}

void servoLOpenCallback()
{
  Remote.println("Opening servo L");
  servoLeft.write(SERVO_L_OPEN);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_L_Pos, SERVO_L_OPEN);
  flash.end();
}

void servoLCloseCallback()
{
  Remote.println("Closing servo L");
  servoLeft.write(SERVO_L_CLOSED);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_L_Pos, SERVO_L_CLOSED);
  flash.end();
}

void servoROpenCallback()
{
  Remote.println("Opening servo R");
  servoRight.write(SERVO_R_OPEN);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_R_Pos, SERVO_R_OPEN);
  flash.end();
}

void servoRCloseCallback()
{
  Remote.println("Closing servo R");
  servoRight.write(SERVO_R_CLOSED);
  flash.begin("ServosPos", false);
  flash.putUInt(flash_R_Pos, SERVO_R_CLOSED);
  flash.end();
}

void setup()
{
  // put your setup code here, to run once:

  flash.begin("UUID", false);

  uuidS = flash.getString("uuid", "");
  if (uuidS.equals(""))

  {
    uint8_t uuid_array[16];
    ESPRandom::uuid4(uuid_array);
    uuidS = ESPRandom::uuidToString(uuid_array);
    flash.putString("uuid", uuidS);
  }

  flash.end();

  Remote.begin(115200);
  Remote.print("UUID is:");
  Remote.println(uuidS);

  servoLeft.attach(SERVO_L_PIN, SERVO_L_MIN, SERVO_L_MAX);
  servoRight.attach(SERVO_R_PIN, SERVO_R_MIN, SERVO_R_MAX);

  flash.begin("ServosPos", true);
  uint32_t servoLPos, servoRPos;
  servoLPos = flash.getUInt(flash_L_Pos, SERVO_L_OPEN);
  servoRPos = flash.getUInt(flash_R_Pos, SERVO_R_OPEN);
  flash.end();
  servoLeft.write((int)servoLPos);
  servoRight.write((int)servoRPos);

  commandToCallbackMap["OL"] = servoLOpenCallback;
  commandToCallbackMap["CL"] = servoLCloseCallback;

  commandToCallbackMap["OR"] = servoROpenCallback;
  commandToCallbackMap["CR"] = servoRCloseCallback;

  commandToCallbackMap["SL"] = servoLSetCallback;
  commandToCallbackMap["SR"] = servoRSetCallback;
}

void loop()
{
  // put your main code here, to run repeatedly:

  // if (Remote.available())
  // {

  //   command.assign((Remote.readStringUntil(terminator)).c_str());
  //   Remote.print("Your command is: ");
  //   Remote.println(command.c_str());
  //   commandToCallbackMap[command]();
  // }

  // Stream& input;

  StaticJsonDocument<96> doc;

  DeserializationError error = deserializeJson(doc, Remote);

  if (error)
  {
    // Remote.print("deserializeJson() failed: ");
    // Remote.println(error.c_str());
   
  }
else{
  JsonObject obj = doc.as<JsonObject>();

  if (obj.containsKey("Open"))
  {
    bool Open_servoL = doc["Open"]["servoL"]; // false
    bool Open_servoR = doc["Open"]["servoR"]; // false

    if (Open_servoL)
      servoLOpenCallback();
    else
      servoLCloseCallback();

    if (Open_servoR)
      servoROpenCallback();
    else
      servoRCloseCallback();
  }
  else if (obj.containsKey("PWM"))
  {
    int PWM_servoL = doc["PWM"]["servoL"]; // 1234
    int PWM_servoR = doc["PWM"]["servoR"]; // 1234
    servoLSetCallback(PWM_servoL);
    servoRSetCallback(PWM_servoR);
  }
}
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval)
  {
    // save the last time you blinked the LED
    previousMillis = currentMillis;

    StaticJsonDocument<64> doc;

    doc["Heartbeat"] = uuidS;
    String hb;
    serializeJson(doc,hb);
    hb.concat("\r\n");
    Remote.print(hb);
  }
}