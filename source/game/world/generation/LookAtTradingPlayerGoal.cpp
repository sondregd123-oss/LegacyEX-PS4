#include "game/world/generation/LookAtTradingPlayerGoal.hpp"

#include <boost/shared_ptr.hpp>
#include <string>

#include "game/core/WanderingTrader.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/Villager.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

LookAtTradingPlayerGoal::LookAtTradingPlayerGoal(Villager* villager)
    : LookAtPlayerGoal(villager, typeid(Player), 8.0f),
      mVillager(villager),
      mTrader(NULL)
{
}

LookAtTradingPlayerGoal::LookAtTradingPlayerGoal(WanderingTrader* trader)
    : LookAtPlayerGoal(trader, typeid(Player), 8.0f),
      mVillager(NULL),
      mTrader(trader)
{
}

bool LookAtTradingPlayerGoal::canUse()
{
    if (mTrader != NULL)
    {
        boost::shared_ptr<Player> player = mTrader->getTradingPlayer();
        if (player == NULL)
            return false;
        mLookAt = boost::weak_ptr<Entity>(boost::dynamic_pointer_cast<Entity>(player));
        return true;
    }

    if (mVillager->isTrading())
    {
        mLookAt = boost::weak_ptr<Entity>(boost::dynamic_pointer_cast<Entity>(mVillager->getTradingPlayer()));
        return true;
    }

    return false;
}

#ifdef MINECRAFT_PC
void LookAtTradingPlayerGoal::stop()
{
    if (PcUpdate114Enabled())
    {
        Mob* mob = mTrader != NULL ? static_cast<Mob*>(mTrader) : static_cast<Mob*>(mVillager);
        mob->getLookControl()->setLookRotation(Vec3::newTemp(0.0, mob->getLookAngle()->y, 0.0), 30.0f, 150.0f);
    }
    LookAtPlayerGoal::stop();
}
#endif
