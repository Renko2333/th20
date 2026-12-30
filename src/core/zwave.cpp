#include "core/stdafx.h"
#include "zwave.h"
#include "main.h"
#include "sound.h"
#include "memory.h"
#include <cstring>

#define SAFE_RELEASE(p) \
    { \
        if (p) \
        { \
            (p)->Release(); \
            (p) = nullptr; \
        } \
    }

#define SAFE_DELETE(p) \
    { \
        if (p) \
        { \
            DELETE_OBJECT(p); \
        } \
    }

#define SAFE_DELETE_ARRAY(p) \
    { \
        if (p) \
        { \
            DELETE_ARRAY(p); \
        } \
    }

CSoundManager::~CSoundManager()
{
    SAFE_RELEASE(device);
}

HRESULT CSoundManager::Initialize(HWND window, DWORD level, DWORD channels,
                                  DWORD frequency, DWORD bits)
{
    SAFE_RELEASE(device);

    HRESULT hr = DirectSoundCreate8(nullptr, &device, nullptr);
    if (FAILED(hr))
    {
        return hr;
    }

    hr = device->SetCooperativeLevel(window, level);
    if (FAILED(hr))
    {
        return hr;
    }

    SetPrimaryBufferFormat(channels, frequency, bits);
    return S_OK;
}

HRESULT CSoundManager::SetPrimaryBufferFormat(DWORD channels, DWORD frequency,
                                              DWORD bits)
{
    if (!device)
    {
        return CO_E_NOTINITIALIZED;
    }

    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
    desc.dwBufferBytes = 0;
    desc.lpwfxFormat = nullptr;

    IDirectSoundBuffer *buffer = nullptr;
    HRESULT hr = device->CreateSoundBuffer(&desc, &buffer, nullptr);
    if (FAILED(hr))
    {
        return hr;
    }
    if (!buffer)
    {
        SAFE_RELEASE(buffer);
        return E_FAIL;
    }

    WAVEFORMATEX format;
    ZeroMemory(&format, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = WORD(channels);
    format.nSamplesPerSec = frequency;
    format.wBitsPerSample = WORD(bits);
    format.nBlockAlign = WORD(format.wBitsPerSample / 8 * format.nChannels);
    format.nAvgBytesPerSec = format.nBlockAlign * format.nSamplesPerSec;

    hr = buffer->SetFormat(&format);
    if (FAILED(hr))
    {
        return hr;
    }

    SAFE_RELEASE(buffer);
    return S_OK;
}

HRESULT CSoundManager::CreateStreaming(CStreamingSound **out,
                                       const char *filename, DWORD flags,
                                       GUID algorithm, DWORD count, DWORD size,
                                       HANDLE event, WaveInfo *info)
{
    if (!device)
    {
        return CO_E_NOTINITIALIZED;
    }

    LPDIRECTSOUNDBUFFER buffer = nullptr;
    CWaveFile *file = nullptr;
    DSBPOSITIONNOTIFY *positions = nullptr;

    file = NEW_OBJECT(CWaveFile);
    if (file->Open(filename, info, 1))
    {
        DELETE_OBJECT(file);
        return E_FAIL;
    }
    DWORD total = size * count;
    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(DSBUFFERDESC));
    desc.dwSize = sizeof(DSBUFFERDESC);
    desc.dwFlags = flags | DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_GLOBALFOCUS |
                   DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME |
                   DSBCAPS_LOCSOFTWARE;
    desc.dwBufferBytes = total;
    desc.guid3DAlgorithm = algorithm;
    desc.lpwfxFormat = &file->m_pInfo->format;
    LPDIRECTSOUNDNOTIFY notify = nullptr;
    HRESULT hr;
    if (FAILED(hr = device->CreateSoundBuffer(&desc, &buffer, nullptr)))
    {
        return E_FAIL;
    }
    if (!buffer)
    {
        return E_FAIL;
    }
    if (FAILED(hr = buffer->QueryInterface(IID_IDirectSoundNotify,
                                           (void **)&notify)))
    {
        return E_FAIL;
    }
    if (!notify)
    {
        return E_FAIL;
    }
    positions = NEW_ARRAY(DSBPOSITIONNOTIFY, count);
    if (!positions)
    {
        return E_OUTOFMEMORY;
    }
    for (DWORD i = 0; i < count; i++)
    {
        positions[i].dwOffset = size * i + size - 1;
        positions[i].hEventNotify = event;
    }
    if (FAILED(hr = notify->SetNotificationPositions(count, positions)))
    {
        SAFE_RELEASE(notify);
        SAFE_DELETE(positions);
        return E_FAIL;
    }
    SAFE_RELEASE(notify);
    SAFE_DELETE(positions);

    *out = NEW_OBJECT(CStreamingSound, buffer, total, file, size);
    (*out)->desc = desc;
    (*out)->manager = this;
    (*out)->event = event;
    (*out)->busy = 0;

    return S_OK;
}

