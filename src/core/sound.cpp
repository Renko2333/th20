#include "core/stdafx.h"
#include "sound.h"
#include "zwave.h"
#include "log.h"
#include "main.h"
#include "filectrl.h"
#include "memory.h"
#include "../game/mother.h"
#include <crtdbg.h>

SoundCtrlInf g_Sound;

static const char *sampleNames[SE_SAMPLE_COUNT] = {
    "se_plst00.wav",   "se_enep00.wav",   "se_pldead00.wav", "se_power0.wav",
    "se_power1.wav",   "se_tan00.wav",    "se_tan01.wav",    "se_tan02.wav",
    "se_ok00.wav",     "se_cancel00.wav", "se_select00.wav", "se_gun00.wav",
    "se_cat00.wav",    "se_lazer00.wav",  "se_lazer01.wav",  "se_enep01.wav",
    "se_damage00.wav", "se_item00.wav",   "se_kira00.wav",   "se_kira01.wav",
    "se_kira02.wav",   "se_timeout.wav",  "se_graze.wav",    "se_powerup.wav",
    "se_pause.wav",    "se_cardget.wav",  "se_damage01.wav", "se_timeout2.wav",
    "se_invalid.wav",  "se_slash.wav",    "se_ch00.wav",     "se_ch01.wav",
    "se_extend.wav",   "se_cardget.wav",  "se_nep00.wav",    "se_bonus.wav",
    "se_bonus2.wav",   "se_enep02.wav",   "se_lazer02.wav",  "se_nodamage.wav",
    "se_boon00.wav",   "se_don00.wav",    "se_boon01.wav",   "se_ch02.wav",
    "se_ch03.wav",     "se_extend2.wav",  "se_pin00.wav",    "se_pin01.wav",
    "se_lgods1.wav",   "se_lgods2.wav",   "se_lgods3.wav",   "se_lgods4.wav",
    "se_lgodsget.wav", "se_msl.wav",      "se_msl2.wav",     "se_pldead01.wav",
    "se_heal.wav",     "se_msl3.wav",     "se_fault.wav",    "se_noise.wav",
    "se_etbreak.wav",  "se_tan03.wav",    "se_wolf.wav",     "se_bonus4.wav",
    "se_big.wav",      "se_item01.wav",   "se_release.wav",  "se_changeitem.wav",
    "se_trophy.wav",   "se_warpl.wav",    "se_warpr.wav",    "se_notice.wav"};

SoundCtrlInf::SoundCtrlInf() noexcept
{
    for (int i = 0; i < SE_COUNT; ++i)
    {
        effects[i].Init(i);
    }
}

void SoundBufferInf::Init(int index)
{
    priority = -1;
    SoundSetting *p = g_SoundSettings;
    while (p)
    {
        if (p->id == index)
        {
            break;
        }
        ++p;
    }
    setting = p;
    id = index;
}

int SoundBufferInf::InitBuffer()
{
    if (!g_Sound.isAvailable())
    {
        return 0;
    }
    if (buffer)
    {
        buffer->Release();
        buffer = nullptr;
    }
    int source = setting->sample;
    if (!g_Sound.uses[source])
    {
        buffer = g_Sound.samples[source];
    }
    else
    {
        g_Sound.GetDevice()->DuplicateSoundBuffer(g_Sound.samples[source], &buffer);
    }
    ++g_Sound.uses[source];
    return 0;
}

void SoundBufferInf::Release()
{
    if (buffer)
    {
        buffer->Release();
        buffer = nullptr;
    }
}

void SoundBufferInf::PlaySE(int value)
{
    if (!buffer)
    {
        return;
    }
    buffer->Stop();
    buffer->SetCurrentPosition(0);
    buffer->SetPan(value);
    pan = value;

    float volume = float(g_Sound.effectVolume) / 100.0f;
    if (g_Sound.effectVolume)
    {
        volume = 1.0f - volume;
        volume = volume * volume * volume;
        volume = 1.0f - volume;
        buffer->SetVolume(int((setting->volume + 5000) * volume) - 5000);
    }
    else
    {
        buffer->SetVolume(DSBVOLUME_MIN);
    }
    buffer->Play(0, 0, setting->playFlags);
}

void SoundBufferInf::Stop()
{
    wasPlaying = 0;
    if (buffer)
    {
        DWORD status;
        wasPlaying = buffer->GetStatus(&status);
        wasPlaying = status & DSBSTATUS_PLAYING;
        buffer->Stop();
    }
}

