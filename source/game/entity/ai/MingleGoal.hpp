#ifndef GAME_ENTITY_AI_MINGLEGOAL_HPP
#define GAME_ENTITY_AI_MINGLEGOAL_HPP

#include <string>
#include <typeinfo>

#include <boost/shared_ptr.hpp>

#include "game/entity/ai/MoveToPOIGoal.hpp"

class Entity;

struct MingleComponent
{
    enum State
    {
        STATE_GO_TO_MEETING = 0,
        STATE_FIND_PARTNER = 1,
        STATE_APPROACH_PARTNER = 2,
        STATE_WAIT_FOR_PARTNER = 3,
        STATE_MINGLE = 4
    };

    MingleComponent() : mState(STATE_GO_TO_MEETING) {}

    int mState;
    std::wstring mPartnerId;
    std::wstring mPreviousPartnerId;
};

class MingleGoal : public MoveToPOIGoal
{
public:
    MingleGoal(Mob* mob, int duration, int cooldown, float speedModifier, float mingleDistance,
               const std::type_info& partnerType);
    virtual ~MingleGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"Mingle"; }

    static MingleComponent* getComponent(Mob* mob);

private:
    boost::shared_ptr<Mob> findPartner(MingleComponent* component);
    bool checkPartner(int expectedState, MingleComponent* component, bool checkDistance);
    void searchForPartner(const std::wstring& previousPartner);
    bool isPartnerCandidate(const boost::shared_ptr<Mob>& candidate, const std::wstring& previousPartner);
    bool pairWith(const boost::shared_ptr<Mob>& partner);
    void approachPartner(MingleComponent* component);
    void waitForPartner(MingleComponent* component);
    void mingle(MingleComponent* component);
    void lookAt(const boost::shared_ptr<Mob>& partner);
    static void resetComponent(MingleComponent* component);

    int mCooldownTimer;
    int mCooldown;
    int mDurationTimer;
    int mDuration;
    int mSearchTimer;
    int mSearchTime;
    int mSoundInterval;
    const std::type_info& mPartnerType;
    float mMingleDistanceSq;
};

#endif
