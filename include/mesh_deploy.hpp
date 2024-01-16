#include <Arduino.h>
#include <stdlib.h>
#include "DRV8825.h"
#include <memory>

namespace MDS{

    typedef enum MDS_State {
    NORMAL,  //not moving pos different than home
    HOMING, // mobing to home
    MOVING, //just nmoving
    HOMED, //at home posution, 
    LOAD_PRESENT, // device is loaded
    LOAD_N_PRESENT, //device is not loaded
    ERROR // stepper driver error
}MDS_state;

typedef enum deploy_speed {
    SLOW,
    MEDIUM,
    FAST
}deploy_speed;

typedef enum command {
    GO_TO,
    MOVE,
    ROTATE_TO,
    ROTATE,
    HOME,
    DEPLOY,
    LIFT,
    LOWER,
    STOP,
    CARGO_CHNG,

}command;


}


class MeshDeployController {
public:

MeshDeployController();
void begin(uint16_t steps,uint16_t microsteps, uint16_t dir_pin, uint16_t step_pin, uint16_t enable_pin,const uint16_t ENDSTOP_TOP, const uint16_t ENDSTOP_BOT);
void setPosLinear(int16_t position);
void setPosAngular(int32_t angular_pos);
void moveLinear(int16_t distance);
void moveAngular(int32_t angular_distance);
void home();
void stop(int32_t value);

void deploy();
static ARDUINO_ISR_ATTR void  endstop_isr(void* arg);
void lowerFork(MDS::deploy_speed);
void liftFork(MDS::deploy_speed);



MDS::MDS_State state;

 QueueHandle_t mds_command_queue;

 typedef struct endstop_isr_st{
    uint16_t ENDSTOP_PIN;
    MeshDeployController *mds;
  }endstop_isr_st_t;




typedef struct MDS_queue_message{
    MDS::command command;
    int32_t value;
}MDS_queue_message_t;

std::unique_ptr<DRV8825> driver;
int16_t pos_linear = 0; //mm

bool home_endstop_state;
bool fork_endstop_state;

 uint16_t ENDSTOP_TOP;
 uint16_t ENDSTOP_BOT;
private:


   endstop_isr_st_t endstop_l_bot;

    endstop_isr_st_t endstop_l_top;



const float deg_per_mm {360/0.8} ;
bool homed = false;
bool load_present;
bool deploy_f = false;


int8_t direction = 1;

 uint16_t MOTOR_STEPS ;
 uint16_t MICROSTEPS;


static void task(void* pvParameters);
void loop();

static const uint8_t mds_command_queue_len = 5;



int32_t pos_angular = 0; //degrees
int32_t target_pos_angular = 0;


};