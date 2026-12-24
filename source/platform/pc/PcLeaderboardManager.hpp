#ifndef PLATFORM_PC_PCLEADERBOARDMANAGER_HPP
#define PLATFORM_PC_PCLEADERBOARDMANAGER_HPP

#include <deque>
#include <pthread.h>

#include "game/core/LeaderboardManager.hpp"

class PcLeaderboardManager : public LeaderboardManager
{
public:
    enum
    {
        STATE_IDLE = 0,
        STATE_GETTING = 1,
        STATE_FAILED = 2,
        STATE_READY = 3,
        STATE_CANCELED = 4
    };

    PcLeaderboardManager();
    virtual ~PcLeaderboardManager();
    virtual void Tick();
    virtual bool OpenSession();
    virtual void CloseSession();
    virtual void DeleteSession();
    virtual bool WriteStats(unsigned int uiNumScores, RegisterScore* pScores);
    virtual bool ReadStats_Friends(LeaderboardReadListener* pReadListener, int iDifficulty, EStatsType eStatsType,
                                   PlayerUID uid, unsigned int uiStartRank, unsigned int uiNumRows);
    virtual bool ReadStats_MyScore(LeaderboardReadListener* pReadListener, int iDifficulty, EStatsType eStatsType,
                                   PlayerUID uid, unsigned int uiNumRows);
    virtual bool ReadStats_TopRank(LeaderboardReadListener* pReadListener, int iDifficulty, EStatsType eStatsType,
                                   unsigned int uiStartRank, unsigned int uiNumRows);
    virtual void FlushStats();
    virtual void CancelOperation();
    virtual bool isIdle();

    void ThreadLoop();

private:
    void Step();
    void SetScore();
    void GetScoreByIds();
    void GetScoreByRange();
    bool LobbyRead(int kind, unsigned int start, unsigned int count);

    unsigned short mOpen;
    bool mThreadStarted;
    volatile bool mRunning;
    bool mReady;
    pthread_t mThread;
    pthread_mutex_t mLock;
    std::deque<RegisterScore> mQueue;
    volatile int mState;
    ReadScore* mScores;
    unsigned int mNumScores;
    unsigned int mMaxRank;
};

#endif
