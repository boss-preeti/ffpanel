#pragma once
#include "mem.hpp"
#include "offsets.hpp"
#include <vector>
#include <string>
#include <algorithm>

struct GuestMemory {
    uintptr_t hostBase = 0;
    uintptr_t guestBase = 0;
    size_t    size = 0;
    uintptr_t il2cppBase = 0;

    bool locate(const Process& p) {
        SYSTEM_INFO si{};
        GetSystemInfo(&si);
        uintptr_t addr = (uintptr_t)si.lpMinimumApplicationAddress;
        uintptr_t max  = (uintptr_t)si.lpMaximumApplicationAddress;
        const size_t MIN_GUEST = 256ull * 1024 * 1024;

        uintptr_t best = 0;
        size_t    bestSize = 0;
        MEMORY_BASIC_INFORMATION mbi{};
        while (addr < max) {
            if (!VirtualQueryEx(p.h, (LPCVOID)addr, &mbi, sizeof(mbi))) break;
            if (mbi.State == MEM_COMMIT &&
                (mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) &&
                mbi.RegionSize >= MIN_GUEST) {
                if (mbi.RegionSize > bestSize) {
                    best = (uintptr_t)mbi.BaseAddress;
                    bestSize = mbi.RegionSize;
                }
            }
            addr = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        }
        if (!best) return false;
        hostBase = best;
        size = bestSize;
        guestBase = 0;

        // scan for libil2cpp.so ELF header inside guest RAM
        const size_t CHUNK = 4 * 1024 * 1024;
        std::vector<uint8_t> buf(CHUNK);
        for (size_t offset = 0; offset + CHUNK <= size; offset += CHUNK) {
            if (!p.read(hostBase + offset, buf.data(), CHUNK)) continue;
            for (size_t i = 0; i + 64 < CHUNK; i += 4) {
                if (buf[i] == 0x7f && buf[i+1] == 'E' &&
                    buf[i+2] == 'L' && buf[i+3] == 'F') {
                    if (buf[i+4] != 2) continue; // 64-bit only
                    uint64_t phoff = *(uint64_t*)&buf[i+32];
                    uint16_t phentsize = *(uint16_t*)&buf[i+54];
                    uint16_t phnum = *(uint16_t*)&buf[i+56];
                    if (phoff > CHUNK || phentsize < 56 || phnum == 0 || phnum > 16)
                        continue;
                    bool ok = false;
                    for (uint16_t k = 0; k < phnum; k++) {
                        size_t po = (size_t)phoff + k * phentsize;
                        if (po + 4 > CHUNK) break;
                        uint32_t ptype = *(uint32_t*)&buf[po];
                        if (ptype == 1) { ok = true; break; }
                    }
                    if (!ok) continue;
                    il2cppBase = hostBase + offset + i;
                    return true;
                }
            }
        }
        return false;
    }

    uintptr_t to_host(uintptr_t guest) const {
        if (guest < guestBase) return 0;
        uintptr_t o = guest - guestBase;
        if (o >= size) return 0;
        return hostBase + o;
    }

    template<typename T>
    T rd(uintptr_t g, const Process& p, T def = T{}) const {
        T v{};
        uintptr_t h = to_host(g);
        if (!h) return def;
        return p.read(h, &v, sizeof(T)) ? v : def;
    }
};
