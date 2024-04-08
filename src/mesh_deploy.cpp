#include "mesh_deploy.hpp"

static const char *TAG = "MDS";

MeshDeployController::MeshDeployController()
{
    ESP_LOGD(TAG, "MDS object created");
}

void MeshDeployController::begin(uint16_t steps, uint16_t microsteps, uint16_t dir_pin, uint16_t step_pin, uint16_t enable_pin, uint16_t ENDSTOP_TOP, uint16_t ENDSTOP_BOT)
{
    this->ENDSTOP_BOT = ENDSTOP_BOT;
    this->ENDSTOP_TOP = ENDSTOP_TOP;

    endstop_l_bot.ENDSTOP_PIN = this->ENDSTOP_BOT,
    endstop_l_bot.mds = this;

    endstop_l_top.ENDSTOP_PIN = this->ENDSTOP_TOP,
    endstop_l_top.mds = this;

    pinMode(ENDSTOP_BOT, INPUT_PULLUP);
    attachInterruptArg(ENDSTOP_BOT, endstop_isr, &endstop_l_bot, CHANGE);

    pinMode(ENDSTOP_TOP, INPUT_PULLUP);
    attachInterruptArg(ENDSTOP_TOP, endstop_isr, &endstop_l_top, CHANGE);

    MOTOR_STEPS = steps;
    MICROSTEPS = microsteps;
    driver.reset(new DRV8825(steps, dir_pin, step_pin, enable_pin));

    mds_command_queue = xQueueCreate(mds_command_queue_len, sizeof(MDS_queue_message_t));

    BaseType_t rV = xTaskCreatePinnedToCore(task, "Mesh Deploy Controller", 1024 * 4, this, 1, NULL, ARDUINO_RUNNING_CORE);
    if (rV != pdPASS)
    {
        ESP_LOGD(TAG, "Task not created");
    }
    ESP_LOGD(TAG, "Task created");
}

void MeshDeployController::task(void *pvParameters)
{

    MeshDeployController *controller = (MeshDeployController *)pvParameters;

    controller->loop();
}

void MeshDeployController::setPosLinear(int16_t position)
{

    setPosAngular(position * deg_per_mm);
}

void MeshDeployController::setPosAngular(int32_t angular_pos)
{

    int32_t distance_tt = angular_pos - pos_angular;
    if (distance_tt > 0 and homed == false)
        return;
    target_pos_angular = angular_pos;
    moveAngular(distance_tt);
}

void MeshDeployController::moveLinear(int16_t distance)
{

    moveAngular(distance * deg_per_mm);
}

void MeshDeployController::moveAngular(int32_t distance)
{

    if (distance < 0 && digitalRead(ENDSTOP_TOP) == LOW)
        return;
    //   ESP_LOGI(TAG,"distance command for start rotate: %i", distance);

    if (distance > 0)
        direction = 1;
    else if (distance < 0)
        direction = -1;

    if (target_pos_angular == pos_angular)
        target_pos_angular += distance;
    if (state != MDS::MDS_State::HOMING)
        state = MDS::MDS_State::MOVING;
    
    driver->enable();
    driver->startRotate(distance);
}

void MeshDeployController::home()
{   
    if (digitalRead(ENDSTOP_TOP) == LOW)
       { state = MDS::MDS_State::HOMED;
        homed = true;
        pos_angular=0;
    pos_linear = pos_angular / deg_per_mm;
    target_pos_angular = pos_angular;

       }
    else
    {

    state = MDS::MDS_State::HOMING;
    moveLinear(-130);
    }
}

void MeshDeployController::deploy()
{
    load_present = !digitalRead(ENDSTOP_BOT);
    if (homed && load_present)
    {
        deploy_f = true;
        setPosLinear(110);
    }
}

void MeshDeployController::lowerFork(MDS::deploy_speed)
{
    if (homed)
        setPosLinear(110);
}

void MeshDeployController::liftFork(MDS::deploy_speed)
{
    if (homed)
        setPosLinear(10);
}

void MeshDeployController::stop(int32_t value)
{

    long steps_rem = driver->stop();
    driver->disable();

    if (value)
    {
        pos_angular = 0;
        state = MDS::MDS_State::HOMED;
        homed = true;
    }
    else
        pos_angular += (target_pos_angular - pos_angular) - direction * (steps_rem * 360 / MOTOR_STEPS / MICROSTEPS);

    pos_linear = pos_angular / deg_per_mm;
    target_pos_angular = pos_angular;
}

