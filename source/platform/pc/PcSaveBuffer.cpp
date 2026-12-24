#include "platform/pc/PcSaveBuffer.hpp"

#include "platform/pc/PcOs.hpp"

#include <stdio.h>
#include <stdlib.h>

namespace
{
const size_t MEGABYTE = 1024 * 1024;
const size_t BLOCK_SIZES[] = {1024 * MEGABYTE, 512 * MEGABYTE, 256 * MEGABYTE, 128 * MEGABYTE, 64 * MEGABYTE};
const int BLOCK_SIZE_COUNT = 5;

const int MAX_BLOCKS = 4;
void* blocks[MAX_BLOCKS];
size_t blockSizes[MAX_BLOCKS];
int blockCount = 0;

void Stop(const char* why, size_t megabytes)
{
    printf("[pc] save: %s (%u MB). Stopping here so that no memory is damaged; the world on disk is the last "
           "complete save.\n",
           why, static_cast<unsigned int>(megabytes));
    fflush(stdout);
    abort();
}
}

void* PcSaveBufferReserve()
{
    if (blockCount == MAX_BLOCKS)
        Stop("too many save buffers were asked for", 0);
    for (int index = 0; index < BLOCK_SIZE_COUNT; ++index)
    {
        void* block = PcOsReservePages(BLOCK_SIZES[index]);
        if (block == 0)
            continue;
        blocks[blockCount] = block;
        blockSizes[blockCount] = BLOCK_SIZES[index];
        ++blockCount;
        if (index != 0)
        {
            printf("[pc] save: only %u MB of address space for the main save\n",
                   static_cast<unsigned int>(BLOCK_SIZES[index] / MEGABYTE));
            fflush(stdout);
        }
        return block;
    }
    Stop("no address space for the world's main save, not even the smallest block", 64);
    return 0;
}

void PcSaveBufferCommit(void* block, unsigned int size)
{
    size_t limit = 0;
    for (int index = 0; index < blockCount; ++index)
    {
        if (blocks[index] == block)
            limit = blockSizes[index];
    }
    if (size > limit)
        Stop("the world's main save has outgrown the memory set aside for it", limit / MEGABYTE);
    if (!PcOsCommitPages(block, size))
        Stop("the computer has no memory left for the world's main save", size / MEGABYTE);
}