/*
 * The stream borrows both data and info from its caller.
 * The circular buffer signals the event at the last byte of each block.
 * OpenFromMemory stores both pointers before rejecting mode zero.
 */
HRESULT CSoundManager::CreateStreamingFromMemory(
    CStreamingSound **out,
    BYTE *data,
    DWORD length,
    WaveInfo *info,
    DWORD flags,
    GUID algorithm,
    DWORD count,
    DWORD size,
    HANDLE event)
{
    DebugPrint("StreamingSound Create \r\n");

    if (!device)
    {
        return CO_E_NOTINITIALIZED;
    }

    LPDIRECTSOUNDBUFFER buffer = nullptr;
    CWaveFile *file = nullptr;
    DSBPOSITIONNOTIFY *positions = nullptr;

    file = NEW_OBJECT(CWaveFile);
    file->OpenFromMemory(data, length, info, 0);

    DWORD total = size * count;
    DSBUFFERDESC desc;
    ZeroMemory(&desc, sizeof(DSBUFFERDESC));
    desc.dwSize = sizeof(DSBUFFERDESC);
    desc.dwFlags = flags | DSBCAPS_CTRLPOSITIONNOTIFY | DSBCAPS_GLOBALFOCUS |
                   DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME |
                   DSBCAPS_LOCSOFTWARE;
    desc.dwBufferBytes = total;
    desc.guid3DAlgorithm = algorithm;
    desc.lpwfxFormat = &file->m_pInfo->format;
    HRESULT hr;
    if (FAILED(hr = device->CreateSoundBuffer(&desc, &buffer, nullptr)))
    {
        return E_FAIL;
    }
    LPDIRECTSOUNDNOTIFY notify = nullptr;
    if (FAILED(hr = buffer->QueryInterface(IID_IDirectSoundNotify,
                                           (void **)&notify)))
    {
        return E_FAIL;
    }
    if (!notify)
    {
        return E_FAIL;
    }
    positions = NEW_ARRAY(DSBPOSITIONNOTIFY, count);
    if (!positions)
    {
        return E_OUTOFMEMORY;
    }
    for (DWORD i = 0; i < count; i++)
    {
        positions[i].dwOffset = size * i + size - 1;
        positions[i].hEventNotify = event;
    }
    if (FAILED(hr = notify->SetNotificationPositions(count, positions)))
    {
        SAFE_RELEASE(notify);
        SAFE_DELETE(positions);
        return E_FAIL;
    }
    SAFE_RELEASE(notify);
    SAFE_DELETE(positions);

    *out = NEW_OBJECT(CStreamingSound, buffer, total, file, size);
    (*out)->desc = desc;
    (*out)->manager = this;
    (*out)->event = event;
    (*out)->busy = 0;
    DebugPrint("Success \r\n");
    return S_OK;
}

CSound::~CSound()
{
    for (DWORD i = 0; i < m_dwNumBuffers; ++i)
    {
        SAFE_RELEASE(m_apDSBuffer[i]);
    }
    SAFE_DELETE_ARRAY(m_apDSBuffer);
    SAFE_DELETE(m_pWaveFile);
}

