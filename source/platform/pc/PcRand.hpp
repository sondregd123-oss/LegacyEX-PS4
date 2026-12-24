#ifndef PLATFORM_PC_PCRAND_HPP
#define PLATFORM_PC_PCRAND_HPP

int PcSharedRand();

struct PcSharedRandom
{
    long operator()(long n) { return PcSharedRand() % n; }
};

#endif
