#include "App_Vehicle.h"
#include "Drv_Pwm.h"
#include "Drv_Dio.h"

/* Adjustable via debugger Watch window */
volatile uint8   g_vehicleCmd   = VEHICLE_SPIN_RIGHT;  /* VehicleCommand */
volatile float32 g_vehicleSpeed = 50.0f;           /* Base speed [%] (0~100) */
volatile float32 g_spinSpeed    = 80.0f;           /* Spin speed [%] — higher to overcome weight */
volatile float32 g_turnRatio    = 0.6f;            /* Inner wheel ratio for turning (0~1) */

void AppVehicle_Init(void)
{
    g_vehicleCmd   = VEHICLE_SPIN_RIGHT;
    g_vehicleSpeed = 50.0f;
    g_spinSpeed    = 80.0f;
    g_turnRatio    = 0.6f;
}

void AppVehicle_Update(void)
{
    float32 speed = g_vehicleSpeed;
    float32 innerSpeed = speed * g_turnRatio;
    MotorDirection dirFL, dirFR, dirRL, dirRR;
    float32 dutyFL, dutyFR, dutyRL, dutyRR;

    switch ((VehicleCommand)g_vehicleCmd)
    {
    case VEHICLE_FORWARD:
        dirFL = MOTOR_FORWARD;  dirFR = MOTOR_FORWARD;
        dirRL = MOTOR_FORWARD;  dirRR = MOTOR_FORWARD;
        dutyFL = speed;  dutyFR = speed;
        dutyRL = speed;  dutyRR = speed;
        break;

    case VEHICLE_REVERSE:
        dirFL = MOTOR_REVERSE;  dirFR = MOTOR_REVERSE;
        dirRL = MOTOR_REVERSE;  dirRR = MOTOR_REVERSE;
        dutyFL = speed;  dutyFR = speed;
        dutyRL = speed;  dutyRR = speed;
        break;

    case VEHICLE_TURN_LEFT:
        dirFL = MOTOR_FORWARD;  dirFR = MOTOR_FORWARD;
        dirRL = MOTOR_FORWARD;  dirRR = MOTOR_FORWARD;
        dutyFL = innerSpeed;  dutyFR = speed;
        dutyRL = innerSpeed;  dutyRR = speed;
        break;

    case VEHICLE_TURN_RIGHT:
        dirFL = MOTOR_FORWARD;  dirFR = MOTOR_FORWARD;
        dirRL = MOTOR_FORWARD;  dirRR = MOTOR_FORWARD;
        dutyFL = speed;  dutyFR = innerSpeed;
        dutyRL = speed;  dutyRR = innerSpeed;
        break;

    case VEHICLE_SPIN_LEFT:
        dirFL = MOTOR_REVERSE;  dirFR = MOTOR_FORWARD;
        dirRL = MOTOR_REVERSE;  dirRR = MOTOR_FORWARD;
        dutyFL = g_spinSpeed;  dutyFR = g_spinSpeed;
        dutyRL = g_spinSpeed;  dutyRR = g_spinSpeed;
        break;

    case VEHICLE_SPIN_RIGHT:
        dirFL = MOTOR_FORWARD;  dirFR = MOTOR_REVERSE;
        dirRL = MOTOR_FORWARD;  dirRR = MOTOR_REVERSE;
        dutyFL = g_spinSpeed;  dutyFR = g_spinSpeed;
        dutyRL = g_spinSpeed;  dutyRR = g_spinSpeed;
        break;

    default: /* VEHICLE_STOP */
        dirFL = MOTOR_STOP;  dirFR = MOTOR_STOP;
        dirRL = MOTOR_STOP;  dirRR = MOTOR_STOP;
        dutyFL = 0.0f;  dutyFR = 0.0f;
        dutyRL = 0.0f;  dutyRR = 0.0f;
        break;
    }

    /* Apply PWM duty */
    DrvPwm_SetDutyFL(dutyFL);
    DrvPwm_SetDutyFR(dutyFR);
    DrvPwm_SetDutyRL(dutyRL);
    DrvPwm_SetDutyRR(dutyRR);

    /* Apply motor direction */
    DrvDio_SetMotorFL(dirFL);
    DrvDio_SetMotorFR(dirFR);
    DrvDio_SetMotorRL(dirRL);
    DrvDio_SetMotorRR(dirRR);
}