CSound::CSound(LPDIRECTSOUNDBUFFER *buffers, DWORD size, DWORD count,
               CWaveFile *file)
{
    m_apDSBuffer = NEW_ARRAY(LPDIRECTSOUNDBUFFER, count);
    DWORD i;
    for (i = 0; i < count; i++)
        m_apDSBuffer[i] = buffers[i];
    m_dwDSBufferSize = size;
    m_dwNumBuffers = count;
    m_pWaveFile = file;
    FillBufferWithSound(m_apDSBuffer[0], FALSE, 0);
    for (i = 0; i < count; i++)
        m_apDSBuffer[i]->SetCurrentPosition(0);
    playing = 0;
    paused = 0;
}

CStreamingSound::CStreamingSound(LPDIRECTSOUNDBUFFER buffer, DWORD size,
                                 CWaveFile *file, DWORD notify)
    : CSound(&buffer, size, 1, file)
{
    event = nullptr;
    state94 = 0;
    busy = 0;
    lastPlayPos = 0;
    playProgress = 0;
    nextWriteOffset = 0;
    fillSilence = FALSE;
    notifySize = notify;
}

HRESULT CStreamingSound::RecreateBuffers(WaveInfo *info)
{
    playing = 0;
    DWORD i;
    if (m_apDSBuffer)
    {
        for (i = 0; i < m_dwNumBuffers; i++)
        {
            if (m_apDSBuffer && m_apDSBuffer[i])
                m_apDSBuffer[i]->Release();
        }
        SAFE_DELETE_ARRAY(m_apDSBuffer);
    }

    DSBPOSITIONNOTIFY *positions = nullptr;
    LPDIRECTSOUNDNOTIFY notify = nullptr;
    m_apDSBuffer = NEW_ARRAY(LPDIRECTSOUNDBUFFER, m_dwNumBuffers);

    DSBUFFERDESC bufferDesc = desc;
    bufferDesc.lpwfxFormat = &info->format;
    for (i = 0; i < m_dwNumBuffers; i++)
    {
        if (FAILED(manager->device->CreateSoundBuffer(
                &bufferDesc, &m_apDSBuffer[i], nullptr)))
            return E_FAIL;
        if (FAILED(m_apDSBuffer[i]->QueryInterface(IID_IDirectSoundNotify,
                                                   (void **)&notify)))
            return E_FAIL;
        if (!notify)
            continue;
        positions = NEW_ARRAY(DSBPOSITIONNOTIFY, 16);
        if (!positions)
            return E_OUTOFMEMORY;
        for (DWORD n = 0; n < 16; n++)
        {
            positions[n].dwOffset = notifySize * n + notifySize - 1;
            positions[n].hEventNotify = event;
        }
        if (FAILED(notify->SetNotificationPositions(16, positions)))
        {
            SAFE_RELEASE(notify);
            SAFE_DELETE_ARRAY(positions);
            return E_FAIL;
        }
        SAFE_RELEASE(notify);
        SAFE_DELETE_ARRAY(positions);
    }
    return S_OK;
}

HRESULT CSound::RestoreBuffer(LPDIRECTSOUNDBUFFER buffer, BOOL *restored)
{
    if (!buffer)
        return CO_E_NOTINITIALIZED;
    if (restored)
        *restored = FALSE;
    DWORD status;
    HRESULT hr = buffer->GetStatus(&status);
    if (FAILED(hr))
        return hr;
    if (status & DSBSTATUS_BUFFERLOST) {
        do {
            hr = buffer->Restore();
            if (hr == DSERR_BUFFERLOST)
                Sleep(10);
        } while ((hr = buffer->Restore()) != S_OK);
        if (restored)
            *restored = TRUE;
        return S_OK;
    } else {
        return S_FALSE;
    }
}

