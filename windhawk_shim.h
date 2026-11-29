// windhawk_shim.h
//
// Stand-ins for the few Windhawk APIs the Dynamic Island mod uses, so the same
// source builds as an ordinary Windows .exe with no Windhawk installed.
//
//   Wh_GetIntSetting / Wh_GetStringSetting  -> settings.ini next to the .exe
//   Wh_GetIntValue  / Wh_SetIntValue        -> state.ini next to the .exe
//   Wh_Log                                  -> OutputDebugString (view with Sysinternals DebugView)
//
// port.ps1 inserts the #include for this file into the mod source automatically.
#pragma once

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <map>
#include <mutex>
#include <string>

// Windows' rpcndr.h does `#define small char`, which breaks the mod's
// `HICON small = nullptr;` in getProcessIcon (Windhawk's compiler never pulls
// that header in, MSVC does). Every system header is already included by the
// time this file is, so dropping the macro here is safe.
#ifdef small
#undef small
#endif

#ifndef WH_MOD_ID
#define WH_MOD_ID L"dynamic-island-for-windows"
#endif

namespace whshim {

inline std::mutex g_mutex;
inline std::map<std::wstring, std::wstring> g_settings;  // "section.key" (lowercase) -> raw value
inline std::map<std::wstring, int> g_values;             // persisted runtime state
inline DWORD g_mainThreadId = 0;

inline std::wstring Lower(std::wstring s) {
    for (wchar_t& c : s) {
        c = static_cast<wchar_t>(towlower(c));
    }
    return s;
}

inline std::wstring Trim(const std::wstring& s) {
    const size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) {
        return std::wstring();
    }
    const size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

inline std::wstring ExeDir() {
    wchar_t path[MAX_PATH] = {};
    const DWORD len = GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring p(path, len);
    const size_t slash = p.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring(L".") : p.substr(0, slash);
}

inline std::wstring SettingsPath() { return ExeDir() + L"\\settings.ini"; }
inline std::wstring StatePath() { return ExeDir() + L"\\state.ini"; }

// Reads a UTF-8 file (BOM optional). UTF-8 matters because DateFormat can hold
// CJK patterns such as yyyy年MM月dd日, which the Win32 INI APIs can't read from
// a UTF-8 file.
inline std::wstring ReadUtf8File(const std::wstring& path) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return std::wstring();
    }

    std::string bytes;
    LARGE_INTEGER size = {};
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart < (1 << 20)) {
        bytes.resize(static_cast<size_t>(size.QuadPart));
        DWORD read = 0;
        if (!ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr)) {
            read = 0;
        }
        bytes.resize(read);
    }
    CloseHandle(file);

    size_t offset = 0;
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
        static_cast<unsigned char>(bytes[1]) == 0xBB &&
        static_cast<unsigned char>(bytes[2]) == 0xBF) {
        offset = 3;
    }
    const int count = static_cast<int>(bytes.size() - offset);
    if (count <= 0) {
        return std::wstring();
    }

    const int wideLen = MultiByteToWideChar(CP_UTF8, 0, bytes.data() + offset, count, nullptr, 0);
    std::wstring text(static_cast<size_t>(wideLen), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, bytes.data() + offset, count, text.data(), wideLen);
    return text;
}

// "[Section]" + "Key = Value"  ->  map["section.key"] = "Value".
// Lines that start with ';' or '#' are comments. A '#' later in a line is kept,
// so hex colors such as PillBgColor=#08080A work.
inline std::map<std::wstring, std::wstring> ParseIni(const std::wstring& text) {
    std::map<std::wstring, std::wstring> out;
    std::wstring section;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t end = text.find(L'\n', pos);
        if (end == std::wstring::npos) {
            end = text.size();
        }
        const std::wstring line = Trim(text.substr(pos, end - pos));
        pos = end + 1;

        if (line.empty() || line[0] == L';' || line[0] == L'#') {
            continue;
        }
        if (line.front() == L'[' && line.back() == L']') {
            section = Lower(Trim(line.substr(1, line.size() - 2)));
            continue;
        }
        const size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) {
            continue;
        }
        std::wstring key = Lower(Trim(line.substr(0, eq)));
        if (key.empty()) {
            continue;
        }
        if (!section.empty()) {
            key = section + L"." + key;
        }
        out[key] = Trim(line.substr(eq + 1));
    }
    return out;
}

