#ifndef GAME_ENTITY_AI_KNOCKBACKROARGOAL_HPP
#define GAME_ENTITY_AI_KNOCKBACKROARGOAL_HPP

#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/entity/ai/Goal.hpp"

class Entity;
class Mob;

class KnockbackRoarGoal : public Goal
{
public:
    KnockbackRoarGoal(Mob* mob, float cooldownSeconds, int duration, int attackTime, int damage, int strength,
                      int range, const std::vector<unsigned long long>& knockbackFilter,
                      const std::vector<unsigned long long>& damageFilter, const std::wstring& roarEndEvent);

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"KnockbackRoar"; }

private:
    static bool isFiltered(boost::shared_ptr<Entity> entity, const std::vector<unsigned long long>& filter);

    int mDuration;
    int mAttackTime;
    int mDamage;
    int mStrength;
    int mRange;
    std::vector<unsigned long long> mKnockbackFilter;
    std::vector<unsigned long long> mDamageFilter;
    std::wstring mRoarEndEvent;
    int mCooldown;
    int mCooldownTicks;
    Mob* mMob;
    int mTicks;
};

#endif
