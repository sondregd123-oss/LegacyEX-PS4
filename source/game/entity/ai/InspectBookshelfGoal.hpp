#ifndef GAME_ENTITY_AI_INSPECTBOOKSHELFGOAL_HPP
#define GAME_ENTITY_AI_INSPECTBOOKSHELFGOAL_HPP

#include <string>

#include "game/entity/ai/BaseMoveToGoal.hpp"

class InspectBookshelfGoal : public BaseMoveToGoal
{
public:
    InspectBookshelfGoal(Mob* mob, double speedModifier, float goalRadius, int searchRange, int searchHeight,
                         int searchCount);
    virtual ~InspectBookshelfGoal() {}

    virtual bool canContinueToUse();
    virtual void tick();
    virtual std::wstring getName() { return L"InspectBookshelf"; }

    virtual bool isValidTarget(Level* level, const BlockPos& pos);
    virtual void moveMobToBlock();

private:
    int mSearchRange;
    int mSearchHeight;
    int mSearchCount;
    BlockPos mBookshelfPos;
};

#endif
