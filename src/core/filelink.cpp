#include "core/stdafx.h"
#include "filectrl.h"
#include <shobjidl.h>

int fileLinkPath(const wchar_t *name, wchar_t *path, int length)
{
    IShellLinkW *link = nullptr;
    IPersistFile *file = nullptr;
    HRESULT hr = CoInitialize(nullptr);
    if (FAILED(hr))
        return -1;
    hr = CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,
                          IID_IShellLinkW,(void **)&link);
    if (SUCCEEDED(hr)) {
        hr = link->QueryInterface(IID_IPersistFile,(void **)&file);
        if (SUCCEEDED(hr)) {
            hr = file->Load(name,STGM_READ);
            if (SUCCEEDED(hr))
                hr = link->GetPath(path,length,nullptr,SLGP_RAWPATH);
            file->Release();
        }
        link->Release();
    }
    CoUninitialize();
    return hr == S_OK ? 0 : -1;
}