HRESULT CSound::FillBufferWithSound(LPDIRECTSOUNDBUFFER buffer, BOOL repeat, DWORD offset)
{
    void *data = nullptr;
    DWORD size = 0;
    DWORD read = 0;
    HRESULT hr;
    if (!buffer)
        return CO_E_NOTINITIALIZED;
    hr = RestoreBuffer(buffer, nullptr);
    if (FAILED(hr))
        return hr;
    hr = buffer->Lock(0, m_dwDSBufferSize, &data, &size, nullptr, nullptr, 0);
    if (FAILED(hr))
        return hr;
    m_pWaveFile->ResetFile(false, offset);
    if (FAILED(hr = m_pWaveFile->Read((BYTE *)data, size, &read)))
        return hr;
    if (!read) {
        FillMemory(data, size, BYTE(m_pWaveFile->m_pInfo->format.wBitsPerSample == 8 ? 128 : 0));
    } else if (read < size) {
        if (repeat) {
            DWORD written = read;
            while (written < size) {
                hr = m_pWaveFile->ResetFile(true, 0);
                if (FAILED(hr))
                    return hr;
                hr = m_pWaveFile->Read((BYTE *)data + written, size - written, &read);
                if (FAILED(hr))
                    return hr;
                written += read;
            }
        } else {
            FillMemory((BYTE *)data + read, size - read,
                       BYTE(m_pWaveFile->m_pInfo->format.wBitsPerSample == 8 ? 128 : 0));
        }
    }
    buffer->Unlock(data, size, nullptr, 0);
    return S_OK;
}

LPDIRECTSOUNDBUFFER CSound::GetBuffer(DWORD index)
{
    if (!m_apDSBuffer)
        return nullptr;
    if (index >= m_dwNumBuffers)
        return nullptr;
    return m_apDSBuffer[index];
}

LPDIRECTSOUNDBUFFER CSound::GetFreeBuffer()
{
    if (!m_apDSBuffer)
        return nullptr;
    DWORD i;
    for (i = 0; i < m_dwNumBuffers; i++) {
        if (m_apDSBuffer[i]) {
            DWORD status = 0;
            m_apDSBuffer[i]->GetStatus(&status);
            if (!(status & DSBSTATUS_PLAYING))
                break;
        }
    }
    if (i != m_dwNumBuffers)
        return m_apDSBuffer[i];
    else
        return m_apDSBuffer[rand() % m_dwNumBuffers];
}

HRESULT CSound::Reposition()
{
    if (!m_apDSBuffer)
        return CO_E_NOTINITIALIZED;
    HRESULT hr = 0;
    for (DWORD i = 0; i < m_dwNumBuffers; ++i)
        hr |= m_apDSBuffer[i]->SetCurrentPosition(0);
    return hr;
}

HRESULT CStreamingSound::Reset(DWORD offset)
{
    if (!m_apDSBuffer[0] || !m_pWaveFile)
        return CO_E_NOTINITIALIZED;
    lastPlayPos = 0;
    playProgress = 0;
    nextWriteOffset = 0;
    state94 = 0;
    fillSilence = FALSE;
    BOOL restored;
    HRESULT hr = RestoreBuffer(m_apDSBuffer[0], &restored);
    if (FAILED(hr))
        return hr;
    if (restored) {
        hr = FillBufferWithSound(m_apDSBuffer[0], FALSE, offset);
        if (FAILED(hr))
            return hr;
    }
    m_pWaveFile->ResetFile(m_pWaveFile->m_state9c == 1, offset);
    return m_apDSBuffer[0]->SetCurrentPosition(0);
}

