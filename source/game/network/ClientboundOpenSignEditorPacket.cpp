#include "game/network/ClientboundOpenSignEditorPacket.hpp"
#include "game/core/DataInputStream.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/network/Packet.hpp"
#include "game/network/PacketListener.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#include "platform/pc/PcWire.hpp"
#endif

ClientboundOpenSignEditorPacket::ClientboundOpenSignEditorPacket()
{
#ifdef MINECRAFT_PC
    woodType = 0;
#endif
}

ClientboundOpenSignEditorPacket::ClientboundOpenSignEditorPacket(const BlockPos& pos)
{
    this->pos = pos;
#ifdef MINECRAFT_PC
    woodType = 0;
#endif
}

#ifdef MINECRAFT_PC
ClientboundOpenSignEditorPacket::ClientboundOpenSignEditorPacket(const BlockPos& pos, int woodType)
{
    this->pos = pos;
    this->woodType = woodType;
}
#endif

ClientboundOpenSignEditorPacket::~ClientboundOpenSignEditorPacket()
{
}

int ClientboundOpenSignEditorPacket::getPacketId()
{
    return 212;
}

void ClientboundOpenSignEditorPacket::read(DataInputStream* input)
{
    pos = input->readBlockPos();
#ifdef MINECRAFT_PC
    if (PcWire114())
        woodType = input->readInt();
#endif
}

void ClientboundOpenSignEditorPacket::write(DataOutputStream* output)
{
    output->writeBlockPos(pos);
#ifdef MINECRAFT_PC
    if (PcWire114())
        output->writeInt(woodType);
#endif
}

void ClientboundOpenSignEditorPacket::handle(PacketListener* listener)
{
    listener->handleOpenSignEditor(shared_from_this());
}

BlockPos ClientboundOpenSignEditorPacket::getPos()
{
    return pos;
}

#ifdef MINECRAFT_PC
int ClientboundOpenSignEditorPacket::getWoodType()
{
    return woodType;
}
#endif
