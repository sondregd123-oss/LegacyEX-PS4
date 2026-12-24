#ifndef GAME_WORLD_GENERATION_VILLAGEMANAGER_HPP
#define GAME_WORLD_GENERATION_VILLAGEMANAGER_HPP

#include <string>
#include <utility>
#include <vector>

#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

#include "game/data/SavedData.hpp"
#include "game/util/AABB.hpp"
#include "game/world/block/BlockPos.hpp"

class Block;
class BlockState;
class CompoundTag;
class Difficulty;
class Dimension;
class Level;
class LivingEntity;
class Mob;
class ParticleType;
class Player;
class Raid;
class Random;
class ServerLevel;
class SoundEvent;
class VillageDwelling;
class VillageManager;

class POIInstance
{
public:
    enum Type
    {
        TYPE_BED = 0,
        TYPE_MEETING = 1,
        TYPE_JOB_SITE = 2,
        TYPE_COUNT = 3
    };

    POIInstance(const BlockPos& pos, bool useAABB, const std::wstring& name, int type, float radius, long long capacity,
                long long weight, SoundEvent* soundEvent, const std::wstring& initEvent, const std::wstring& endEvent);

    void addOwner(long long count);
    void removeOwner(long long count);
    bool isFull();
    bool isReachable();
    void spawnParticles(ServerLevel* level, const ParticleType* particle);

    BlockPos mPos;
    std::wstring mName;
    std::wstring mInitEvent;
    std::wstring mEndEvent;
    SoundEvent* mSoundEvent;
    int mType;
    float mRadius;
    long long mOwnerCount;
    long long mCapacity;
    long long mWeight;
    short mSkipCount;
    bool mUseAABB;
    VillageDwelling* mVillage;
};

struct POIBlueprint
{
    const Block* mBlock;
    std::wstring mName;
    std::wstring mInitEvent;
    std::wstring mEndEvent;
    SoundEvent* mSoundEvent;
    int mType;
    float mRadius;
    long long mCapacity;
    long long mWeight;
    bool mUseAABB;
};

class VillageDwelling
{
public:
    enum Role
    {
        ROLE_INHABITANT = 0,
        ROLE_DEFENDER = 1,
        ROLE_HOSTILE = 2,
        ROLE_PASSIVE = 3,
        ROLE_COUNT = 4
    };

    VillageDwelling(VillageManager* manager, const std::wstring& uuid);
    ~VillageDwelling();

    void tick(long long tick);
    void addDweller(int role, const std::wstring& id);
    void removeDweller(int role, const std::wstring& id);
    void refreshDweller(int role, const std::wstring& id);
    bool hasDweller(int role, const std::wstring& id);
    bool addPOI(const boost::shared_ptr<POIInstance>& poi);
    void claimPOI(const std::wstring& id, const boost::shared_ptr<POIInstance>& poi);
    void removePOI(const boost::shared_ptr<POIInstance>& poi);
    void releaseAllPOIs();
    void recalcBounds();
    int countBeds();
    bool isDead();
    bool canBreed();
    void setBreedCooldown();
    boost::shared_ptr<POIInstance> getClosestClaimedPOI(int type, const BlockPos& pos);
    std::vector<boost::weak_ptr<POIInstance> >* getUnclaimedPOIs(int type);
    void addAggressor(const std::wstring& id);
    boost::shared_ptr<LivingEntity> getClosestAggressor(Mob* mob);
    int modifyStanding(const std::wstring& playerId, int amount);
    void rewardAllPlayers(int amount);
    boost::shared_ptr<Player> getClosestBadStandingPlayer(Mob* mob);
    boost::shared_ptr<POIInstance> getClaimedPOI(const std::wstring& id, int type);
    Raid* getRaid();
    void tryCreateRaid();
    const AABB& getRaidBounds();
    bool pickRaidSpawnPoint(int failures, double& x, double& y, double& z, bool& valid);
    void spawnRaidGroup(double x, double y, double z, int wave, std::vector<std::wstring>& raiders);
    void registerRaiders(std::vector<std::wstring>& raiders);
    bool isRaiderInVillage(const std::wstring& id);
    void soundTheAlarm();
    void playRaidHorn(double x, double y, double z);
    void updateRaidLocation(const std::vector<std::wstring>& raiders);
    void onRaidVictory();

    void load(CompoundTag* tag);
    CompoundTag* save();

    std::wstring mUuid;
    AABB mBounds;

private:
    struct DwellerEntry
    {
        std::wstring mId;
        long long mTicksUnseen;
    };

    struct AggressorEntry
    {
        std::wstring mId;
        long long mTime;
    };

    struct ClaimEntry
    {
        std::wstring mId;
        boost::weak_ptr<POIInstance> mPOIs[POIInstance::TYPE_COUNT];
    };

