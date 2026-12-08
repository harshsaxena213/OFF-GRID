#pragma once

#include "config.h"

extern volatile uint32_t cAllAdverts;
extern uint32_t cRxAdverts, cUniqFrags, cDupFrags;
extern uint32_t cRelayQueued, cRelayDropped, cTxStarted;
extern uint32_t cMsgSent, cMsgRecv;
extern uint32_t cHttpReq, cApiReq, cAuthFail;
extern uint32_t loopHz;

extern uint32_t nodeId;
extern uint16_t beaconSeq;
extern uint32_t sketchSize, sketchFree;

extern portMUX_TYPE dataMux;
extern QueueHandle_t rxQueue;
