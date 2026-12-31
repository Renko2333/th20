#include "core/stdafx.h"
#include "replay.h"
#include "../core/filectrl.h"
#include "../pack/LzssUtil.h"
#include <filesystem>
#include "../core/pad.h"
#include "../core/main.h"
#include "../core/random.h"
#include "../core/sound.h"
#include "game.h"
#include "fps.h"
#include "pause.h"
#include "mother.h"
#include "ascii.h"
#include "scoretext.h"
#include "weaponstone.h"

ReplayInf *g_Replay;

ReplayInf::~ReplayInf()
{
    DELETE_OBJECT_NO_CLEAR(file);
    for (int i = 0; i < 8; ++i)
        clearBlocks(i);

    DELETE_OBJECT(header);
    for (int i = 0; i < 8; ++i)
    {
        DELETE_OBJECT(recorded[i]);
    }

    if (calc)
        g_Func->deleteFunc(calc);
    if (calc2)
        g_Func->deleteFunc(calc2);
    if (draw)
        g_Func->deleteFunc(draw);
    if (this == g_Replay)
        g_Replay = nullptr;
}

int ReplayInf::Init(ReplayMode type, const char *path)
{
    mode = type;
    if (mode == REPLAY_RECORD)
    {
        blocks[g_GameData.getStage()].InitLinks();
        file = NEW_OBJECT(ReplayFileHeaderInf);

        file->fileHeaderSize = sizeof(ReplayFileHeaderInf);
        file->dataHeaderSize = sizeof(ReplayDataHeaderInf);
        file->stageHeaderSize = sizeof(ReplayStageDataHeaderInf);

        header = NEW_OBJECT(ReplayDataHeaderInf);
        recorded[g_GameData.getStage()] = NEW_OBJECT(ReplayStageDataHeaderInf);
        auto record = recorded[g_GameData.getStage()];

        header->character = g_GameData.getCharacter();
        for (auto i : StoneSlot{})
        {
            header->stones[i] = getCharaData(0)->getWeapon(i);
            header->enabled[i] = getCharaData(0)->isEnabled(i);
        }
        header->difficulty = g_GameData.getDifficulty();
        header->flags.practice = g_GameData.isPractice();
        header->flags.spellPractice = g_GameData.isSpellPractice() ? 1 : 0;
        header->card = g_GameData.getStageCard();
        if (g_Game)
        {
            header->config = g_Game->config;
        }

        record->stage = (short)g_GameData.getStage();
        record->seed = g_GameRandom.GetSeed();
        DebugPrint("RandomSeed %d\n", record->seed);
        g_GameRandom.ResetCount();
        record->flags.gameStart = isGameStart();
        if (isGameStart())
        {
            record->point.x = 0;
            record->point.y = 0;
        }

        record->start.play = *getGamePlayData();
        for (int i = 0; i < 20; ++i)
        {
            record->cardTimes[i] = 0xdeaddead * i;
        }
        header->continues = g_GameData.getContinues();

        calc = createCalcFuncStop(21, calcRecordFunc, this);
        calc2 = createCalcFuncStop(46, calcSkipFunc, this);
        draw = createDrawFuncStop(91, drawFunc, this);
        stage = g_GameData.getStage();
        frame = -1;
    }
    else if (mode == REPLAY_PLAYBACK)
    {
        if (Load(path))
        {
            return -1;
        }

        g_Game->config = header->config;
        auto currentStage = &stages[g_GameData.getStage()];
        auto record = currentStage->header;
        currentStage->Sync();
        g_GameData.setCharacter(header->character);
        {
            int j = 0;
            for (auto i : StoneSlot{})
            {
                getCharaData(0)->setStoneType(i, header->stones[j++]);
            }
        }
        getWeaponStone(0)->createWeapons(getCharaData(0)->getCharacter());
        g_GameData.setRank(header->difficulty);
        g_GameRandom.Init(record->seed);
        DebugPrint("RandomSeed %d\n", record->seed);
        g_GameRandom.ResetCount();
        *getGamePlayData() = record->start.play;
        if (g_GameData.getStageCard() >= 0)
        {
            g_GameData.setMode(GameDataInf::SpellPractice);
        }
        else
        {
            g_GameData.setMode(GameDataInf::Normal);
        }

        calc = createCalcFuncStop(21, calcPlayFunc, this);
        calc2 = createCalcFuncStop(46, calcSkipFunc, this);
        draw = createDrawFuncStop(91, drawFunc, this);
        stage = -1;
    }
    else if (mode == REPLAY_LOAD_ONLY)
    {
        if (Load(path))
        {
            return -1;
        }
    }
    return 0;
}