HRESULT CSound::Play(DWORD playPriority, DWORD playFlags, DWORD offset)
{
    if (!m_apDSBuffer)
        return CO_E_NOTINITIALIZED;
    LPDIRECTSOUNDBUFFER buffer = GetFreeBuffer();
    if (!buffer)
        return E_FAIL;
    BOOL restored;
    HRESULT hr = RestoreBuffer(buffer, &restored);
    if (FAILED(hr))
        return hr;
    if (restored) {
        if (FAILED(hr = FillBufferWithSound(buffer, FALSE, offset)))
            return hr;
        Reposition();
    }
    fadeMode = 0;
    fadeTime = 0;
    fadeLength = 0;
    SetVolume(0);
    playing = 1;
    priority = playPriority;
    flags = playFlags;
    clock.state = 0;
    clock.start = g_Main.getTime();
    clock.time = 0;
    clock.paused = 0;
    clock.pause = 0;
    return buffer->Play(0, playPriority, playFlags);
}

HRESULT CSound::Stop(int close)
{
    if (!m_apDSBuffer)
        return CO_E_NOTINITIALIZED;
    HRESULT hr = 0;
    playing = 0;
    paused = 0;
    for (DWORD i = 0; i < m_dwNumBuffers; ++i) {
        hr |= m_apDSBuffer[i]->Stop();
        hr |= m_apDSBuffer[i]->SetCurrentPosition(0);
    }
    fadeMode = 0;
    if (close)
        m_pWaveFile->Close();
    return hr;
}

HRESULT CSound::Pause()
{
    if (!m_apDSBuffer)
        return CO_E_NOTINITIALIZED;
    HRESULT hr = 0;
    if (!playing) {
        paused = 0;
        return CO_E_NOTINITIALIZED;
    }
    playing = 0;
    paused = 1;
    hr |= m_apDSBuffer[0]->Stop();
    clock.pause = g_Main.getTime();
    DWORD position = m_pWaveFile->getFilePosition() - m_pWaveFile->m_pInfo->offset;
    m_pWaveFile->m_dwPosition = position;
    m_pWaveFile->Close();
    return hr;
}

HRESULT CSound::ReOpen(WaveInfo *info, DWORD offset)
{
    return m_pWaveFile->ReOpen(info, offset);
}

HRESULT CSound::UnPause()
{
    if (!m_apDSBuffer)
        return CO_E_NOTINITIALIZED;
    if (!paused)
        return CO_E_NOTINITIALIZED;
    paused = 0;
    ReOpen(m_pWaveFile->GetInfo(), m_pWaveFile->getPosition());
    auto buffer = m_apDSBuffer[0];
    playing = 1;
    double now = g_Main.getTime();
    clock.paused = now - clock.pause + clock.paused;
    return buffer->Play(0, priority, flags);
}

double CSound::getTime()
{
    double t = g_Main.getTime();
    t -= clock.start + clock.paused;
    double length = m_pWaveFile->m_pInfo->end;
    length /= m_pWaveFile->m_pInfo->format.nSamplesPerSec / 8.0;
    length /= m_pWaveFile->m_pInfo->format.wBitsPerSample;
    length /= m_pWaveFile->m_pInfo->format.nChannels;
    double repeat = double(m_pWaveFile->m_pInfo->end) - double(m_pWaveFile->m_pInfo->loopStart);
    repeat /= m_pWaveFile->m_pInfo->format.nSamplesPerSec;
    repeat /= m_pWaveFile->m_pInfo->format.wBitsPerSample / 8.0;
    repeat /= m_pWaveFile->m_pInfo->format.nChannels;
    while (t >= length)
        t -= repeat;
    return t;
}

HRESULT CSound::SetVolume(int volume)
{
    float value = float(g_Sound.musicVolume) / 100.0f;
    if (g_Sound.musicVolume) {
        value = 1.0f - value;
        value = value * value;
        value = 1.0f - value;
        return m_apDSBuffer[0]->SetVolume(int((volume + 5000) * value) - 5000);
    } else {
        return m_apDSBuffer[0]->SetVolume(DSBVOLUME_MIN);
    }
}

int CSound::FadeOutStep()
{
    if (fadeMode == 1) {
        --fadeTime;
        if (fadeTime <= 0) {
            fadeMode = 0;
            m_apDSBuffer[0]->Stop();
            return 1;
        }
        int volume = fadeTime * 5000 / fadeLength - 5000;
        SetVolume(volume);
    }
    return 0;
}

