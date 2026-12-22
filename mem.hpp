#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <vector>
#include <string>
#include <cstring>

struct Process {
    HANDLE  h = nullptr;
    DWORD   pid = 0;
    std::wstring name;

    bool open(const wchar_t* exe) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return false;
        PROCESSENTRY32W pe{ sizeof(pe) };
        if (Process32FirstW(snap, &pe)) {
            do {
                if (_wcsicmp(pe.szExeFile, exe) == 0) {
                    pid = pe.th32ProcessID;
                    name = pe.szExeFile;
                    break;
                }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
        if (!pid) return false;
        h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
        return h != nullptr;
    }

    bool read(uintptr_t addr, void* buf, size_t n) const {
        if (!addr) return false;
        SIZE_T got = 0;
        return ReadProcessMemory(h, (LPCVOID)addr, buf, n, &got) && got == n;
    }

    template<typename T>
    T rd(uintptr_t addr, T def = T{}) const {
        T v{};
        if (!read(addr, &v, sizeof(T))) v = def;
        return v;
    }

    bool alive() const { return h && pid; }
    ~Process() { if (h) CloseHandle(h); }
};

struct Module { std::wstring name; uintptr_t base; size_t size; };

inline std::vector<Module> list_modules(DWORD pid) {
    std::vector<Module> out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return out;
    MODULEENTRY32W me{ sizeof(me) };
    if (Module32FirstW(snap, &me)) {
        do {
            out.push_back({ me.szModule, (uintptr_t)me.modBaseAddr, me.modBaseSize });
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return out;
}