void ReplayInf::clearBlocks(int index)
{
    auto item = blocks[index].Next();
    while (item)
    {
        auto next = item->Next();
        DELETE_OBJECT_NO_CLEAR(item->getData());
        item = next;
    }
}

int ReplayInf::calcRecordFunc(void *p)
{
    return static_cast<ReplayInf *>(p)->CalcRecord();
}

int ReplayInf::calcPlayFunc(void *p)
{
    return static_cast<ReplayInf *>(p)->CalcPlay();
}

ReplayInf *startReplay(ReplayMode mode, const char *path)
{
    auto replay = NEW_OBJECT(ReplayInf);
    if (replay->Init(mode, path))
    {
        goto error;
    }

    g_Replay = replay;
    return replay;

error:
    if (replay)
    {
        DELETE_OBJECT(replay);
    }
    return nullptr;
}

ReplayInf *startReadReplay(const char *name)
{
    auto replay = NEW_OBJECT(ReplayInf);
    if (replay->Init(REPLAY_LOAD_ONLY, name))
    {
        DELETE_OBJECT(replay);
        return nullptr;
    }
    return replay;
}

void PadInf::setPlayInput()
{
    unsigned bit = 1;
    unsigned keys = gameKey;
    gameRepeat = 0;
    gameLongPress = 0;

    for (unsigned i = 0; i < KeyCount; i++, keys >>= 1, bit <<= 1)
    {
        if (keys & 1)
        {
            gameCount[i]++;
            gameHeld[i]++;

            if (gameCount[i] >= 8)
            {
                gameLongPress |= bit;
            }

            if (gameCount[i] >= 26)
            {
                gameRepeat |= bit;
                gameCount[i] -= 8;
            }
        }
        else
        {
            gameCount[i] = 0;
            gameHeld[i] = 0;
        }
    }

    gamePress = (gameKey ^ gameLast) & gameKey;
    gameRelease = (gameKey ^ gameLast) & ~gameKey;
}

int ReplayRecDataInf::WriteSpeed(BYTE value)
{
    *speed = value;
    ++speed;

    return (speed - &speeds[0] >= Capacity / FpsInterval) ? 1 : 0;
}

int ReplayRecDataInf::WriteFrame(
    unsigned short keys,
    unsigned short press,
    unsigned short release)
{
    frame->keys = keys;
    frame->press = press;
    frame->release = release;
    ++frame;

    return (frame - &frames[0] >= Capacity) ? 1 : 0;
}

int ReplayInf::CalcRecord()
{
    if (!g_Game)
    {
        return FUNC_NEXT;
    }

    g_PadData[0].gameLast = g_PadData[0].gameKey;
    g_PadData[0].gameKey = g_PadData[0].key & PAD_GAME_MASK;
    g_PadData[0].setPlayInput();

    if (g_Mother.config.flags.holdShotForSlow &&
        PAD_HELD(0, PAD_SHOT) && PAD_HOLD_FRAMES(0, PAD_SHOT_BIT) >= 10)
    {
        g_PadData[0].gameKey |= PAD_SLOW;
    }

    if (frame < 0)
    {
        return FUNC_NEXT;
    }

    if (frame % ReplayRecDataInf::FpsInterval == 0)
    {
        current->getData()->WriteSpeed(
            g_FPS->GetFPS() + .5f >= 256
                ? 255
                : BYTE(g_FPS->GetFPS() + .5f));
    }

    if (current->getData()->WriteFrame(
            (unsigned short)g_PadData[0].gameKey,
            (unsigned short)g_PadData[0].gamePress,
            (unsigned short)g_PadData[0].gameRelease))
    {
        current = newBlock(g_GameData.getStage());
    }
    ++frame;

    return FUNC_NEXT;
}

