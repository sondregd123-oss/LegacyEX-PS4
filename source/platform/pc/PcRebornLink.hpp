#ifndef PLATFORM_PC_PCREBORNLINK_HPP
#define PLATFORM_PC_PCREBORNLINK_HPP

#include <stddef.h>
#include <vector>

const int kPcRebornHeaderSize = 6;
const unsigned int kPcRebornMaxPayload = 4 * 1024 * 1024;

const unsigned char kPcRebornChannelSessionInfo = 0xf9;
const unsigned char kPcRebornChannelQuery = 0xfa;
const unsigned char kPcRebornChannelJoinFailed = 0xfc;
const unsigned char kPcRebornChannelLeave = 0xfd;
const unsigned char kPcRebornChannelJoin = 0xfe;
const unsigned char kPcRebornChannelRoomSync = 0xff;

void PcRebornSetPort(int port);
int PcRebornPort();

void PcRebornAddStation(unsigned long long stationId);
void PcRebornRemoveStation(unsigned long long stationId);
bool PcRebornIsStation(unsigned long long stationId);
bool PcRebornHasStations();

void PcRebornAddFrame(unsigned char channel, unsigned char flags, const unsigned char* payload, size_t size,
                      std::vector<unsigned char>* out);

bool PcRebornSessionInfo(const std::vector<unsigned char>& sessionData, unsigned short port,
                         std::vector<unsigned char>* frames);

bool PcRebornIncoming(unsigned char channel, unsigned char flags, const unsigned char* payload, size_t size,
                      std::vector<unsigned char>* message);

void PcRebornOutgoing(unsigned long long localStation, unsigned long long peerStation, const unsigned char* data,
                      unsigned int size, std::vector<unsigned char>* frames);

#endif
