#include "rad_sense_app.h"

/*
 * Global data structure.
 */
RAD_SENSE_AppData_t RAD_SENSE_AppData;

/*
 * Application entry point and main process loop.
 */
void RAD_SENSE_AppMain(void)
{
    int32 status = CFE_SUCCESS;

    /*
     * App initialization.
     */
    status = RAD_SENSE_AppInit();
    if (status != CFE_SUCCESS)
    {
        RAD_SENSE_AppData.RunStatus = CFE_ES_RunStatus_APP_ERROR;
    }

    /*
     * Run loop.
     */
    while (CFE_ES_RunLoop(&RAD_SENSE_AppData.RunStatus))
    {
        /*
         * Pend on the arrival of the next software bus message.
         */
        status = CFE_SB_ReceiveBuffer(&RAD_SENSE_AppData.HkBuffer, RAD_SENSE_AppData.HkPipe, CFE_SB_PEND_FOREVER);

        /*
         * If the CFE_SB_ReceiveBuffer was successful, continue to process the command packet.
         * If not, exit the application in error.
         */
        if (status == CFE_SUCCESS)
        {
            RAD_SENSE_ProcessHkPacket();
        }
        else
        {
            CFE_EVS_SendEvent(RAD_SENSE_PIPE_ERR_EID, CFE_EVS_EventType_ERROR,
                              "RAD_SENSE: software bus pipe read error = 0x%08X", (unsigned int)status);
            RAD_SENSE_AppData.RunStatus = CFE_ES_RunStatus_APP_ERROR;
        }
    }

    /*
     * Exit the application through cFE.
     */
    CFE_ES_ExitApp(RAD_SENSE_AppData.RunStatus);
}

int32 RAD_SENSE_AppInit(void)
{
    int32 status = CFE_SUCCESS;

    RAD_SENSE_AppData.RunStatus = CFE_ES_RunStatus_APP_RUN;

    /*
     * Register events without filter.
     */
    status = CFE_EVS_Register(NULL, 0, CFE_EVS_EventFilter_BINARY);
    if (status != CFE_SUCCESS)
    {
        RAD_SENSE_SYSLOG("Error registering for event services: 0x%08X\n", (unsigned int)status);
        return status;
    }

    /*
     * Create the software bus pipe for housekeeping commands.
     */
    status = CFE_SB_CreatePipe(&RAD_SENSE_AppData.HkPipe, 8, "RAD_SENSE_HK_PIPE");
    if (status != CFE_SUCCESS)
    {
        CFE_EVS_SendEvent(RAD_SENSE_PIPE_ERR_EID, CFE_EVS_EventType_ERROR,
                          "Error creating SB pipe, RC=0x%08X", (unsigned int)status);
        return status;
    }

    /*
     * Subscribe to housekeeping message requests.
     */
    status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(RAD_SENSE_REQ_HK_MID), RAD_SENSE_AppData.HkPipe);
    if (status != CFE_SUCCESS)
    {
        CFE_EVS_SendEvent(RAD_SENSE_SUB_HK_ERR_EID, CFE_EVS_EventType_ERROR,
                          "Error Subscribing to HK Request, MID=0x%04X, RC=0x%08X",
                          RAD_SENSE_REQ_HK_MID, (unsigned int)status);
        return status;
    }

    /*
     * Initialize housekeeping packet and reset its values.
     */
    CFE_MSG_Init(CFE_MSG_PTR(RAD_SENSE_AppData.HkTelemetryPkt.TlmHeader),
                 CFE_SB_ValueToMsgId(RAD_SENSE_HK_TLM_MID),
                 RAD_SENSE_HK_TLM_LENGTH);
    RAD_SENSE_AppData.HkTelemetryPkt.HkRequestCount = 0;
    RAD_SENSE_AppData.HkTelemetryPkt.AccumulatedDose = 0;

    /*
     * Send an information event that the app has initialized.
     */
    status = CFE_EVS_SendEvent(
        RAD_SENSE_STARTUP_INF_EID, CFE_EVS_EventType_INFORMATION,
        "RAD_SENSE initialized. Version %d.%d.%d.%d", RAD_SENSE_MAJOR_VERSION,
        RAD_SENSE_MINOR_VERSION, RAD_SENSE_REVISION, RAD_SENSE_MISSION_REV
    );
    if (status != CFE_SUCCESS)
    {
        RAD_SENSE_SYSLOG("Error sending initialization event: 0x%08X\n", (unsigned int)status);
        return status;
    }

    return status;
}

/*
 * Process packets received on the housekeeping pipe.
 */
void RAD_SENSE_ProcessHkPacket(void)
{
    CFE_SB_MsgId_t MsgId = CFE_SB_INVALID_MSG_ID;
    CFE_MSG_GetMsgId(&RAD_SENSE_AppData.HkBuffer->Msg, &MsgId);

    if (CFE_SB_MsgIdToValue(MsgId) == RAD_SENSE_REQ_HK_MID)
    {
        // Confirm the message size is equal to a no-arguments command.
        CFE_MSG_Size_t MsgSize = 0;
        CFE_MSG_GetSize(&RAD_SENSE_AppData.HkBuffer->Msg, &MsgSize);
        if (MsgSize != RAD_SENSE_NOARGS_CMD_LENGTH)
        {
            CFE_EVS_SendEvent(RAD_SENSE_MSGSIZE_ERR_EID, CFE_EVS_EventType_ERROR,
                              "RAD_SENSE: HK message size mismatch: expected = %zu, observed = %zu",
                              RAD_SENSE_NOARGS_CMD_LENGTH, MsgSize);
            return;
        }

        // Confirm the function code is the only one we defined.
        CFE_MSG_FcnCode_t FcnCode = 0;
        CFE_MSG_GetFcnCode(&RAD_SENSE_AppData.HkBuffer->Msg, &FcnCode);
        if (FcnCode != RAD_SENSE_REQ_HK_TLM)
        {
            CFE_EVS_SendEvent(RAD_SENSE_FCNCODE_ERR_EID, CFE_EVS_EventType_ERROR,
                              "RAD_SENSE: HK message FcnCode mismatch: expected = %u, observed = %u",
                              (unsigned int)RAD_SENSE_REQ_HK_TLM, (unsigned int)FcnCode);
            return;
        }

        RAD_SENSE_AppData.HkTelemetryPkt.HkRequestCount += 1;

        // Timestamp and publish housekeeping packet.
        CFE_SB_TimeStampMsg((CFE_MSG_Message_t *)&RAD_SENSE_AppData.HkTelemetryPkt);
        CFE_SB_TransmitMsg((CFE_MSG_Message_t *)&RAD_SENSE_AppData.HkTelemetryPkt, true);
    }
    return;
}
