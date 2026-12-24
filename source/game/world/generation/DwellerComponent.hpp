#ifndef GAME_WORLD_GENERATION_DWELLERCOMPONENT_HPP
#define GAME_WORLD_GENERATION_DWELLERCOMPONENT_HPP

#include <string>

#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

class CompoundTag;
class DamageSource;
class LivingEntity;
class Mob;
class VillageDwelling;
class VillageManager;

class DwellerComponent
{
public:
    DwellerComponent(Mob* mob, int role, long long updateBase, int updateVariance, bool canFindPOI, bool canMigrate,
                     int firstFoundingReward, float migrationRadius);

    void tick();
    int getRole();
    bool keepsJob();
    const std::wstring& getPreferredProfession();
    void setPreferredProfession(const std::wstring& profession);
    void clearPreferredProfession();
    boost::shared_ptr<VillageDwelling> getVillage();
    void onDeath(const DamageSource* source);
    void setVillageById(const std::wstring& villageId);

    void load(CompoundTag* tag);
    void save(CompoundTag* tag);

private:
    VillageManager* getManager();
    void onLastHurtBy(const boost::shared_ptr<LivingEntity>& attacker);
    bool needsNewVillage(VillageDwelling* village);
    void joinVillage(const boost::shared_ptr<VillageDwelling>& village);

    Mob* mMob;
    int mDwellingType;
    int mRole;
    std::wstring mDwellingUniqueId;
    boost::weak_ptr<VillageDwelling> mVillage;
    long long mUpdateBase;
    int mUpdateVariance;
    int mFirstFoundingReward;
    float mMigrationRadius;
    bool mCanFindPOI;
    bool mCanMigrate;
    bool mHasJoined;
    bool mRewardPlayersOnFirstFounding;
    std::wstring mPreferredProfession;
    long long mCountdown;
    int mHandledHurtTimestamp;
};

#endif
