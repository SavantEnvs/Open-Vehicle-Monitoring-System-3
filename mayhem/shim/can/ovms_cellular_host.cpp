/* Host definitions for the firmware objects the GSM mux decoder links against. The modem is
 * storage only (its constructor starts the UART driver and tasks): data it would send is
 * dropped, and demultiplexed channel data is not consumed further. HexDump only logs. */
#include "ovms_cellular.h"
#include "gsmmux.h"
#include "ovms_command.h"

uint32_t monotonictime = 0;
alignas(modem) static unsigned char ovms_host_modem_storage[sizeof(modem)];
modem* ovms_host_modem() { return reinterpret_cast<modem*>(ovms_host_modem_storage); }
alignas(OvmsCommandApp) unsigned char ovms_host_mycommandapp[sizeof(OvmsCommandApp)] asm("MyCommandApp");

void modem::tx(uint8_t*, size_t) {}
void modem::tx(const char*, ssize_t) {}
void modem::IncomingMuxData(GsmMuxChannel*) {}
int OvmsCommandApp::HexDump(const char*, const char*, const char*, size_t, size_t) { return 0; }
// main/ovms.cpp places these objects in internal RAM via heap_caps; on the host that is the
// ordinary heap (matching the default operator delete they are released with).
void* InternalRamAllocated::operator new(std::size_t sz) { return ::operator new(sz); }
void* InternalRamAllocated::operator new[](std::size_t sz) { return ::operator new[](sz); }
