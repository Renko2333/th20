#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

struct WaveInfo {
    char name[16];
    int offset;
    int size;
    int loopStart;
    int end;
    WAVEFORMATEX format;
};

class CWaveFile {
public:
    WAVEFORMATEX *m_pwfx;
    MMCKINFO m_ck, m_ckRiff;
    DWORD m_dwSize;
    MMIOINFO m_mmioinfoOut;
    DWORD m_dwFlags;
    BOOL m_bIsReadingFromMemory;
    BYTE *m_pbData, *m_pbDataCur;
    ULONG m_ulDataSize;
    HANDLE m_hFile;
    WaveInfo *m_pInfo;
    const char *m_pFileName;
    DWORD m_dwPosition;
    int m_state9c;

    CWaveFile() noexcept;
    ~CWaveFile();
    HRESULT Open(const char *filename, WaveInfo *info, DWORD flags);
    HRESULT OpenResource(const char *name, WaveInfo *info, DWORD flags);
    HRESULT OpenFromMemory(BYTE *data, ULONG size, WaveInfo *info, DWORD flags);
    HRESULT Close();
    HRESULT Read(BYTE *buffer, DWORD size, DWORD *read);
    HRESULT ReOpen(WaveInfo *info, DWORD offset);
    HRESULT ResetFile(bool loop, DWORD offset);
    DWORD getFilePosition() { return SetFilePointer(m_hFile, 0, nullptr, FILE_CURRENT); }
    DWORD getPosition() { return m_dwPosition; }
    WaveInfo *GetInfo() { return m_pInfo; }
};

class CSoundManager;

class CSound {
protected:
    LPDIRECTSOUNDBUFFER *m_apDSBuffer;
    DWORD m_dwDSBufferSize;
    CWaveFile *m_pWaveFile;
    DWORD m_dwNumBuffers;

    HRESULT RestoreBuffer(LPDIRECTSOUNDBUFFER buffer, BOOL *restored);

public:
    int fadeTime, fadeLength, fadeMode;
    DWORD priority, flags;
    struct {
        int state;
        double start, pause, paused, time;
    } clock;
    int playing, paused;
    DSBUFFERDESC desc;
    CSoundManager *manager;

    CSound(LPDIRECTSOUNDBUFFER *buffers, DWORD size, DWORD count, CWaveFile *file);
    virtual ~CSound();
    virtual HRESULT Reset(DWORD) { return S_OK; }
    HRESULT FillBufferWithSound(LPDIRECTSOUNDBUFFER buffer, BOOL repeat, DWORD offset);
    CWaveFile *GetWaveFile() { return m_pWaveFile; }
    LPDIRECTSOUNDBUFFER GetBuffer(DWORD index);
    LPDIRECTSOUNDBUFFER GetFreeBuffer();
    HRESULT Reposition();
    HRESULT Play(DWORD priority, DWORD flags, DWORD offset);
    HRESULT Stop(int close);
    HRESULT Pause();
    HRESULT UnPause();
    HRESULT ReOpen(WaveInfo *info, DWORD offset);
    double getTime();
    HRESULT SetVolume(int volume);
    void FadeOut(float seconds) {
        fadeMode = 1;
        int frames = int(seconds * 60);
        fadeTime = frames;
        fadeLength = frames;
    }
    int FadeOutStep();
    int FadeInStep();
    int FadeOutPartial();
    int FadeInPartial();
};

class CStreamingSound : public CSound {
protected:
    DWORD lastPlayPos, playProgress, nextWriteOffset, state94;
    BOOL fillSilence;
    DWORD notifySize;

public:
    HANDLE event;
    int busy;

    CStreamingSound(LPDIRECTSOUNDBUFFER buffer, DWORD size, CWaveFile *file, DWORD notify);
    ~CStreamingSound() override {}
    HRESULT Reset(DWORD offset) override;
    HRESULT RecreateBuffers(WaveInfo *info);
    HRESULT HandleWaveStreamNotification(BOOL loop);
    void setTime(double seconds);
    HRESULT SetWave(WaveInfo *info);
};

class CSoundManager {
public:
    IDirectSound8 *device = nullptr;
    CSoundManager() noexcept {}
    ~CSoundManager();
    IDirectSound8 *GetDevice() { return device; }
    HRESULT Initialize(HWND window, DWORD level, DWORD channels, DWORD frequency, DWORD bits);
    HRESULT SetPrimaryBufferFormat(DWORD channels, DWORD frequency, DWORD bits);
    HRESULT CreateStreaming(CStreamingSound **out, const char *filename, DWORD flags, GUID algorithm,
                            DWORD count, DWORD size, HANDLE event, WaveInfo *info);
    HRESULT CreateStreamingFromMemory(CStreamingSound **out, BYTE *data, DWORD length, WaveInfo *info,
                                      DWORD flags, GUID algorithm, DWORD count, DWORD size, HANDLE event);
};
