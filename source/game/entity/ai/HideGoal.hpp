#ifndef GAME_ENTITY_AI_HIDEGOAL_HPP
#define GAME_ENTITY_AI_HIDEGOAL_HPP

#include <string>

#include "game/entity/ai/MoveToPOIGoal.hpp"

class HideGoal : public MoveToPOIGoal
{
public:
    HideGoal(Mob* mob, double speedModifier, float duration);
    virtual ~HideGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void stop();
    virtual std::wstring getName() { return L"Hide"; }
    virtual boost::shared_ptr<POIInstance> getPOI(int poiType);

private:
    short mRetries;
};

#endif
