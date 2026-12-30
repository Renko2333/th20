#include "core/stdafx.h"
#include "score.h"
#include "fps.h"
#include "carddata.h"
#include "stone.h"
#include "../core/log.h"
#include "../pack/LzssUtil.h"
#include "../core/filectrl.h"
#include <filesystem>

ScoreInf *g_Score;

ScoreInf::ScoreInf()
{
    worker.Join();
    worker.Start(this, &ScoreInf::LoadThread, nullptr);
}

ScoreInf::~ScoreInf()
{
    Save();
    worker.Join();

    if (data.file)
    {
        FREE_OBJECT(data.file);
    }
    if (data.data)
    {
        FREE_OBJECT(data.data);
    }
    if (backup.file)
    {
        FREE_OBJECT(backup.file);
    }
    if (backup.data)
    {
        FREE_OBJECT(backup.data);
    }
}

void CharaScoreInf::Init()
{
    type = 'RC';
    version = 1;
    size = sizeof(CharaScoreInf);
    for (int i = 0; i < DifficultyCount; ++i)
    {
        for (int j = 0; j < BestCount; ++j)
        {
            best[i][j].score = 100000 - j * 10000;
            best[i][j].stage = 1;
            strcpy_s(best[i][j].name, 10, "--------");
            best[i][j].date = 0;
            best[i][j].continues = 0;
            best[i][j].slow = 0;
        }
    }
    for (int i = 0; i < CARD_COUNT; ++i)
    {
        cards[i].number = i;
        cards[i].difficulty = g_CardDifficulty[i];
    }
}

void ScoreSystemInf::Init()
{
    type = 'TS';
    version = 2;
    size = sizeof(ScoreSystemInf);
    strcpy_s(name, 10, "        ");
    for (int i = 0; i < 32; ++i)
        change[i] = BYTE(g_EffectRandom.Rand() & 255);
    for (int i = 0; i < 32; ++i)
        history[i] = BYTE(g_EffectRandom.Rand() & 255);
    acquired.at(STONE_COMMON) = 9;
    setUpdated();
}

void ScoreInf::LoadThread(void *)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
    std::filesystem::path path(g_Main.dataPath);
    path /= "scoreth20bak.dat";
    std::string file = path.string();
    const char *name = file.c_str();
    backup.file = (ScoreFileHeaderInf *)fileLoad(name, &backup.fileSize, 1);
    backup.system.Init();
    // Original loop includes the next row's first table, then the separate current table.
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 10; ++j)
            backup.scores[i][j].Init();
    AcquireData(&backup);
    path = g_Main.dataPath;
    path /= "scoreth20.dat";
    file = path.string();
    name = file.c_str();
    data.file = (ScoreFileHeaderInf *)fileLoad(name, &data.fileSize, 1);
    data.system.Init();
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 10; ++j)
            data.scores[i][j].Init();
    Restore();
    DebugPrint("Score.LoadThread end\n");
}

void ScoreInf::SaveThread(void *)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SCORE));
    SaveData("scoreth20bak.dat", &backup);
    SaveData("scoreth20.dat", &data);
    Backup();
    DebugPrint("Score.SaveThread end\n");
}

void startScore()
{
    g_Score = NEW_OBJECT(ScoreInf);
}

void endScore()
{
    if (g_Score)
    {
        DELETE_OBJECT(g_Score);
    }
    g_Score = nullptr;
}

CharaScoreInf *ScoreInf::getPlayerTable()
{
    return getCharaTable(g_GameData.getCharacter(), g_GameData.getWeaponType());
}

int CharaScoreInf::Insert()
{
    auto entry = best[g_GameData.getDifficulty()];
    int i;
    for (i = 0; i < BestCount; ++i)
    {
        if (entry->score <= g_GameData.getSumScore())
            break;
        ++entry;
    }
    if (i >= BestCount)
        return -1;
    for (int j = BestCount - 1; j > i; --j)
        best[g_GameData.getDifficulty()][j] = best[g_GameData.getDifficulty()][j - 1];
    entry->score = g_GameData.getSumScore();
    entry->continues = (signed char)g_GameData.getContinues();
    entry->stage = (signed char)g_GameData.getStage();
    std::time(&entry->date);
    strcpy_s(entry->name, 10, "        ");
    entry->slow = g_FPS->getSlowRate();
    return i;
}

void CharaScoreInf::InsertPractice()
{
    if (stageScore[g_GameData.getDifficulty()][g_GameData.getStage() - 1].score <
        g_GameData.getSumScore())
        stageScore[g_GameData.getDifficulty()][g_GameData.getStage() - 1].score =
            g_GameData.getSumScore();
}

