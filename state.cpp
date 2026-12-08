#include "state.h"

volatile uint32_t cAllAdverts = 0;
uint32_t cRxAdverts = 0, cUniqFrags = 0, cDupFrags = 0;
uint32_t cRelayQueued = 0, cRelayDropped = 0, cTxStarted = 0;
uint32_t cMsgSent = 0, cMsgRecv = 0;
uint32_t cHttpReq = 0, cApiReq = 0, cAuthFail = 0;
uint32_t loopHz = 0;

uint32_t nodeId = 0;
uint16_t beaconSeq = 0;
uint32_t sketchSize = 0, sketchFree = 0;

portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;

QueueHandle_t rxQueue;
