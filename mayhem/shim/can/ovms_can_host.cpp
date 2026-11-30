/* Host definitions for the firmware objects the CAN format parsers link against. None of this
 * replaces parser code: the module has no CAN buses (GetBus/FindDeviceByName return NULL, so
 * parsed frames carry no origin and are dropped), and command registration is a no-op.
 * HexByte/GetCanLogTypeName are only used by the output encoders (canformat::get), which the
 * harness does not call, so reaching them traps instead of running a stand-in. */
#include "canformat.h"
#include "can.h"
#include "pcp.h"

// MyCan / MyPcpApp: storage only (their constructors start firmware tasks and drivers).
alignas(can) unsigned char ovms_host_mycan[sizeof(can)] asm("MyCan");
alignas(pcpapp) unsigned char ovms_host_mypcpapp[sizeof(pcpapp)] asm("MyPcpApp");

canbus* can::GetBus(int) { return NULL; }
void can::IncomingFrame(CAN_frame_t*) {}
pcp* pcpapp::FindDeviceByName(const char*) { return NULL; }

OvmsCommand* OvmsCommand::RegisterCommand(const char*, const char*, OvmsCommandExecuteCallback_t,
    const char*, int, int, bool, OvmsCommandValidateCallback_t, OvmsCommandType) { return NULL; }

char* HexByte(char*, uint8_t) { __builtin_trap(); }
const char* GetCanLogTypeName(CAN_log_type_t) { __builtin_trap(); }