int SoundCtrlInf::LoadBGMFormat(const char *path)
{
    formatData = (WaveInfo *)fileLoad(path, nullptr, 0);
    return !formatData ? -1 : 0;
}

int SoundCtrlInf::SetVolume()
{
    for (auto &request : requests)
    {
        request.id = -1;
    }
    if (!manager)
    {
        return -1;
    }
    if (!device)
    {
        return 0;
    }
    musicVolume = g_Mother.config.musicVolume;
    effectVolume = g_Mother.config.effectVolume;

    float volume = float(musicVolume) / 100.0f;
    if (effectVolume)
    {
        volume = 1.0f - volume;
        volume *= volume;
        volume *= volume;
        volume = 1.0f - volume;
        level = int(5000.0f * volume) - 5000;
    }
    else
    {
        level = DSBVOLUME_MIN;
    }
    level = level * 9 / 10;
    return 0;
}

void SoundCtrlInf::Play(int id, int pan)
{
    int priority = g_SoundSettings[id].priority;

    int i = 0;
    for (auto &request : requests)
    {
        if (request.id < 0)
        {
            break;
        }
        if (request.id == id)
        {
            if (request.count < SERequest::MaxCount && request.count >= 0)
            {
                request.pan[request.count] = pan;
                ++request.count;
            }
            return;
        }
        ++i;
    }

    if (i >= RequestCount)
    {
        return;
    }

    requests.at(i).id = id;
    requests[i].pan[0] = pan;
    requests[i].count = 1;
    effects[id].SetPriority(priority);
}

void SoundCtrlInf::Play(int id, float x)
{
    Play(id, int(x * 1000.0f / 192.0f));
}

void SoundCtrlInf::setPan(int id, float x)
{
    int pan = int(x * 1000.0f / 192.0f);
    effects[id].setPan(pan);
}

void SoundCtrlInf::Stop(int id)
{
    if (id < 0)
    {
        for (int i = 0; i < SE_COUNT; ++i)
        {
            effects[i].Stop();
        }
        return;
    }
    int i = 0;
    for (auto &request : requests)
    {
        if (request.id < 0)
        {
            break;
        }
        if (request.id == id)
        {
            request.count = -1;
            return;
        }
        ++i;
    }

    if (i >= RequestCount)
    {
        return;
    }

    requests[i].id = id;
    requests[i].count = -1;
}

void SoundCtrlInf::deleteData(int index)
{
    FREE_OBJECT(files[index].data);
}

int SoundCtrlInf::Init(HWND hwnd)
{
    requests.fill({-1});
    manager = NEW_OBJECT(CSoundManager);

    if (FAILED(manager->Initialize(hwnd, DSSCL_PRIORITY, 2, 44100, 16)))
    {
        g_Log.addLog("DirectSound オブジェクトの初期化が失敗したよ\r\n");

        if (manager)
        {
            DELETE_OBJECT(manager);
        }

        return -1;
    }

    device = manager->GetDevice();
    notifyThread = nullptr;

    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_GLOBALFOCUS | DSBCAPS_LOCSOFTWARE;
    desc.dwBufferBytes = 32768;

    WAVEFORMATEX format;
    ZeroMemory(&format, sizeof(format));
    format.cbSize = 0;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 44100;
    format.nAvgBytesPerSec = 44100 * 4;
    format.nBlockAlign = 4;
    format.wBitsPerSample = 16;
    desc.lpwfxFormat = &format;

    if (FAILED(device->CreateSoundBuffer(&desc, &silentBuffer, nullptr)))
    {
        return -1;
    }

    void *ptr, *ptr2;

    DWORD size, size2;

    if (FAILED(silentBuffer->Lock(0, 32768, &ptr, &size, &ptr2, &size2, 0)))
    {
        return -1;
    }

    std::memset(ptr, 0, size);
    silentBuffer->Unlock(ptr, size, ptr2, size2);
    silentBuffer->Play(0, 0, DSBPLAY_LOOPING);

    musicVolume = 100;
    effectVolume = 100;
    SetTimer(hwnd, 0, 250, nullptr);
    window = hwnd;

    for (int i = 0; i < SE_SAMPLE_COUNT; i++)
    {
        if (g_Sound.PreLoad(i, sampleNames[i]))
        {
            g_Log.addLog(
                "error : Sound ファイルが読み込めない データを確認 %s\r\n",
                sampleNames[i]);
            return 1;
        }
    }

    for (auto &effect : g_Sound.effects)
    {
        if (effect.InitBuffer())
        {
            return -1;
        }
    }

    samples.fill(nullptr);
    g_Log.addLog("DirectSound は正常に初期化されました\r\n");
    return 0;
}

