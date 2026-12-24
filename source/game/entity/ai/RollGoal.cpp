#include "game/entity/ai/RollGoal.hpp"

#include <cmath>

#include "game/core/Mth.hpp"
#include "game/core/Panda.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"

RollGoal::RollGoal(Panda* panda, float probability)
    : mPanda(panda), mRollXd(0.0), mRollZd(0.0), mProbability(probability)
{
    setRequiredControlFlags(7);
}

bool RollGoal::canUse()
{
    float yRot = mPanda->mYRot * Mth::DEG_TO_RAD;
    float xDir = -Mth::sin(yRot);
    float zDir = Mth::cos(yRot);
    int dx = 0;
    int dz = 0;
    if (std::fabs(xDir) > 0.5f)
        dx = Mth::floor(xDir / std::fabs(xDir));
    if (std::fabs(zDir) > 0.5f)
        dz = Mth::floor(zDir / std::fabs(zDir));

    BlockPos pos(mPanda->mX, mPanda->mY, mPanda->mZ);
    Block* below = mPanda->mLevel->getBlockState(pos.offset(dx, -1, dz))->getBlock();
    Block* ahead = mPanda->mLevel->getBlockState(pos.offset(dx, 0, dz))->getBlock();

    if (!canContinueToUse() || mPanda->isPassenger() || mPanda->isInWater() || ahead->mIsFence)
        return false;
    if (below == Blocks::air)
        return true;
    return mPanda->mLevel->mRandom->nextFloat() <= mProbability;
}

bool RollGoal::canContinueToUse()
{
    return mPanda->getRollCounter() < 32;
}

bool RollGoal::canInterrupt()
{
    return false;
}

void RollGoal::start()
{
    mPanda->setSharedFlag(Entity::FLAG_ROLLING, true);
}

void RollGoal::stop()
{
    mPanda->setSharedFlag(Entity::FLAG_ROLLING, false);
}

void RollGoal::tick()
{
    int rollCounter = mPanda->getRollCounter();
    if (rollCounter > 32 || mPanda->mLevel->mIsClientSide)
        return;

    if (rollCounter == 0)
    {
        mPanda->mYd = 0.27000001072883606;
        float yRot = mPanda->mYRot * Mth::DEG_TO_RAD;
        float push = mPanda->isBaby() ? 0.1f : 0.2f;
        mPanda->mXd -= static_cast<double>(Mth::sin(yRot) * push);
        mPanda->mZd += static_cast<double>(Mth::cos(yRot) * push);
        mRollXd = mPanda->mXd;
        mRollZd = mPanda->mZd;
        return;
    }

    float counter = static_cast<float>(rollCounter);
    if (counter != 32.0f * 0.25f - 1.0f && counter != 32.0f * 0.5f - 1.0f && counter != 32.0f * 0.75f - 1.0f)
    {
        mPanda->mXd = mRollXd;
        mPanda->mZd = mRollZd;
        return;
    }

    if (mPanda->mOnGround)
        mPanda->mYd = 0.27000001072883606;
    mPanda->mXd = 0.0;
    mPanda->mZd = 0.0;
}

std::wstring RollGoal::getName()
{
    return L"RollGoal";
}
