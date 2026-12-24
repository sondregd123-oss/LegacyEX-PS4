#ifndef GAME_ENTITY_AI_MOVETOPOIGOAL_HPP
#define GAME_ENTITY_AI_MOVETOPOIGOAL_HPP

#include <boost/shared_ptr.hpp>

#include "game/entity/ai/BaseMoveToGoal.hpp"
#include "game/util/AABB.hpp"

class Path;
class POIInstance;

class MoveToPOIGoal : public BaseMoveToGoal
{
public:
    MoveToPOIGoal(Mob* mob, double speedModifier, int poiType, float timeoutCooldown);
    virtual ~MoveToPOIGoal();

    virtual bool canUse();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"MoveToPOI"; }

    virtual bool isValidTarget(Level* level, const BlockPos& pos);
    virtual void moveMobToBlock();
    virtual BlockPos getMoveToTarget();

    virtual bool findTarget(int poiType);
    virtual boost::shared_ptr<POIInstance> getPOI(int poiType);

protected:
    bool checkReach(const BlockPos& pos, bool useAABB);
    void updateSkipCount();
    bool touchesPOIBox(const AABB& box);

    int mPOIType;
    AABB mPOIBox;
    bool mUseAABB;
    bool mRejectPartialPaths;
    Path* mPath;
};

#endif