void ReplayInf::resetPlayback()
{
    playFlags.ended = 0;
}

int ReplayInf::CalcPlay()
{
    if (!g_Game)
    {
        return FUNC_NEXT;
    }

    if (isStopped())
    {
        return FUNC_NEXT;
    }

    if (stages[stage].index < 0)
    {
        g_PadData[0].gameKey = 0;
        g_PadData[0].gamePress = 0;
        g_PadData[0].gameRelease = 0;

        return FUNC_NEXT;
    }

    if (stage >= 0)
    {
        g_PadData[0].gameLast = g_PadData[0].gameKey;

        if (stages[stage].index <
            stages[stage].header->frameCount)
        {
            if (stages[stage].frame->keys ==
                    ReplayFrameDataInf::End &&
                stages[stage].frame->press ==
                    ReplayFrameDataInf::End &&
                stages[stage].frame->release ==
                    ReplayFrameDataInf::End)
            {
                g_PadData[0].gameKey = 0;
                g_PadData[0].gamePress = 0;
                g_PadData[0].gameRelease = 0;
                g_Pause->OpenReplayEnd();
                stage = -1;

                return FUNC_NEXT;
            }

            g_PadData[0].gameKey = stages[stage].frame->keys;
            g_PadData[0].gamePress = stages[stage].frame->press;
            g_PadData[0].gameRelease =
                stages[stage].frame->release;
            g_PadData[0].setPlayInput();
            fps = *stages[stage].speed;
            stages[stage].frame++;

            if (frame % ReplayRecDataInf::FpsInterval == 0)
            {
                stages[stage].speed++;
            }
        }
        else
        {
            g_PadData[0].gameKey = 0;
            g_PadData[0].gamePress = 0;
            g_PadData[0].gameRelease = 0;
        }

        stages[stage].index++;
    }
    else
    {
        g_PadData[0].gameKey = 0;
        g_PadData[0].gamePress = 0;
        g_PadData[0].gameRelease = 0;
    }
    ++frame;

    return FUNC_NEXT;
}

int ReplayInf::calcSkipFunc(void *p)
{
    if (g_Game && g_Game->isLoading())
    {
        return FUNC_NEXT;
    }

    return static_cast<ReplayInf *>(p)->CalcSkip();
}

int ReplayInf::CalcSkip()
{
    if (!g_Game)
    {
        return FUNC_NEXT;
    }

    if (mode == REPLAY_PLAYBACK)
    {
        if (PAD_KEY(0, PAD_SKIP) || PAD_KEY(0, PAD_SHOT))
        {
            fastForwarding = 1;

            if (frame % 8)
            {
                return FUNC_RESTART;
            }
        }
        else
        {
            if (fastForwarding)
            {
                g_Sound.seek(
                    (getGamePlayData()->getCounterStage() - 8) /
                    60.);
            }

            fastForwarding = 0;
        }
    }

    return FUNC_NEXT;
}

int ReplayInf::drawFunc(void *p)
{
    if (g_Game && g_Game->isLoading())
    {
        return FUNC_NEXT;
    }

    return static_cast<ReplayInf *>(p)->Draw();
}

