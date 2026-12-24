#ifndef GAME_WORLD_GENERATION_SCHEDULECOMPONENT_HPP
#define GAME_WORLD_GENERATION_SCHEDULECOMPONENT_HPP

#include <string>
#include <vector>

class Mob;

class ScheduleComponent
{
public:
    ScheduleComponent(Mob* mob, int interval);

    void addEntry(int start, int end, const std::wstring& event);
    void tick();
    void reset();

private:
    struct Entry
    {
        unsigned int mStart;
        unsigned int mEnd;
        std::wstring mEvent;
    };

    int mInterval;
    Mob* mMob;
    std::vector<Entry> mEntries;
    std::wstring mCurrentEvent;
    int mLastTick;
};

#endif