int ScoreInf::AcquireData(ScoreDataInf *scores)
{
    if (!scores->file)
    {
    init:
        DebugPrint("Init ScoreFile\n");
        if (scores->file)
            FREE_OBJECT(scores->file);

        scores->file = ALLOCATE(ScoreFileHeaderInf, sizeof(ScoreFileHeaderInf));
        memset(scores->file, 0, sizeof(ScoreFileHeaderInf));
        scores->file->signature = ScoreFileHeaderInf::Signature;
        scores->file->version = ScoreFileHeaderInf::Version;
        scores->file->state20 = 256;
        scores->file->cardSize = sizeof(CardRecord);
        scores->file->tableSize = sizeof(CharaScoreInf);
        scores->file->systemSize = sizeof(ScoreSystemInf);
        scores->file->dataSize = sizeof(ScoreDataInf);
    }
    else
    {
        if (scores->file->signature != ScoreFileHeaderInf::Signature ||
            scores->file->version != ScoreFileHeaderInf::Version ||
            scores->file->compressedSize != int(scores->fileSize - sizeof(ScoreFileHeaderInf)) ||
            scores->file->cardSize != sizeof(CardRecord) ||
            scores->file->tableSize != sizeof(CharaScoreInf) ||
            scores->file->systemSize != sizeof(ScoreSystemInf) ||
            scores->file->dataSize != sizeof(ScoreDataInf))
        {
            DebugPrint("Attention : ScoreFile の Version が変わったので作り直しました\n");
            goto init;
        }
        decode((BYTE *)&scores->file[1], scores->file->compressedSize, 0xac, 0x35, 0x10,
               scores->file->compressedSize);
        auto compressed = (BYTE *)&scores->file[1];
        scores->data = ALLOCATE(ScoreChunkInf, scores->file->originalSize * 4);
        Pbg::Decode(compressed, scores->file->compressedSize, (BYTE *)scores->data,
                    scores->file->originalSize);
        int remaining = scores->file->originalSize;
        auto chunk = scores->data;
        while (remaining > 0)
        {
            if (chunk->type == 'RC')
            {
                if (chunk->version == 1 &&
                    chunk->getSum(sizeof(CharaScoreInf)) == chunk->chunkChecksum &&
                    chunk->size == sizeof(CharaScoreInf))
                {
                    auto table = static_cast<CharaScoreInf *>(chunk);
                    if (table->player != 2)
                        scores->scores[table->player][table->stone] = *table;
                    else
                        scores->current = *table;
                }
            }
            else if (chunk->type == 'TS')
            {
                if (chunk->version == 2 &&
                    chunk->getSum(sizeof(ScoreSystemInf)) == chunk->chunkChecksum &&
                    chunk->size == sizeof(ScoreSystemInf))
                {
                    scores->system = *static_cast<ScoreSystemInf *>(chunk);
                }
            }
            else
            {
                DebugPrint("error ScoreFile Data Error\n");
                break;
            }
            remaining -= chunk->size;
            if (remaining < 0)
            {
                DebugPrint("error ScoreFile Data Error\n");
                break;
            }
            chunk = (ScoreChunkInf *)((BYTE *)chunk + chunk->size);
        }
    }
    return 0;
}

int ScoreInf::SaveData(const char *filename, ScoreDataInf *scores)
{
    if (!scores->file)
        return -1;

    char *buffer = ALLOCATE(char, 2 * 1024 * 1024);
    int size = 0;
    memcpy(buffer + size, scores->file, sizeof(ScoreFileHeaderInf));
    size += sizeof(ScoreFileHeaderInf);
    for (auto player : CharacterType{})
    {
        for (auto stone : StoneType{})
        {
            if (scores->scores[player][stone].type == 'RC')
            {
                scores->scores[player][stone].player = player;
                scores->scores[player][stone].stone = stone;
                scores->scores[player][stone].chunkChecksum =
                    scores->scores[player][stone].getSum(sizeof(CharaScoreInf));
                memcpy(buffer + size, &scores->scores[player][stone], sizeof(CharaScoreInf));
                size += sizeof(CharaScoreInf);
            }
        }
    }
    scores->current.player = 2;
    scores->current.chunkChecksum = scores->current.getSum(sizeof(CharaScoreInf));
    memcpy(buffer + size, &scores->current, sizeof(CharaScoreInf));
    size += sizeof(CharaScoreInf);
    scores->system.chunkChecksum = scores->system.getSum(sizeof(ScoreSystemInf));
    memcpy(buffer + size, &scores->system, sizeof(ScoreSystemInf));
    size += sizeof(ScoreSystemInf);

    auto file = (ScoreFileHeaderInf *)buffer;
    scores->file->originalSize = size - sizeof(ScoreFileHeaderInf);
    auto compressed =
        Pbg::Encode((BYTE *)&file[1], scores->file->originalSize, &scores->file->compressedSize);
    scores->file->fileSize = scores->file->compressedSize + sizeof(ScoreFileHeaderInf);
    encode(compressed, scores->file->compressedSize, 0xac, 0x35, 0x10,
           scores->file->compressedSize);
    {
        std::filesystem::path path(g_Main.dataPath);
        path /= filename;
        std::string output = path.string();
        const char *name = output.c_str();
        if (fileInitWrite(name))
        {
            g_Log.addLogError("error : スコアファイルが書き込めない\n");
            FREE_OBJECT(compressed);
            FREE_OBJECT(buffer);
            return -1;
        }
        fileWrite(scores->file, sizeof(ScoreFileHeaderInf));
        fileWrite(compressed, scores->file->compressedSize);
        fileClose();
        FREE_OBJECT(compressed);
    }
    FREE_OBJECT(buffer);
    return 0;
}

int ScoreInf::Restore()
{
    auto dest = &data;
    memcpy(dest->scores, backup.scores, sizeof(backup.scores) + sizeof(backup.current));
    memcpy(&dest->system, &backup.system, sizeof(backup.system));
    int result = AcquireData(dest);
    Backup();
    return result;
}

int ScoreInf::Backup()
{
    memcpy(backup.scores, data.scores, sizeof(data.scores) + sizeof(data.current));
    memcpy(&backup.system, &data.system, sizeof(data.system));
    return 0;
}

int ScoreInf::Save()
{
    worker.Join();
    worker.Start(this, &ScoreInf::SaveThread, nullptr);
    return 0;
}

unsigned ScoreChunkInf::getSum(int length)
{
    auto data = reinterpret_cast<const BYTE *>(this) + 8;
    unsigned sum = 0;
    for (int i = 0; i < length - 8; ++i)
        sum += data[i];
    return sum;
}
