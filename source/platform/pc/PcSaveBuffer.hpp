#ifndef PLATFORM_PC_PCSAVEBUFFER_HPP
#define PLATFORM_PC_PCSAVEBUFFER_HPP

void* PcSaveBufferReserve();

void PcSaveBufferCommit(void* block, unsigned int size);

#endif