static char *SearchChunk(
    char *data,
    const char *type,
    DWORD *size,
    DWORD length)
{
    while (length > 0)
    {
        *size = *(DWORD *)&data[4];

        if (!std::strncmp(data, type, 4))
        {
            return &data[8];
        }

        length -= *size + 8;
        data += *size + 8;
    }

    return nullptr;
}

int SoundCtrlInf::PreLoad(int index, const char *path)
{
    char *file = (char *)fileLoad(path, nullptr, 0);

    if (!file)
    {
        return -1;
    }

    char *data = file;

    DWORD length;

    char *p;
    WAVEFORMATEX format;

    if (std::strncmp(data, "RIFF", 4))
    {
        goto error;
    }

    data += 4;
    length = *(DWORD *)data;
    data += 4;

    if (std::strncmp(data, "WAVE", 4))
    {
        goto error;
    }

    data += 4;

    DWORD size;
    p = SearchChunk(data, "fmt ", &size, length - 12);

    if (!p)
    {
        goto error;
    }

    format = *(WAVEFORMATEX *)p;
    p = SearchChunk(data, "data", &size, length - 12);

    if (!p)
    {
        goto error;
    }

    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_GLOBALFOCUS | DSBCAPS_LOCSOFTWARE |
                   DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN;
    desc.dwBufferBytes = size;
    desc.lpwfxFormat = &format;

    if (FAILED(g_Sound.GetDevice()
                   ->CreateSoundBuffer(&desc, &samples[index], nullptr)))
    {
        goto error;
    }

    void *ptr, *ptr2;

    DWORD bytes, bytes2;

    if (FAILED(samples[index]->Lock(0, size, &ptr, &bytes, &ptr2, &bytes2, 0)))
    {
        goto error;
    }

    std::memcpy(ptr, p, bytes);

    if (bytes2)
    {
        std::memcpy(ptr2, p + bytes, bytes2);
    }

    samples[index]->Unlock(ptr, bytes, ptr2, bytes2);
    FREE_OBJECT(file);
    DebugPrint("Create Sound Buffer %s\n", path);
    return 0;
error:
    FREE_OBJECT(file);
    return 0;
}

int SoundCtrlInf::StartStreaming(const char *path)
{
    strcpy_s(filename, 256, path);

    if (!manager)
    {
        return -1;
    }

    if (!device)
    {
        return -1;
    }

    DebugPrint("Streming BGM Start\r\n");
    StopStreaming();

    auto info = &formatData[0];

    DWORD block = info->format.nBlockAlign;

    DWORD rate = info->format.nSamplesPerSec;

    DWORD size = rate * 4 * block / 16;
    size -= size % block;
    notifyEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    notifyThread = CreateThread(
        nullptr,
        0,
        NotifyProc,
        g_Mother.window,
        0,
        &notifyThreadID);
    HRESULT hr = manager->CreateStreaming(
        &stream,
        path,
        DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_GETCURRENTPOSITION2,
        GUID_NULL,
        16,
        size,
        notifyEvent,
        info);
    if (FAILED(hr))
    {
        DebugPrint(
            "error : "
            "ストリーミング用サウンドバッファを作成出来ませんでした\r\n");
        return -1;
    }

    return 0;
}

int SoundCtrlInf::SearchWave(const char *path)
{
    int index = 0;

    char nameOnly[128];
    const char *p = std::strrchr(path, '/');

    if (!p)
    {
        p = std::strrchr(path, '\\');
    }

    if (!p)
    {
        strcpy_s(nameOnly, 128, path);
    }
    else
    {
        strcpy_s(nameOnly, 128, &p[1]);
    }

    while (formatData[index].name[0])
    {
        if (!std::strcmp(formatData[index].name, nameOnly))
        {
            break;
        }
        ++index;
    }

    if (!formatData[index].name[0])
    {
        index = 0;
    }

    return index;
}

int SoundCtrlInf::LoadNext(const char *path)
{
    if (!stream)
    {
        return -1;
    }

    int index = SearchWave(path);
    stream->ReOpen(&formatData[index], 0);
    DebugPrint("Streming BGM Reopen %d\r\n", index);
    strcpy_s(currentName, 256, path);
    return 0;
}

