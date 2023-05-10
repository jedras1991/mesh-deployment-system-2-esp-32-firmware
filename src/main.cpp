#include <Arduino.h>
#include <ESP32Servo.h>
#include <map>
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
#define SERVO_L_PIN 12
#define SERVO_R_PIN 13

// max nad min pulse width in microseconds
#define SERVO_L_MIN 500
#define SERVO_L_MAX 2500

#define SERVO_R_MIN 500
#define SERVO_R_MAX 2500

// angles in degrees for rack open/closed
#define SERVO_L_OPEN 0
#define SERVO_L_CLOSED 180

#define SERVO_R_OPEN 180
#define SERVO_R_CLOSED 0

// #define BTSERIAL;

#ifdef BTSERIAL
HardwareSerial Remote = BTSerial;
#else
HardwareSerial Remote = Serial;
#endif

Servo servoLeft;
Servo servoRight;

void servoLOpenCallback()
{
  Remote.println("Opening servo L");
  servoLeft.write(SERVO_L_OPEN);
}

void servoLCloseCallback()
{
  Remote.println("Closing servo L");
  servoLeft.write(SERVO_L_CLOSED);
  ;
}

void servoROpenCallback()
{
  Remote.println("Opening servo R");
  servoRight.write(SERVO_R_OPEN);
}

void servoRCloseCallback()
{
  Remote.println("Closing servo R");
  servoRight.write(SERVO_R_CLOSED);
  ;
}

std::string command;

std::map<std::string, void (*)()> commandToCallbackMap;

const char terminator = '\n';

void setup()
{
  // put your setup code here, to run once:
  Remote.begin(115200);

  servoLeft.attach(SERVO_L_PIN, SERVO_L_MIN, SERVO_L_MAX);
  servoRight.attach(SERVO_R_PIN, SERVO_R_MIN, SERVO_R_MAX);

  servoLeft.write(SERVO_L_OPEN);
  servoRight.write(SERVO_R_OPEN);

  commandToCallbackMap["OL"] = servoLOpenCallback;
  commandToCallbackMap["CL"] = servoLCloseCallback;

  commandToCallbackMap["OR"] = servoROpenCallback;
  commandToCallbackMap["CR"] = servoRCloseCallback;
}

void loop()
{
  // put your main code here, to run repeatedly:

  if (Remote.available())
  {

    command.assign((Remote.readStringUntil(terminator)).c_str());
    Remote.print("Your command is: ");
    Remote.println(command.c_str());
    commandToCallbackMap[command]();
  }
}