int CSound::FadeInStep()
{
    if (fadeMode == 2) {
        --fadeTime;
        if (fadeTime <= 0) {
            fadeMode = 0;
            return 1;
        }
        int volume = 0 - fadeTime * 5000 / fadeLength;
        SetVolume(volume);
    }
    return 0;
}

int CSound::FadeOutPartial()
{
    if (fadeMode == 4) {
        --fadeTime;
        if (fadeTime <= 0) {
            fadeMode = 0;
            return 1;
        }
        int volume = fadeTime * 1000 / fadeLength - 1000;
        SetVolume(volume);
    }
    return 0;
}

int CSound::FadeInPartial()
{
    if (fadeMode == 3) {
        --fadeTime;
        if (fadeTime <= 0) {
            fadeMode = 0;
            return 1;
        }
        int volume = 0 - fadeTime * 1000 / fadeLength;
        SetVolume(volume);
    }
    return 0;
}

HRESULT CStreamingSound::HandleWaveStreamNotification(BOOL loop)
{
    void *data = nullptr;
    void *extra = nullptr;
    if (!m_apDSBuffer || !m_pWaveFile)
        return CO_E_NOTINITIALIZED;
    std::lock_guard lock(g_Mutex.getMutex(LOCK_STREAM));
    HRESULT hr;
    DWORD cursor, writing;
    DWORD size, extraSize;
    DWORD read;
    BOOL restored;
    DWORD current, delta;
    m_apDSBuffer[0]->GetCurrentPosition(&cursor, &writing);
    if ((nextWriteOffset >= writing - notifySize && nextWriteOffset < writing) ||
        (int(writing - notifySize) < 0 && nextWriteOffset >= m_dwDSBufferSize - notifySize)) {
        DebugPrint("Stream Skip\n");
        hr = CO_E_NOTINITIALIZED;
        goto finish;
    }
    if (FAILED(hr = RestoreBuffer(m_apDSBuffer[0], &restored))) {
        DebugPrint("error : RestoreBuffer in HandleWaveStreamNotification\r\n");
        goto finish;
    }
    if (restored) {
        if (FAILED(hr = FillBufferWithSound(m_apDSBuffer[0], FALSE, 0))) {
            DebugPrint("error : FillBufferWithSound in HandleWaveStreamNotification\r\n");
        }
        goto finish;
    }
    if (FAILED(hr = m_apDSBuffer[0]->Lock(nextWriteOffset, notifySize, &data, &size,
                                          &extra, &extraSize, 0))) {
        DebugPrint("error : Buffer->Lock in HandleWaveStreamNotification\r\n");
        goto finish;
    }
    if (extra)
        return E_UNEXPECTED;
    if (!fillSilence) {
        if (FAILED(hr = m_pWaveFile->Read((BYTE *)data, size, &read))) {
            DebugPrint("error : m_pWaveFile->Read in HandleWaveStreamNotification\r\n");
            goto finish;
        }
    } else {
        FillMemory(data, size, BYTE(m_pWaveFile->m_pInfo->format.wBitsPerSample == 8 ? 128 : 0));
        read = size;
    }
    if (read < size) {
        m_pWaveFile->m_state9c = 1;
        if (!loop) {
            FillMemory((BYTE *)data + read, size - read,
                       BYTE(m_pWaveFile->m_pInfo->format.wBitsPerSample == 8 ? 128 : 0));
            fillSilence = TRUE;
        } else {
            DWORD written = read;
            while (written < size) {
                if (FAILED(hr = m_pWaveFile->ResetFile(true, 0))) {
                    DebugPrint("error : m_pWaveFile->ResetFile in HandleWaveStreamNotification\r\n");
                    goto finish;
                }
                if (FAILED(hr = m_pWaveFile->Read((BYTE *)data + written, size - written, &read))) {
                    DebugPrint("error : m_pWaveFile->Read(+) in HandleWaveStreamNotification\r\n");
                    goto finish;
                }
                written += read;
            }
        }
    }
    m_apDSBuffer[0]->Unlock(data, size, nullptr, 0);
    if (FAILED(hr = m_apDSBuffer[0]->GetCurrentPosition(&current, nullptr))) {
        DebugPrint("error : m_apDSBuffer[0]->GetCurrentPosition in HandleWaveStreamNotification\r\n");
        goto finish;
    }
    if (current < lastPlayPos)
        delta = m_dwDSBufferSize - lastPlayPos + current;
    else
        delta = current - lastPlayPos;
    playProgress += delta;
    lastPlayPos = current;
    nextWriteOffset += size;
    nextWriteOffset %= m_dwDSBufferSize;
    hr = S_OK;
finish:
    return hr;
}

