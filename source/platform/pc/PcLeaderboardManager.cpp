#include "platform/pc/PcLeaderboardManager.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "game/network/LeaderboardReadListener.hpp"
#include "platform/pc/PcAccount.hpp"
#include "platform/pc/PcLobbyClient.hpp"
#include "platform/pc/PcLobbyProtocol.hpp"
#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcPaths.hpp"
#include "platform/wiiu/CProfile.hpp"

LeaderboardManager* g_pLeaderboardManager = new PcLeaderboardManager();

static const int COMMENT_WORDS = LeaderboardManager::RegisterScore::COMMENT_DATA_SIZE;

struct StoreEntry
{
    int board;
    PlayerUID uid;
    std::wstring name;
    unsigned int score;
    unsigned int comment[COMMENT_WORDS];
};

static std::vector<StoreEntry> gStore;
static bool gStoreLoaded = false;

static std::string StorePath()
{
    return PcSaveRoot() + "/leaderboards.txt";
}

static void PutHex(std::string& out, const unsigned char* bytes, int count)
{
    static const char DIGITS[] = "0123456789abcdef";
    for (int i = 0; i < count; i++)
    {
        out += DIGITS[bytes[i] >> 4];
        out += DIGITS[bytes[i] & 15];
    }
}

static bool GetHex(const char*& text, unsigned char* bytes, int count)
{
    for (int i = 0; i < count; i++)
    {
        unsigned int value = 0;
        if (sscanf(text, "%2x", &value) != 1)
            return false;
        bytes[i] = (unsigned char)value;
        text += 2;
    }
    return true;
}

static void StoreLoad()
{
    gStoreLoaded = true;
    gStore.clear();
    FILE* file = fopen(StorePath().c_str(), "r");
    if (file == NULL)
        return;
    char line[1024];
    while (fgets(line, sizeof(line), file) != NULL)
    {
        StoreEntry entry;
        int used = 0;
        if (sscanf(line, "%d %n", &entry.board, &used) != 1)
            continue;
        const char* p = line + used;
        if (!GetHex(p, (unsigned char*)&entry.uid, sizeof(PlayerUID)) || *p != ' ')
            continue;
        p++;
        if (sscanf(p, "%u %n", &entry.score, &used) != 1)
            continue;
        p += used;
        if (!GetHex(p, (unsigned char*)entry.comment, sizeof(entry.comment)) || *p != ' ')
            continue;
        p++;
        while (p[0] != 0 && p[1] != 0 && p[0] != '\n')
        {
            unsigned char pair[2];
            if (!GetHex(p, pair, 2))
                break;
            entry.name += (wchar_t)(pair[0] | (pair[1] << 8));
        }
        gStore.push_back(entry);
    }
    fclose(file);
}

static void StoreSave()
{
    std::string text;
    for (size_t i = 0; i < gStore.size(); i++)
    {
        const StoreEntry& entry = gStore[i];
        char head[32];
        sprintf(head, "%d ", entry.board);
        text += head;
        PutHex(text, (const unsigned char*)&entry.uid, sizeof(PlayerUID));
        sprintf(head, " %u ", entry.score);
        text += head;
        PutHex(text, (const unsigned char*)entry.comment, sizeof(entry.comment));
        text += ' ';
        for (size_t c = 0; c < entry.name.size(); c++)
        {
            unsigned char pair[2] = {(unsigned char)(entry.name[c] & 0xff), (unsigned char)((entry.name[c] >> 8) & 0xff)};
            PutHex(text, pair, 2);
        }
        text += '\n';
    }
    std::string path = StorePath();
    std::string temp = path + ".tmp";
    FILE* file = fopen(temp.c_str(), "w");
    if (file == NULL)
        return;
    fwrite(text.data(), 1, text.size(), file);
    fclose(file);
    remove(path.c_str());
    rename(temp.c_str(), path.c_str());
}

static bool SameUid(const PlayerUID& a, const PlayerUID& b)
{
    return a == b;
}

static bool Better(int board, unsigned int a, unsigned int b)
{
    if (board >= 200)
        return a < b;
    return a > b;
}

