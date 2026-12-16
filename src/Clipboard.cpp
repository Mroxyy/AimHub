#include "Clipboard.h"

#include <windows.h>

#include <cstring>

bool copyToClipboard(const std::string& text) {
    if (!OpenClipboard(nullptr)) {
        return false;
    }
    EmptyClipboard();
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
    if (!memory) {
        CloseClipboard();
        return false;
    }
    void* data = GlobalLock(memory);
    std::memcpy(data, text.c_str(), text.size() + 1);
    GlobalUnlock(memory);
    HANDLE result = SetClipboardData(CF_TEXT, memory);
    CloseClipboard();
    return result != nullptr;
}

std::string pasteFromClipboard() {
    if (!OpenClipboard(nullptr)) {
        return "";
    }
    HANDLE data = GetClipboardData(CF_TEXT);
    if (!data) {
        CloseClipboard();
        return "";
    }
    const char* text = static_cast<const char*>(GlobalLock(data));
    std::string value = text ? text : "";
    GlobalUnlock(data);
    CloseClipboard();
    return value;
}
