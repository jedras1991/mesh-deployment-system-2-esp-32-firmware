#include <Arduino.h>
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

#if CONFIG_FREERTOS_UNICORE
static const BaseType_t app_cpu = 0;
#else
static const BaseType_t app_cpu = 1;
#endif

// All pin numbers are allowed, but only pins 2,4,12-19,21-23,25-27,32-33 are recommended.
const uint16_t MOT_L_PIN_A1 {13};
const uint16_t MOT_L_PIN_A2 {12};

const uint16_t MOT_L_PIN_B1 {13};
const uint16_t MOT_L_PIN_B2 {12};

const uint16_t ENDSTOP_L_TOP {15};
const uint16_t ENDSTOP_L_BOT {16};

const uint16_t MOT_R_PIN_A1 {13};
const uint16_t MOT_R_PIN_A2 {12};

const uint16_t MOT_R_PIN_B1{13};
const uint16_t MOT_R_PIN_B2{12};

const uint16_t ENDSTOP_R_TOP{15};
const uint16_t ENDSTOP_R_BOT{16};

const uint16_t STEPS_PER_ROT{200};
const uint16_t SCREW_PITCH{1}       // mm
const uint16_t MOVEMENT_LENGTH{200} // mm

const uint16_t MOTOR_STEPS 200;
const uint16_t MICROSTEPS 16;

const uint16_t DIR 8;
const uint16_t STEP 9;
const uint16_t SLEEP 13 ;

// const uint16_t MODE0 10
// const uint16_t MODE1 11
// const uint16_t MODE2 12




// #define BTSERIAL;

#ifdef BTSERIAL
HardwareSerial Remote = BTSerial;
#else
HardwareSerial Remote = Serial;
#endif

std::string command;

std::map<std::string, void (*)()> commandToCallbackMap;


Preferences flash;


String uuidS;

void sendHeartBeat(void *parameter)
{
  Remote.print("Send running on core: ");
  Remote.print(xPortGetCoreID());
  Remote.print(" with priority: ");
  Remote.println(uxTaskPriorityGet(NULL));

  StaticJsonDocument<64> doc;
  while (1)
  {

    doc["Heartbeat"] = uuidS;
    String hb;
    serializeJson(doc, hb);
    hb.concat("\r\n");
    Remote.print(hb);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void receiveCommands(void *parameter)
{
  Remote.print("Receive running on core: ");
  Remote.print(xPortGetCoreID());
  Remote.print(" with priority: ");
  Remote.println(uxTaskPriorityGet(NULL));

  while ((1))
  {
    StaticJsonDocument<96> doc;

    DeserializationError error = deserializeJson(doc, Remote);
          Remote.println("TEST");

    if (error)
    {
      Remote.print("deserializeJson() failed: ");
      Remote.println(error.c_str());
    }
    else
    {
      JsonObject obj = doc.as<JsonObject>();

      if (obj.containsKey("Open"))
      {
        bool Open_servoL = doc["Open"]["servoL"]; // false
        bool Open_servoR = doc["Open"]["servoR"]; // false
        Remote.print("OpenL: ");
        Remote.println(Open_servoL);
          Remote.print("OpenR: ");
        Remote.println(Open_servoR);
        // if (Open_servoL)
        //   servoLOpenCallback();
        // else
        //   servoLCloseCallback();

        // if (Open_servoR)
        //   servoROpenCallback();
        // else
        //   servoRCloseCallback();
      }
      else if (obj.containsKey("PWM"))
      {
        // int PWM_servoL = doc["PWM"]["servoL"]; // 1234
        // int PWM_servoR = doc["PWM"]["servoR"]; // 1234
        // servoLSetCallback(PWM_servoL);
        // servoRSetCallback(PWM_servoR);
      }
    }
    
  }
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

  Remote.print("Setup and loop running on core: ");
  Remote.print(xPortGetCoreID());
  Remote.print(" with priority: ");
  Remote.println(uxTaskPriorityGet(NULL));

  xTaskCreatePinnedToCore(sendHeartBeat, "sendHeartbeat", 2048, NULL, 2, NULL, app_cpu);
  xTaskCreatePinnedToCore(receiveCommands, "receiveCommands", 2048, NULL, 1, NULL, app_cpu);
  vTaskDelete(NULL);
}

void loop()
{

}