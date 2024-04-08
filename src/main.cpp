#include <Arduino.h>
#include <map>
#include <stdlib.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <ESPRandom.h>
#include "mesh_deploy.hpp"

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

static const char *TAG = "Main";

// All pin numbers are allowed, but only pins 2,4,12-19,21-23,25-27,32-33 are recommended.

const uint16_t ENDSTOP_L_TOP{15};
const uint16_t ENDSTOP_L_BOT{2};

const uint16_t ENDSTOP_R_TOP{12};
const uint16_t ENDSTOP_R_BOT{13};

const uint16_t STEPS_PER_ROT{200};
const float SCREW_PITCH{0.8};        // mm
const uint16_t MOVEMENT_LENGTH{120}; // mm

const uint16_t MOTOR_STEPS{200};
const uint16_t MICROSTEPS{1};

const uint16_t DIR{32};
const uint16_t STEP{33};
const uint16_t ENABLE{25};

const uint16_t DIR_R{26};
const uint16_t STEP_R{27};
const uint16_t ENABLE_R{14};


// #define BTSERIAL;

#ifdef BTSERIAL
HardwareSerial Remote = BTSerial;
#else
HardwareSerial Remote = Serial;
#endif

std::string command;

std::map<std::string, void (*)()> commandToCallbackMap;

Preferences flash;
MeshDeployController mdsL;
MeshDeployController mdsR;



String uuidS;

void sendHeartBeat(void *parameter)
{
  Remote.print("Send running on core: ");
  Remote.print(xPortGetCoreID());
  Remote.print(" with priority: ");
  Remote.println(uxTaskPriorityGet(NULL));

  StaticJsonDocument<192> doc;
  while (1)
  {
    doc["Heartbeat"]["device"] = "Mesh Deploy System";
    doc["Heartbeat"]["uuid"] = uuidS;

    doc["Heartbeat"]["stateL"] = mdsL.state;
    doc["Heartbeat"]["posL"] = mdsL.pos_linear;
    doc["Heartbeat"]["stateR"] = mdsR.state;
    doc["Heartbeat"]["posR"] = mdsR.pos_linear;


    String hb;
    serializeJson(doc, hb);
    hb.concat("\r\n");
    Remote.print(hb);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

void receiveCommands(void *parameter)
{
  ESP_LOGI(TAG, "Receive running on core: %i with priority: %i", xPortGetCoreID(), uxTaskPriorityGet(NULL));

  while ((1))
  {
    StaticJsonDocument<96> doc;

    DeserializationError error = deserializeJson(doc, Remote);
    // Remote.println("TEST");
    ESP_LOGE(TAG, "test_esp_log");

    if (error)
    {
      ESP_LOGE(TAG, "deserializeJson() failed: %s", error.c_str());
    }
    else
    {
      String resp;
      JsonObject obj = doc.as<JsonObject>();
      const char* sidet = "";
      
          JsonObject::iterator it  = obj.begin();
         JsonObject obj2 = it->value();
          
      if (obj2.containsKey("Side"))
          sidet = obj2["Side"];

      ESP_LOGE(TAG, "Side: %s", sidet);

      std::string side  = std::string(sidet);      



      if (obj.containsKey("SetPos"))
      {
        int pos = doc["SetPos"]["Val"];
      
        ESP_LOGI(TAG, "Received SetPos command with value: %i", pos);
        MeshDeployController::MDS_queue_message_t mess = {
            .command = MDS::command::GO_TO,
            .value = pos};

        if(side == "L")
          xQueueSend(mdsL.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
      else if(side == "R")
          xQueueSend(mdsR.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
      ;
      resp = "Setting Pos";
      }
      else if (obj.containsKey("Move"))
      {
         int val = doc["Move"]["Val"];
        ESP_LOGI(TAG, "Received Move command with value: %i", val);
        MeshDeployController::MDS_queue_message_t mess = {
            .command = MDS::command::MOVE,
            .value = val};
        if(side == "L")

        xQueueSend(mdsL.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
              else if(side == "R")
          xQueueSend(mdsR.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
          ;
      resp = "Moving";

      }
       else if (obj.containsKey("Home"))
      {
        ESP_LOGI(TAG, "Received Home command");
        MeshDeployController::MDS_queue_message_t mess = {
            .command = MDS::command::HOME,
            };
        if(side == "L")

        xQueueSend(mdsL.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
              else if(side == "R")
          xQueueSend(mdsR.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
          ;
      resp = "Homing";

      }
       else if (obj.containsKey("Deploy"))
      {
         
        ESP_LOGI(TAG, "Received Deploy command");
        MeshDeployController::MDS_queue_message_t mess = {
            .command = MDS::command::DEPLOY,
            };
        if(side == "L")

        xQueueSend(mdsL.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
              else if(side == "R")
          xQueueSend(mdsR.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
          ;
      resp = "Deploying";

      }
       else if (obj.containsKey("Stop"))
      {
        ESP_LOGI(TAG, "Received Stop command");
        MeshDeployController::MDS_queue_message_t mess = {
            .command = MDS::command::STOP,
            .value = 0};
        if(side == "L")

        xQueueSend(mdsL.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
              else if(side == "R")
          xQueueSend(mdsR.mds_command_queue, &mess, 1000 / portTICK_PERIOD_MS);
          ;
      resp = "Stopping";

      }
    resp.concat(side.c_str());
    
    resp.concat("\r\n");

    Remote.print(resp);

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
  // ESP_LOGD(TAG,"ENDSTOP_L_BOT_PIN: %i | ENDSTOP_L_TOP_PIN: %i",endstop_l_bot.ENDSTOP_PIN, endstop_l_top.ENDSTOP_PIN);

  mdsL.begin(MOTOR_STEPS, MICROSTEPS, DIR, STEP, ENABLE, ENDSTOP_L_TOP, ENDSTOP_L_BOT);
  mdsR.begin(MOTOR_STEPS, MICROSTEPS, DIR_R, STEP_R, ENABLE_R, ENDSTOP_R_TOP, ENDSTOP_R_BOT);



  xTaskCreatePinnedToCore(sendHeartBeat, "sendHeartbeat", 2048, NULL, 2, NULL, app_cpu);
  xTaskCreatePinnedToCore(receiveCommands, "receiveCommands", 2048, NULL, 1, NULL, app_cpu);
  // vTaskDelete(NULL);
}

void loop()
{
  ESP_LOGI(TAG, "Free heap memory [Bytes]: %i", xPortGetFreeHeapSize());
  // ESP_LOGI(TAG,"GPIO 15 state: %i | GPIO 02 state: %i",digitalRead(15),digitalRead(2));

  // ESP_LOGI(TAG, "Position: %i", mds.pos_linear);
  // ESP_LOGI(TAG, "State: %i", mds.state);

  vTaskDelay(1000 / portTICK_PERIOD_MS);
  //   MeshDeployController::MDS_queue_message_t mds_queue_mess =
  //   {.command = MDS::command::LOWER,
  //     .value = 37};
  //   xQueueSend(mds.mds_command_queue,&mds_queue_mess,1000/portTICK_PERIOD_MS);

  // vTaskDelay(500/portTICK_PERIOD_MS);
}