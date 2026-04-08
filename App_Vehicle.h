#ifndef APP_VEHICLE_H
#define APP_VEHICLE_H

#include "Ifx_Types.h"

typedef enum
{
    VEHICLE_STOP       = 0,
    VEHICLE_FORWARD    = 1,
    VEHICLE_REVERSE    = 2,
    VEHICLE_TURN_LEFT  = 3,
    VEHICLE_TURN_RIGHT = 4,
    VEHICLE_SPIN_LEFT  = 5,
    VEHICLE_SPIN_RIGHT = 6
} VehicleCommand;

extern volatile uint8 g_vehicleCmd;

void AppVehicle_Init(void);
void AppVehicle_Update(void);

#endif /* APP_VEHICLE_H */
