#ifndef GAME_WORLD_GENERATION_RAID_HPP
#define GAME_WORLD_GENERATION_RAID_HPP

#include <string>
#include <vector>

class CompoundTag;
class Difficulty;
class Level;
class Random;
class ServerLevel;
class VillageDwelling;

class Raid
{
public:
    enum State
    {
        STATE_PREPARING = 0,
        STATE_PICKING_SPAWN_POINT = 1,
        STATE_SPAWNING = 2,
        STATE_WAVE_IN_PROGRESS = 3,
        STATE_VICTORY = 4,
        STATE_OVER = 5
    };

    Raid(VillageDwelling* village, int preparationTicks, int groupCompleteDelay, int locationUpdateInterval,
         const Difficulty* difficulty, int maxSpawnFailures);

    void tick();
    int getState();
    long long getTicksInState();
    float getProgress();
    int getRaiderCount();
    const std::vector<std::wstring>& getRaiders();
    void save(CompoundTag* tag);
    void load(CompoundTag* tag);

    static void spawnGroup(ServerLevel* level, int wave, double x, double y, double z, bool randomize,
                           std::vector<std::wstring>& spawned);
    static bool findSpawnPos(Level* level, Random* random, double& x, double& y, double& z, int horizontalRange,
                             int verticalRange, int tries);
    static void addRaider(std::vector<std::wstring>& raiders, const std::wstring& id);

private:
    void setState(int state);

    VillageDwelling* mVillage;
    int mState;
    unsigned char mWavesDone;
    unsigned char mNumWaves;
    long long mTicksInState;
    int mPreparationTicks;
    int mGroupCompleteDelayBase;
    int mGroupCompleteDelay;
    int mLocationUpdateIntervalBase;
    int mLocationUpdateInterval;
    double mSpawnX;
    double mSpawnY;
    double mSpawnZ;
    std::vector<std::wstring> mRaiders;
    unsigned char mWaveSize;
    unsigned char mMaxSpawnFailures;
    unsigned char mSpawnFailures;
};

#endif
