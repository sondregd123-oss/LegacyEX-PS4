#include "game/world/generation/RaidComponent.hpp"

#include "game/data/CompoundTag.hpp"

RaidComponent::RaidComponent() : mIsInRaid(false), mReactToBell(false)
{
}

void RaidComponent::load(CompoundTag* tag)
{
    mIsInRaid = tag->getBoolean(L"IsInRaid");
    mReactToBell = tag->getBoolean(L"ReactToBell");
}

void RaidComponent::save(CompoundTag* tag)
{
    tag->putBoolean(L"IsInRaid", mIsInRaid);
    tag->putBoolean(L"ReactToBell", mReactToBell);
}
