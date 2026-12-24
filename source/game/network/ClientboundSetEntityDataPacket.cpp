#include "game/network/ClientboundSetEntityDataPacket.hpp"

#include "game/core/DataInputStream.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/network/Packet.hpp"
#include "game/network/PacketListener.hpp"

ClientboundSetEntityDataPacket::ClientboundSetEntityDataPacket()
{
    unpackedData = NULL;
    id = -1;
#ifdef MINECRAFT_PC
    mPcLiving = false;
#endif
}

ClientboundSetEntityDataPacket::ClientboundSetEntityDataPacket(int id, int entityType,
                                                               boost::shared_ptr<SynchedEntityData> entityData,
                                                               bool sendAll)
{
    this->id = id;
    this->entityType = entityType;
    this->entityData = entityData;
#ifdef MINECRAFT_PC
    mPcLiving = entityData->PcOwnerIsLiving();
#endif

    if (sendAll)
    {
        unpackedData = entityData->getAll();
        entityData->clearDirty();
    }
    else
    {
        unpackedData = entityData->packDirty();
    }
}

ClientboundSetEntityDataPacket::~ClientboundSetEntityDataPacket()
{
    if (unpackedData != NULL)
    {
        for (unsigned int i = 0; i < unpackedData->size(); i++)
        {
            delete unpackedData->at(i);
        }
    }

    delete unpackedData;
}

int ClientboundSetEntityDataPacket::getPacketId()
{
    return 40;
}

void ClientboundSetEntityDataPacket::read(DataInputStream* input)
{
    id = input->readVarInt();
    entityType = input->readInt();
    unpackedData = SynchedEntityData::unpack(input);
}

void ClientboundSetEntityDataPacket::write(DataOutputStream* output)
{
    output->writeVarInt(id);
    output->writeInt(entityType);
#ifdef MINECRAFT_PC
    SynchedEntityData::PcSetLivingOwner(mPcLiving);
#endif
    SynchedEntityData::pack(unpackedData, output);
#ifdef MINECRAFT_PC
    SynchedEntityData::PcSetLivingOwner(false);
#endif
}

void ClientboundSetEntityDataPacket::handle(PacketListener* listener)
{
    listener->handleSetEntityData(shared_from_this());
}

int ClientboundSetEntityDataPacket::getEstimatedSize()
{
    return 5;
}

int ClientboundSetEntityDataPacket::getId()
{
    return id;
}

int ClientboundSetEntityDataPacket::getEntityType()
{
    return entityType;
}

std::vector<DataItem*>* ClientboundSetEntityDataPacket::getUnpackedData()
{
    return unpackedData;
}