void CStreamingSound::setTime(double seconds)
{
    std::lock_guard lock(g_Mutex.getMutex(LOCK_STREAM));
    m_apDSBuffer[0]->Stop();
    int offset = int(m_pWaveFile->m_pInfo->format.nSamplesPerSec * seconds);
    offset *= m_pWaveFile->m_pInfo->format.wBitsPerSample / 8;
    offset *= m_pWaveFile->m_pInfo->format.nChannels;
    offset -= m_pWaveFile->m_pInfo->format.nBlockAlign;
    if (offset < 0)
        offset = 0;
    RecreateBuffers(m_pWaveFile->m_pInfo);
    Reset(offset);
    m_pWaveFile->m_dwSize = m_pWaveFile->m_ck.cksize;
    FillBufferWithSound(m_apDSBuffer[0], m_pWaveFile->m_pInfo->end ? TRUE : FALSE, offset);
    Play(priority, flags, offset);
    clock.start -= seconds;
}

HRESULT CStreamingSound::SetWave(WaveInfo *info)
{
    const HRESULT hr = S_OK;
    double seconds = getTime();
    m_pWaveFile->m_pInfo = info;
    setTime(seconds);
    return hr;
}

CWaveFile::CWaveFile() noexcept
{
    m_pInfo = nullptr;
    m_pwfx = nullptr;
    m_dwSize = 0;
    m_bIsReadingFromMemory = FALSE;
    ZeroMemory(&m_ck, sizeof(MMCKINFO));
    ZeroMemory(&m_ckRiff, sizeof(MMCKINFO));
    ZeroMemory(&m_mmioinfoOut, sizeof(MMCKINFO));
    m_dwFlags = 0;
    m_pbData = nullptr;
    m_pbDataCur = nullptr;
    m_ulDataSize = 0;
    m_hFile = nullptr;
    m_pFileName = nullptr;
    m_dwPosition = 0;
    m_state9c = 0;
}

CWaveFile::~CWaveFile()
{
    Close();
}

HRESULT CWaveFile::Open(const char *filename, WaveInfo *info, DWORD flags)
{
    m_dwFlags = flags;
    m_bIsReadingFromMemory = FALSE;
    if (m_dwFlags == 1) {
        if (!filename)
            return E_INVALIDARG;
        DebugPrint("Streaming File Open %s\r\n", filename);
        WCHAR path[MAX_PATH+1] = {};
        MultiByteToWideChar(932, 0, filename, -1, path, MAX_PATH);
        m_hFile = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (m_hFile == INVALID_HANDLE_VALUE) {
            DebugPrint("error!\n");
            return E_FAIL;
        }
        m_pInfo = info;
        m_pFileName = filename;
        ResetFile(false, 0);
        m_dwSize = m_ck.cksize;
        m_state9c = 0;
    }
    return S_OK;
}