int ReplayInf::Draw()
{
    if (!g_Game)
    {
        return FUNC_NEXT;
    }

    if (mode == REPLAY_RECORD)
    {
    }
    else if (mode == REPLAY_PLAYBACK)
    {
        FVector pos(383, 450, 0);
        g_Ascii->setColor(
            fps < 30.f   ? 0xff5050ff
            : fps < 50.f ? 0xffa0a0ff
                         : 0xffffffff);
        g_Ascii->Printf(pos, "%3d", fps);
        g_Ascii->setColor(0xffffffff);
    }

    return FUNC_NEXT;
}

int ReplayInf::Save(
    const char *path,
    const char *name,
    int,
    int finish)
{
    int first = 0;

    int last = 0;
    strcpy_s(header->name, 9, name);

    for (int i = int(strlen(name)); i < 8; ++i)
    {
        header->name[i] = ' ';
    }

    if (!playFlags.saved && finish)
    {
        if (current->getData()->WriteFrame(
                ReplayFrameDataInf::End,
                ReplayFrameDataInf::End,
                ReplayFrameDataInf::End))
        {
            current = newBlock(stage);
        }
    }

    int size = sizeof(ReplayDataHeaderInf);

    int stageCount = 0;

    for (int i = 0; i < 8; ++i)
    {
        if (!recorded[i])
        {
            continue;
        }

        if (!first)
        {
            first = i;
        }

        last = i;

        if (!playFlags.saved)
        {
            recorded[i]->size = 0;
        }

        size += sizeof(ReplayStageDataHeaderInf);

        auto item = blocks[i].Next();

        while (item)
        {
            size += item->getData()->getSize();

            if (!playFlags.saved)
            {
                recorded[i]->size += item->getData()->getSize();
                recorded[i]->frameCount +=
                    item->getData()->getFrameCount();
            }

            item = item->Next();
        }
        ++stageCount;
    }

    header->stageCount = stageCount;
    header->score = g_GameData.getSumScore();
    header->slow = g_FPS->getSlowRate();

    void *data = ALLOCATE(void, size);
    size = 0;
    memcpy((BYTE *)data + size, header, sizeof(ReplayDataHeaderInf));
    size += sizeof(ReplayDataHeaderInf);

    for (int i = 0; i < 8; ++i)
    {
        if (!recorded[i])
        {
            continue;
        }
        memcpy((BYTE *)data + size, recorded[i],
               sizeof(ReplayStageDataHeaderInf));
        size += sizeof(ReplayStageDataHeaderInf);

        auto item = blocks[i].Next();
        ReplayRecDataInf *block;
        while (item)
        {
            block = item->getData();
            memcpy((BYTE *)data + size, &block->frames[0],
                   block->getSizeKeys());
            size += block->getSizeKeys();
            item = item->Next();
        }

        item = blocks[i].Next();
        while (item)
        {
            block = item->getData();
            memcpy((BYTE *)data + size, &block->speeds[0], block->getSizeFPS());
            size += block->getSizeFPS();
            item = item->Next();
        }
    }

    int compressedSize;
    auto compressed = Pbg::Encode((BYTE *)data, size, &compressedSize);
    FREE_OBJECT(data);
    encode(compressed, compressedSize, 0x7d, 0x3a, 0x100, compressedSize);
    encode(compressed, compressedSize, 0x5c, 0xe1, 0x400, compressedSize);
    file->originalSize = size;
    file->compressedSize = compressedSize;
    file->userOffset = file->compressedSize + sizeof(ReplayFileHeaderInf);
    {
        std::filesystem::path dest(g_Main.dataPath);
        dest /= "replay";
        dest /= path;
        std::string output = dest.string();
        const char *outputName = output.c_str();
        fileInitWrite(outputName);
        fileWrite(file, sizeof(ReplayFileHeaderInf));
        fileWrite(compressed, compressedSize);
        FREE_OBJECT(compressed);
    }
    auto buffer = ALLOCATE(char, 65535);
    memset(buffer, 0, 65535);
    auto user = (ReplayUserInf *)buffer;
    user->Init();
    user->type = ReplayUserInf::Info;
    char *text = (char *)&user[1];
    text += sprintf_s(text, 60000, "%s リプレイファイル情報\r\n", "東方錦上京");
    text += sprintf_s(text, 60000, "Version %s\r\n", "1.00c");
    text += sprintf_s(text, 60000, "Name %s\r\n", header->name);
    std::tm date = {};
    localtime_s(&date, &header->date);
    text += sprintf_s(text, 60000, "Date %.2d/%.2d/%.2d %.2d:%.2d\r\n",
                      date.tm_year % 100, date.tm_mon + 1, date.tm_mday,
                      date.tm_hour, date.tm_min);
    text +=
        sprintf_s(text, 60000, "Chara %s\r\n",
                  g_CharacterNames[header->character * STONE_TYPE_COUNT + header->stones[STONE_MAIN]]);
    text += sprintf_s(text, 60000, "Rank %s\r\n",
                      g_DifficultyNames[header->difficulty]);
    if (header->lastStage > 7)
    {
        if (first == 7)
        {
            text += sprintf_s(text, 60000, "Extra Stage Clear\r\n");
        }
        else
        {
            text += sprintf_s(text, 60000, "Stage All Clear\r\n");
        }
    }
    else if (first == last)
    {
        if (first == 7)
        {
            text += sprintf_s(text, 60000, "Extra Stage\r\n");
        }
        else
        {
            text += sprintf_s(text, 60000, "Stage %d\r\n", first);
        }
    }
    else
    {
        text += sprintf_s(text, 60000, "Stage %d ～ %d\r\n", first, last);
    }
    text += sprintf_s(text, 60000, "Score %llu\r\n", header->score);
    text += sprintf_s(text, 60000, "Slow Rate %2.2f\r\n", header->slow);
    ++text;
    if ((text - buffer) % 4)
    {
        text += 4 - (text - buffer) % 4;
    }
    user->size = int(text - buffer);
    fileWrite(buffer, int(text - buffer));

    memset(buffer, 0, 65535);
    user = (ReplayUserInf *)buffer;
    user->Init();
    user->type = ReplayUserInf::Comment;
    text = (char *)&user[1];
    text += sprintf_s(text, 60000, "コメントを書けます");
    ++text;
    if ((text - buffer) % 4)
    {
        text += 4 - (text - buffer) % 4;
    }
    user->size = int(text - buffer);
    fileWrite(buffer, int(text - buffer));
    FREE_OBJECT(buffer);
    fileClose();
    playFlags.saved = 1;
    return 0;
}

