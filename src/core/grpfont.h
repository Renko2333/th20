#pragma once
#include <array>
#include <functional>
#include <list>
#include <memory_resource>
#include <windows.h>
#include <d3d9.h>

inline constexpr wchar_t defaultFace[] = L"ＭＳ ゴシック";
extern const float fontSize[22];
void setupFonts();
void finishFonts();
SIZE getTextSize(const char *text, int font);
void setOutlineScale(float scale);
SIZE grpPrint(const RECT *rect, int x, DWORD color, DWORD edge, const char *text,
              IDirect3DTexture9 *texture, int font, int spacing, int outline,
              bool *complete = nullptr, std::function<void()> callback = nullptr);

void grpPrintQueue();
