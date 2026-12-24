#ifndef GAME_ENTITY_AI_DRINKPOTIONGOAL_HPP
#define GAME_ENTITY_AI_DRINKPOTIONGOAL_HPP

#include <string>
#include <vector>

#include "game/entity/ai/Goal.hpp"

class AttributeModifier;
class Mob;
class Potion;

class DrinkPotionGoal : public Goal
{
public:
    typedef bool (*Condition)(Mob* mob);

    struct PotionEntry
    {
        PotionEntry(Potion* potion, float chance, Condition condition)
            : mPotion(potion),
              mChance(chance),
              mCondition(condition)
        {
        }

        Potion* mPotion;
        float mChance;
        Condition mCondition;
    };

    DrinkPotionGoal(Mob* mob, float speedModifier, const std::vector<PotionEntry>& potions);
    virtual ~DrinkPotionGoal();

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"DrinkPotion"; }

private:
    Mob* mMob;
    float mSpeedModifier;
    std::vector<PotionEntry> mPotions;
    int mCheckCounter;
    int mUseTime;
    AttributeModifier* mSpeedPenalty;
};

#endif
