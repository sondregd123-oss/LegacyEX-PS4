#ifndef GAME_WORLD_GENERATION_RAIDCOMPONENT_HPP
#define GAME_WORLD_GENERATION_RAIDCOMPONENT_HPP

class CompoundTag;

class RaidComponent
{
public:
    RaidComponent();

    void load(CompoundTag* tag);
    void save(CompoundTag* tag);

    bool mIsInRaid;
    bool mReactToBell;
};

#endif
