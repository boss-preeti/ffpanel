#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <intrin.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <ctime>
#include <cstdio>

#pragma comment(lib, "bcrypt.lib")

// FILL: 64 bytes X||Y from keygen init (replace these 64 zeroes)
static const uint8_t kPubKey[64] = {
    253, 241, 121, 4, 156, 189, 203, 94,
    3, 181, 23, 118, 220, 101, 169, 218,
    147, 122, 125, 107, 6, 57, 38, 161,
    154, 7, 152, 237, 25, 125, 220, 119,
    210, 142, 20, 140, 76, 241, 6, 101,
    241, 46, 217, 2, 247, 88, 51, 159,
    50, 21, 246, 18, 142, 106, 196, 236,
    143, 184, 205, 250, 96, 176, 166, 75
};

static std::vector<uint8_t> b64d(const std::string& s) {
    auto val = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+' || c == '-') return 62;
        if (c == '/' || c == '_') return 63;
        return -1;
    };
    std::vector<uint8_t> out;
    int buf = 0, bits = 0;
    for (char c : s) {
        if (c == '=') break;
        int v = val(c);
        if (v < 0) continue;
        buf = (buf << 6) | v;
        bits += 6;
        if (bits >= 8) { bits -= 8; out.push_back((buf >> bits) & 0xFF); }
    }
    return out;
}

static void sha256(const uint8_t* d, size_t n, uint8_t out[32]) {
    BCRYPT_ALG_HANDLE h = nullptr; BCRYPT_HASH_HANDLE hh = nullptr;
    BCryptOpenAlgorithmProvider(&h, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    BCryptCreateHash(h, &hh, nullptr, 0, nullptr, 0, 0);
    BCryptHashData(hh, (PUCHAR)d, (ULONG)n, 0);
    BCryptFinishHash(hh, out, 32, 0);
    BCryptDestroyHash(hh); BCryptCloseAlgorithmProvider(h, 0);
}

inline std::string compute_hwid() {
    std::string m;
    HKEY hk;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Cryptography",
                      0, KEY_READ | KEY_WOW64_64KEY, &hk) == ERROR_SUCCESS) {
        wchar_t buf[64] = {0}; DWORD sz = sizeof(buf);
        if (RegQueryValueExW(hk, L"MachineGuid", nullptr, nullptr,
                             (LPBYTE)buf, &sz) == ERROR_SUCCESS)
            m.append((char*)buf, sz / 2);
        RegCloseKey(hk);
    }
    DWORD serial = 0;
    GetVolumeInformationA("C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
    m += std::to_string(serial);
    int cpu[4]; __cpuid(cpu, 0);
    m.append((char*)&cpu[1], 4); m.append((char*)&cpu[3], 4);
    uint8_t d[32]; sha256((uint8_t*)m.data(), m.size(), d);
    char hex[65] = {0};
    for (int i = 0; i < 32; i++) sprintf(hex + 2*i, "%02x", d[i]);
    return hex;
}

static bool ecdsa_verify(const uint8_t sig[64], const uint8_t* msg, size_t n) {
    struct { BCRYPT_ECCKEY_BLOB hdr; uint8_t xy[64]; } blob{};
    blob.hdr.dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC;
    blob.hdr.cbKey = 32;
    memcpy(blob.xy, kPubKey, 64);

    BCRYPT_ALG_HANDLE a = nullptr;
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) < 0) return false;
    BCRYPT_KEY_HANDLE k = nullptr;
    if (BCryptImportKeyPair(a, nullptr, BCRYPT_ECCPUBLIC_BLOB, &k,
                            (PUCHAR)&blob, sizeof(blob), 0) < 0) {
        BCryptCloseAlgorithmProvider(a, 0); return false;
    }
    uint8_t hash[32]; sha256(msg, n, hash);
    NTSTATUS st = BCryptVerifySignature(k, nullptr, hash, 32, (PUCHAR)sig, 64, 0);
    BCryptDestroyKey(k); BCryptCloseAlgorithmProvider(a, 0);
    return st >= 0;
}

static bool dbg_check() {
    if (IsDebuggerPresent()) return true;
    BOOL r = FALSE; CheckRemoteDebuggerPresent(GetCurrentProcess(), &r);
    if (r) return true;
    HMODULE n = GetModuleHandleA("ntdll.dll");
    if (n) {
        using F = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
        auto q = (F)GetProcAddress(n, "NtQueryInformationProcess");
        if (q) { DWORD port = 0; if (q(GetCurrentProcess(), 7, &port, sizeof(port), nullptr) == 0 && port) return true; }
    }
    return false;
}

inline bool license_check() {
    if (dbg_check()) return false;

    wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH);
    std::wstring dir = p; dir = dir.substr(0, dir.find_last_of(L"\\/"));
    std::wstring kp = dir + L"\\license.txt";

    HANDLE f = CreateFileW(kp.c_str(), GENERIC_READ, FILE_SHARE_READ,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD sz = GetFileSize(f, nullptr);
    if (sz == 0 || sz > 4096) { CloseHandle(f); return false; }
    std::string tok(sz, '\0'); DWORD got = 0;
    ReadFile(f, &tok[0], sz, &got, nullptr); CloseHandle(f);
    while (!tok.empty() && (tok.back()=='\n'||tok.back()=='\r'||tok.back()==' ')) tok.pop_back();

    auto dot = tok.find('.');
    if (dot == std::string::npos) return false;
    std::string b64p = tok.substr(0, dot), b64s = tok.substr(dot+1);

    auto sig = b64d(b64s);
    if (sig.size() != 64) return false;
    if (!ecdsa_verify(sig.data(), (const uint8_t*)b64p.data(), b64p.size())) return false;

    auto pay = b64d(b64p);
    std::string body((char*)pay.data(), pay.size());

    auto get = [&](const char* key) -> std::string {
        std::string nd = std::string("\"") + key + "\":\"";
        auto i = body.find(nd); if (i == std::string::npos) return "";
        i += nd.size(); auto e = body.find('"', i);
        return e == std::string::npos ? "" : body.substr(i, e - i);
    };

    if (get("h") != compute_hwid()) return false;
    try {
        int64_t exp = std::stoll(get("e"));
        if ((int64_t)time(nullptr) > exp) return false;
    } catch (...) { return false; }

    return true;
}
