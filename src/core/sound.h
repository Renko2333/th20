#pragma once

#include "sedata.h"
#include "zwave.h"
#include <array>
#include <memory_resource>
#include <vector>

struct SERequest {
    static constexpr int MaxCount = 60;
    int id = 0;
    int count = 0;
    int pan[128] = {};
};

struct StreamCommand {
    int code = 0;
    int param = 0;
    int time = 0;
    char name[256] = {};
};

class SoundBufferInf {
public:
    IDirectSoundBuffer *buffer = nullptr;
    int priority = -1;
    SoundSetting *setting = nullptr;
    int id = 0;
    int pan = 0;
    int wasPlaying = 0;

    void Init(int index);
    void SetPriority(int n) { priority = n; }
    void Release();
    int InitBuffer();
    void PlaySE(int value);
    void Resume() {
        if (buffer && wasPlaying)
            buffer->Play(0,0,setting->playFlags);
    }
    void setPan(int value) { buffer->SetPan(value); }
    void Stop();
};

struct SoundDataInf {
    WaveInfo *info = nullptr;
    void *data = nullptr;
    BYTE *start = nullptr;
    DWORD length = 0;
};

class SoundCtrlInf {
public:
    IDirectSound8 *device = nullptr;
    IDirectSoundBuffer *silentBuffer = nullptr;
    HWND window = nullptr;
    CSoundManager *manager = nullptr;
    DWORD notifyThreadID = 0;
    HANDLE notifyThread = nullptr;
    int state18 = 0;
    static constexpr int RequestCount = 12;
    std::array<SERequest, RequestCount> requests;
    std::pmr::vector<SoundDataInf> files;
    int currentSlot = 0;
    WaveInfo *formatData = nullptr;
    char currentName[256] = {};
    std::array<SoundBufferInf, SE_COUNT> effects;
    std::array<IDirectSoundBuffer *, SE_SAMPLE_COUNT> samples = {nullptr};
    std::array<int, SE_SAMPLE_COUNT> uses = {};
    char name[256] = {};
    std::array<StreamCommand, 32> commands;
    char names[16][256] = {{}};
    char filename[256] = {};
    CStreamingSound *stream = nullptr;
    int state57c8 = 0;
    HANDLE notifyEvent = nullptr;
    int state57d0 = 0;
    int baseOffset = 0;
    int state57d8 = 0;
    int musicVolume = 0;
    int effectVolume = 0;
    int level = 0;

    SoundCtrlInf() noexcept;
    int isAvailable() { return manager ? 1 : 0; }
    IDirectSound8 *GetDevice() { return device; }
    int Init(HWND window);
    int PreLoad(int index, const char *path);
    int SetVolume();
    int LoadBGMFormat(const char *path);
    int StartStreaming(const char *path);
    int SearchWave(const char *path);
    void addCommand(int code, int param, const char *path);
    int PreLoadBGM(int index, const char *path);
    int LoadBGMStream(int index);
    int LoadNext(const char *path);
    void StopStreaming();
    static DWORD WINAPI NotifyProc(void *param);
    void deleteData(int index);
    void Play(int id, int pan);
    void Play(int id, float x);
    void setPan(int id, float x);
    void Stop(int id);
    void AllStopSE() {
        requests[0].id = -1;
        for (int i = 0; i < SE_COUNT; ++i)
            effects[i].Stop();
    }
    void AllResumeSE() {
        for (int i = 0; i < SE_COUNT; ++i)
            effects[i].Resume();
    }
    void VolumeUpdate() { addCommand(8,0,"SetVol"); }
    void ResumeBGM() { addCommand(7,0,"UnPause"); }
    void resetName() { name[0] = 0; }
    void PauseBGM() { addCommand(6,0,"Pause"); }
    double getSoundTime() {
        double time = stream->getTime();
        return time;
    }
    void seek(double seconds) {
        stream->setTime(seconds);
    }
    int Process();
    void FadeUpdate() {
        if (stream) {
            stream->FadeOutStep();
            stream->FadeInStep();
            stream->FadeOutPartial();
            stream->FadeInPartial();
        }
    }
    void FadeOut(float seconds);
    char *getLastName() { return name; }
    int End();
};

extern SoundCtrlInf g_Sound;