static void StoreRecord(int board, const PlayerUID& uid, const std::wstring& name, unsigned int score,
                        const unsigned int* comment)
{
    if (!gStoreLoaded)
        StoreLoad();
    StoreEntry* found = NULL;
    for (size_t i = 0; i < gStore.size(); i++)
    {
        if (gStore[i].board == board && SameUid(gStore[i].uid, uid))
            found = &gStore[i];
    }
    if (found != NULL && Better(board, found->score, score))
        return;
    if (found == NULL)
    {
        gStore.push_back(StoreEntry());
        found = &gStore.back();
        found->board = board;
        found->uid = uid;
    }
    found->name = name;
    found->score = score;
    memcpy(found->comment, comment, sizeof(found->comment));
    StoreSave();
}

static void StoreBoard(int board, std::vector<StoreEntry>& entries, std::vector<unsigned int>& ranks)
{
    if (!gStoreLoaded)
        StoreLoad();
    entries.clear();
    ranks.clear();
    for (size_t i = 0; i < gStore.size(); i++)
    {
        if (gStore[i].board == board)
            entries.push_back(gStore[i]);
    }
    for (size_t i = 1; i < entries.size(); i++)
    {
        for (size_t j = i; j > 0 && Better(board, entries[j].score, entries[j - 1].score); j--)
            std::swap(entries[j], entries[j - 1]);
    }
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (i > 0 && entries[i].score == entries[i - 1].score)
            ranks.push_back(ranks[i - 1]);
        else
            ranks.push_back((unsigned int)i + 1);
    }
}

static int BoardId(int type, int difficulty)
{
    switch (type)
    {
    case LeaderboardManager::eStatsType_Travelling:
        return difficulty >= 0 && difficulty < 4 ? difficulty + 1 : -1;
    case LeaderboardManager::eStatsType_Mining:
        return difficulty >= 0 && difficulty < 4 ? difficulty + 5 : -1;
    case LeaderboardManager::eStatsType_Farming:
        return difficulty >= 0 && difficulty < 4 ? difficulty + 9 : -1;
    case LeaderboardManager::eStatsType_Kills:
        return difficulty >= 1 && difficulty < 4 ? difficulty + 12 : -1;
    case LeaderboardManager::eStatsType_GlideScoreAttack:
        return difficulty >= 0 && difficulty < 12 ? difficulty + 100 : -1;
    case LeaderboardManager::eStatsType_GlideTimeAttack:
        return difficulty >= 0 && difficulty < 12 ? difficulty + 200 : -1;
    }
    return -1;
}

static unsigned int CommentShort(const unsigned int* comment, int offset)
{
    unsigned short value;
    memcpy(&value, (const char*)comment + offset, 2);
    return value;
}

static unsigned int CommentInt(const unsigned int* comment, int offset)
{
    unsigned int value;
    memcpy(&value, (const char*)comment + offset, 4);
    return value;
}

static void FillColumns(LeaderboardManager::ReadScore& score, int type, const unsigned int* comment)
{
    unsigned short count = 0;
    unsigned int* out = score.m_auiStats;
    memset(out, 0, sizeof(score.m_auiStats));
    switch (type)
    {
    case LeaderboardManager::eStatsType_Travelling:
        count = 4;
        for (int i = 0; i < 4; i++)
            out[i] = CommentInt(comment, i * 4);
        break;
    case LeaderboardManager::eStatsType_Mining:
        count = 7;
        out[0] = CommentShort(comment, 0);
        out[1] = CommentShort(comment, 6);
        out[2] = CommentShort(comment, 4);
        out[3] = CommentShort(comment, 2);
        out[4] = CommentShort(comment, 8);
        out[5] = CommentShort(comment, 10);
        out[6] = CommentShort(comment, 12);
        break;
    case LeaderboardManager::eStatsType_Farming:
        count = 6;
        for (int i = 0; i < 6; i++)
            out[i] = CommentShort(comment, i * 2);
        break;
    case LeaderboardManager::eStatsType_Kills:
        count = 7;
        for (int i = 0; i < 7; i++)
            out[i] = CommentShort(comment, i * 2);
        break;
    case LeaderboardManager::eStatsType_GlideScoreAttack:
        count = 3;
        out[0] = CommentShort(comment, 4);
        out[1] = CommentShort(comment, 6);
        out[2] = CommentInt(comment, 0);
        break;
    case LeaderboardManager::eStatsType_GlideTimeAttack:
        count = 1;
        out[0] = CommentInt(comment, 0);
        break;
    }
    score.m_usNumStats = count;
}

