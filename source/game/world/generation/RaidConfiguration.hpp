#ifndef GAME_WORLD_GENERATION_RAIDCONFIGURATION_HPP
#define GAME_WORLD_GENERATION_RAIDCONFIGURATION_HPP

class CompoundTag;
class DwellerComponent;
class GoalSelector;
class Mob;

class RaidConfiguration
{
public:
    RaidConfiguration();
    ~RaidConfiguration();

    bool apply(Mob* mob, GoalSelector* goals, int priority, float speed);
    DwellerComponent* getDweller();
    bool isRaider();
    bool wasLoadedAsRaider();
    void save(CompoundTag* tag);
    void load(CompoundTag* tag);
    void onLoaded(Mob* mob);

private:
    DwellerComponent* mDweller;
    bool mLoadedAsRaider;
};

#endif
