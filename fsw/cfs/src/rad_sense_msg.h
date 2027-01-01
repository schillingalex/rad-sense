#ifndef RAD_SENSE_MSG_H
#define RAD_SENSE_MSG_H

#include "cfe.h"

/*
 * Telemetry Request Command Codes.
 */
#define RAD_SENSE_REQ_HK_TLM 0

/*
 * Generic "no arguments" command type definition.
 */
typedef struct
{
    // Every command requires a header used to identify it.
    CFE_MSG_CommandHeader_t CmdHeader;

} RAD_SENSE_NoArgs_cmd_t;
#define RAD_SENSE_NOARGS_CMD_LENGTH sizeof(RAD_SENSE_NoArgs_cmd_t)

/*
 * Rad-sense housekeeping type definition
 */
typedef struct
{
    CFE_MSG_TelemetryHeader_t TlmHeader;
    uint32                    HkRequestCount;

    // Accumulated dose recorded so far in mGy.
    double                    AccumulatedDose;

} __attribute__((packed)) RAD_SENSE_Hk_tlm_t;
#define RAD_SENSE_HK_TLM_LENGTH sizeof(RAD_SENSE_Hk_tlm_t)

#endif /* RAD_SENSE_MSG_H */