static void FillScore(LeaderboardManager::ReadScore& score, const StoreEntry& entry, unsigned int rank, int type)
{
    score.m_uid = entry.uid;
    score.m_uiRank = rank;
    score.m_wsGamertag = entry.name;
    score.m_uiRating = entry.score;
    score.m_iMessageStringId = 0;
    FillColumns(score, type, entry.comment);
}

static void FillLobbyScore(LeaderboardManager::ReadScore& score, const PcLobbyScore& row, int type)
{
    ACTUuid uuid;
    memcpy(uuid.data, row.uuid, 16);
    score.m_uid = PlayerUID(uuid, true, false);
    score.m_uiRank = row.rank;
    score.m_wsGamertag = row.name;
    score.m_uiRating = row.score;
    score.m_iMessageStringId = 0;
    FillColumns(score, type, row.comment);
}

static bool OwnIdentity(const PlayerUID& uid)
{
    unsigned char uuid[16];
    PcAccountUuid(uuid);
    if (memcmp(uuid, uid.uuid.data, 16) == 0)
        return true;
    for (int guest = 1; guest <= kPcGuestIdentities; guest++)
    {
        PcGuestAccountUuid(guest, uuid);
        if (memcmp(uuid, uid.uuid.data, 16) == 0)
            return true;
    }
    return false;
}

static void SendStoreToLobby()
{
    if (!gStoreLoaded)
        StoreLoad();
    for (size_t i = 0; i < gStore.size(); i++)
    {
        const StoreEntry& entry = gStore[i];
        if (OwnIdentity(entry.uid))
            PcLobbyClientPostScore(entry.uid.uuid.data, entry.board, entry.score, entry.comment, entry.name);
    }
}

static bool Online()
{
    return gProfile->IsSignedIn(gProfile->GetPrimaryPad());
}

static void* ThreadMain(void* manager)
{
    PcOsSetCurrentThreadName("Leaderboards");
    ((PcLeaderboardManager*)manager)->ThreadLoop();
    return NULL;
}

PcLeaderboardManager::PcLeaderboardManager()
    : LeaderboardManager(), mOpen(0), mThreadStarted(false), mRunning(false), mReady(false), mState(STATE_IDLE),
      mScores(NULL), mNumScores(0), mMaxRank(0)
{
    pthread_mutex_init(&mLock, NULL);
}

PcLeaderboardManager::~PcLeaderboardManager()
{
    mRunning = false;
    if (mThreadStarted)
        pthread_join(mThread, NULL);
    pthread_mutex_destroy(&mLock);
    delete[] mScores;
}

void PcLeaderboardManager::Tick()
{
    if (mState == STATE_FAILED)
    {
        if (m_pReadListener != NULL)
        {
            ReadView view = {0, NULL};
            m_pReadListener->OnStatsReadComplete(eStatsReturn_NetworkError, 0, view);
        }
        mState = STATE_IDLE;
    }
    else if (mState == STATE_CANCELED)
    {
        mState = STATE_IDLE;
    }
    else if (mState == STATE_READY)
    {
        if (m_pReadListener != NULL)
        {
            ReadView view = {mNumScores, mScores};
            m_pReadListener->OnStatsReadComplete(mNumScores == 0 ? eStatsReturn_NoResults : eStatsReturn_Success,
                                                 (int)mMaxRank, view);
        }
        mState = STATE_IDLE;
        delete[] mScores;
        mScores = NULL;
    }
}

bool PcLeaderboardManager::OpenSession()
{
    if (mOpen == 0 && !mThreadStarted)
    {
        mRunning = true;
        mThreadStarted = pthread_create(&mThread, NULL, ThreadMain, this) == 0;
    }
    mOpen++;
    return true;
}

