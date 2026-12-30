#ifndef RAD_SENSE_APP_H
#define RAD_SENSE_APP_H

#include "cfe.h"
#include "rad_sense_events.h"
#include "rad_sense_msg.h"
#include "rad_sense_msgids.h"

#define RAD_SENSE_MAJOR_VERSION 1
#define RAD_SENSE_MINOR_VERSION 0
#define RAD_SENSE_REVISION      0
#define RAD_SENSE_MISSION_REV   0

/*
 * Custom syslog write macro prepending the RAD_SENSE prefix for convenience.
 */
#define RAD_SENSE_SYSLOG(...) CFE_ES_WriteToSysLog("RAD_SENSE: " __VA_ARGS__)

typedef struct
{
    // App run status for controlling the application state.
    uint32 RunStatus;

    // Pipe ID to use for housekeeping commands.
    CFE_SB_PipeId_t HkPipe;
    // Message buffer for the housekeeping message from the software bus.
    CFE_SB_Buffer_t *HkBuffer;

    // Housekeeping telemetry packet.
    RAD_SENSE_Hk_tlm_t HkTelemetryPkt;

} RAD_SENSE_AppData_t;

void RAD_SENSE_AppMain(void);
int32 RAD_SENSE_AppInit(void);
void RAD_SENSE_ProcessHkPacket(void);

#endif /* RAD_SENSE_APP_H */