ARDUINO_ISR_ATTR void MeshDeployController::endstop_isr(void *arg)
{
    MeshDeployController::endstop_isr_st_t *endstop_st = static_cast<MeshDeployController::endstop_isr_st_t *>(arg);

    //   ESP_LOGD(TAG,"Interrupt caused by pin: %i", endstop_st->ENDSTOP_PIN);
    

    if (endstop_st->ENDSTOP_PIN == endstop_st->mds->ENDSTOP_TOP && digitalRead(endstop_st->mds->ENDSTOP_TOP) == LOW) // if home endstop hit stop the motor
    {
        MeshDeployController::MDS_queue_message_t mess = {
            .command = MDS::command::STOP,
            .value = 1};
        xQueueSendToFrontFromISR(endstop_st->mds->mds_command_queue, &mess, NULL);
    }

    if (endstop_st->ENDSTOP_PIN == endstop_st->mds->ENDSTOP_BOT) // if fork endstop activates
    {
        MeshDeployController::MDS_queue_message_t mess =
            {
                .command = MDS::command::CARGO_CHNG};

        mess.value = digitalRead(endstop_st->mds->ENDSTOP_BOT);

        xQueueSendFromISR(endstop_st->mds->mds_command_queue, &mess, NULL);
        if (endstop_st->mds->deploy_f && mess.value == HIGH)
        {
            mess.command = MDS::command::STOP;
            mess.value = 0;
            endstop_st->mds->deploy_f = false;
            xQueueSendToFrontFromISR(endstop_st->mds->mds_command_queue, &mess, NULL);

            mess.command = MDS::command::MOVE;
            mess.value = 4;
            xQueueSendFromISR(endstop_st->mds->mds_command_queue, &mess, NULL);

            
        }
    }
}

void MeshDeployController::loop()
{
    ESP_LOGD(TAG, "MDS loop task running with priority: %i", uxTaskPriorityGet(NULL));

    vTaskDelay(100);

    driver->begin(MOTOR_STEPS, MICROSTEPS);
    driver->setEnableActiveState(LOW);
    driver->setSpeedProfile(driver->LINEAR_SPEED, 250, 250);

    driver->enable();
    vTaskDelay(100);
    driver->disable();

   // moveLinear(-100);
    // driver->startRotate(-100*360/0.8);
    // bool state = 0;

    // TU WSTAW NEXT ACTION DEBILU
    while (1)
    { // {
        long is = driver->nextAction();
        pos_angular += (target_pos_angular - pos_angular) - direction * (driver->getStepsRemaining() * 360 / MOTOR_STEPS / MICROSTEPS);
        pos_linear = pos_angular / deg_per_mm;

        if (state == MDS::MDS_State::MOVING)
        {
            if (is == 0 && pos_linear != 0)
                {state = MDS::MDS_State::NORMAL;
                driver->disable();
                }
            else if (is == 0 && pos_linear == 0)
         {       state = MDS::MDS_State::HOMED;
                driver->disable();
        }
        }

        // if(is==0)
        // {

        // driver->startRotate((state?45:-45)*360/0.8);
        // state = !state;
        // }

        MDS_queue_message_t mds_queue_mess;
        if (xQueueReceive(mds_command_queue, &mds_queue_mess, 0) == pdTRUE)
        {
            ESP_LOGI(TAG, "Command received: %i, value received: %i", mds_queue_mess.command, mds_queue_mess.value);

            switch (mds_queue_mess.command)
            {
            case MDS::command::GO_TO:
                setPosLinear(mds_queue_mess.value);
                break;
            case MDS::command::MOVE:
                moveLinear(mds_queue_mess.value);
                break;
            case MDS::command::ROTATE_TO:
                setPosAngular(mds_queue_mess.value);
                break;
            case MDS::command::ROTATE:
                moveAngular(mds_queue_mess.value);
                break;
            case MDS::command::HOME:
                home();
                break;
            case MDS::command::DEPLOY:
                deploy();
                break;
            case MDS::command::LIFT:
                liftFork(MDS::deploy_speed::MEDIUM);
                break;
            case MDS::command::LOWER:
                lowerFork(MDS::deploy_speed::MEDIUM);
                break;
            case MDS::command::STOP:
                stop(mds_queue_mess.value);
                break;
            case MDS::command::CARGO_CHNG:
                if (mds_queue_mess.value)
                    {state = MDS::MDS_State::LOAD_N_PRESENT;
                load_present = false;
                    }
                else
                   { state = MDS::MDS_State::LOAD_PRESENT;
                load_present = true;
            }
            default:
                break;
            }
        }
    }
}
