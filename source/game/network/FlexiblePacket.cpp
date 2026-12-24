#include "game/network/FlexiblePacket.hpp"

#include "game/core/DataInputStream.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/network/Packet.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#include "platform/pc/PcWire.hpp"
#endif

FlexiblePacket::FlexiblePacket()
{
    strings = std::vector<std::wstring>();
    ints = std::vector<int>();
    bools = std::vector<bool>();
    floats = std::vector<float>();
}

void FlexiblePacket::read(DataInputStream* input)
{
    unsigned int header = input->readInt();
    int stringCount = header & 0xFF;
    int intCount = (header >> 8) & 0xFFF;
    int boolCount = (header >> 20) & 0xFF;
    int floatCount = header >> 28;
#ifdef MINECRAFT_PC
    int longCount = PcWire114() ? input->readInt() : 0;
#endif

    for (int i = 0; i < stringCount; ++i)
    {
        strings.push_back(Packet::readUtf(input, 123));
    }

    for (int i = 0; i < intCount; ++i)
    {
        ints.push_back(input->readVarInt());
    }

    if (boolCount > 0)
    {
        unsigned char bits = input->readByte();

        for (int i = 0; i < boolCount; ++i)
        {
            bools.push_back(((static_cast<unsigned int>(bits) >> i) & 1) != 0);
        }
    }

    for (int i = 0; i < floatCount; ++i)
    {
        floats.push_back(input->readFloat());
    }
#ifdef MINECRAFT_PC

    for (int i = 0; i < longCount; ++i)
    {
        longs.push_back(input->readLong());
    }
#endif
}

void FlexiblePacket::write(DataOutputStream* output)
{
    int header = strings.size() & 0xFF;
    header |= (ints.size() & 0xFFF) << 8;
    header |= (bools.size() & 0xFF) << 20;
    header |= (floats.size() & 0xF) << 28;
    output->writeInt(header);
#ifdef MINECRAFT_PC
    if (PcWire114())
        output->writeInt((int)longs.size());
#endif

    for (int i = 0; i < strings.size(); ++i)
    {
        Packet::writeUtf(strings[i], output);
    }

    for (int i = 0; i < ints.size(); ++i)
    {
        output->writeVarInt(ints[i]);
    }

    if (!bools.empty())
    {
        unsigned char bits = 0;

        for (int i = 0; i < bools.size(); ++i)
        {
            if (bools[i])
            {
                bits |= (1 << i);
            }
        }

        output->writeByte(bits);
    }

    for (int i = 0; i < floats.size(); ++i)
    {
        output->writeFloat(floats[i]);
    }
#ifdef MINECRAFT_PC

    if (PcWire114())
    {
        for (int i = 0; i < longs.size(); ++i)
        {
            output->writeLong(longs[i]);
        }
    }
#endif
}

int FlexiblePacket::getEstimatedSize()
{
    int size = 0;

    for (int i = 0; i < strings.size(); ++i)
    {
        size += strings[i].size();
    }

    int intSize = ints.size() * 4;
    int boolSize = bools.empty() ? 0 : 1;
    int floatSize = floats.size() * 4;
#ifdef MINECRAFT_PC
    if (PcWire114())
        return size + intSize + boolSize + floatSize + 4 + 4 + (int)longs.size() * 8;
#endif
    return size + intSize + boolSize + floatSize + 4;
}