void SoundCtrlInf::FadeOut(float seconds)
{
    if (stream)
    {
        stream->FadeOut(seconds);
    }
}

int SoundCtrlInf::End()
{
    if (formatData)
    {
        FREE_OBJECT(formatData);
    }

    unsigned i;

    for (i = 0; i < SE_COUNT; ++i)
    {
        effects[i].Release();
    }

    if (!manager)
    {
        return 0;
    }

    KillTimer(window, 1);
    StopStreaming();
    device = nullptr;
    silentBuffer->Stop();

    if (silentBuffer)
    {
        silentBuffer->Release();
        silentBuffer = nullptr;
    }

    if (stream)
    {
        DELETE_OBJECT(stream);
    }

    if (manager)
    {
        DELETE_OBJECT(manager);
    }

    for (i = 0; i < files.size(); i++)
    {
        deleteData(i);
    }

    return 0;
}

int SoundCtrlInf::PreLoadBGM(int index, const char *path)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_FILE));

    if (files.size() <= unsigned(index))
    {
        files.resize(index + 1);
    }

    if (files[index].data && !std::strcmp(path, names[index]))
    {
        return 0;
    }

    strcpy_s(g_Sound.names[index], 256, path);

    if (!g_Mother.getPreloadBGM())
    {
        return 0;
    }

    if (!manager)
    {
        return 0;
    }

    deleteData(index);
    DebugPrint("Streming BGM PreLoad %d\r\n", index);
    WCHAR wide[MAX_PATH + 1] = {};
    MultiByteToWideChar(932, 0, filename, -1, wide, MAX_PATH);
    HANDLE handle = CreateFileW(
        wide,
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
        nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        DebugPrint("error : bgmfile is not find %s\r\n", filename);
        return -1;
    }

    int n = SearchWave(path);
    SetFilePointer(handle, formatData[n].offset, nullptr, FILE_BEGIN);

    auto buffer = ALLOCATE(char, formatData[n].size);

    if (!buffer)
    {
        CloseHandle(handle);
        DebugPrint("error : bgmfile is not find %s\r\n", filename);
        return -1;
    }

    DWORD read;
    ReadFile(handle, buffer, formatData[n].size, &read, nullptr);
    CloseHandle(handle);
    files[index].info = &formatData[n];
    files[index].data = buffer;
    files[index].start = (BYTE *)buffer;
    files[index].length = files[index].info->size;
    return 0;
}

int SoundCtrlInf::LoadBGMStream(int index)
{
    if (!manager)
    {
        return -1;
    }
    if (!g_Mother.config.soundMode)
    {
        return -1;
    }
    if (!device)
    {
        return -1;
    }
    if (!g_Mother.getPreloadBGM())
    {
        return LoadNext(names[index]);
    }
    if (files.size() <= unsigned(index))
    {
        files.resize(index + 1);
    }
    if (!files[index].data)
    {
        return -1;
    }
    strcpy_s(currentName, 256, names[index]);
    DebugPrint("Streming BGM Load no %d\r\n", index);
    DWORD block = files[index].info->format.nBlockAlign;
    DWORD rate = files[index].info->format.nSamplesPerSec;
    DWORD size = rate * 4 * block / 16;
    size -= size % block;
    notifyEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    notifyThread = CreateThread(
        nullptr,
        0,
        NotifyProc,
        g_Mother.window,
        0,
        &notifyThreadID);
    HRESULT hr = manager->CreateStreamingFromMemory(
        &stream,
        files[index].start,
        files[index].length,
        files[index].info,
        DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_GETCURRENTPOSITION2,
        GUID_NULL,
        16,
        size,
        notifyEvent);
    if (FAILED(hr))
    {
        DebugPrint(
            "error : "
            "ストリーミング用サウンドバッファを作成出来ませんでした\r\n");
        return -1;
    }
    DebugPrint("load comp\r\n");
    currentSlot = index;
    return 0;
}

void SoundCtrlInf::StopStreaming()
{
    if (stream)
    {
        DebugPrint("Streming BGM stop\r\n");
        stream->Stop(1);
        if (notifyThread)
        {
            PostThreadMessage(notifyThreadID, WM_QUIT, 0, 0);
            DebugPrint("stop m_dwNotifyThreadID\r\n");
            while (WaitForSingleObject(notifyThread, 256) != WAIT_OBJECT_0)
            {
                PostThreadMessage(notifyThreadID, WM_QUIT, 0, 0);
            }
            DebugPrint("stop comp\r\n");
            CloseHandle(notifyThread);
            CloseHandle(notifyEvent);
            notifyThread = nullptr;
        }
        if (stream)
        {
            DELETE_OBJECT(stream);
        }
    }
}