    void updateAggressors();
    void findClosest(Mob* mob, const std::vector<std::wstring>& ids, boost::shared_ptr<LivingEntity>& closest,
                     float& closestDistance);
    void trySpawnGolem(int beds);
    void trySpawnCat(int beds);
    bool findSpawnPos(const BlockPos& center, const BlockPos& size, BlockPos& found);
    bool isAreaClear(const BlockPos& pos, const BlockPos& size);
    boost::shared_ptr<Mob> spawnVillageMob(const wchar_t* type, const BlockPos& pos, const std::wstring& event);
    void updateDwellerTimes();
    void validatePOIs();
    void assignPOIs();
    bool tryClaimPOI(int type, const std::wstring& id);
    bool claimPreferredJobSite(const std::wstring& id, const std::wstring& profession);
    bool claimWeightedJobSite(const std::wstring& id);
    void returnPOI(const boost::shared_ptr<POIInstance>& poi);
    ClaimEntry* getClaims(const std::wstring& id);
    boost::shared_ptr<Mob> getMob(const std::wstring& id);
    void spawnMobParticles(const boost::shared_ptr<Mob>& mob, const ParticleType* particle);
    void loadInfo(CompoundTag* tag);
    void loadDwellers(CompoundTag* tag);
    void loadPOIs(CompoundTag* tag);
    void loadRaid(CompoundTag* tag);
    void createRaid(const Difficulty* difficulty);
    void deleteRaid();
    void tickRaid();
    void ringBellsForRaid();
    void applyHeroOfTheVillage();
    void getRandomEdgeOffset(double& x, double& y, double& z);
    bool findRaidSpawnPointAround(float distance, float factor, bool useHeightmap, bool fromEdge, double& x, double& y,
                                  double& z);
    bool findPlayerCentricRaidSpawnPoint(bool useHeightmap, double& x, double& y, double& z);

    VillageManager* mManager;
    AABB mRaidBounds;
    long long mTick;
    long long mMTick;
    long long mVHTime;
    bool mInitialized;
    int mVersion;
    std::vector<DwellerEntry> mDwellers[ROLE_COUNT];
    std::vector<ClaimEntry> mClaims;
    std::vector<boost::weak_ptr<POIInstance> > mUnclaimed[POIInstance::TYPE_COUNT];
    std::vector<AggressorEntry> mAggressors;
    std::vector<std::wstring> mAlarmPlayers;
    std::vector<std::pair<std::wstring, int> > mPlayerStanding;
    Raid* mRaid;
    long long mNextRaidBellTick;
};

class VillageManager : public SavedData
{
public:
    VillageManager(const std::wstring& id);

    void setLevel(ServerLevel* level);
    ServerLevel* getLevel();
    void tick();
    void queueScan(const BlockPos& pos);
    boost::shared_ptr<VillageDwelling> getVillageByUuid(const std::wstring& uuid);
    boost::shared_ptr<VillageDwelling> getClosestVillage(const BlockPos& pos, int radius);
    boost::shared_ptr<VillageDwelling> getClosestRaidedVillage(const BlockPos& pos);
    boost::shared_ptr<POIInstance> getPOIAt(const BlockPos& pos);
    void registerPOI(const boost::shared_ptr<POIInstance>& poi);
    void unregisterPOI(const boost::shared_ptr<POIInstance>& poi);
    const POIBlueprint* getBlueprint(const Block* block);
    const POIBlueprint* getBlueprintByName(const std::wstring& name, int type);
    bool isPOIBlock(const BlockState* state);
    SoundEvent* getSoundEventByName(const std::wstring& name);
    long long getTickCount();

    virtual void load(CompoundTag* tag);
    virtual CompoundTag* save(CompoundTag* tag);
    static std::wstring getFileId(Dimension* dimension);

private:
    void initBlueprints();
    void scanAround(const BlockPos& pos);
    void createPOI(const BlockPos& pos, const POIBlueprint* blueprint);
    void placeNewPOIs();
    void placeBed(const boost::shared_ptr<POIInstance>& poi);
    void placeOther(const boost::shared_ptr<POIInstance>& poi);
    void removeDeadVillages();

    ServerLevel* mLevel;
    std::vector<BlockPos> mScanQueue;
    std::vector<boost::shared_ptr<POIInstance> > mNewPOIs;
    std::vector<boost::shared_ptr<VillageDwelling> > mVillages;
    std::vector<boost::shared_ptr<POIInstance> > mPOIs[POIInstance::TYPE_COUNT];
    std::vector<POIBlueprint> mBlueprints;
    int mTickCount;
    CompoundTag* mTraderSchedule;
};

#endif