const char *ReplayInf::getUserNo()
{
    static char number[5];
    memcpy(number, &filename[7], 4);
    number[4] = 0;
    return number;
}

int ReplayInf::Load(const char *path)
{
    strcpy_s(filename, 256, path);
    std::filesystem::path source(g_Main.dataPath);
    source /= "replay";
    source /= path;
    std::string input = source.string();
    const char *name = input.c_str();

    BYTE *compressed = nullptr;
    if (!g_GameData.hasFlag5())
    {
        if (!fileExists(name))
        {
            goto error;
        }
        if (fileOpen(name))
        {
            goto error;
        }
        file = (ReplayFileHeaderInf *)fileLoad(sizeof(ReplayFileHeaderInf));
        if (file->signature != ReplayFileHeaderInf::Signature ||
            file->version != ReplayFileHeaderInf::Version ||
            file->fileHeaderSize != sizeof(ReplayFileHeaderInf) ||
            file->dataHeaderSize != sizeof(ReplayDataHeaderInf) ||
            file->stageHeaderSize != sizeof(ReplayStageDataHeaderInf))
        {
            DebugPrint("Attention : リプレイファイルのバージョンが違います\n");
            fileClose();
            goto error;
        }
        compressed = (BYTE *)fileLoad(file->compressedSize);
        fileClose();
    }
    else
    {
        unsigned size;
        file = (ReplayFileHeaderInf *)fileLoad(path, &size, 0);
        compressed = (BYTE *)&file[1];
    }

    loaded = ALLOCATE(ReplayFrameDataInf, file->originalSize);
    decode(compressed, file->compressedSize, 0x5c, 0xe1, 0x400,
           file->compressedSize);
    decode(compressed, file->compressedSize, 0x7d, 0x3a, 0x100,
           file->compressedSize);
    Pbg::Decode(compressed, file->compressedSize, (BYTE *)loaded,
                file->originalSize);
    header = (ReplayDataHeaderInf *)loaded;
    {
        auto part = (ReplayStageDataHeaderInf *)&header[1];
        for (int i = 0; i < (header->stageCount >= 8 ? 6 : header->stageCount);
             ++i)
        {
            stages[part->stage].header = part;
            stages[part->stage].frames = (ReplayFrameDataInf *)&part[1];
            stages[part->stage].speeds =
                (BYTE *)&stages[part->stage].frames[part->frameCount];
            part =
                (ReplayStageDataHeaderInf *)((BYTE *)part + part->size +
                                             sizeof(ReplayStageDataHeaderInf));
        }
    }
    if (!g_GameData.hasFlag5())
    {
        FREE_OBJECT(compressed);
    }
    return 0;
error:
    return -1;
}

