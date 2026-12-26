#ifndef RAD_SENSE_MSG_H
#define RAD_SENSE_MSG_H

#include "cfe.h"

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
#define RAD_SENSE_HK_TLM_LNGTH sizeof(RAD_SENSE_Hk_tlm_t)

#endif /* RAD_SENSE_MSG_H */