int SoundCtrlInf::Process()
{
    {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SOUND));
        if (!manager)
        {
            return 0;
        }
    }
    int i;
    auto request = &commands[0];
    int again;
retry: {
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SOUND));
    again = 0;
    switch (request->code)
    {
        case 8:
            if (stream)
            {
                stream->SetVolume(0);
            }
            break;
        case 1:
            if (g_Mother.getPreloadBGM())
            {
                DebugPrint("Sound : PreLoad Stage\r\n");
                if (!request->time)
                {
                    StopStreaming();
                    PreLoadBGM(request->param, request->name);
                    again = 1;
                    break;
                }
            }
            else
            {
                DebugPrint("Sound : PreLoad Stage\r\n");
                PreLoadBGM(request->param, request->name);
                again = 1;
                break;
            }
            request->time++;
            goto effectsOnly;
        case 2:
            if (g_Mother.getPreloadBGM() && request->param >= 0)
            {
                if (request->time == 0)
                {
                    DebugPrint("Sound : Load Stage\r\n");
                    if (LoadBGMStream(request->param))
                    {
                        break;
                    }
                }
                else if (request->time == 2)
                {
                    DebugPrint("Sound : Reset Stage\r\n");
                    if (stream)
                    {
                        if (FAILED(stream->Reset(0)))
                        {
                            break;
                        }
                    }
                }
                else if (request->time == 5)
                {
                    DebugPrint("Sound : Fill Buffer Stage\r\n");
                    auto buffer = stream->GetBuffer(0);
                    request->param =
                        stream->GetWaveFile()->GetInfo()->end ? 1 : 0;
                    if (FAILED(stream->FillBufferWithSound(
                            buffer,
                            request->param,
                            0)))
                    {
                        break;
                    }
                }
                else if (request->time == 7)
                {
                    DebugPrint("Sound : Play Stage\r\n");
                    stream->Play(0, DSBPLAY_LOOPING, 0);
                }
                else if (request->time >= 20)
                {
                    break;
                }
            }
            else
            {
                if (!stream)
                {
                    break;
                }
                if (request->time == 0)
                {
                    DebugPrint("Sound : Stop Stage\r\n");
                    stream->Stop(0);
                }
                else if (request->time == 1)
                {
                    if (stream->busy)
                    {
                        goto effectsOnly;
                    }
                    auto path = request->param >= 0 ? names[request->param]
                                                    : request->name;
                    strcpy_s(name, 256, path);
                    request->param = SearchWave(path);
                    DebugPrint("Sound : Recreate Stage\r\n");
                    stream->RecreateBuffers(&formatData[request->param]);
                }
                else if (request->time == 2)
                {
                    DebugPrint("Sound : ReOpen Stage\r\n");
                    stream->ReOpen(&formatData[request->param], 0);
                }
                else if (request->time == 3)
                {
                    DebugPrint("Sound : Fill Buffer Stage\r\n");
                    auto buffer = stream->GetBuffer(0);
                    stream->Reset(0);
                    request->param =
                        stream->GetWaveFile()->GetInfo()->end ? 1 : 0;
                    if (FAILED(stream->FillBufferWithSound(
                            buffer,
                            request->param,
                            0)))
                    {
                        break;
                    }
                }
                else if (request->time == 4)
                {
                    DebugPrint("Sound : Play Stage\r\n");
                    stream->Play(0, DSBPLAY_LOOPING, 0);
                }
                else if (request->time >= 7)
                {
                    break;
                }
            }
            request->time++;
            goto effectsOnly;
        case 4:
            if (!stream)
            {
                break;
            }
            if (request->time == 0)
            {
                DebugPrint("Sound : Stop Stage\r\n");
                stream->Stop(1);
            }
            else if (request->time == 1)
            {
                DebugPrint("Sound : Thread Stop Stage\r\n");
                if (!notifyThread)
                {
                    break;
                }
                PostThreadMessage(notifyThreadID, WM_QUIT, 0, 0);
            }
            else if (request->time == 2)
            {
                if (WaitForSingleObject(notifyThread, 256) != WAIT_OBJECT_0)
                {
                    DebugPrint("Sound : Thread Stop Wait Stage\r\n");
                    PostThreadMessage(notifyThreadID, WM_QUIT, 0, 0);
                    request->time--;
                }
                else
                {
                    notifyThread = nullptr;
                }
            }
            else if (request->time == 3)
            {
                DebugPrint("Sound : Handle Close Stage\r\n");
                CloseHandle(notifyThread);
                CloseHandle(notifyEvent);
                notifyThread = nullptr;
                if (stream)
                {
                    DELETE_OBJECT(stream);
                }
                stream = nullptr;
            }
            else if (request->time == 10)
            {
                break;
            }
            request->time++;
            goto effectsOnly;
        case 3:
            if (!stream)
            {
                break;
            }
            if (request->time == 0)
            {
                DebugPrint("Sound : Stop Stage\r\n");
                stream->Stop(1);
            }
            else if (request->time == 1)
            {
                break;
            }
            request->time++;
            goto effectsOnly;
        case 5:
            DebugPrint("Sound : Fade Out Stage %d\r\n", request->param);
            g_Sound.FadeOut(float(request->param));
            break;
        case 6:
            if (g_Mother.config.soundMode == 1 && stream)
            {
                if (stream->busy)
                {
                    DebugPrint("locked\n");
                    goto effectsOnly;
                }
                if (stream)
                {
                    stream->Pause();
                }
            }
            break;
        case 7:
            if (g_Mother.config.soundMode == 1 && stream)
            {
                if (stream->busy)
                {
                    goto effectsOnly;
                }
                if (stream)
                {
                    stream->UnPause();
                }
            }
            break;
        case 9:
            if (stream)
            {
                auto path = request->name;
                int index = SearchWave(path);
                stream->SetWave(&formatData[index]);
                break;
            }
            break;
        default:
            goto effectsOnly;
    }
    for (i = 0; i < 31; ++i, ++request)
    {
        if (!request->code)
        {
            break;
        }
        request[0] = request[1];
    }
}
    Sleep(1);
    if (again)
    {
        goto retry;
    }