int ReplayInf::CalcSummary(int cleared)
{
    std::time(&header->date);
    header->lastStage = cleared ? cleared + 7 : g_GameData.getStage();
    return 0;
}

void ReplayPlayInf::Sync()
{
    frame = frames;
    speed = speeds;
    index = -1;
}

void ReplayPlayInf::Start()
{
    frame = frames;
    speed = speeds;
    index = 0;
}

void ReplayInf::Play()
{
    if (calc)
    {
        calc->setFuncActive();
    }
    if (calc2)
    {
        calc2->setFuncActive();
    }
    if (draw)
    {
        draw->setFuncActive();
    }

    g_PadData[0].ResetRepeat();

    if (mode == REPLAY_RECORD)
    {
        auto record = recorded[g_GameData.getStage()];
        clearBlocks(g_GameData.getStage());
        current = newBlock(g_GameData.getStage());
        record->start.play = *getGamePlayData();
        record->point = getPlayer(0)->getPoint();
        record->focused = getPlayer(0)->getFocus();
        frame = 0;
    }
    else if (mode == REPLAY_PLAYBACK)
    {
        auto record = stages[g_GameData.getStage()].header;
        stage = g_GameData.getStage();
        *getGamePlayData() = record->start.play;
        getPlayer(0)->setInputPoint(record->point);
        getPlayer(0)->setFocused(record->focused ? true : false);
        getPlayer(0)->resetHistory();
        stages[g_GameData.getStage()].Start();
        getPlayer(0)->OptionCalc(-1);
        resetPlayback();
    }
    frame = 0;
}

void ReplayInf::Stop()
{
    if (calc2)
    {
        calc2->resetFuncActive();
    }
    if (draw)
    {
        draw->resetFuncActive();
    }
}

void ReplayInf::setStage()
{
    if (mode == REPLAY_RECORD)
    {
        recorded[g_GameData.getStage()] = NEW_OBJECT(ReplayStageDataHeaderInf);
        auto record = recorded[g_GameData.getStage()];
        record->seed = g_GameRandom.GetSeed();
        g_EffectRandom.Init(record->seed);
        g_GameRandom.ResetCount();
        record->stage = (short)g_GameData.getStage();
        record->flags.gameStart = isGameStart();
    }
    else if (mode == REPLAY_PLAYBACK)
    {
        auto next = &stages[g_GameData.getStage()];
        auto record = next->header;
        next->Sync();
        g_GameRandom.Init(record->seed);
        g_EffectRandom.Init(record->seed);
        g_GameRandom.ResetCount();
    }
}
