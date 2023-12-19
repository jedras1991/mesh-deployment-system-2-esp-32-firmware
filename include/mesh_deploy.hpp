#include "Arduino.h"
#include <stdlib.h>
#include "DRV8825.h"
#include <memory>

namespace MDS{

    typedef enum MDS_State {
    NORMAL,  //not moving pos different than home
    HOMING, // mobing to home
    ROTATING, //just nmoving
    HOMED, //at home posution, 
    GROUND_HIT, // fork_endstop_hiy
    ERROR // stepper driver error
}MDS_state;

typedef enum deploy_speed {
    SLOW,
    MEDIUM,
    FAST
}deploy_speed;

}


class MeshDeployController {
public:

MeshDeployController();
void begin();
void setPosLinear(uint16_t position);
void setPosAngular(uint16_t angular_pos);
void moveLinear(int distance);
void moveAngular(int angular_distance);
void home();
void deploy(MDS::deploy_speed);

void lowerFork(MDS::deploy_speed);
void liftFork(MDS::deploy_speed);

uint16_t pos_linear; //mm
uint16_t pos_angular; //degrees
bool home_endstop_state;
bool fork_endstop_state;

MDS::MDS_State state;


private:

std::unique_ptr<DRV8825> driver;
static void task(void* pvParameters);
void loop();


};