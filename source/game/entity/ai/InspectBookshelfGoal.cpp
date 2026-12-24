#include "game/entity/ai/InspectBookshelfGoal.hpp"

#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"

InspectBookshelfGoal::InspectBookshelfGoal(Mob* mob, double speedModifier, float goalRadius, int searchRange,
                                           int searchHeight, int searchCount)
    : BaseMoveToGoal(mob, speedModifier, 8.0f, static_cast<double>(goalRadius), 1200, 1200),
      mSearchRange(searchRange),
      mSearchHeight(searchHeight),
      mSearchCount(searchCount),
      mBookshelfPos(0, 0, 0)
{
}

bool InspectBookshelfGoal::canContinueToUse()
{
    return isValidTarget(mMob->mLevel, mBookshelfPos);
}

void InspectBookshelfGoal::tick()
{
    BaseMoveToGoal::tick();
    mMob->getLookControl()->setLookAt(static_cast<double>(mBookshelfPos.x) + 0.5,
                                      static_cast<double>(mBookshelfPos.y) + 0.5,
                                      static_cast<double>(mBookshelfPos.z) + 0.5, 60.0f,
                                      static_cast<float>(mMob->getMaxHeadXRot()));
}

bool InspectBookshelfGoal::isValidTarget(Level* level, const BlockPos& pos)
{
    return level->getBlockState(pos)->getBlock() == Blocks::bookshelf;
}

void InspectBookshelfGoal::moveMobToBlock()
{
    mMob->getNavigation()->moveTo(static_cast<double>(mTargetPos.x) + 0.5, static_cast<double>(mTargetPos.y) + 1.0,
                                  static_cast<double>(mTargetPos.z) + 0.5, mSpeedModifier);
}