effectsOnly:
    if (!g_Mother.config.effectsEnabled)
    {
        return commands[0].code;
    }
    {
        std::lock_guard lock(g_Mutex.getMutex(LOCK_SOUND));
        i = 0;
        for (auto &sample : requests)
        {
            if (sample.id < 0)
            {
                break;
            }
            int id = sample.id;
            sample.id = -1;
            if (sample.count < 0)
            {
                effects[id].Stop();
                sample.count = 0;
                continue;
            }
            int pan = 0;
            for (int n = 0; n < sample.count; ++n)
            {
                pan += sample.pan[n];
            }
            if (sample.count > 0)
            {
                pan /= sample.count;
            }
            sample.count = 0;
            effects[id].PlaySE(pan);
        }
    }
    return commands[0].code;
}

DWORD WINAPI SoundCtrlInf::NotifyProc(void *)
{
    BOOL done = FALSE;
    const BOOL loop = TRUE;
    HRESULT hr;
    while (!done)
    {
        DWORD result = MsgWaitForMultipleObjects(
            1,
            &g_Sound.notifyEvent,
            FALSE,
            INFINITE,
            QS_ALLEVENTS);
        if (!g_Sound.stream)
        {
            done = TRUE;
        }
        switch (result)
        {
            case WAIT_OBJECT_0:
                if (g_Sound.stream && g_Sound.stream->playing)
                {
                    g_Sound.stream->busy = 1;
                    if (FAILED(
                            hr = g_Sound.stream->HandleWaveStreamNotification(
                                loop)))
                    {
                        _RPTF1(
                            _CRT_WARN,
                            "HandleWaveStreamNotification failed (%08lx)\n",
                            hr);
                    }
                    g_Sound.stream->busy = 0;
                }
                break;
            case WAIT_OBJECT_0 + 1:
                MSG msg;
                while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
                {
                    if (msg.message == WM_QUIT)
                    {
                        done = TRUE;
                    }
                }
                break;
        }
    }
    DebugPrint("atention : ストリーミング用スレッドは終了しました。\r\n");
    return 0;
}

void SoundCtrlInf::addCommand(int code, int param, const char *path)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_SOUND));
    for (int i = 0; i < 31; ++i)
    {
        if (commands[i].code)
        {
            continue;
        }
        commands[i].code = code;
        commands[i].param = param;
        strcpy_s(commands[i].name, 256, path);
        commands[i].time = 0;
        break;
    }
    DebugPrint("Sound Que Add %d\r\n", code);
}