HRESULT CWaveFile::OpenResource(const char *name, WaveInfo *info, DWORD flags)
{
    if (!name || !info)
        return E_INVALIDARG;
    HRSRC res = FindResourceA(nullptr, name, "WAVE");
    if (!res)
        res = FindResourceA(nullptr, name, "WAV");
    if (!res)
        return E_FAIL;

    DWORD size = SizeofResource(nullptr, res);
    HGLOBAL handle = LoadResource(nullptr, res);
    BYTE *data = handle ? (BYTE *)LockResource(handle) : nullptr;
    if (!data)
        return E_FAIL;
    if (DWORD(info->offset) > size || DWORD(info->end) > size - info->offset)
        return E_FAIL;
    return OpenFromMemory(data + info->offset, info->end, info, flags);
}

HRESULT CWaveFile::OpenFromMemory(BYTE *data, ULONG size, WaveInfo *info, DWORD flags)
{
    m_pInfo = info;
    m_ulDataSize = size;
    m_pbData = data;
    m_pbDataCur = m_pbData;
    m_bIsReadingFromMemory = TRUE;
    if (flags != 1)
        return E_NOTIMPL;
    return S_OK;
}

HRESULT CWaveFile::ReOpen(WaveInfo *info, DWORD offset)
{
    if (m_bIsReadingFromMemory)
        return E_FAIL;
    if (m_hFile == INVALID_HANDLE_VALUE)
        Open(m_pFileName, info, 1);
    if (m_hFile == INVALID_HANDLE_VALUE)
        return E_FAIL;
    m_state9c = 0;
    m_pInfo = info;
    DebugPrint("%s %d %d\n", info, info->loopStart, info->end);
    ResetFile(false, offset);
    m_dwSize = m_ck.cksize;
    return S_OK;
}

HRESULT CWaveFile::Close()
{
    if (m_dwFlags == 1) {
        DebugPrint("Streaming File Close \r\n");
        CloseHandle(m_hFile);
        m_hFile = INVALID_HANDLE_VALUE;
    }
    return S_OK;
}

HRESULT CWaveFile::ResetFile(bool loop, DWORD offset)
{
    if (m_bIsReadingFromMemory) {
        m_pbDataCur = m_pbData;
        if (m_pInfo->end > 0)
            m_ulDataSize = m_pInfo->end;
        if (loop && m_pInfo->loopStart > 0)
            m_pbDataCur += m_pInfo->loopStart;
    } else {
        if (m_hFile == INVALID_HANDLE_VALUE || !m_hFile)
            return CO_E_NOTINITIALIZED;
        DWORD pos;
        if (loop && m_pInfo->loopStart > 0) {
            pos = SetFilePointer(m_hFile, g_Sound.baseOffset + m_pInfo->loopStart + m_pInfo->offset, nullptr, FILE_BEGIN);
            m_ck.cksize = m_pInfo->end - m_pInfo->loopStart;
        } else {
            if (offset >= DWORD(m_pInfo->end))
                offset -= m_pInfo->end - m_pInfo->loopStart;
            pos = SetFilePointer(m_hFile, g_Sound.baseOffset + m_pInfo->offset + offset, nullptr, FILE_BEGIN);
            m_ck.cksize = m_pInfo->end - offset;
        }
    }
    return S_OK;
}

HRESULT CWaveFile::Read(BYTE *buffer, DWORD size, DWORD *read)
{
    if (m_bIsReadingFromMemory) {
        if (!m_pbDataCur)
            return CO_E_NOTINITIALIZED;
        if (read)
            *read = 0;
        if (m_pbDataCur + size > m_pbData + m_ulDataSize)
            size = m_ulDataSize - (m_pbDataCur - m_pbData);
        std::memcpy(buffer, m_pbDataCur, size);
        m_pbDataCur += size;
        if (read)
            *read = size;
        return S_OK;
    } else {
        if (!m_hFile)
            return CO_E_NOTINITIALIZED;
        if (!buffer || !read)
            return E_INVALIDARG;
        DWORD count = size;
        if (count > m_ck.cksize)
            count = m_ck.cksize;
        m_ck.cksize -= count;
        DWORD actual;
        ReadFile(m_hFile, buffer, count, &actual, nullptr);
        if (read)
            *read = actual;
        return S_OK;
    }
}
