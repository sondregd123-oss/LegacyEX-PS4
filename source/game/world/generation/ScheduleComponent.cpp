#include "game/world/generation/ScheduleComponent.hpp"

#include "game/entity/mob/Mob.hpp"
#include "game/world/Level.hpp"

ScheduleComponent::ScheduleComponent(Mob* mob, int interval) : mInterval(interval), mMob(mob), mLastTick(0)
{
}

void ScheduleComponent::addEntry(int start, int end, const std::wstring& event)
{
    Entry entry;
    entry.mStart = static_cast<unsigned int>(start);
    entry.mEnd = static_cast<unsigned int>(end);
    entry.mEvent = event;
    mEntries.push_back(entry);
}

void ScheduleComponent::tick()
{
    if (mMob->mTickCount - mLastTick < mInterval)
        return;
    mLastTick = mMob->mTickCount;
    unsigned int time = static_cast<unsigned int>(static_cast<int>(mMob->mLevel->getDayTime() % 24000));
    for (size_t i = 0; i < mEntries.size(); ++i)
    {
        const Entry& entry = mEntries[i];
        if (entry.mStart <= time && mCurrentEvent != entry.mEvent && time < entry.mEnd)
        {
            std::wstring event = entry.mEvent;
            mMob->fireEvent(event);
            mCurrentEvent = event;
            return;
        }
    }
}

void ScheduleComponent::reset()
{
    mCurrentEvent = L"";
}
