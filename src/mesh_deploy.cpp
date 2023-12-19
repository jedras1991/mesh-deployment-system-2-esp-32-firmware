#include "mesh_deploy.hpp"

static const char *TAG = "MDS";


MeshDeployController::MeshDeployController(){

}

void MeshDeployController::begin(){

   BaseType_t rV = xTaskCreatePinnedToCore(task, "Mesh Deploy Controller", 1024 * 4, this, 1, NULL, ARDUINO_RUNNING_CORE);
    if (rV != pdPASS)
    {
        ESP_LOGE(TAG, "task not created");
    }
driver.reset(new DRV8825()));


}

 void MeshDeployController::task(void *pvParameters)
{

    MeshDeployController* controller = (MeshDeployController *)pvParameters;

    controller->loop();
}

void MeshDeployController::setPosLinear(uint16_t position){

}

void MeshDeployController::setPosAngular(uint16_t angular_pos){

}

void MeshDeployController::moveLinear(int distance){

}

void MeshDeployController::moveAngular(int distance){

}

void MeshDeployController::home(){

}

void MeshDeployController::deploy(MDS::deploy_speed){

}

void MeshDeployController::lowerFork(MDS::deploy_speed){

}

void MeshDeployController::liftFork(MDS::deploy_speed){

}

void MeshDeployController::loop()
{

    while (1)
    {
    }
}
