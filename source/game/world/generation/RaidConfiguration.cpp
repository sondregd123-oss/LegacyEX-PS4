#include "game/world/generation/RaidConfiguration.hpp"

#include <string>

#include "game/data/CompoundTag.hpp"
#include "game/entity/ai/GoalSelector.hpp"
#include "game/entity/ai/MoveToVillageGoal.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/VillageManager.hpp"

static const std::wstring HAS_DWELLER_COMPONENT_KEY(L"hasDwellerComponent");

RaidConfiguration::RaidConfiguration() : mDweller(NULL), mLoadedAsRaider(false)
{
}

RaidConfiguration::~RaidConfiguration()
{
    delete mDweller;
}

bool RaidConfiguration::apply(Mob* mob, GoalSelector* goals, int priority, float speed)
{
    if (mDweller != NULL)
        return false;
    mDweller = new DwellerComponent(mob, VillageDwelling::ROLE_HOSTILE, 60, 40, false, false, 0, 10.0f);
    goals->addGoal(priority, new MoveToVillageGoal(mob, speed, 2.0f, 0, 1, 10), true);
    return true;
}

DwellerComponent* RaidConfiguration::getDweller()
{
    return mDweller;
}

bool RaidConfiguration::isRaider()
{
    return mDweller != NULL && mDweller->getRole() == VillageDwelling::ROLE_HOSTILE;
}

bool RaidConfiguration::wasLoadedAsRaider()
{
    return mLoadedAsRaider;
}

void RaidConfiguration::save(CompoundTag* tag)
{
    tag->putBoolean(HAS_DWELLER_COMPONENT_KEY, mDweller != NULL);
}

void RaidConfiguration::load(CompoundTag* tag)
{
    mLoadedAsRaider = tag->getBoolean(HAS_DWELLER_COMPONENT_KEY);
}

void RaidConfiguration::onLoaded(Mob* mob)
{
    if (mLoadedAsRaider)
        mob->fireEvent(L"minecraft:spawn_for_raid");
}