void PcLeaderboardManager::CloseSession()
{
    mOpen--;
}

void PcLeaderboardManager::DeleteSession()
{
}

bool PcLeaderboardManager::WriteStats(unsigned int uiNumScores, RegisterScore* pScores)
{
    pthread_mutex_lock(&mLock);
    for (unsigned int i = 0; i < uiNumScores; i++)
        mQueue.push_back(pScores[i]);
    pthread_mutex_unlock(&mLock);
    delete[] pScores;
    return true;
}

bool PcLeaderboardManager::ReadStats_Friends(LeaderboardReadListener* pReadListener, int iDifficulty,
                                             EStatsType eStatsType, PlayerUID uid, unsigned int uiStartRank,
                                             unsigned int uiNumRows)
{
    if (mState != STATE_IDLE)
        return false;
    if (!LeaderboardManager::ReadStats_Friends(pReadListener, iDifficulty, eStatsType, uid, uiStartRank, uiNumRows))
        return false;
    mState = STATE_GETTING;
    return true;
}

bool PcLeaderboardManager::ReadStats_MyScore(LeaderboardReadListener* pReadListener, int iDifficulty,
                                             EStatsType eStatsType, PlayerUID uid, unsigned int uiNumRows)
{
    if (mState != STATE_IDLE)
        return false;
    if (!LeaderboardManager::ReadStats_MyScore(pReadListener, iDifficulty, eStatsType, uid, uiNumRows))
        return false;
    mState = STATE_GETTING;
    return true;
}

bool PcLeaderboardManager::ReadStats_TopRank(LeaderboardReadListener* pReadListener, int iDifficulty,
                                             EStatsType eStatsType, unsigned int uiStartRank, unsigned int uiNumRows)
{
    if (mState != STATE_IDLE)
        return false;
    if (!LeaderboardManager::ReadStats_TopRank(pReadListener, iDifficulty, eStatsType, uiStartRank, uiNumRows))
        return false;
    mState = STATE_GETTING;
    return true;
}

void PcLeaderboardManager::FlushStats()
{
}

void PcLeaderboardManager::CancelOperation()
{
    m_pReadListener = NULL;
    mState = STATE_CANCELED;
}

bool PcLeaderboardManager::isIdle()
{
    return mState == STATE_IDLE;
}

void PcLeaderboardManager::ThreadLoop()
{
    bool busy = false;
    bool sentStore = false;
    for (;;)
    {
        bool lobby = PcLobbyClientHasLeaderboards();
        if (lobby && !sentStore)
            SendStoreToLobby();
        sentStore = lobby;
        if (busy || mOpen != 0)
            Step();
        pthread_mutex_lock(&mLock);
        bool waiting = !mQueue.empty();
        pthread_mutex_unlock(&mLock);
        busy = waiting && Online();
        if (!busy && mState != STATE_GETTING)
            PcOsSleepMilliseconds(50);
        if (!mRunning && !busy && mState != STATE_GETTING)
            break;
    }
}

void PcLeaderboardManager::Step()
{
    if (!mReady)
    {
        if (!Online())
            return;
        mReady = true;
    }
    if (mState == STATE_GETTING)
    {
        if (m_eReadType == eReadType_Friends || m_eReadType == eReadType_MyScore)
            GetScoreByIds();
        else if (m_eReadType == eReadType_TopRank)
            GetScoreByRange();
        return;
    }
    pthread_mutex_lock(&mLock);
    bool waiting = !mQueue.empty();
    pthread_mutex_unlock(&mLock);
    if (waiting)
        SetScore();
}

void PcLeaderboardManager::SetScore()
{
    pthread_mutex_lock(&mLock);
    if (mQueue.empty())
    {
        pthread_mutex_unlock(&mLock);
        return;
    }
    RegisterScore score = mQueue.front();
    mQueue.pop_front();
    pthread_mutex_unlock(&mLock);

    int board = BoardId(score.m_eStatsType, score.m_iDifficulty);
    if (board < 0)
        return;
    PlayerUID uid;
    gProfile->GetXUID(score.m_iPad, &uid, true);
    const wchar_t* name = gProfile->GetGamertag(score.m_iPad);
    std::wstring text = name != NULL ? std::wstring(name) : std::wstring();
    StoreRecord(board, uid, text, (unsigned int)score.m_iScore, score.m_auiCommentData);
    PlayerUID identity;
    gProfile->GetXUID(score.m_iPad, &identity, false);
    if (PcLobbyClientHasLeaderboards())
        PcLobbyClientPostScore(identity.uuid.data, board, (unsigned int)score.m_iScore, score.m_auiCommentData, text);
}