// Caller must hold g_mutex. Writes to a temp file first so a crash mid-write
// can't leave a half-written state.ini behind.
inline void WriteStateLocked() {
    std::string utf8 = "; Runtime state written by Dynamic Island. Safe to delete.\r\n";
    for (const auto& [key, value] : g_values) {
        const int n = WideCharToMultiByte(CP_UTF8, 0, key.c_str(), static_cast<int>(key.size()),
                                          nullptr, 0, nullptr, nullptr);
        std::string k(static_cast<size_t>(n), '\0');
        WideCharToMultiByte(CP_UTF8, 0, key.c_str(), static_cast<int>(key.size()), k.data(), n,
                            nullptr, nullptr);
        utf8 += k + "=" + std::to_string(value) + "\r\n";
    }

    const std::wstring path = StatePath();
    const std::wstring temp = path + L".tmp";
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    DWORD written = 0;
    const BOOL ok = WriteFile(file, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
    CloseHandle(file);
    if (ok) {
        MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
    } else {
        DeleteFileW(temp.c_str());
    }
}

inline void ReloadSettings() {
    auto parsed = ParseIni(ReadUtf8File(SettingsPath()));
    std::lock_guard lock(g_mutex);
    g_settings = std::move(parsed);
}

inline void Init() {
    ReloadSettings();
    auto state = ParseIni(ReadUtf8File(StatePath()));
    std::lock_guard lock(g_mutex);
    g_values.clear();
    for (const auto& [key, value] : state) {
        g_values[key] = _wtoi(value.c_str());
    }
}

inline FILETIME SettingsWriteTime() {
    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (GetFileAttributesExW(SettingsPath().c_str(), GetFileExInfoStandard, &data)) {
        return data.ftLastWriteTime;
    }
    return FILETIME{};
}

}  // namespace whshim

// ── Windhawk API stand-ins ──────────────────────────────────────────────────

inline int Wh_GetIntSetting(PCWSTR name) {
    std::wstring value;
    {
        std::lock_guard lock(whshim::g_mutex);
        const auto it = whshim::g_settings.find(whshim::Lower(name));
        if (it == whshim::g_settings.end()) {
            return 0;
        }
        value = whshim::Lower(it->second);
    }
    if (value == L"true" || value == L"yes" || value == L"on") return 1;
    if (value == L"false" || value == L"no" || value == L"off") return 0;
    return _wtoi(value.c_str());
}

inline PCWSTR Wh_GetStringSetting(PCWSTR name) {
    std::wstring value;
    {
        std::lock_guard lock(whshim::g_mutex);
        const auto it = whshim::g_settings.find(whshim::Lower(name));
        if (it != whshim::g_settings.end()) {
            value = it->second;
        }
    }
    wchar_t* buffer = new wchar_t[value.size() + 1];
    wmemcpy(buffer, value.c_str(), value.size());
    buffer[value.size()] = L'\0';
    return buffer;
}

inline void Wh_FreeStringSetting(PCWSTR value) {
    delete[] value;
}

inline int Wh_GetIntValue(PCWSTR name, int defaultValue) {
    std::lock_guard lock(whshim::g_mutex);
    const auto it = whshim::g_values.find(whshim::Lower(name));
    return it == whshim::g_values.end() ? defaultValue : it->second;
}

inline BOOL Wh_SetIntValue(PCWSTR name, int value) {
    std::lock_guard lock(whshim::g_mutex);
    const std::wstring key = whshim::Lower(name);
    const auto it = whshim::g_values.find(key);
    if (it != whshim::g_values.end() && it->second == value) {
        return TRUE;  // unchanged, skip the disk write
    }
    whshim::g_values[key] = value;
    whshim::WriteStateLocked();
    return TRUE;
}

inline void Wh_Log(PCWSTR format, ...) {
    wchar_t buffer[1024];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(buffer, _countof(buffer), _TRUNCATE, format, args);
    va_end(args);

    std::wstring line = L"[DynamicIsland] ";
    line += buffer;
    line += L"\n";
    OutputDebugStringW(line.c_str());
}