bool PcLeaderboardManager::LobbyRead(int kind, unsigned int start, unsigned int count)
{
    if (!PcLobbyClientHasLeaderboards())
        return false;
    PlayerUID me;
    gProfile->GetXUID(gProfile->GetPrimaryPad(), &me, false);
    unsigned int request = PcLobbyClientAskScores(kind, BoardId(m_eStatsType, m_iDifficulty), start, count,
                                                  me.uuid.data);
    if (request == 0)
        return false;
    std::vector<PcLobbyScore> rows;
    unsigned int total = 0;
    int result = 0;
    for (int waited = 0; waited < 15000 && mState != STATE_CANCELED; waited += 20)
    {
        result = PcLobbyClientTakeScores(request, &rows, &total);
        if (result != 0)
            break;
        PcOsSleepMilliseconds(20);
    }
    if (mState == STATE_CANCELED)
        return true;
    if (result != 1)
    {
        mState = STATE_FAILED;
        return true;
    }
    delete[] mScores;
    mScores = rows.empty() ? NULL : new ReadScore[rows.size()];
    for (size_t i = 0; i < rows.size(); i++)
        FillLobbyScore(mScores[i], rows[i], m_eStatsType);
    mNumScores = (unsigned int)rows.size();
    mMaxRank = total;
    if (mState != STATE_CANCELED)
        mState = STATE_READY;
    return true;
}

void PcLeaderboardManager::GetScoreByIds()
{
    if (mState == STATE_CANCELED)
        return;
    if (LobbyRead(m_eReadType == eReadType_Friends ? kScoresFriends : kScoresMine, 0,
                  m_eReadType == eReadType_Friends ? 100 : 1))
        return;
    int board = BoardId(m_eStatsType, m_iDifficulty);
    PlayerUID me;
    gProfile->GetXUID(gProfile->GetPrimaryPad(), &me, true);
    std::vector<StoreEntry> entries;
    std::vector<unsigned int> ranks;
    StoreBoard(board, entries, ranks);

    std::vector<int> found;
    for (size_t i = 0; i < entries.size(); i++)
    {
        if (SameUid(entries[i].uid, me))
            found.push_back((int)i);
    }
    delete[] mScores;
    mScores = found.empty() ? NULL : new ReadScore[found.size()];
    for (size_t i = 0; i < found.size(); i++)
        FillScore(mScores[i], entries[found[i]], ranks[found[i]], m_eStatsType);
    mNumScores = (unsigned int)found.size();
    mMaxRank = mNumScores;
    if (mState != STATE_CANCELED)
        mState = STATE_READY;
}

void PcLeaderboardManager::GetScoreByRange()
{
    if (mState == STATE_CANCELED)
        return;
    if (LobbyRead(kScoresTop, m_uiStartRank, m_uiNumRows))
        return;
    int board = BoardId(m_eStatsType, m_iDifficulty);
    std::vector<StoreEntry> entries;
    std::vector<unsigned int> ranks;
    StoreBoard(board, entries, ranks);

    unsigned int start = m_uiStartRank > 0 ? m_uiStartRank - 1 : 0;
    unsigned int count = 0;
    if (start < entries.size())
        count = std::min((unsigned int)entries.size() - start, m_uiNumRows);
    delete[] mScores;
    mScores = count == 0 ? NULL : new ReadScore[count];
    for (unsigned int i = 0; i < count; i++)
        FillScore(mScores[i], entries[start + i], ranks[start + i], m_eStatsType);
    mNumScores = count;
    mMaxRank = (unsigned int)entries.size();
    if (mState != STATE_CANCELED)
        mState = STATE_READY;
}
