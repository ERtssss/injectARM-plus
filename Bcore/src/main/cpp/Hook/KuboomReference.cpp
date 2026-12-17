#include <list>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <thread>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <jni.h>
#include <unistd.h>
#include <dirent.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include <sys/mman.h>
#include <android/log.h>
#include <elf.h>
#include <link.h>
#include <deque>
#include <time.h>

#ifndef DT_GNU_HASH
#define DT_GNU_HASH 0x6ffffef5
#endif

#ifndef SEC_RELEASE_MODE
#define SEC_RELEASE_MODE 0
#endif

#include "../Includes/Logger.h"
#include "../Includes/obfuscate.h"
#include "../Includes/Utils.hpp"
#include "../Includes/Menu/Menu.hpp"
#include "../Includes/Menu/Jni.hpp"
#include "../Includes/Macros.h"
#include "../Dobby/dobby.h"
#include "HookRegistry.h"
#include "KuboomReference.h"

#if SEC_RELEASE_MODE
  #undef LOGI
  #undef LOGD
  #undef LOGW
  #undef LOGE
  #define LOGI(...) ((void)0)
  #define LOGD(...) ((void)0)
  #define LOGW(...) ((void)0)
  #define LOGE(...) ((void)0)
  #define MDBG(...) ((void)0)
#else
  #define MDBG(fmt, ...) __android_log_print(ANDROID_LOG_ERROR, "MOD_DBG", fmt, ##__VA_ARGS__)
#endif

namespace injectarmplus {
namespace kuboomref {

#define targetLibName OBFUSCATE("libil2cpp.so")

static const int MAX_FEAT_NUM = 160;
namespace Security {

constexpr uint64_t Hash64Rec(const char* s, uint64_t h) {
    return (*s == '\0')
        ? h
        : Hash64Rec(s + 1, (h ^ static_cast<uint64_t>(static_cast<unsigned char>(*s))) * 1099511628211ULL);
}

constexpr uint64_t Hash64(const char* s) {
    return Hash64Rec(s, 14695981039346656037ULL);
}

inline uint64_t Hash64Runtime(const char* s) {
    uint64_t h = 14695981039346656037ULL;
    if (!s) return h;
    while (*s) {
        h ^= static_cast<uint64_t>(static_cast<unsigned char>(*s++));
        h *= 1099511628211ULL;
    }
    return h;
}

inline uint64_t CombineHash(uint64_t a, uint64_t b) {
    return a ^ (b + 0x9E3779B97F4A7C15ULL + (a << 6) + (a >> 2));
}

#define H64(str) (Security::Hash64(str))

template <typename T>
class SecVar {
    static_assert(sizeof(T) <= sizeof(uint32_t), "SecVar supports bool/int/float");
    std::atomic<uint64_t> packed_;

    static uint32_t NextKey(uint32_t x) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        return x ? x : 0xA5C3F00Du;
    }

    static uint64_t Pack(T val, uint32_t key) {
        uint32_t bits = 0;
        std::memcpy(&bits, &val, sizeof(T));
        uint32_t enc = bits ^ key;
        return (static_cast<uint64_t>(key) << 32) | static_cast<uint64_t>(enc);
    }

public:
    explicit SecVar(T init = T{}) {
        uint32_t seed = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this) ^ 0x9E3779B9u);
        packed_.store(Pack(init, NextKey(seed)), std::memory_order_relaxed);
    }

    T Get() const {
        uint64_t p = packed_.load(std::memory_order_relaxed);
        uint32_t key = static_cast<uint32_t>(p >> 32);
        uint32_t bits = static_cast<uint32_t>(p & 0xFFFFFFFFu) ^ key;
        T out{};
        std::memcpy(&out, &bits, sizeof(T));
        return out;
    }

    void Set(T val) {
        uint64_t cur = packed_.load(std::memory_order_relaxed);
        uint32_t nk = NextKey(static_cast<uint32_t>(cur >> 32) ^ 0x5BD1E995u);
        packed_.store(Pack(val, nk), std::memory_order_relaxed);
    }

    void ReKey() {
        uint64_t cur = packed_.load(std::memory_order_relaxed);
        for (int tries = 0; tries < 3; ++tries) {
            uint32_t oldKey = static_cast<uint32_t>(cur >> 32);
            uint32_t bits = static_cast<uint32_t>(cur & 0xFFFFFFFFu) ^ oldKey;
            uint32_t newKey = NextKey(oldKey ^ 0x27D4EB2Du);
            uint64_t next = (static_cast<uint64_t>(newKey) << 32) | static_cast<uint64_t>(bits ^ newKey);
            if (packed_.compare_exchange_weak(cur, next, std::memory_order_relaxed)) break;
        }
    }

    operator T() const { return Get(); }
    SecVar& operator=(T val) { Set(val); return *this; }
};

static std::atomic<bool> g_Tampered(false);
static std::atomic<bool> g_WatchdogStarted(false);

inline bool IsTampered() {
    return g_Tampered.load(std::memory_order_relaxed);
}

static bool IsOwnChildPid(int pid) {
    if (pid <= 0) return false;
    char path[64];
    std::snprintf(path, sizeof(path), OBFUSCATE("/proc/%d/status"), pid);
    FILE* f = std::fopen(path, "r");
    if (!f) return false;
    char line[128];
    int ppid = -1;
    while (std::fgets(line, sizeof(line), f)) {
        if (std::strncmp(line, OBFUSCATE("PPid:"), 5) == 0) {
            ppid = std::atoi(line + 5);
            break;
        }
    }
    std::fclose(f);
    return ppid == static_cast<int>(getpid());
}

static bool HasTracerPid() {
    FILE* f = std::fopen(OBFUSCATE("/proc/self/status"), "r");
    if (!f) return false;
    char line[256];
    bool traced = false;
    while (std::fgets(line, sizeof(line), f)) {
        if (std::strncmp(line, OBFUSCATE("TracerPid:"), 10) == 0) {
            int pid = std::atoi(line + 10);
            if (pid > 0 && !IsOwnChildPid(pid)) traced = true;
            break;
        }
    }
    std::fclose(f);
    return traced;
}

static bool HasSuspiciousMaps() {
    FILE* f = std::fopen(OBFUSCATE("/proc/self/maps"), "r");
    if (!f) return false;
    char line[512];
    bool bad = false;
    while (std::fgets(line, sizeof(line), f)) {
        if (std::strstr(line, OBFUSCATE("frida")) ||
            std::strstr(line, OBFUSCATE("gum-js-loop")) ||
            std::strstr(line, OBFUSCATE("libgadget")) ||
            std::strstr(line, OBFUSCATE("libmemdumper"))) {
            bad = true;
            break;
        }
    }
    std::fclose(f);
    return bad;
}

static bool HasFridaThreads() {
    DIR* dir = opendir(OBFUSCATE("/proc/self/task"));
    if (!dir) return false;
    bool bad = false;
    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr) {
        if (ent->d_name[0] < '0' || ent->d_name[0] > '9') continue;
        char path[128];
        std::snprintf(path, sizeof(path), OBFUSCATE("/proc/self/task/%s/comm"), ent->d_name);
        FILE* f = std::fopen(path, "r");
        if (!f) continue;
        char name[64] = { 0 };
        if (std::fgets(name, sizeof(name), f)) {
            if (std::strstr(name, OBFUSCATE("gum-js-loop")) ||
                std::strstr(name, OBFUSCATE("pool-frida")) ||
                std::strstr(name, OBFUSCATE("linjector"))) {
                bad = true;
            }
        }
        std::fclose(f);
        if (bad) break;
    }
    closedir(dir);
    return bad;
}

static void* WatchdogThread(void*) {
    sleep(6);
    while (true) {
#if SEC_RELEASE_MODE
        if (HasTracerPid() || HasSuspiciousMaps() || HasFridaThreads()) {
            g_Tampered.store(true, std::memory_order_relaxed);
            break;
        }
#endif
        sleep(3);
    }
    return nullptr;
}

inline void StartWatchdog() {
    if (g_WatchdogStarted.exchange(true)) return;
    pthread_t pt;
    if (pthread_create(&pt, nullptr, WatchdogThread, nullptr) == 0) {
        pthread_detach(pt);
    }
}

} // namespace Security

static uintptr_t     g_Il2CppBase             = 0;
static volatile bool g_Il2CppInitDone         = false;
static volatile bool g_Ready                  = false;
static volatile bool g_RetryReq               = false;
static size_t        g_Off_UnityObj_CachedPtr = 0x10;

static int g_HooksOk = 0, g_HooksTotal = 0;
static int g_PatchOk = 0, g_PatchTotal = 0;
static int g_ErrClass = 0, g_ErrMethod = 0, g_ErrAddr = 0, g_ErrHook = 0;

static bool g_ToggleState[MAX_FEAT_NUM] = { false };

static bool IsSanePtr(const void* p) {
    uintptr_t v = (uintptr_t)p;
    return v >= 0x10000000ULL && v < 0x0000FFFFFFFFFFFFULL;
}

static bool IsUnityObjAlive(void* obj) {
    if (!IsSanePtr(obj)) return false;
    return (*(void**)((uintptr_t)obj + g_Off_UnityObj_CachedPtr)) != nullptr;
}

struct Vec3      { float x, y, z; };
struct Vec2      { float x, y; };
struct Quat      { float x, y, z, w; };
struct Ray       { Vec3 m_Origin; Vec3 m_Direction; };
struct ColorRGBA { float r, g, b, a; };

// ARM64 ABI CodeStage ObscuredTypes
struct ObscuredFloatVal {
    int32_t currentCryptoKey;
    int32_t _pad0;
    void*   hiddenValue;
    float   fakeValue;
    uint8_t inited;
    uint8_t _pad1[3];
};

struct ObscuredIntVal {
    int32_t currentCryptoKey;
    int32_t hiddenValue;
    int32_t fakeValue;
    uint8_t inited;
    uint8_t _pad[3];
};

struct Il2CppDomain;
struct Il2CppAssembly;
struct Il2CppImage;
struct Il2CppClass;
struct Il2CppType;
struct FieldInfo;
struct MethodInfo { void* methodPointer; };

typedef int32_t (*il2cpp_init_t)(const char*);
typedef int32_t (*il2cpp_init_utf16_t)(const uint16_t*);
typedef Il2CppDomain* (*il2cpp_domain_get_t)();
typedef void* (*il2cpp_thread_attach_t)(Il2CppDomain*);
typedef const Il2CppAssembly** (*il2cpp_domain_get_assemblies_t)(const Il2CppDomain*, size_t*);
typedef const Il2CppImage* (*il2cpp_assembly_get_image_t)(const Il2CppAssembly*);
typedef Il2CppClass* (*il2cpp_class_from_name_t)(const Il2CppImage*, const char*, const char*);
typedef size_t (*il2cpp_image_get_class_count_t)(const Il2CppImage*);
typedef Il2CppClass* (*il2cpp_image_get_class_t)(const Il2CppImage*, size_t);
typedef Il2CppClass* (*il2cpp_class_get_parent_t)(Il2CppClass*);
typedef Il2CppClass* (*il2cpp_class_get_nested_types_t)(Il2CppClass*, void**);
typedef const char* (*il2cpp_class_get_name_t)(Il2CppClass*);
typedef const char* (*il2cpp_class_get_namespace_t)(Il2CppClass*);
typedef Il2CppClass* (*il2cpp_object_get_class_t)(void*);
typedef const Il2CppType* (*il2cpp_class_get_type_t)(Il2CppClass*);
typedef void* (*il2cpp_type_get_object_t)(const Il2CppType*);
typedef bool (*il2cpp_class_is_subclass_of_t)(Il2CppClass*, Il2CppClass*, bool);
typedef Il2CppClass* (*il2cpp_class_from_il2cpp_type_t)(const Il2CppType*);
typedef const MethodInfo* (*il2cpp_class_get_method_from_name_t)(Il2CppClass*, const char*, int);
typedef const MethodInfo* (*il2cpp_class_get_methods_t)(Il2CppClass*, void**);
typedef const char* (*il2cpp_method_get_name_t)(const MethodInfo*);
typedef uint32_t (*il2cpp_method_get_param_count_t)(const MethodInfo*);
typedef const Il2CppType* (*il2cpp_method_get_param_t)(const MethodInfo*, uint32_t);
typedef uint32_t (*il2cpp_method_get_flags_t)(const MethodInfo*, uint32_t*);
typedef const Il2CppType* (*il2cpp_method_get_return_type_t)(const MethodInfo*);
typedef int (*il2cpp_type_get_type_t)(const Il2CppType*);
typedef FieldInfo* (*il2cpp_class_get_field_from_name_t)(Il2CppClass*, const char*);
typedef FieldInfo* (*il2cpp_class_get_fields_t)(Il2CppClass*, void**);
typedef const char* (*il2cpp_field_get_name_t)(FieldInfo*);
typedef size_t (*il2cpp_field_get_offset_t)(FieldInfo*);
typedef uint32_t (*il2cpp_field_get_flags_t)(FieldInfo*);
typedef const Il2CppType* (*il2cpp_field_get_type_t)(FieldInfo*);
typedef void (*il2cpp_field_static_get_value_t)(FieldInfo*, void*);
typedef void* (*il2cpp_string_new_t)(const char*);
typedef int32_t (*il2cpp_string_length_t)(void*);
typedef const uint16_t* (*il2cpp_string_chars_t)(void*);
typedef uint32_t (*il2cpp_array_length_t)(void*);
typedef void* (*il2cpp_runtime_invoke_t)(const MethodInfo*, void*, void**, void**);

static il2cpp_init_t       orig_il2cpp_init       = nullptr;
static il2cpp_init_utf16_t orig_il2cpp_init_utf16 = nullptr;

static int32_t hk_il2cpp_init(const char* domain_name) {
    int32_t res = orig_il2cpp_init(domain_name);
    g_Il2CppInitDone = true;
    LOGI(OBFUSCATE("il2cpp_init done (res=%d)"), res);
    return res;
}

static int32_t hk_il2cpp_init_utf16(const uint16_t* domain_name) {
    int32_t res = orig_il2cpp_init_utf16(domain_name);
    g_Il2CppInitDone = true;
    LOGI(OBFUSCATE("il2cpp_init_utf16 done (res=%d)"), res);
    return res;
}

// ============================================================
//   ARM64 Hex DobbyCodePatch
// ============================================================
enum PatchKind {
    PK_RET       = 0, // 4B: RET
    PK_RET_TRUE  = 1, // 8B: MOV W0, #1; RET
    PK_RET_FALSE = 2, // 8B: MOV W0, #0; RET
    PK_RET_999   = 3, // 8B: MOV W0, #999; RET
    PK_RET_0F    = 4, // 8B: FMOV S0, WZR; RET
    PK_RET_0D    = 5  // 8B: FMOV D0, XZR; RET
};

enum RetExpect    { RET_ANY = 0, RET_VOID = 1, RET_BOOL = 2, RET_INT = 3, RET_FLOAT = 4, RET_DBL = 5 };
enum StaticExpect { STAT_ANY = -1, STAT_INSTANCE = 0, STAT_STATIC = 1 };

struct DynPatchEntry {
    int       featNum;
    uintptr_t addr;
    size_t    size;
    uint8_t   origBytes[8];
    uint8_t   patchBytes[8];
    bool      applied;
};

static pthread_mutex_t                     g_PatchMutex = PTHREAD_MUTEX_INITIALIZER;
static std::vector<DynPatchEntry>          g_DynPatches;
static std::unordered_map<uintptr_t, bool> g_HookedAddrs;

static bool WriteCodeBytes(uintptr_t addr, const void* data, size_t size) {
    if (!addr || !data || size == 0) return false;
#if defined(__aarch64__)
    if (DobbyCodePatch((void*)addr, (uint8_t*)data, (uint32_t)size) == 0) {
        return true;
    }
#endif
    long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) pageSize = 4096;
    uintptr_t mask  = (uintptr_t)pageSize - 1;
    uintptr_t start = addr & ~mask;
    uintptr_t end   = (addr + size + mask) & ~mask;
    if (mprotect((void*)start, (size_t)(end - start), PROT_READ | PROT_WRITE) != 0) return false;
    memcpy((void*)addr, data, size);
    __builtin___clear_cache((char*)addr, (char*)(addr + size));
    mprotect((void*)start, (size_t)(end - start), PROT_READ | PROT_EXEC);
    return true;
}

static void ApplyFeaturePatches(int featNum, bool enable) {
    if (enable && Security::IsTampered()) return;
    pthread_mutex_lock(&g_PatchMutex);
    for (size_t i = 0; i < g_DynPatches.size(); ++i) {
        DynPatchEntry& e = g_DynPatches[i];
        if (e.featNum != featNum || !e.addr) continue;
        if (enable && !e.applied) {
            if (WriteCodeBytes(e.addr, e.patchBytes, e.size)) e.applied = true;
        } else if (!enable && e.applied) {
            if (WriteCodeBytes(e.addr, e.origBytes, e.size)) e.applied = false;
        }
    }
    pthread_mutex_unlock(&g_PatchMutex);
}

namespace AutoUpdate {
    static il2cpp_domain_get_t                 domain_get                 = nullptr;
    static il2cpp_thread_attach_t              thread_attach              = nullptr;
    static il2cpp_domain_get_assemblies_t      domain_get_assemblies      = nullptr;
    static il2cpp_assembly_get_image_t         assembly_get_image         = nullptr;
    static il2cpp_class_from_name_t            class_from_name            = nullptr;
    static il2cpp_image_get_class_count_t      image_get_class_count      = nullptr;
    static il2cpp_image_get_class_t            image_get_class            = nullptr;
    static il2cpp_class_get_parent_t           class_get_parent           = nullptr;
    static il2cpp_class_get_nested_types_t     class_get_nested_types     = nullptr;
    static il2cpp_class_get_name_t             class_get_name             = nullptr;
    static il2cpp_class_get_namespace_t        class_get_namespace        = nullptr;
    static il2cpp_object_get_class_t           object_get_class           = nullptr;
    static il2cpp_class_get_type_t             class_get_type             = nullptr;
    static il2cpp_type_get_object_t            type_get_object            = nullptr;
    static il2cpp_class_is_subclass_of_t       class_is_subclass_of       = nullptr;
    static il2cpp_class_from_il2cpp_type_t     class_from_il2cpp_type     = nullptr;
    static il2cpp_class_get_method_from_name_t class_get_method_from_name = nullptr;
    static il2cpp_class_get_methods_t          class_get_methods          = nullptr;
    static il2cpp_method_get_name_t            method_get_name            = nullptr;
    static il2cpp_method_get_param_count_t     method_get_param_count     = nullptr;
    static il2cpp_method_get_param_t           method_get_param           = nullptr;
    static il2cpp_method_get_flags_t           method_get_flags           = nullptr;
    static il2cpp_method_get_return_type_t     method_get_return_type     = nullptr;
    static il2cpp_type_get_type_t              type_get_type              = nullptr;
    static il2cpp_class_get_field_from_name_t  class_get_field_from_name  = nullptr;
    static il2cpp_class_get_fields_t           class_get_fields           = nullptr;
    static il2cpp_field_get_name_t             field_get_name             = nullptr;
    static il2cpp_field_get_offset_t           field_get_offset           = nullptr;
    static il2cpp_field_get_flags_t            field_get_flags            = nullptr;
    static il2cpp_field_get_type_t             field_get_type             = nullptr;
    static il2cpp_field_static_get_value_t     field_static_get_value     = nullptr;
    static il2cpp_string_new_t                 string_new                 = nullptr;
    static il2cpp_string_length_t              string_length              = nullptr;
    static il2cpp_string_chars_t               string_chars               = nullptr;
    static il2cpp_array_length_t               array_length               = nullptr;
    static il2cpp_runtime_invoke_t             runtime_invoke             = nullptr;

    static std::unordered_map<uint64_t, Il2CppClass*> g_ClsHashCache;

    typedef void* (*FindObjectsOfTypeAll_t)(void* typeObj);
    static FindObjectsOfTypeAll_t fn_FindObjectsOfTypeAll = nullptr;
    static Il2CppClass*           cls_UnityObject         = nullptr;

    typedef ObscuredFloatVal (*ObscuredFloat_FromFloat_t)(float val);
    typedef ObscuredIntVal   (*ObscuredInt_FromInt_t)(int32_t val);
    static ObscuredFloat_FromFloat_t fn_ObscuredFloat_FromFloat = nullptr;
    static ObscuredInt_FromInt_t     fn_ObscuredInt_FromInt     = nullptr;

    struct ElfSymResolver {
        uintptr_t        base     = 0;
        const Elf64_Sym* symtab   = nullptr;
        const char*      strtab   = nullptr;
        size_t           symCount = 0;

        static uintptr_t FixPtr(uintptr_t val, uintptr_t loadBias) {
            return (val && val < loadBias) ? (loadBias + val) : val;
        }

        bool Parse(const struct dl_phdr_info* info) {
            base = (uintptr_t)info->dlpi_addr;
            if (!base) return false;

            const Elf64_Dyn* dyn = nullptr;
            for (int i = 0; i < info->dlpi_phnum; ++i) {
                if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) {
                    dyn = (const Elf64_Dyn*)(base + info->dlpi_phdr[i].p_vaddr);
                    break;
                }
            }
            if (!dyn) return false;

            const uint32_t* sysvHash = nullptr;
            const uint32_t* gnuHash  = nullptr;

            for (; dyn->d_tag != DT_NULL; ++dyn) {
                uintptr_t val = (uintptr_t)dyn->d_un.d_ptr;
                if      (dyn->d_tag == DT_SYMTAB)   symtab   = (const Elf64_Sym*)FixPtr(val, base);
                else if (dyn->d_tag == DT_STRTAB)   strtab   = (const char*)FixPtr(val, base);
                else if (dyn->d_tag == DT_HASH)     sysvHash = (const uint32_t*)FixPtr(val, base);
                else if (dyn->d_tag == DT_GNU_HASH) gnuHash  = (const uint32_t*)FixPtr(val, base);
            }
            if (!symtab || !strtab) return false;

            if (sysvHash) {
                symCount = sysvHash[1];
            } else if (gnuHash) {
                uint32_t nbuckets  = gnuHash[0];
                uint32_t symoffset = gnuHash[1];
                uint32_t bloomSize = gnuHash[2];
                if (nbuckets == 0 || nbuckets > 0x100000u || bloomSize > 0x100000u) return false;
                const uint32_t* buckets = (const uint32_t*)((const uint64_t*)(gnuHash + 4) + bloomSize);
                const uint32_t* chains  = buckets + nbuckets;
                uint32_t maxIdx = 0;
                for (uint32_t i = 0; i < nbuckets; ++i) {
                    if (buckets[i] > maxIdx) maxIdx = buckets[i];
                }
                if (maxIdx >= symoffset) {
                    uint32_t idx = maxIdx;
                    uint32_t guard = 0;
                    while ((chains[idx - symoffset] & 1u) == 0 && ++guard < 0x200000u) ++idx;
                    symCount = idx + 1;
                } else {
                    symCount = symoffset;
                }
            }
            return symCount > 0;
        }

        void* Find(const char* name) const {
            if (!symtab || !strtab || !name) return nullptr;
            for (size_t i = 0; i < symCount; ++i) {
                const Elf64_Sym& s = symtab[i];
                if (s.st_shndx == SHN_UNDEF || s.st_value == 0) continue;
                if (strcmp(strtab + s.st_name, name) == 0) {
                    return (void*)(base + s.st_value);
                }
            }
            return nullptr;
        }
    };

    struct PhdrFindCtx {
        const char*     libName;
        ElfSymResolver* out;
        bool            found;
    };

    static int FindLibPhdrCb(struct dl_phdr_info* info, size_t, void* data) {
        PhdrFindCtx* ctx = (PhdrFindCtx*)data;
        if (!info || !info->dlpi_name || !info->dlpi_name[0]) return 0;
        if (strstr(info->dlpi_name, ctx->libName)) {
            if (ctx->out->Parse(info)) {
                ctx->found = true;
                return 1;
            }
        }
        return 0;
    }

    static uintptr_t FindLibFromMaps(const char* name, char* outPath, size_t outSize) {
        FILE* f = fopen(OBFUSCATE("/proc/self/maps"), "r");
        if (!f) return 0;
        char line[512];
        uintptr_t minBase = 0;
        bool saved = false;
        size_t nameLen = strlen(name);
        while (fgets(line, sizeof(line), f)) {
            if (!strstr(line, name)) continue;
            char* p = strchr(line, '/');
            if (!p) continue;
            size_t len = strlen(p);
            while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r')) p[--len] = '\0';
            if (len < nameLen || strcmp(p + len - nameLen, name) != 0) continue;
            uintptr_t s = (uintptr_t)strtoull(line, nullptr, 16);
            if (s && (!minBase || s < minBase)) minBase = s;
            if (!saved && outPath && outSize > 0) { snprintf(outPath, outSize, "%s", p); saved = true; }
        }
        fclose(f);
        return minBase;
    }

    static uintptr_t RefreshBase() {
        if (g_Il2CppBase) return g_Il2CppBase;
        if (domain_get) {
            Dl_info info;
            if (dladdr((void*)domain_get, &info) && info.dli_fbase) {
                g_Il2CppBase = (uintptr_t)info.dli_fbase;
                return g_Il2CppBase;
            }
        }
        uintptr_t b = FindLibFromMaps(targetLibName, nullptr, 0);
        if (b) g_Il2CppBase = b;
        return g_Il2CppBase;
    }

    static bool IsValidAddr(uintptr_t addr) {
        uintptr_t base = g_Il2CppBase ? g_Il2CppBase : RefreshBase();
        if (!base || !addr || addr < base || addr > base + 0x20000000) return false;
#if defined(__aarch64__)
        if ((addr & 3) != 0) return false;
#endif
        return true;
    }

    static void* SafeInvoke(const MethodInfo* mi, void* obj, void** params = nullptr) {
        if (!mi || !runtime_invoke) return nullptr;
        void* exc = nullptr;
        void* ret = runtime_invoke(mi, obj, params, &exc);
        if (exc) {
            MDBG("SafeInvoke C# exc in %s", method_get_name ? method_get_name(mi) : "?");
            return nullptr;
        }
        return ret;
    }

    static size_t GetArm64CodeLen(uintptr_t addr) {
#if defined(__aarch64__)
        const uint32_t* code = (const uint32_t*)addr;
        for (int i = 0; i < 4; ++i) {
            uint32_t insn = code[i];
            if (insn == 0xD65F03C0u ||
                (insn & 0xFC000000u) == 0x14000000u ||
                (insn & 0xFFFFFC1Fu) == 0xD61F0000u) {
                return (size_t)((i + 1) * 4);
            }
        }
#endif
        return 16;
    }

    static bool ResolveExportsAndHookInit() {
        ElfSymResolver elf;
        PhdrFindCtx ctx = { targetLibName, &elf, false };
        dl_iterate_phdr(FindLibPhdrCb, &ctx);
        if (!ctx.found || !elf.base) return false;

        g_Il2CppBase = elf.base;

        domain_get                 = (il2cpp_domain_get_t)elf.Find(OBFUSCATE("il2cpp_domain_get"));
        thread_attach              = (il2cpp_thread_attach_t)elf.Find(OBFUSCATE("il2cpp_thread_attach"));
        domain_get_assemblies      = (il2cpp_domain_get_assemblies_t)elf.Find(OBFUSCATE("il2cpp_domain_get_assemblies"));
        assembly_get_image         = (il2cpp_assembly_get_image_t)elf.Find(OBFUSCATE("il2cpp_assembly_get_image"));
        class_from_name            = (il2cpp_class_from_name_t)elf.Find(OBFUSCATE("il2cpp_class_from_name"));
        image_get_class_count      = (il2cpp_image_get_class_count_t)elf.Find(OBFUSCATE("il2cpp_image_get_class_count"));
        image_get_class            = (il2cpp_image_get_class_t)elf.Find(OBFUSCATE("il2cpp_image_get_class"));
        class_get_parent           = (il2cpp_class_get_parent_t)elf.Find(OBFUSCATE("il2cpp_class_get_parent"));
        class_get_nested_types     = (il2cpp_class_get_nested_types_t)elf.Find(OBFUSCATE("il2cpp_class_get_nested_types"));
        class_get_name             = (il2cpp_class_get_name_t)elf.Find(OBFUSCATE("il2cpp_class_get_name"));
        class_get_namespace        = (il2cpp_class_get_namespace_t)elf.Find(OBFUSCATE("il2cpp_class_get_namespace"));
        object_get_class           = (il2cpp_object_get_class_t)elf.Find(OBFUSCATE("il2cpp_object_get_class"));
        class_get_type             = (il2cpp_class_get_type_t)elf.Find(OBFUSCATE("il2cpp_class_get_type"));
        type_get_object            = (il2cpp_type_get_object_t)elf.Find(OBFUSCATE("il2cpp_type_get_object"));
        class_is_subclass_of       = (il2cpp_class_is_subclass_of_t)elf.Find(OBFUSCATE("il2cpp_class_is_subclass_of"));
        class_from_il2cpp_type     = (il2cpp_class_from_il2cpp_type_t)elf.Find(OBFUSCATE("il2cpp_class_from_il2cpp_type"));
        class_get_method_from_name = (il2cpp_class_get_method_from_name_t)elf.Find(OBFUSCATE("il2cpp_class_get_method_from_name"));
        class_get_methods          = (il2cpp_class_get_methods_t)elf.Find(OBFUSCATE("il2cpp_class_get_methods"));
        method_get_name            = (il2cpp_method_get_name_t)elf.Find(OBFUSCATE("il2cpp_method_get_name"));
        method_get_param_count     = (il2cpp_method_get_param_count_t)elf.Find(OBFUSCATE("il2cpp_method_get_param_count"));
        method_get_param           = (il2cpp_method_get_param_t)elf.Find(OBFUSCATE("il2cpp_method_get_param"));
        method_get_flags           = (il2cpp_method_get_flags_t)elf.Find(OBFUSCATE("il2cpp_method_get_flags"));
        method_get_return_type     = (il2cpp_method_get_return_type_t)elf.Find(OBFUSCATE("il2cpp_method_get_return_type"));
        type_get_type              = (il2cpp_type_get_type_t)elf.Find(OBFUSCATE("il2cpp_type_get_type"));
        class_get_field_from_name  = (il2cpp_class_get_field_from_name_t)elf.Find(OBFUSCATE("il2cpp_class_get_field_from_name"));
        class_get_fields           = (il2cpp_class_get_fields_t)elf.Find(OBFUSCATE("il2cpp_class_get_fields"));
        field_get_name             = (il2cpp_field_get_name_t)elf.Find(OBFUSCATE("il2cpp_field_get_name"));
        field_get_offset           = (il2cpp_field_get_offset_t)elf.Find(OBFUSCATE("il2cpp_field_get_offset"));
        field_get_flags            = (il2cpp_field_get_flags_t)elf.Find(OBFUSCATE("il2cpp_field_get_flags"));
        field_get_type             = (il2cpp_field_get_type_t)elf.Find(OBFUSCATE("il2cpp_field_get_type"));
        field_static_get_value     = (il2cpp_field_static_get_value_t)elf.Find(OBFUSCATE("il2cpp_field_static_get_value"));
        string_new                 = (il2cpp_string_new_t)elf.Find(OBFUSCATE("il2cpp_string_new"));
        string_length              = (il2cpp_string_length_t)elf.Find(OBFUSCATE("il2cpp_string_length"));
        string_chars               = (il2cpp_string_chars_t)elf.Find(OBFUSCATE("il2cpp_string_chars"));
        array_length               = (il2cpp_array_length_t)elf.Find(OBFUSCATE("il2cpp_array_length"));
        runtime_invoke             = (il2cpp_runtime_invoke_t)elf.Find(OBFUSCATE("il2cpp_runtime_invoke"));

        if (!domain_get || !domain_get_assemblies || !assembly_get_image ||
            !class_from_name || !class_get_method_from_name) return false;

#if defined(__aarch64__)
        void* pInit      = elf.Find(OBFUSCATE("il2cpp_init"));
        void* pInitUtf16 = elf.Find(OBFUSCATE("il2cpp_init_utf16"));
        if (pInit && !orig_il2cpp_init && IsValidAddr((uintptr_t)pInit))
            DobbyHook(pInit, (void*)hk_il2cpp_init, (void**)&orig_il2cpp_init);
        if (pInitUtf16 && !orig_il2cpp_init_utf16 && IsValidAddr((uintptr_t)pInitUtf16))
            DobbyHook(pInitUtf16, (void*)hk_il2cpp_init_utf16, (void**)&orig_il2cpp_init_utf16);
#endif
        return true;
    }

    static bool AttachThreadSafe() {
        if (!domain_get || !domain_get_assemblies) return false;
        Il2CppDomain* dom = domain_get();
        if (!dom) return false;
        size_t count = 0;
        const Il2CppAssembly** asms = domain_get_assemblies(dom, &count);
        if (!asms || count < 5) return false;
        if (thread_attach) thread_attach(dom);
        RefreshBase();
        return true;
    }

    static void* NewString(const char* s) {
        if (!string_new || !s) return nullptr;
        return string_new(s);
    }

    static std::string ReadIl2CppString(void* strObj) {
        if (!IsSanePtr(strObj) || !string_length || !string_chars) return "";
        int32_t len = string_length(strObj);
        if (len <= 0 || len > 512) return "";
        const uint16_t* chars = string_chars(strObj);
        if (!IsSanePtr(chars)) return "";
        std::string out;
        out.reserve((size_t)len);
        for (int32_t i = 0; i < len; ++i) {
            uint16_t c = chars[i];
            out.push_back((c < 0x80) ? (char)c : '?');
        }
        return out;
    }

    static void BuildClassHashCache() {
        g_ClsHashCache.clear();
        if (!domain_get || !domain_get_assemblies || !assembly_get_image ||
            !image_get_class_count || !image_get_class || !class_get_name || !class_get_namespace) return;
        Il2CppDomain* dom = domain_get();
        if (!dom) return;
        size_t count = 0;
        const Il2CppAssembly** asms = domain_get_assemblies(dom, &count);
        if (!asms) return;
        for (size_t i = 0; i < count; ++i) {
            const Il2CppImage* img = assembly_get_image(asms[i]);
            if (!img) continue;
            size_t cc = image_get_class_count(img);
            for (size_t j = 0; j < cc; ++j) {
                Il2CppClass* k = image_get_class(img, j);
                if (!k) continue;
                const char* cn = class_get_name(k);
                if (!cn) continue;
                uint64_t h = Security::CombineHash(
                    Security::Hash64Runtime(class_get_namespace(k)),
                    Security::Hash64Runtime(cn)
                );
                g_ClsHashCache.emplace(h, k);
            }
        }
    }

    static void ClearClassHashCache() {
        g_ClsHashCache.clear();
    }

    static Il2CppClass* GetClassHash(uint64_t nsHash, uint64_t clsHash) {
        if (g_ClsHashCache.empty()) BuildClassHashCache();
        auto it = g_ClsHashCache.find(Security::CombineHash(nsHash, clsHash));
        return (it != g_ClsHashCache.end()) ? it->second : nullptr;
    }

    static Il2CppClass* GetNestedClassHash(Il2CppClass* parent, uint64_t nestedHash) {
        if (!parent || !class_get_nested_types || !class_get_name) return nullptr;
        void* iter = nullptr;
        while (Il2CppClass* n = class_get_nested_types(parent, &iter)) {
            const char* nn = class_get_name(n);
            if (nn && Security::Hash64Runtime(nn) == nestedHash) return n;
        }
        return nullptr;
    }

    static const MethodInfo* FindMethodHash(Il2CppClass* klass, uint64_t methodHash, int args, int firstParamType = -1) {
        if (!klass || !class_get_methods || !method_get_name || !method_get_param_count) return nullptr;
        for (Il2CppClass* cur = klass; cur; cur = class_get_parent ? class_get_parent(cur) : nullptr) {
            void* iter = nullptr;
            while (const MethodInfo* mi = class_get_methods(cur, &iter)) {
                if ((int)method_get_param_count(mi) != args) continue;
                if (Security::Hash64Runtime(method_get_name(mi)) != methodHash) continue;
                if (firstParamType >= 0 && args > 0 && method_get_param && type_get_type) {
                    const Il2CppType* pt = method_get_param(mi, 0);
                    if (!pt || type_get_type(pt) != firstParamType) continue;
                }
                return mi;
            }
        }
        return nullptr;
    }

    static bool CheckSignature(const MethodInfo* mi, StaticExpect statExp, RetExpect retExp, const char* tag) {
        if (!mi) return false;
        if (statExp != STAT_ANY && method_get_flags) {
            bool isStatic = ((method_get_flags(mi, nullptr) & 0x0010u) != 0);
            if (isStatic != (statExp == STAT_STATIC)) { LOGI("SKIP static [%s]", tag); return false; }
        }
        if (retExp != RET_ANY && method_get_return_type && type_get_type) {
            const Il2CppType* rt = method_get_return_type(mi);
            if (rt) {
                int t = type_get_type(rt);
                bool ok = (retExp == RET_VOID  && t == 0x01) ||
                          (retExp == RET_BOOL  && t == 0x02) ||
                          (retExp == RET_INT   && (t == 0x08 || t == 0x09 || t == 0x11)) ||
                          (retExp == RET_FLOAT && t == 0x0C) ||
                          (retExp == RET_DBL   && t == 0x0D);
                if (!ok) { LOGI("SKIP ret 0x%x [%s]", t, tag); return false; }
            }
        }
        return true;
    }

    static size_t GetFieldOffHash(Il2CppClass* klass, uint64_t fieldHash) {
        if (!klass || !class_get_fields || !field_get_name || !field_get_offset) return 0;
        for (Il2CppClass* cur = klass; cur; cur = class_get_parent ? class_get_parent(cur) : nullptr) {
            void* iter = nullptr;
            while (FieldInfo* f = class_get_fields(cur, &iter)) {
                const char* fn = field_get_name(f);
                if (fn && Security::Hash64Runtime(fn) == fieldHash) {
                    return field_get_offset(f);
                }
            }
        }
        return 0;
    }

    static size_t GetFieldOffHash(uint64_t nsHash, uint64_t clsHash, uint64_t fieldHash) {
        return GetFieldOffHash(GetClassHash(nsHash, clsHash), fieldHash);
    }

    static void* GetMethodPtrHash(Il2CppClass* k, uint64_t methodHash, int args, int firstParamType = -1) {
        if (!k) return nullptr;
        const MethodInfo* mi = FindMethodHash(k, methodHash, args, firstParamType);
        if (!mi || !mi->methodPointer || !IsValidAddr((uintptr_t)mi->methodPointer)) return nullptr;
        return mi->methodPointer;
    }

    static void* GetMethodPtrHash(uint64_t nsHash, uint64_t clsHash, uint64_t methodHash, int args, int firstParamType = -1) {
        return GetMethodPtrHash(GetClassHash(nsHash, clsHash), methodHash, args, firstParamType);
    }

    static void InitObjectFinder() {
        cls_UnityObject = GetClassHash(H64("UnityEngine"), H64("Object"));
        fn_FindObjectsOfTypeAll = (FindObjectsOfTypeAll_t)GetMethodPtrHash(
            H64("UnityEngine"), H64("Resources"), H64("FindObjectsOfTypeAll"), 1);

        // ObscuredFloat::op_Implicit(float) и ObscuredInt::op_Implicit(int)
        fn_ObscuredFloat_FromFloat = (ObscuredFloat_FromFloat_t)GetMethodPtrHash(
            H64("CodeStage.AntiCheat.ObscuredTypes"), H64("ObscuredFloat"), H64("op_Implicit"), 1, 0x0C);
        fn_ObscuredInt_FromInt = (ObscuredInt_FromInt_t)GetMethodPtrHash(
            H64("CodeStage.AntiCheat.ObscuredTypes"), H64("ObscuredInt"), H64("op_Implicit"), 1, 0x08);
    }

    static ObscuredFloatVal MakeObscuredFloat(float val) {
        if (fn_ObscuredFloat_FromFloat) return fn_ObscuredFloat_FromFloat(val);
        ObscuredFloatVal out{};
        out.fakeValue = val;
        out.inited = 1;
        return out;
    }

    static ObscuredIntVal MakeObscuredInt(int32_t val) {
        if (fn_ObscuredInt_FromInt) return fn_ObscuredInt_FromInt(val);
        ObscuredIntVal out{};
        out.hiddenValue = val;
        out.fakeValue = val;
        out.inited = 1;
        return out;
    }

    static void* FindStaticSelfInstance(Il2CppClass* klass) {
        if (!klass || !class_get_fields || !field_get_flags || !field_get_type ||
            !class_from_il2cpp_type || !field_static_get_value) return nullptr;
        void* iter = nullptr;
        while (FieldInfo* f = class_get_fields(klass, &iter)) {
            if ((field_get_flags(f) & 0x0010u) == 0) continue;
            const Il2CppType* ft = field_get_type(f);
            if (!ft) continue;
            if (class_from_il2cpp_type(ft) == klass) {
                void* val = nullptr;
                field_static_get_value(f, &val);
                if (IsSanePtr(val)) return val;
            }
        }
        return nullptr;
    }

    static void* GetStaticFieldPtr(Il2CppClass* klass, uint64_t fieldHash) {
        if (!klass || !class_get_fields || !field_get_name || !field_static_get_value) return nullptr;
        void* iter = nullptr;
        while (FieldInfo* f = class_get_fields(klass, &iter)) {
            if ((field_get_flags(f) & 0x0010u) == 0) continue;
            const char* fn = field_get_name(f);
            if (fn && Security::Hash64Runtime(fn) == fieldHash) {
                void* val = nullptr;
                field_static_get_value(f, &val);
                return val;
            }
        }
        return nullptr;
    }

    static std::vector<void*> FindObjectsOfClass(Il2CppClass* klass) {
        std::vector<void*> out;
        if (!klass) return out;
        if (fn_FindObjectsOfTypeAll && cls_UnityObject && class_is_subclass_of &&
            class_get_type && type_get_object && class_is_subclass_of(klass, cls_UnityObject, false)) {
            const Il2CppType* t = class_get_type(klass);
            void* typeObj = t ? type_get_object(t) : nullptr;
            void* arr = typeObj ? fn_FindObjectsOfTypeAll(typeObj) : nullptr;
            if (IsSanePtr(arr)) {
                uint32_t len = array_length ? array_length(arr) : *(uint32_t*)((uintptr_t)arr + 0x18);
                if (len > 4096) len = 4096;
                void** elems = (void**)((uintptr_t)arr + 0x20);
                out.reserve(len);
                for (uint32_t i = 0; i < len; ++i) {
                    if (IsSanePtr(elems[i])) out.push_back(elems[i]);
                }
            }
        }
        if (out.empty()) {
            if (void* inst = FindStaticSelfInstance(klass)) out.push_back(inst);
        }
        return out;
    }

    static bool PatchMethodInfo(int featNum, const MethodInfo* mi, PatchKind kind, RetExpect retExp,
                                StaticExpect statExp, const char* tag) {
        if (!mi || !mi->methodPointer) { g_ErrMethod++; return false; }
        if (!CheckSignature(mi, statExp, retExp, tag)) { g_ErrMethod++; return false; }

        uintptr_t addr = (uintptr_t)mi->methodPointer;
        if (!IsValidAddr(addr)) { g_ErrAddr++; return false; }

        size_t patchSize = (kind == PK_RET) ? 4 : 8;
        if (GetArm64CodeLen(addr) < patchSize) { g_ErrHook++; return false; }

        pthread_mutex_lock(&g_PatchMutex);
        if (g_HookedAddrs.count(addr) || !hookreg::claimHook((void*)addr, hookreg::OwnerReference)) { pthread_mutex_unlock(&g_PatchMutex); g_ErrAddr++; return false; }
        for (size_t i = 0; i < g_DynPatches.size(); ++i) {
            if (g_DynPatches[i].addr == addr) {
                bool sameFeat = (g_DynPatches[i].featNum == featNum);
                pthread_mutex_unlock(&g_PatchMutex);
                if (sameFeat) { g_PatchOk++; return true; }
                g_ErrAddr++;
                return false;
            }
        }

        DynPatchEntry e;
        e.featNum = featNum;
        e.addr    = addr;
        e.size    = patchSize;
        e.applied = false;
        memcpy(e.origBytes, (const void*)addr, patchSize);

        static const uint8_t kRet[4]      = { 0xC0, 0x03, 0x5F, 0xD6 };
        static const uint8_t kRetTrue[8]  = { 0x20, 0x00, 0x80, 0x52, 0xC0, 0x03, 0x5F, 0xD6 };
        static const uint8_t kRetFalse[8] = { 0x00, 0x00, 0x80, 0x52, 0xC0, 0x03, 0x5F, 0xD6 };
        static const uint8_t kRet999[8]   = { 0xE0, 0x7C, 0x80, 0x52, 0xC0, 0x03, 0x5F, 0xD6 };
        static const uint8_t kRet0F[8]    = { 0xE0, 0x03, 0x27, 0x1E, 0xC0, 0x03, 0x5F, 0xD6 };
        static const uint8_t kRet0D[8]    = { 0xE0, 0x03, 0x67, 0x9E, 0xC0, 0x03, 0x5F, 0xD6 };

        const uint8_t* src = kRet;
        if      (kind == PK_RET_TRUE)  src = kRetTrue;
        else if (kind == PK_RET_FALSE) src = kRetFalse;
        else if (kind == PK_RET_999)   src = kRet999;
        else if (kind == PK_RET_0F)    src = kRet0F;
        else if (kind == PK_RET_0D)    src = kRet0D;
        memcpy(e.patchBytes, src, patchSize);

        g_DynPatches.push_back(e);
        pthread_mutex_unlock(&g_PatchMutex);
        g_PatchOk++;
        return true;
    }

    static bool HookMethodInfo(const MethodInfo* mi, StaticExpect statExp, RetExpect retExp,
                               void* replace, void** orig, const char* tag) {
        if (!mi || !mi->methodPointer) { g_ErrMethod++; return false; }
        if (!CheckSignature(mi, statExp, retExp, tag)) { g_ErrMethod++; return false; }

        uintptr_t addr = (uintptr_t)mi->methodPointer;
        if (!IsValidAddr(addr) || g_HookedAddrs.count(addr) || !hookreg::claimHook((void*)addr, hookreg::OwnerReference)) { g_ErrAddr++; return false; }
        if (GetArm64CodeLen(addr) < 16) { g_ErrHook++; LOGI("SKIP tiny [%s]", tag); return false; }

#if defined(__aarch64__)
        if (DobbyHook((void*)addr, replace, orig) == 0) {
            g_HookedAddrs[addr] = true;
            g_HooksOk++;
            return true;
        }
#endif
        hookreg::releaseHook((void*)addr, hookreg::OwnerReference);
        g_ErrHook++;
        return false;
    }

        static bool HookClassMethodHash(Il2CppClass* klass, uint64_t methodHash, int args,
                                    StaticExpect statExp, RetExpect retExp,
                                    void* replace, void** orig, int firstParamType = -1) {
        g_HooksTotal++;
        if (*orig != nullptr) { g_HooksOk++; return true; }
        if (!klass) { g_ErrClass++; return false; }
        return HookMethodInfo(FindMethodHash(klass, methodHash, args, firstParamType), statExp, retExp, replace, orig, "");
    }

    static bool HookHash(uint64_t nsHash, uint64_t clsHash, uint64_t methodHash, int args,
                         StaticExpect statExp, RetExpect retExp, void* replace, void** orig,
                         int firstParamType = -1) {
        return HookClassMethodHash(GetClassHash(nsHash, clsHash), methodHash, args, statExp, retExp, replace, orig, firstParamType);
    }



    static bool HookOrPatchBoolHash(int featNum, uint64_t nsHash, uint64_t clsHash, uint64_t methodHash, int args,
                                    StaticExpect statExp, bool patchReturnVal, void* replace, void** orig) {
        g_HooksTotal++;
        if (*orig != nullptr) { g_HooksOk++; return true; }
        Il2CppClass* klass = GetClassHash(nsHash, clsHash);
        if (!klass) { g_ErrClass++; return false; }
        const MethodInfo* mi = FindMethodHash(klass, methodHash, args);
        if (!mi || !mi->methodPointer) { g_ErrMethod++; return false; }
        uintptr_t addr = (uintptr_t)mi->methodPointer;
        if (IsValidAddr(addr) && GetArm64CodeLen(addr) < 16) {
            g_HooksTotal--;
            g_PatchTotal++;
            return PatchMethodInfo(featNum, mi, patchReturnVal ? PK_RET_TRUE : PK_RET_FALSE, RET_BOOL, statExp, "");
        }
        return HookMethodInfo(mi, statExp, RET_BOOL, replace, orig, "");
    }

    static bool HookOrPatchIntHash(int featNum, uint64_t nsHash, uint64_t clsHash, uint64_t methodHash, int args,
                                   StaticExpect statExp, PatchKind fallbackKind, void* replace, void** orig) {
        g_HooksTotal++;
        if (*orig != nullptr) { g_HooksOk++; return true; }
        Il2CppClass* klass = GetClassHash(nsHash, clsHash);
        if (!klass) { g_ErrClass++; return false; }
        const MethodInfo* mi = FindMethodHash(klass, methodHash, args);
        if (!mi || !mi->methodPointer) { g_ErrMethod++; return false; }
        uintptr_t addr = (uintptr_t)mi->methodPointer;
        if (IsValidAddr(addr) && GetArm64CodeLen(addr) < 16) {
            g_HooksTotal--;
            g_PatchTotal++;
            return PatchMethodInfo(featNum, mi, fallbackKind, RET_INT, statExp, "");
        }
        return HookMethodInfo(mi, statExp, RET_INT, replace, orig, "");
    }

    static bool HookOrPatchVoidHash(int featNum, uint64_t nsHash, uint64_t clsHash, uint64_t methodHash, int args,
                                    StaticExpect statExp, void* replace, void** orig) {
        g_HooksTotal++;
        if (*orig != nullptr) { g_HooksOk++; return true; }
        Il2CppClass* klass = GetClassHash(nsHash, clsHash);
        if (!klass) { g_ErrClass++; return false; }
        const MethodInfo* mi = FindMethodHash(klass, methodHash, args);
        if (!mi || !mi->methodPointer) { g_ErrMethod++; return false; }
        uintptr_t addr = (uintptr_t)mi->methodPointer;
        if (IsValidAddr(addr) && GetArm64CodeLen(addr) < 16) {
            g_HooksTotal--;
            g_PatchTotal++;
            return PatchMethodInfo(featNum, mi, PK_RET, RET_VOID, statExp, "");
        }
        return HookMethodInfo(mi, statExp, RET_VOID, replace, orig, "");
    }
}
namespace Kuboom {
    static constexpr int kAutoProtectDelaySec = 12;

    enum Feature {
        FEAT_ANTIBAN          = 1,
        FEAT_BARKDOG_BYPASS   = 2,
        FEAT_LUA_MONITOR      = 3,
        FEAT_ANTIKICK         = 4,
        FEAT_AIMBOT           = 5,
        FEAT_AIM_FOV          = 6,
        FEAT_AUTOFIRE         = 7,
        FEAT_SILENT_AIM       = 8,
        FEAT_SILENT_FOV       = 9,
        FEAT_WALLBANG         = 10,
        FEAT_NO_RECOIL        = 11,
        FEAT_NO_SPREAD        = 12,
        FEAT_NO_SHAKE         = 13,
        FEAT_FIRE_RATE        = 14,
        FEAT_DAMAGE_MULT      = 15,
        FEAT_FAST_RELOAD      = 16,
        FEAT_INF_AMMO         = 17,
        FEAT_SHOTGUN_PELLETS  = 18,
        FEAT_BURST_SHOTS      = 19,
        FEAT_ALWAYS_SHOOT     = 20,
        FEAT_GRENADE_MOD      = 21,
        FEAT_GODMODE          = 22,
        FEAT_ANTI_FLASH       = 23,
        FEAT_ANTI_FREEZE_SLOW = 24,
        FEAT_NO_FALL          = 25,
        FEAT_SPEED_MULT       = 26,
        FEAT_JUMP_MULT        = 27,
        FEAT_ALL_PERKS        = 28,
        FEAT_INF_STAMINA      = 29,
        FEAT_AIR_JUMP         = 30,
        FEAT_TELEPORT_UP      = 31,
        FEAT_INSTANT_BOMB     = 32,
        FEAT_ESP_BOX          = 33,
        FEAT_ESP_LINE         = 34,
        FEAT_ESP_HEALTH       = 35,
        FEAT_WALL_NAMES       = 36,
        FEAT_RADAR_ALL        = 37,
        FEAT_REVEAL_HIDDEN    = 38,
        FEAT_NO_FOG           = 39,
        FEAT_FOV_VAL          = 40,
        FEAT_THIRD_PERSON     = 41,
        FEAT_ESP_BOX3D        = 61,
        FEAT_ESP_LINE_POS     = 62,
        FEAT_ESP_NAME         = 63,
        FEAT_ESP_DISTANCE     = 64,
        FEAT_ESP_SKELETON     = 65,
        FEAT_ESP_LOOK_DIR     = 66,
        FEAT_ESP_TRAIL        = 67,
        FEAT_ESP_BULLET_TRACE = 68,
        FEAT_ESP_OFF_X        = 69,
        FEAT_ESP_OFF_Y        = 70,
        FEAT_PVE_PACIFY       = 42,
        FEAT_PVE_ONEHIT       = 43,
        FEAT_LAB_SAFE_LIMIT   = 44,
        FEAT_NO_ADS           = 45,
        FEAT_INSTANT_REWARDED = 46,
        FEAT_UNLOCK_ALL       = 47,
        FEAT_FREE_BOMB_SHOP   = 48,
        FEAT_LOCAL_VIP        = 49,
        FEAT_DEV_CONSOLE      = 50,
        FEAT_EXEC_CMD_BTN     = 51,
        FEAT_EXEC_LUA_BTN     = 52,
        FEAT_DEV_INPUT_TEXT   = 53,
        FEAT_FAKE_LAG         = 54,
        FEAT_FAKE_LAG_MS      = 55,
        FEAT_CLAIM_MASTER     = 56,
        FEAT_RESTART_ROUND    = 57,
        FEAT_ADD_SCORE        = 58,
        FEAT_SPAWN_MONSTER    = 59,
        FEAT_RETRY            = 60
    };
    static Security::SecVar<bool>  s_AntiBan(true);
    static Security::SecVar<bool>  s_BarkDogBypass(true);
    static constexpr const char*   kOrigSigHash = "";

    static Security::SecVar<bool>  s_LuaMonitor(false);
    static Security::SecVar<bool>  s_AntiKick(true);

    static Security::SecVar<bool>  s_Aimbot(false);
    static Security::SecVar<float> s_AimFov(45.0f);
    static Security::SecVar<bool>  s_AutoFire(false);
    static Security::SecVar<bool>  s_SilentAim(false);
    static Security::SecVar<float> s_SilentFov(35.0f);
    static Security::SecVar<bool>  s_Wallbang(false);
    static Security::SecVar<bool>  s_NoRecoil(false);
    static Security::SecVar<bool>  s_NoSpread(false);
    static Security::SecVar<bool>  s_NoShake(false);
    static Security::SecVar<float> s_FireRateMult(1.0f);
    static Security::SecVar<float> s_DamageMult(1.0f);
    static Security::SecVar<bool>  s_FastReload(false);
    static Security::SecVar<bool>  s_InfAmmo(false);
    static Security::SecVar<int>   s_ShotgunPellets(1);
    static Security::SecVar<int>   s_BurstShots(1);
    static Security::SecVar<bool>  s_AlwaysShoot(false);
    static Security::SecVar<bool>  s_GrenadeMod(false);

    static Security::SecVar<bool>  s_GodMode(false);
    static Security::SecVar<bool>  s_AntiFlash(false);
    static Security::SecVar<bool>  s_AntiFreezeSlow(false);
    static Security::SecVar<bool>  s_NoFall(false);
    static Security::SecVar<float> s_SpeedMult(1.0f);
    static Security::SecVar<float> s_JumpMult(1.0f);
    static Security::SecVar<bool>  s_AllPerks(false);
    static Security::SecVar<bool>  s_InfStamina(false);
    static Security::SecVar<bool>  s_AirJump(false);
    static Security::SecVar<bool>  s_InstantBomb(false);

        static Security::SecVar<bool>  s_EspBox(false);
    static Security::SecVar<bool>  s_EspBox3D(false);
    static Security::SecVar<bool>  s_EspLine(false);
    static Security::SecVar<int>   s_EspLinePos(0);
    static Security::SecVar<bool>  s_EspHealth(false);
    static Security::SecVar<bool>  s_EspName(false);
    static Security::SecVar<bool>  s_EspDistance(false);
    static Security::SecVar<bool>  s_EspSkeleton(false);
    static Security::SecVar<bool>  s_EspLookDir(false);
    static Security::SecVar<bool>  s_EspTrail(false);
    static Security::SecVar<bool>  s_EspBulletTrace(false);

    static Security::SecVar<bool>  s_WallNames(false);
    static Security::SecVar<bool>  s_RadarAll(false);
    static Security::SecVar<bool>  s_RevealHidden(false);
    static Security::SecVar<bool>  s_NoFog(false);
    static Security::SecVar<float> s_FovVal(0.0f);
    static Security::SecVar<bool>  s_ThirdPerson(false);

    static Security::SecVar<bool>  s_PvePacify(false);
    static Security::SecVar<bool>  s_PveOneHit(false);
    static Security::SecVar<bool>  s_LabSafeLimit(true);

    static Security::SecVar<bool>  s_NoAds(false);
    static Security::SecVar<bool>  s_InstantRewarded(false);
    static Security::SecVar<bool>  s_UnlockAll(false);
    static Security::SecVar<bool>  s_FreeBombShop(false);
    static Security::SecVar<bool>  s_LocalVip(false);

    static Security::SecVar<bool>  s_DevConsole(false);
    static Security::SecVar<bool>  s_FakeLag(false);
    static Security::SecVar<int>   s_FakeLagMs(150);

    static std::mutex  s_TextMutex;
    static std::string s_DevInputText;

    static std::atomic<bool> req_StopDetectors(false);
    static std::atomic<bool> req_TeleportUp(false);
    static std::atomic<bool> req_ThirdPersonToggle(false);
    static std::atomic<bool> req_ExecCmd(false);
    static std::atomic<bool> req_ExecLua(false);
    static std::atomic<bool> req_ClaimMaster(false);
    static std::atomic<bool> req_RestartRound(false);
    static std::atomic<bool> req_AddScore(false);
    static std::atomic<bool> req_SpawnMonster(false);
    static Il2CppClass* cls_Kube         = nullptr;
    static Il2CppClass* cls_PlayerConfig = nullptr;
    static Il2CppClass* cls_PlayerScript = nullptr;
    static Il2CppClass* cls_BCS          = nullptr;
    static Il2CppClass* cls_Pawn         = nullptr;
    static Il2CppClass* cls_Laboratory   = nullptr;
    static Il2CppClass* cls_MunityNet    = nullptr;
    static Il2CppClass* cls_NetObj       = nullptr;
    static Il2CppClass* cls_GUIConsole   = nullptr;
    static Il2CppClass* cls_ZEvalEngine  = nullptr;
    static size_t off_PC_autoaimAngle      = 0;
    static size_t off_PC_autoaimForce      = 0;
    static size_t off_PC_autoaimHeli       = 0;
    static size_t off_PC_spreadSize        = 0;
    static size_t off_PC_additionalSpread  = 0;
    static size_t off_PC_sniperNoAim       = 0;
    static size_t off_PC_accuracyOnJump    = 0;
    static size_t off_PC_autoFireDist      = 0;
    static size_t off_PC_autoFireDistAim   = 0;
    static size_t off_PC_fullShotDelay     = 0;
    static size_t off_PC_regenDelta        = 0;

    static size_t off_PS_fallDamage        = 0;
    static size_t off_PS_saveFallVel       = 0;
    static size_t off_PS_jumpSpeed         = 0;
    static size_t off_PS_rotationY         = 0;

    static size_t off_BCS_gravity          = 0;
    static size_t off_BCS_ps               = 0;
    static size_t off_BCS_NO               = 0;

    static size_t off_Bullet_dist          = 0;
    static size_t off_Bullet_fatalDist     = 0;
    static size_t off_Bullet_falloffEnd    = 0;
    static size_t off_Bullet_canDmgDist    = 0;

    static size_t off_Shotgun_rounds       = 0;
    static size_t off_Burst_numShots       = 0;
    static size_t off_Burst_deltaShot      = 0;

    static size_t off_Gren_selfGuided      = 0;
    static size_t off_Gren_homingSens      = 0;
    static size_t off_Gren_maxDist         = 0;
    static size_t off_Gren_maxAngle        = 0;
    static size_t off_Gren_colAct          = 0;
    static size_t off_Gren_colTimeout      = 0;
    static size_t off_Gren_expRadius       = 0;
    static size_t off_Exp_radius           = 0;

    static size_t off_Hold_holdTime        = 0;
    static size_t off_Term_minHack         = 0;
    static size_t off_Term_maxHack         = 0;
    static size_t off_HoldPt_holdTime      = 0;
    static size_t off_HoldPt_delay         = 0;

    static size_t off_Trap_startDist       = 0;
    static size_t off_Trap_fullDist        = 0;
    static size_t off_FPSCam_fov           = 0;

    static size_t off_Monster_health       = 0;
    static size_t off_Enemy_health         = 0;
    static size_t off_Lab_config           = 0;
    static size_t off_Lab_tempSecret       = 0;
    static size_t off_Console_show         = 0;
    typedef void    (*ActStop_t)();
    typedef void*   (*PC_get_playerConfig_t)();
    typedef bool    (*PS_get_islocal_t)(void*);
    typedef int32_t (*Pawn_getTeam_t)(void*);
    typedef int32_t (*Pawn_GetHealth_t)(void*);
    typedef int32_t (*Pawn_GetMaxHealth_t)(void*);
    typedef float   (*Pawn_getAimHeight_t)(void*);
    typedef void*   (*Pawn_getCollider_t)(void*);
    typedef void**  (*BCS_GetPawnTargets_t)(void*);
    typedef void*   (*BCS_GetCamera_t)(void*);
    typedef void*   (*Comp_get_transform_t)(void*);
    typedef Vec3    (*Trans_get_position_t)(void*);
    typedef Vec3    (*Cam_WorldToScreen_t)(void*, Vec3);
    typedef int32_t (*Screen_get_int_t)();
    typedef bool    (*Col_Raycast_t)(void*, Ray, void*, float);
    typedef void    (*PS_Teleport_t)(void*, Vec3, Vec3);
    typedef void    (*PS_SetView_t)(void*, bool);
    typedef void    (*PS_SetFogMode_t)(void*, int32_t);
    typedef void    (*Weapon_AddClips_t)(void*);
    typedef int32_t (*LabCfg_GetMaxSecret_t)(void*);
    typedef void    (*Console_Execute_t)(void*, void*);
    typedef void*   (*ZEval_Exec_t)(void*, void*);
    typedef void*   (*Mun_get_player_t)();
    typedef bool    (*Mun_SetMaster_t)(void*);
    typedef void*   (*Mun_get_netPeer_t)();
    typedef void*   (*Peer_get_simSet_t)(void*);
    typedef void    (*Sim_set_enabled_t)(void*, bool);
    typedef void    (*Sim_set_outLag_t)(void*, int32_t);
    typedef void    (*Sim_set_outLoss_t)(void*, int32_t);
    typedef void    (*NO_RoundRestart_t)(void*, int32_t);
    typedef void    (*NO_ChangeTeamScore_t)(void*, int32_t, int32_t);
    typedef void    (*NO_SpawnMonster_t)(void*, void*, Vec3);
    typedef void*   (*PS_get_playerName_t)(void*);

    static ActStop_t             fn_ACT_StopObscured    = nullptr;
    static ActStop_t             fn_ACT_StopSpeed       = nullptr;
    static ActStop_t             fn_ACT_StopWall        = nullptr;
    static ActStop_t             fn_ACT_StopInj         = nullptr;
    static PC_get_playerConfig_t fn_PC_get_playerConfig = nullptr;
    static PS_get_islocal_t      fn_PS_get_islocal      = nullptr;
    static Pawn_getTeam_t        fn_Pawn_getTeam        = nullptr;
    static Pawn_GetHealth_t      fn_Pawn_GetHealth      = nullptr;
    static Pawn_GetMaxHealth_t   fn_Pawn_GetMaxHealth   = nullptr;
    static Pawn_getAimHeight_t   fn_Pawn_getAimHeight   = nullptr;
    static Pawn_getCollider_t    fn_Pawn_getCollider    = nullptr;
    static BCS_GetPawnTargets_t  fn_BCS_GetPawnTargets  = nullptr;
    static BCS_GetCamera_t       fn_BCS_GetCamera       = nullptr;
    static Comp_get_transform_t  fn_Comp_get_transform  = nullptr;
    static Trans_get_position_t  fn_Trans_get_position  = nullptr;
	    typedef Vec3  (*Trans_get_vec3_t)(void*);
    typedef void* (*Comp_GetCompInChildren_t)(void*, void*);
    typedef bool  (*Anim_get_isHuman_t)(void*);
    typedef void* (*Anim_GetBoneTransform_t)(void*, int32_t);

    static Trans_get_vec3_t         fn_Trans_get_forward     = nullptr;
    static Trans_get_vec3_t         fn_Trans_get_right       = nullptr;
    static Trans_get_vec3_t         fn_Trans_get_up          = nullptr;
    static Comp_GetCompInChildren_t fn_Comp_GetCompInChildren = nullptr;
    static Anim_get_isHuman_t       fn_Anim_get_isHuman      = nullptr;
    static Anim_GetBoneTransform_t  fn_Anim_GetBoneTransform = nullptr;
    static void*                    obj_AnimatorType         = nullptr;

    static Cam_WorldToScreen_t   fn_Cam_WorldToScreen   = nullptr;
    static Screen_get_int_t      fn_Screen_width        = nullptr;
    static Screen_get_int_t      fn_Screen_height       = nullptr;
    static Col_Raycast_t         fn_Col_Raycast         = nullptr;
    static PS_Teleport_t         fn_PS_Teleport         = nullptr;
    static PS_SetView_t          fn_PS_SetView          = nullptr;
    static PS_SetFogMode_t       fn_PS_SetFogMode       = nullptr;
    static Weapon_AddClips_t     fn_Weapon_AddClips     = nullptr;
    static LabCfg_GetMaxSecret_t fn_LabCfg_GetMaxSecret = nullptr;
    static Console_Execute_t     fn_Console_Execute     = nullptr;
    static ZEval_Exec_t          fn_ZEval_Exec          = nullptr;
    static Mun_get_player_t      fn_Mun_get_player      = nullptr;
    static Mun_SetMaster_t       fn_Mun_SetMaster       = nullptr;
    static Mun_get_netPeer_t     fn_Mun_get_netPeer     = nullptr;
    static Peer_get_simSet_t     fn_Peer_get_simSet     = nullptr;
    static Sim_set_enabled_t     fn_Sim_set_enabled     = nullptr;
    static Sim_set_outLag_t      fn_Sim_set_outLag      = nullptr;
    static Sim_set_outLoss_t     fn_Sim_set_outLoss     = nullptr;
    static NO_RoundRestart_t     fn_NO_RoundRestart     = nullptr;
    static NO_ChangeTeamScore_t  fn_NO_ChangeTeamScore  = nullptr;
    static NO_SpawnMonster_t     fn_NO_SpawnMonster     = nullptr;
    static PS_get_playerName_t   fn_PS_get_playerName   = nullptr;

    // Буфер ESP данных для JNI GetEspData
    static std::mutex               g_EspMutex;
    static std::vector<std::string> g_EspLines;

    static Vec3 GetObjPos(void* comp) {
        Vec3 z{0.f, 0.f, 0.f};
        if (!IsUnityObjAlive(comp) || !fn_Comp_get_transform || !fn_Trans_get_position) return z;
        void* tr = fn_Comp_get_transform(comp);
        if (!IsUnityObjAlive(tr)) return z;
        return fn_Trans_get_position(tr);
    }

	    static double NowSec() {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
    }

    static inline Vec3 VAdd(Vec3 a, Vec3 b) { return Vec3{a.x + b.x, a.y + b.y, a.z + b.z}; }
    static inline Vec3 VSub(Vec3 a, Vec3 b) { return Vec3{a.x - b.x, a.y - b.y, a.z - b.z}; }
    static inline Vec3 VMul(Vec3 a, float s) { return Vec3{a.x * s, a.y * s, a.z * s}; }
    static inline float VDot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    static inline float VLen(Vec3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
    static inline Vec3 VNorm(Vec3 a) {
        float l = VLen(a);
        return (l > 1e-5f) ? Vec3{a.x / l, a.y / l, a.z / l} : Vec3{0.f, 0.f, 1.f};
    }
    static inline Vec3 VLerp(Vec3 a, Vec3 b, float t) {
        return Vec3{a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
    }

    static Vec3 GetObjForward(void* comp) {
        if (!IsUnityObjAlive(comp) || !fn_Comp_get_transform || !fn_Trans_get_forward) return Vec3{0.f, 0.f, 1.f};
        void* tr = fn_Comp_get_transform(comp);
        return IsUnityObjAlive(tr) ? VNorm(fn_Trans_get_forward(tr)) : Vec3{0.f, 0.f, 1.f};
    }

    static Vec3 GetObjRight(void* comp) {
        if (!IsUnityObjAlive(comp) || !fn_Comp_get_transform || !fn_Trans_get_right) return Vec3{1.f, 0.f, 0.f};
        void* tr = fn_Comp_get_transform(comp);
        return IsUnityObjAlive(tr) ? VNorm(fn_Trans_get_right(tr)) : Vec3{1.f, 0.f, 0.f};
    }

    static Vec3 GetObjUp(void* comp) {
        if (!IsUnityObjAlive(comp) || !fn_Comp_get_transform || !fn_Trans_get_up) return Vec3{0.f, 1.f, 0.f};
        void* tr = fn_Comp_get_transform(comp);
        return IsUnityObjAlive(tr) ? VNorm(fn_Trans_get_up(tr)) : Vec3{0.f, 1.f, 0.f};
    }

	    static void* GetBCSInstance();

    // 1. Bullet Tracing
    struct BulletTracer {
        Vec3   start;
        Vec3   end;
        double spawnTime;
    };
    static constexpr double kBulletTraceLifetime = 0.80;
    static std::mutex                g_TracerMutex;
    static std::vector<BulletTracer> g_BulletTracers;

    static void PushBulletTracer(Vec3 rayOrigin, Vec3 rayDir, Vec3 hitPt) {
        if (!s_EspBulletTrace.Get()) return;
        double now = NowSec();
        Vec3 dirN = VNorm(rayDir);
        float totalDist = VLen(VSub(hitPt, rayOrigin));
        Vec3 startPos = rayOrigin;
        if (totalDist > 1.2f) {
            void* bcs = GetBCSInstance();
            void* cam = (bcs && fn_BCS_GetCamera) ? fn_BCS_GetCamera(bcs) : nullptr;
            if (IsUnityObjAlive(cam)) {
                Vec3 camR = GetObjRight(cam);
                Vec3 camU = GetObjUp(cam);
                startPos = VAdd(rayOrigin, VAdd(VMul(dirN, 0.45f), VSub(VMul(camR, 0.13f), VMul(camU, 0.09f))));
            } else {
                startPos = VAdd(rayOrigin, VMul(dirN, 0.40f));
            }
        }
        std::lock_guard<std::mutex> lk(g_TracerMutex);
        if (!g_BulletTracers.empty()) {
            const BulletTracer& last = g_BulletTracers.back();
            if ((now - last.spawnTime) < 0.008 && VLen(VSub(last.end, hitPt)) < 0.08f) return;
        }
        if (g_BulletTracers.size() >= 48) {
            g_BulletTracers.erase(g_BulletTracers.begin());
        }
        g_BulletTracers.push_back(BulletTracer{startPos, hitPt, now});
    }

    // 2. Enemy Trail Walk Phase
    struct TrailNode {
        Vec3   pos;
        double time;
    };
    struct EnemyTrack {
        std::deque<TrailNode> points;
        Vec3   lastPos{0.f, 0.f, 0.f};
        double lastSeen = 0.0;
        float  walkPhase = 0.0f;
        float  smoothSpeed = 0.0f;
        int    kind = 0;
        void*  cachedAnimator = nullptr;
        bool   animatorChecked = false;
        bool   isHumanoid = false;
    };
    static std::unordered_map<uintptr_t, EnemyTrack> g_EnemyTracks;

    static void UpdateEnemyTrack(uintptr_t key, void* pawn, Vec3 foot, int kind, double now) {
        EnemyTrack& tr = g_EnemyTracks[key];
        tr.kind = kind;
        double dt = (tr.lastSeen > 0.0) ? (now - tr.lastSeen) : 0.016;
        if (dt < 0.001) dt = 0.001;
        if (dt > 0.25)  dt = 0.25;

        if (tr.lastSeen > 0.0) {
            Vec3 d = VSub(foot, tr.lastPos);
            float step = VLen(d);
            if (step > 6.5f) {
                tr.points.clear();
                tr.smoothSpeed = 0.0f;
            } else {
                float horizSpeed = std::sqrt(d.x * d.x + d.z * d.z) / (float)dt;
                tr.smoothSpeed += (std::min(horizSpeed, 12.0f) - tr.smoothSpeed) * 0.25f;
                if (tr.smoothSpeed > 0.25f) {
                    tr.walkPhase += tr.smoothSpeed * (float)dt * 2.15f;
                }
            }
        }
        tr.lastPos = foot;
        tr.lastSeen = now;
        if (!tr.animatorChecked && fn_Comp_GetCompInChildren && obj_AnimatorType) {
            tr.animatorChecked = true;
            void* anim = fn_Comp_GetCompInChildren(pawn, obj_AnimatorType);
            if (IsUnityObjAlive(anim)) {
                tr.cachedAnimator = anim;
                tr.isHumanoid = (fn_Anim_get_isHuman != nullptr) && fn_Anim_get_isHuman(anim);
            }
        } else if (tr.cachedAnimator && !IsUnityObjAlive(tr.cachedAnimator)) {
            tr.cachedAnimator = nullptr;
            tr.isHumanoid = false;
        }
        if (s_EspTrail.Get()) {
            Vec3 trailPos{foot.x, foot.y + 0.12f, foot.z};
            if (tr.points.empty() || VLen(VSub(trailPos, tr.points.back().pos)) >= 0.24f) {
                tr.points.push_back(TrailNode{trailPos, now});
            } else {
                tr.points.back().pos = trailPos;
                tr.points.back().time = now;
            }
            float totalLen = 0.0f;
            size_t keepFrom = 0;
            if (tr.points.size() >= 2) {
                for (int idx = (int)tr.points.size() - 1; idx > 0; --idx) {
                    totalLen += VLen(VSub(tr.points[idx].pos, tr.points[idx - 1].pos));
                    if (totalLen > 10.0f) {
                        keepFrom = (size_t)idx;
                        break;
                    }
                }
                while (keepFrom > 0 && tr.points.size() > 2) {
                    tr.points.pop_front();
                    --keepFrom;
                }
            }
            while (tr.points.size() > 64) tr.points.pop_front();
        } else if (!tr.points.empty()) {
            tr.points.clear();
        }
    }

    static bool ProjectWorldNorm(void* cam, int32_t sw, int32_t sh, Vec3 worldPt, float& outNx, float& outNy) {
        Vec3 sp = fn_Cam_WorldToScreen(cam, worldPt);
        if (sp.z <= 0.08f) return false;
        outNx = sp.x / (float)sw;
        outNy = ((float)sh - sp.y) / (float)sh;
        return std::isfinite(outNx) && std::isfinite(outNy);
    }

    static bool ProjectClippedSegment(void* cam, Vec3 camPos, Vec3 camFwd, int32_t sw, int32_t sh,
                                      Vec3 a, Vec3 b, float& x1, float& y1, float& x2, float& y2, bool& endBehind) {
        constexpr float kNear = 0.22f;
        float da = VDot(VSub(a, camPos), camFwd) - kNear;
        float db = VDot(VSub(b, camPos), camFwd) - kNear;
        endBehind = (db <= 0.0f);
        if (da <= 0.0f && db <= 0.0f) return false;
        if (da <= 0.0f) {
            float t = (-da) / (db - da + 1e-6f);
            a = VLerp(a, b, t);
        } else if (db <= 0.0f) {
            float t = (-db) / (da - db + 1e-6f);
            b = VLerp(b, a, t);
        }
        return ProjectWorldNorm(cam, sw, sh, a, x1, y1) && ProjectWorldNorm(cam, sw, sh, b, x2, y2);
    }


    static void* GetBCSInstance() {
        if (!cls_Kube) return nullptr;
        void* bcs = AutoUpdate::GetStaticFieldPtr(cls_Kube, H64("BCS"));
        return IsUnityObjAlive(bcs) ? bcs : nullptr;
    }

    static void* GetLocalPlayer() {
        void* bcs = GetBCSInstance();
        if (!bcs || !off_BCS_ps) return nullptr;
        void* ps = *(void**)((uintptr_t)bcs + off_BCS_ps);
        return IsUnityObjAlive(ps) ? ps : nullptr;
    }
    static void (*orig_Kube_Ban)(int32_t, const void*) = nullptr;
    static void hk_Kube_Ban(int32_t reason, const void* m) {
        if (s_AntiBan.Get()) {
            MDBG("BLOCKED Kube.Ban(reason=%d)", reason);
            return;
        }
        orig_Kube_Ban(reason, m);
    }

    static void (*orig_OH_Banned)(void*, int32_t, const void*) = nullptr;
    static void hk_OH_Banned(void* self, int32_t reason, const void* m) {
        if (s_AntiBan.Get()) {
            MDBG("BLOCKED OH.Banned(reason=%d)", reason);
            return;
        }
        orig_OH_Banned(self, reason, m);
    }

    static void (*orig_GPS_BanPlayer)(void*, void*, const void*) = nullptr;
    static void hk_GPS_BanPlayer(void* self, void* reasonStr, const void* m) {
        if (s_AntiBan.Get()) {
            MDBG("BLOCKED GPS.BanPlayer(%s)", AutoUpdate::ReadIl2CppString(reasonStr).c_str());
            return;
        }
        orig_GPS_BanPlayer(self, reasonStr, m);
    }

    static void (*orig_GPS_DetectCopy)(void*, const void*) = nullptr;
    static void hk_GPS_DetectCopy(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_GPS_DetectCopy(self, m);
    }

    static void (*orig_BCS_invSpeedHack)(void*, const void*) = nullptr;
    static void hk_BCS_invSpeedHack(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_BCS_invSpeedHack(self, m);
    }

    static bool (*orig_Duel_ACDie)(void*, void*, const void*) = nullptr;
    static bool hk_Duel_ACDie(void* self, void* ps, const void* m) {
        if (s_AntiBan.Get()) return false;
        return orig_Duel_ACDie(self, ps, m);
    }

    static bool (*orig_PS_DuelKillHack)(void*, void*, const void*) = nullptr;
    static bool hk_PS_DuelKillHack(void* self, void* info, const void* m) {
        if (s_AntiBan.Get()) return false;
        return orig_PS_DuelKillHack(self, info, m);
    }

    static bool (*orig_PS_ValidKiller)(void*, void*, int16_t, const void*) = nullptr;
    static bool hk_PS_ValidKiller(void* self, void* killer, int16_t wt, const void* m) {
        if (s_AntiBan.Get()) return true;
        return orig_PS_ValidKiller(self, killer, wt, m);
    }

    static bool (*orig_PS_CheckDmgVec)(void*, int16_t, int16_t, float, float, const void*) = nullptr;
    static bool hk_PS_CheckDmgVec(void* self, int16_t a, int16_t b, float c, float d, const void* m) {
        if (s_AntiBan.Get()) return true;
        return orig_PS_CheckDmgVec(self, a, b, c, d, m);
    }

    static bool (*orig_PS_ValidPVE)(void*, void*, int16_t, const void*) = nullptr;
    static bool hk_PS_ValidPVE(void* self, void* killer, int16_t wt, const void* m) {
        if (s_AntiBan.Get()) return true;
        return orig_PS_ValidPVE(self, killer, wt, m);
    }

    static bool (*orig_BCS_ValidItemDmg)(void*, void*, int32_t, Vec3, int16_t, const void*) = nullptr;
    static bool hk_BCS_ValidItemDmg(void* self, void* trg, int32_t kid, Vec3 pos, int16_t wt, const void* m) {
        if (s_AntiBan.Get()) return true;
        return orig_BCS_ValidItemDmg(self, trg, kid, pos, wt, m);
    }

    static bool (*orig_IS_get_isOk)(void*, const void*) = nullptr;
    static bool hk_IS_get_isOk(void* self, const void* m) {
        if (s_AntiBan.Get()) return true;
        return orig_IS_get_isOk(self, m);
    }

    static bool (*orig_RVC_get_isOk)(void*, const void*) = nullptr;
    static bool hk_RVC_get_isOk(void* self, const void* m) {
        if (s_AntiBan.Get()) return true;
        return orig_RVC_get_isOk(self, m);
    }

    static void (*orig_ACMON_Slow)(void*, const void*) = nullptr;
    static void hk_ACMON_Slow(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACMON_Slow(self, m);
    }

    static void (*orig_ACMON_My)(void*, const void*) = nullptr;
    static void hk_ACMON_My(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACMON_My(self, m);
    }

    static void (*orig_ACMON_Static)(const void*) = nullptr;
    static void hk_ACMON_Static(const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACMON_Static(m);
    }

    static void (*orig_ACT_Obscured)(void*, const void*) = nullptr;
    static void hk_ACT_Obscured(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACT_Obscured(self, m);
    }

    static void (*orig_ACT_Speed)(void*, const void*) = nullptr;
    static void hk_ACT_Speed(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACT_Speed(self, m);
    }

    static void (*orig_ACT_Wall)(void*, const void*) = nullptr;
    static void hk_ACT_Wall(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACT_Wall(self, m);
    }

            static void (*orig_ACT_Inj)(void*, const void*) = nullptr;
    static void hk_ACT_Inj(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACT_Inj(self, m);
    }

    static void (*orig_ACT_OnCheat)(void*, const void*) = nullptr;
    static void hk_ACT_OnCheat(void* self, const void* m) {
        if (s_AntiBan.Get()) {
            MDBG("BLOCKED ACTk OnCheatingDetected");
            return;
        }
        orig_ACT_OnCheat(self, m);
    }

    static void (*orig_ACT_OnInj)(void*, const void*) = nullptr;
    static void hk_ACT_OnInj(void* self, const void* m) {
        if (s_AntiBan.Get()) {
            MDBG("BLOCKED ACTk OnInjectionDetected");
            return;
        }
        orig_ACT_OnInj(self, m);
    }

    static void (*orig_ACT_WallDetect)(void*, const void*) = nullptr;
    static void hk_ACT_WallDetect(void* self, const void* m) {
        if (s_AntiBan.Get()) return;
        orig_ACT_WallDetect(self, m);
    }

    static bool (*orig_BarkDog_Eat)(const void*) = nullptr;
    static bool hk_BarkDog_Eat(const void* m) {
        if (s_BarkDogBypass.Get()) return true;
        return orig_BarkDog_Eat(m);
    }

    static void* (*orig_OH_GetSigHash)(void*, const void*) = nullptr;
    static void* hk_OH_GetSigHash(void* self, const void* m) {
        if (s_BarkDogBypass.Get() && kOrigSigHash[0] != '\0') {
            return AutoUpdate::NewString(kOrigSigHash);
        }
        void* res = orig_OH_GetSigHash(self, m);
        static bool s_LogOH = false;
        if (!s_LogOH && IsSanePtr(res)) {
            s_LogOH = true;
            MDBG("SIG_OH: %s", AutoUpdate::ReadIl2CppString(res).c_str());
        }
        return res;
    }

    static void* (*orig_PM_GetSigHash)(void*, const void*) = nullptr;
    static void* hk_PM_GetSigHash(void* self, const void* m) {
        if (s_BarkDogBypass.Get() && kOrigSigHash[0] != '\0') {
            return AutoUpdate::NewString(kOrigSigHash);
        }
        void* res = orig_PM_GetSigHash(self, m);
        static bool s_LogPM = false;
        if (!s_LogPM && IsSanePtr(res)) {
            s_LogPM = true;
            MDBG("SIG_PM: %s", AutoUpdate::ReadIl2CppString(res).c_str());
        }
        return res;
    }


    static void* (*orig_ZEval_Exec)(void*, void*, const void*) = nullptr;
    static void* hk_ZEval_Exec(void* code, void* v2, const void* m) {
        if (s_LuaMonitor.Get()) {
            MDBG("ZEvalEngine.Exec: %s", AutoUpdate::ReadIl2CppString(code).c_str());
        }
        return orig_ZEval_Exec(code, v2, m);
    }

    static void (*orig_NO_KickPlayer)(void*, void*, void*, const void*) = nullptr;
    static void hk_NO_KickPlayer(void* self, void* test, void* info, const void* m) {
        if (s_AntiKick.Get()) {
            MDBG("BLOCKED _KickPlayer");
            return;
        }
        orig_NO_KickPlayer(self, test, info, m);
    }

    static void (*orig_NO_BanPlayer)(void*, int32_t, void*, const void*) = nullptr;
    static void hk_NO_BanPlayer(void* self, int32_t oid, void* info, const void* m) {
        if (s_AntiKick.Get()) {
            MDBG("BLOCKED _BanPlayer(oid=%d)", oid);
            return;
        }
        orig_NO_BanPlayer(self, oid, info, m);
    }

    static bool (*orig_Mun_CloseConn)(void*, const void*) = nullptr;
    static bool hk_Mun_CloseConn(void* kickPlayer, const void* m) {
        if (s_AntiKick.Get()) return false;
        return orig_Mun_CloseConn(kickPlayer, m);
    }

    static Vec3 (*orig_PS_calcShotPoint)(void*, Vec3, Vec3, float, const void*) = nullptr;
    static Vec3 hk_PS_calcShotPoint(void* self, Vec3 rayOrigin, Vec3 rayDirection, float dist, const void* m) {
                Vec3 origPt = orig_PS_calcShotPoint(self, rayOrigin, rayDirection, dist, m);
        if (!IsUnityObjAlive(self)) return origPt;
        bool isLocal = (!fn_PS_get_islocal || fn_PS_get_islocal(self));
        if (!isLocal) return origPt;
        if (!s_SilentAim.Get()) {
            if (s_EspBulletTrace.Get()) PushBulletTracer(rayOrigin, rayDirection, origPt);
            return origPt;
        }


        void* bcs = GetBCSInstance();
        if (!bcs || !fn_BCS_GetPawnTargets || !fn_Pawn_GetHealth) return origPt;
        void** targetsArr = fn_BCS_GetPawnTargets(bcs);
        if (!IsSanePtr(targetsArr)) return origPt;

        int32_t myTeam = fn_Pawn_getTeam ? fn_Pawn_getTeam(self) : -1;
        uint32_t len = AutoUpdate::array_length ? AutoUpdate::array_length(targetsArr) : *(uint32_t*)((uintptr_t)targetsArr + 0x18);
        if (len > 256) len = 256;
        void** elems = (void**)((uintptr_t)targetsArr + 0x20);

        float maxFovRad = s_SilentFov.Get() * (3.14159265f / 180.0f);
        float bestCos = std::cos(maxFovRad);
        Vec3 bestHead = origPt;
        bool foundTarget = false;

        float dirLen = std::sqrt(rayDirection.x * rayDirection.x + rayDirection.y * rayDirection.y + rayDirection.z * rayDirection.z);
        if (dirLen < 1e-4f) return origPt;
        Vec3 dirN{ rayDirection.x / dirLen, rayDirection.y / dirLen, rayDirection.z / dirLen };

        for (uint32_t i = 0; i < len; ++i) {
            void* pawn = elems[i];
            if (!IsUnityObjAlive(pawn) || pawn == self) continue;
            if (fn_Pawn_GetHealth(pawn) <= 0) continue;
            if (fn_Pawn_getTeam && myTeam != 0 && fn_Pawn_getTeam(pawn) == myTeam) continue;

            Vec3 pos = GetObjPos(pawn);
            float aimH = fn_Pawn_getAimHeight ? fn_Pawn_getAimHeight(pawn) : 1.5f;
            Vec3 head{ pos.x, pos.y + aimH, pos.z };

            Vec3 toTarget{ head.x - rayOrigin.x, head.y - rayOrigin.y, head.z - rayOrigin.z };
            float d = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z);
            if (d < 0.2f || d > dist) continue;

            float dot = (toTarget.x * dirN.x + toTarget.y * dirN.y + toTarget.z * dirN.z) / d;
            if (dot > bestCos) {
                bestCos = dot;
                bestHead = head;
                foundTarget = true;
            }
        }
                Vec3 finalPt = foundTarget ? bestHead : origPt;
        if (s_EspBulletTrace.Get()) {
            PushBulletTracer(rayOrigin, rayDirection, finalPt);
        }
        return finalPt;

    }

    static void (*orig_Bullet_SetDamageParam)(void*, void*, const void*) = nullptr;
    static void hk_Bullet_SetDamageParam(void* self, void* dm, const void* m) {
        orig_Bullet_SetDamageParam(self, dm, m);
        if (s_Wallbang.Get() && IsSanePtr(self)) {
            if (off_Bullet_dist)       *(float*)((uintptr_t)self + off_Bullet_dist)       = 9999.0f;
            if (off_Bullet_fatalDist)  *(float*)((uintptr_t)self + off_Bullet_fatalDist)  = 9999.0f;
            if (off_Bullet_falloffEnd) *(float*)((uintptr_t)self + off_Bullet_falloffEnd) = 9999.0f;
            if (off_Bullet_canDmgDist) *(float*)((uintptr_t)self + off_Bullet_canDmgDist) = 9999.0f;
        }
    }

    static bool (*orig_Bullet_Raycast)(void*, Ray, void*, float, int32_t, const void*) = nullptr;
    static bool hk_Bullet_Raycast(void* self, Ray ray, void* rch, float distance, int32_t layer, const void* m) {
        if (s_Wallbang.Get()) {
            distance = 9999.0f;
            void* bcs = GetBCSInstance();
            void* localPs = GetLocalPlayer();
            if (bcs && fn_BCS_GetPawnTargets && fn_Pawn_getCollider && fn_Col_Raycast && fn_Pawn_GetHealth) {
                void** targetsArr = fn_BCS_GetPawnTargets(bcs);
                if (IsSanePtr(targetsArr)) {
                    int32_t myTeam = (localPs && fn_Pawn_getTeam) ? fn_Pawn_getTeam(localPs) : -1;
                    uint32_t len = AutoUpdate::array_length ? AutoUpdate::array_length(targetsArr) : *(uint32_t*)((uintptr_t)targetsArr + 0x18);
                    if (len > 256) len = 256;
                    void** elems = (void**)((uintptr_t)targetsArr + 0x20);
                    for (uint32_t i = 0; i < len; ++i) {
                        void* pawn = elems[i];
                        if (!IsUnityObjAlive(pawn) || pawn == localPs) continue;
                        if (fn_Pawn_GetHealth(pawn) <= 0) continue;
                        if (fn_Pawn_getTeam && myTeam != 0 && fn_Pawn_getTeam(pawn) == myTeam) continue;
                        void* col = fn_Pawn_getCollider(pawn);
                        if (IsUnityObjAlive(col) && fn_Col_Raycast(col, ray, rch, distance)) {
                            return true;
                        }
                    }
                }
            }
        }
        return orig_Bullet_Raycast(self, ray, rch, distance, layer, m);
    }

    static void (*orig_FPSCam_Recoil)(void*, float, const void*) = nullptr;
    static void hk_FPSCam_Recoil(void* self, float force, const void* m) {
        if (s_NoRecoil.Get()) return;
        orig_FPSCam_Recoil(self, force, m);
    }

    static void (*orig_FPSCam_CalcRecoil)(void*, const void*) = nullptr;
    static void hk_FPSCam_CalcRecoil(void* self, const void* m) {
        if (s_NoRecoil.Get()) return;
        orig_FPSCam_CalcRecoil(self, m);
    }

    static void (*orig_RecoilMotion_Tick)(void*, int32_t, const void*) = nullptr;
    static void hk_RecoilMotion_Tick(void* self, int32_t shots, const void* m) {
        if (s_NoRecoil.Get()) return;
        orig_RecoilMotion_Tick(self, shots, m);
    }

    static void (*orig_PS_CalcRecoilCam)(void*, const void*) = nullptr;
    static void hk_PS_CalcRecoilCam(void* self, const void* m) {
        if (s_NoRecoil.Get()) return;
        orig_PS_CalcRecoilCam(self, m);
    }

    static void (*orig_PS_SetRecoilAcc)(void*, const void*) = nullptr;
    static void hk_PS_SetRecoilAcc(void* self, const void* m) {
        if (s_NoRecoil.Get()) return;
        orig_PS_SetRecoilAcc(self, m);
    }

    static float (*orig_PS_get_CurAcc)(void*, const void*) = nullptr;
    static float hk_PS_get_CurAcc(void* self, const void* m) {
        if (s_NoSpread.Get()) return 0.0f;
        return orig_PS_get_CurAcc(self, m);
    }

    static void (*orig_Smooth_Shake)(void*, float, float, float, float, const void*) = nullptr;
    static void hk_Smooth_Shake(void* self, float a, float b, float c, float d, const void* m) {
        if (s_NoShake.Get()) return;
        orig_Smooth_Shake(self, a, b, c, d, m);
    }

    static void (*orig_Sway_Tick)(void*, Vec2, Vec2, const void*) = nullptr;
    static void hk_Sway_Tick(void* self, Vec2 a, Vec2 b, const void* m) {
        if (s_NoShake.Get()) return;
        orig_Sway_Tick(self, a, b, m);
    }

    static float (*orig_WPO_DeltaShotMod)(void*, int32_t, const void*) = nullptr;
    static float hk_WPO_DeltaShotMod(void* self, int32_t idx, const void* m) {
        float delay = orig_WPO_DeltaShotMod(self, idx, m);
        float mult = s_FireRateMult.Get();
        if (mult > 1.05f) return delay / mult;
        return delay;
    }

    static float (*orig_PS_get_DamageMul)(void*, const void*) = nullptr;
    static float hk_PS_get_DamageMul(void* self, const void* m) {
        float mul = orig_PS_get_DamageMul(self, m);
        float mult = s_DamageMult.Get();
        if (mult > 1.05f) return mul * mult;
        return mul;
    }

    static float (*orig_PS_get_ReloadMul)(void*, const void*) = nullptr;
    static float hk_PS_get_ReloadMul(void* self, const void* m) {
        if (s_FastReload.Get()) return 0.05f;
        return orig_PS_get_ReloadMul(self, m);
    }

    static bool (*orig_PS_NeedAmmo)(void*, const void*) = nullptr;
    static bool hk_PS_NeedAmmo(void* self, const void* m) {
        if (s_InfAmmo.Get()) return false;
        return orig_PS_NeedAmmo(self, m);
    }

    static void (*orig_Weapon_EmptyClip)(void*, const void*) = nullptr;
    static void hk_Weapon_EmptyClip(void* self, const void* m) {
        if (s_InfAmmo.Get() && fn_Weapon_AddClips && IsUnityObjAlive(self)) {
            fn_Weapon_AddClips(self);
            return;
        }
        orig_Weapon_EmptyClip(self, m);
    }

    static void (*orig_Shotgun_DoTrace)(void*, const void*) = nullptr;
    static void hk_Shotgun_DoTrace(void* self, const void* m) {
        int r = s_ShotgunPellets.Get();
        if (r > 1 && IsSanePtr(self) && off_Shotgun_rounds) {
            *(int32_t*)((uintptr_t)self + off_Shotgun_rounds) = r;
        }
        orig_Shotgun_DoTrace(self, m);
    }

    static void (*orig_Burst_WeaponShot)(void*, void*, Vec3, void*, const void*) = nullptr;
    static void hk_Burst_WeaponShot(void* self, void* go, Vec3 pt, void* dm, const void* m) {
        int b = s_BurstShots.Get();
        if (b > 1 && IsSanePtr(self)) {
            if (off_Burst_numShots)  *(int32_t*)((uintptr_t)self + off_Burst_numShots) = b;
            if (off_Burst_deltaShot) *(float*)((uintptr_t)self + off_Burst_deltaShot)  = 0.01f;
        }
        orig_Burst_WeaponShot(self, go, pt, dm, m);
    }

    static bool (*orig_Weapon_canShoot)(void*, const void*) = nullptr;
    static bool hk_Weapon_canShoot(void* self, const void* m) {
        if (s_AlwaysShoot.Get()) return true;
        return orig_Weapon_canShoot(self, m);
    }

    static bool (*orig_Weapon_isValidAnim)(void*, const void*) = nullptr;
    static bool hk_Weapon_isValidAnim(void* self, const void* m) {
        if (s_AlwaysShoot.Get()) return true;
        return orig_Weapon_isValidAnim(self, m);
    }

    static void (*orig_Gren_InternalStart)(void*, const void*) = nullptr;
    static void hk_Gren_InternalStart(void* self, const void* m) {
        orig_Gren_InternalStart(self, m);
        if (s_GrenadeMod.Get() && IsSanePtr(self)) {
            if (off_Gren_selfGuided) *(bool*)((uintptr_t)self + off_Gren_selfGuided)   = true;
            if (off_Gren_homingSens) *(float*)((uintptr_t)self + off_Gren_homingSens) = 25.0f;
            if (off_Gren_maxDist)    *(float*)((uintptr_t)self + off_Gren_maxDist)    = 100.0f;
            if (off_Gren_maxAngle)   *(float*)((uintptr_t)self + off_Gren_maxAngle)   = 180.0f;
            if (off_Gren_colAct)     *(bool*)((uintptr_t)self + off_Gren_colAct)      = true;
            if (off_Gren_colTimeout) *(float*)((uintptr_t)self + off_Gren_colTimeout) = 0.0f;
            if (off_Gren_expRadius)  *(float*)((uintptr_t)self + off_Gren_expRadius)  = 25.0f;
        }
    }

    static void (*orig_Exp_DoExplosion)(void*, const void*) = nullptr;
    static void hk_Exp_DoExplosion(void* self, const void* m) {
        if (s_GrenadeMod.Get() && IsSanePtr(self) && off_Exp_radius) {
            *(float*)((uintptr_t)self + off_Exp_radius) = 25.0f;
        }
        orig_Exp_DoExplosion(self, m);
    }

    static void (*orig_PS_RealApplyDmg)(void*, void*, int16_t, int16_t, Vec3, Vec3, void*, const void*) = nullptr;
    static void hk_PS_RealApplyDmg(void* self, void* killer, int16_t wt, int16_t dmg, Vec3 fPos, Vec3 dPos, void* info, const void* m) {
        if (s_GodMode.Get() && IsUnityObjAlive(self) && fn_PS_get_islocal && fn_PS_get_islocal(self)) {
            return;
        }
        orig_PS_RealApplyDmg(self, killer, wt, dmg, fPos, dPos, info, m);
    }

    static void (*orig_PS_ApplyFlash)(void*, Vec3, const void*) = nullptr;
    static void hk_PS_ApplyFlash(void* self, Vec3 pos, const void* m) {
        if (s_AntiFlash.Get()) return;
        orig_PS_ApplyFlash(self, pos, m);
    }

    static void (*orig_PS_DrawFlash)(void*, const void*) = nullptr;
    static void hk_PS_DrawFlash(void* self, const void* m) {
        if (s_AntiFlash.Get()) return;
        orig_PS_DrawFlash(self, m);
    }

    static void (*orig_PS_Freeze)(void*, float, void*, const void*) = nullptr;
    static void hk_PS_Freeze(void* self, float t, void* info, const void* m) {
        if (s_AntiFreezeSlow.Get()) return;
        orig_PS_Freeze(self, t, info, m);
    }

    static void (*orig_PS_SetSpeed)(void*, bool, float, float, int32_t, const void*) = nullptr;
    static void hk_PS_SetSpeed(void* self, bool slow, float mult, float time, int32_t spr, const void* m) {
        if (s_AntiFreezeSlow.Get() && slow) return;
        orig_PS_SetSpeed(self, slow, mult, time, spr, m);
    }

    static float (*orig_PS_get_realRunSpeed)(void*, const void*) = nullptr;
    static float hk_PS_get_realRunSpeed(void* self, const void* m) {
        float sp = orig_PS_get_realRunSpeed(self, m);
        float mult = s_SpeedMult.Get();
        if (mult > 1.05f && IsUnityObjAlive(self) && (!fn_PS_get_islocal || fn_PS_get_islocal(self))) {
            return sp * mult;
        }
        return sp;
    }

    static bool (*orig_PS_HasPerk)(void*, int32_t, const void*) = nullptr;
    static bool hk_PS_HasPerk(void* self, int32_t perk, const void* m) {
        if (s_AllPerks.Get() && IsUnityObjAlive(self) && (!fn_PS_get_islocal || fn_PS_get_islocal(self))) {
            return true;
        }
        return orig_PS_HasPerk(self, perk, m);
    }

    static float (*orig_PS_get_stamina)(void*, const void*) = nullptr;
    static float hk_PS_get_stamina(void* self, const void* m) {
        if (s_InfStamina.Get()) return 100.0f;
        return orig_PS_get_stamina(self, m);
    }

    static bool (*orig_PS_get_grounded)(void*, const void*) = nullptr;
    static bool hk_PS_get_grounded(void* self, const void* m) {
        if (s_AirJump.Get()) return true;
        return orig_PS_get_grounded(self, m);
    }

    static float (*orig_Bomb_get_reloadTime)(void*, const void*) = nullptr;
    static float hk_Bomb_get_reloadTime(void* self, const void* m) {
        if (s_InstantBomb.Get()) return 0.05f;
        return orig_Bomb_get_reloadTime(self, m);
    }

    static void (*orig_Hold_Update)(void*, const void*) = nullptr;
    static void hk_Hold_Update(void* self, const void* m) {
        if (s_InstantBomb.Get() && IsSanePtr(self) && off_Hold_holdTime) {
            *(float*)((uintptr_t)self + off_Hold_holdTime) = 0.05f;
        }
        orig_Hold_Update(self, m);
    }

    static void (*orig_Term_Update)(void*, const void*) = nullptr;
    static void hk_Term_Update(void* self, const void* m) {
        if (s_InstantBomb.Get() && IsSanePtr(self)) {
            if (off_Term_minHack) *(float*)((uintptr_t)self + off_Term_minHack) = 0.05f;
            if (off_Term_maxHack) *(float*)((uintptr_t)self + off_Term_maxHack) = 0.05f;
        }
        orig_Term_Update(self, m);
    }

    static void (*orig_HoldPt_Update)(void*, const void*) = nullptr;
    static void hk_HoldPt_Update(void* self, const void* m) {
        if (s_InstantBomb.Get() && IsSanePtr(self)) {
            if (off_HoldPt_holdTime) *(float*)((uintptr_t)self + off_HoldPt_holdTime) = 0.05f;
            if (off_HoldPt_delay)    *(float*)((uintptr_t)self + off_HoldPt_delay)    = 0.0f;
        }
        orig_HoldPt_Update(self, m);
    }

    static bool (*orig_GT_alwaysShowNames)(const void*) = nullptr;
    static bool hk_GT_alwaysShowNames(const void* m) {
        if (s_WallNames.Get()) return true;
        return orig_GT_alwaysShowNames(m);
    }

    static bool (*orig_Pawn_ShowUiName)(void*, const void*) = nullptr;
    static bool hk_Pawn_ShowUiName(void* self, const void* m) {
        if (s_WallNames.Get()) return true;
        return orig_Pawn_ShowUiName(self, m);
    }

    static bool (*orig_GT_showMiniMap)(void*, const void*) = nullptr;
    static bool hk_GT_showMiniMap(void* self, const void* m) {
        if (s_RadarAll.Get()) return true;
        return orig_GT_showMiniMap(self, m);
    }

    static void (*orig_Pawn_SetVisible)(void*, bool, const void*) = nullptr;
    static void hk_Pawn_SetVisible(void* self, bool vis, const void* m) {
        if (s_RevealHidden.Get()) vis = true;
        orig_Pawn_SetVisible(self, vis, m);
    }

    static void (*orig_Dread_SwitchSmoke)(void*, bool, const void*) = nullptr;
    static void hk_Dread_SwitchSmoke(void* self, bool on, const void* m) {
        if (s_RevealHidden.Get()) on = false;
        orig_Dread_SwitchSmoke(self, on, m);
    }

    static void (*orig_TrapVis_Update)(void*, const void*) = nullptr;
    static void hk_TrapVis_Update(void* self, const void* m) {
        if (s_RevealHidden.Get() && IsSanePtr(self)) {
            if (off_Trap_startDist) *(float*)((uintptr_t)self + off_Trap_startDist) = 999.0f;
            if (off_Trap_fullDist)  *(float*)((uintptr_t)self + off_Trap_fullDist)  = 999.0f;
        }
        orig_TrapVis_Update(self, m);
    }

    static void (*orig_PS_FogUpdate)(void*, const void*) = nullptr;
    static void hk_PS_FogUpdate(void* self, const void* m) {
        if (s_NoFog.Get()) {
            if (fn_PS_SetFogMode && IsUnityObjAlive(self)) fn_PS_SetFogMode(self, 0);
            return;
        }
        orig_PS_FogUpdate(self, m);
    }

    static void (*orig_FPSCam_AnimateFOV)(void*, const void*) = nullptr;
    static void hk_FPSCam_AnimateFOV(void* self, const void* m) {
        float fov = s_FovVal.Get();
        if (fov >= 60.0f && IsSanePtr(self) && off_FPSCam_fov) {
            *(float*)((uintptr_t)self + off_FPSCam_fov) = fov;
        }
        orig_FPSCam_AnimateFOV(self, m);
    }

    static bool (*orig_Bot_FireToTarget)(void*, void*, const void*) = nullptr;
    static bool hk_Bot_FireToTarget(void* self, void* pawn, const void* m) {
        if (s_PvePacify.Get()) return false;
        return orig_Bot_FireToTarget(self, pawn, m);
    }

    static bool (*orig_Enemy_FireToTarget)(void*, void*, const void*) = nullptr;
    static bool hk_Enemy_FireToTarget(void* self, void* pawn, const void* m) {
        if (s_PvePacify.Get()) return false;
        return orig_Enemy_FireToTarget(self, pawn, m);
    }

    static void (*orig_Monster_CreateHit)(void*, const void*) = nullptr;
    static void hk_Monster_CreateHit(void* self, const void* m) {
        if (s_PvePacify.Get()) return;
        orig_Monster_CreateHit(self, m);
    }

    static void (*orig_Monster_Init)(void*, const void*) = nullptr;
    static void hk_Monster_Init(void* self, const void* m) {
        orig_Monster_Init(self, m);
        if (s_PveOneHit.Get() && IsSanePtr(self) && off_Monster_health) {
            *(int32_t*)((uintptr_t)self + off_Monster_health) = 1;
        }
    }

    static void (*orig_Enemy_IntRespawn)(void*, const void*) = nullptr;
    static void hk_Enemy_IntRespawn(void* self, const void* m) {
        orig_Enemy_IntRespawn(self, m);
        if (s_PveOneHit.Get() && IsSanePtr(self) && off_Enemy_health) {
            *(int32_t*)((uintptr_t)self + off_Enemy_health) = 1;
        }
    }

    static void (*orig_Lab_AddSecret)(void*, int32_t, const void*) = nullptr;
    static void hk_Lab_AddSecret(void* self, int32_t cnt, const void* m) {
        if (s_LabSafeLimit.Get() && IsSanePtr(self) && off_Lab_config && off_Lab_tempSecret && fn_LabCfg_GetMaxSecret) {
            void* cfg = *(void**)((uintptr_t)self + off_Lab_config);
            if (IsSanePtr(cfg)) {
                int32_t maxSec = fn_LabCfg_GetMaxSecret(cfg);
                int32_t curSec = *(int32_t*)((uintptr_t)self + off_Lab_tempSecret);
                if (maxSec > 0 && curSec + cnt > maxSec) {
                    cnt = std::max(0, maxSec - curSec);
                    MDBG("LabSafeLimit clamped secret add -> %d (max=%d)", cnt, maxSec);
                }
            }
        }
        if (cnt > 0) orig_Lab_AddSecret(self, cnt, m);
    }

    static void (*orig_Inter_Show)(void*, void*, const void*) = nullptr;
    static void hk_Inter_Show(void* self, void* pl, const void* m) {
        if (s_NoAds.Get()) return;
        orig_Inter_Show(self, pl, m);
    }

    static bool (*orig_XADS_IsTime)(const void*) = nullptr;
    static bool hk_XADS_IsTime(const void* m) {
        if (s_NoAds.Get()) return false;
        return orig_XADS_IsTime(m);
    }

    static void (*orig_Max_ShowInter)(void*, void*, void*, const void*) = nullptr;
    static void hk_Max_ShowInter(void* a, void* b, void* c, const void* m) {
        if (s_NoAds.Get()) return;
        orig_Max_ShowInter(a, b, c, m);
    }

    static void (*orig_Max_ShowAppOpen)(void*, void*, void*, const void*) = nullptr;
    static void hk_Max_ShowAppOpen(void* a, void* b, void* c, const void* m) {
        if (s_NoAds.Get()) return;
        orig_Max_ShowAppOpen(a, b, c, m);
    }

    static void (*orig_Max_ShowBanner)(void*, const void*) = nullptr;
    static void hk_Max_ShowBanner(void* a, const void* m) {
        if (s_NoAds.Get()) return;
        orig_Max_ShowBanner(a, m);
    }

    static bool (*orig_Rew_IsReady)(void*, const void*) = nullptr;
    static bool hk_Rew_IsReady(void* self, const void* m) {
        if (s_InstantRewarded.Get()) return true;
        return orig_Rew_IsReady(self, m);
    }

    static bool (*orig_Max_IsRewReady)(void*, const void*) = nullptr;
    static bool hk_Max_IsRewReady(void* a, const void* m) {
        if (s_InstantRewarded.Get()) return true;
        return orig_Max_IsRewReady(a, m);
    }

    static void (*orig_AnyAds_OnReward)(void*, void*, void*, const void*) = nullptr;
    static void (*orig_Rew_ShowRewarded)(void*, void*, void*, const void*) = nullptr;
    static void hk_Rew_ShowRewarded(void* self, void* opts, void* placement, const void* m) {
        if (s_InstantRewarded.Get() && orig_AnyAds_OnReward && IsUnityObjAlive(self)) {
            orig_AnyAds_OnReward(self, AutoUpdate::NewString("rewarded_bypass"), nullptr, nullptr);
            return;
        }
        orig_Rew_ShowRewarded(self, opts, placement, m);
    }

    static float (*orig_GPS_GetAdsDelay)(void*, void*, const void*) = nullptr;
    static float hk_GPS_GetAdsDelay(void* self, void* k, const void* m) {
        if (s_InstantRewarded.Get()) return 0.0f;
        return orig_GPS_GetAdsDelay(self, k, m);
    }

    static float (*orig_RewBox_getDelay)(void*, const void*) = nullptr;
    static float hk_RewBox_getDelay(void* self, const void* m) {
        if (s_InstantRewarded.Get()) return 0.0f;
        return orig_RewBox_getDelay(self, m);
    }

    static bool (*orig_IS_IsWpnAvail)(void*, int32_t, const void*) = nullptr;
    static bool hk_IS_IsWpnAvail(void* self, int32_t id, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_IS_IsWpnAvail(self, id, m);
    }

    static bool (*orig_IS_IsWpnSkin)(void*, int32_t, const void*) = nullptr;
    static bool hk_IS_IsWpnSkin(void* self, int32_t id, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_IS_IsWpnSkin(self, id, m);
    }

    static bool (*orig_IS_CanUseSpec)(void*, int32_t, int32_t, const void*) = nullptr;
    static bool hk_IS_CanUseSpec(void* self, int32_t a, int32_t b, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_IS_CanUseSpec(self, a, b, m);
    }

    static bool (*orig_WR_needUnlock)(int32_t, const void*) = nullptr;
    static bool hk_WR_needUnlock(int32_t id, const void* m) {
        if (s_UnlockAll.Get()) return false;
        return orig_WR_needUnlock(id, m);
    }

    static bool (*orig_WR_needCareer)(int32_t, const void*) = nullptr;
    static bool hk_WR_needCareer(int32_t id, const void* m) {
        if (s_UnlockAll.Get()) return false;
        return orig_WR_needCareer(id, m);
    }

    static bool (*orig_WR_upgLocked)(int32_t, const void*) = nullptr;
    static bool hk_WR_upgLocked(int32_t lvl, const void* m) {
        if (s_UnlockAll.Get()) return false;
        return orig_WR_upgLocked(lvl, m);
    }

    static bool (*orig_Skin_hasItem)(void*, const void*) = nullptr;
    static bool hk_Skin_hasItem(void* self, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_Skin_hasItem(self, m);
    }

    static bool (*orig_Prof_hasItem)(void*, const void*) = nullptr;
    static bool hk_Prof_hasItem(void* self, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_Prof_hasItem(self, m);
    }

    static bool (*orig_Ava_canUse)(void*, const void*) = nullptr;
    static bool hk_Ava_canUse(void* self, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_Ava_canUse(self, m);
    }

    static bool (*orig_PS_IsWpnSkinValid)(void*, int32_t, const void*) = nullptr;
    static bool hk_PS_IsWpnSkinValid(void* self, int32_t id, const void* m) {
        if (s_UnlockAll.Get()) return true;
        return orig_PS_IsWpnSkinValid(self, id, m);
    }

    static ObscuredIntVal (*orig_BCS_get_ShopMoney)(void*, const void*) = nullptr;
    static ObscuredIntVal hk_BCS_get_ShopMoney(void* self, const void* m) {
        if (s_FreeBombShop.Get()) return AutoUpdate::MakeObscuredInt(16000);
        return orig_BCS_get_ShopMoney(self, m);
    }

    static void (*orig_WpnShop_RecalcPrice)(void*, int32_t, const void*) = nullptr;
    static void hk_WpnShop_RecalcPrice(void* self, int32_t price, const void* m) {
        if (s_FreeBombShop.Get()) price = 0;
        orig_WpnShop_RecalcPrice(self, price, m);
    }

    static bool (*orig_GPS_get_isVIP)(void*, const void*) = nullptr;
    static bool hk_GPS_get_isVIP(void* self, const void* m) {
        if (s_LocalVip.Get()) return true;
        return orig_GPS_get_isVIP(self, m);
    }

    static void UpdatePlayerConfigAndFields() {
        if (fn_PC_get_playerConfig) {
            void* pc = fn_PC_get_playerConfig();
            if (IsSanePtr(pc)) {
                if (s_Aimbot.Get()) {
                    float fov = s_AimFov.Get();
                    if (off_PC_autoaimAngle) *(ObscuredFloatVal*)((uintptr_t)pc + off_PC_autoaimAngle) = AutoUpdate::MakeObscuredFloat(fov);
                    if (off_PC_autoaimForce) *(ObscuredFloatVal*)((uintptr_t)pc + off_PC_autoaimForce) = AutoUpdate::MakeObscuredFloat(2.5f);
                    if (off_PC_autoaimHeli)  *(ObscuredFloatVal*)((uintptr_t)pc + off_PC_autoaimHeli)  = AutoUpdate::MakeObscuredFloat(fov);
                }
                if (s_AutoFire.Get()) {
                    if (off_PC_autoFireDist)    *(ObscuredFloatVal*)((uintptr_t)pc + off_PC_autoFireDist)    = AutoUpdate::MakeObscuredFloat(250.0f);
                    if (off_PC_autoFireDistAim) *(ObscuredFloatVal*)((uintptr_t)pc + off_PC_autoFireDistAim) = AutoUpdate::MakeObscuredFloat(250.0f);
                }
                if (s_NoSpread.Get()) {
                    if (off_PC_spreadSize)       *(float*)((uintptr_t)pc + off_PC_spreadSize)       = 0.0f;
                    if (off_PC_additionalSpread) *(float*)((uintptr_t)pc + off_PC_additionalSpread) = 0.0f;
                    if (off_PC_sniperNoAim)      *(float*)((uintptr_t)pc + off_PC_sniperNoAim)      = 0.0f;
                    if (off_PC_accuracyOnJump)   *(float*)((uintptr_t)pc + off_PC_accuracyOnJump)   = 0.0f;
                }
                if (s_FireRateMult.Get() > 1.05f && off_PC_fullShotDelay) {
                    *(float*)((uintptr_t)pc + off_PC_fullShotDelay) = 0.0f;
                }
                if (s_InfStamina.Get() && off_PC_regenDelta) {
                    *(float*)((uintptr_t)pc + off_PC_regenDelta) = 50.0f;
                }
            }
        }

        void* ps = GetLocalPlayer();
        if (ps) {
            if (s_NoFall.Get()) {
                if (off_PS_fallDamage)  *(float*)((uintptr_t)ps + off_PS_fallDamage)  = 0.0f;
                if (off_PS_saveFallVel) *(float*)((uintptr_t)ps + off_PS_saveFallVel) = 999.0f;
            }
            float jMult = s_JumpMult.Get();
            if (jMult > 1.05f) {
                if (off_PS_jumpSpeed) *(float*)((uintptr_t)ps + off_PS_jumpSpeed) = 7.5f * jMult;
                void* bcs = GetBCSInstance();
                if (bcs && off_BCS_gravity) {
                    *(ObscuredFloatVal*)((uintptr_t)bcs + off_BCS_gravity) = AutoUpdate::MakeObscuredFloat(9.81f / jMult);
                }
            }
        }

        if (cls_Kube && off_Console_show) {
            void* con = AutoUpdate::GetStaticFieldPtr(cls_Kube, H64("console"));
            if (IsUnityObjAlive(con)) {
                *(bool*)((uintptr_t)con + off_Console_show) = s_DevConsole.Get();
            }
        }

        if (cls_MunityNet && fn_Peer_get_simSet && fn_Sim_set_enabled) {
            static bool s_PrevLag = false;
            bool curLag = s_FakeLag.Get();
            if (curLag || s_PrevLag) {
                void* peer = fn_Mun_get_netPeer
                    ? fn_Mun_get_netPeer()
                    : AutoUpdate::GetStaticFieldPtr(cls_MunityNet, H64("networkingPeer"));

                void* sim  = IsSanePtr(peer) ? fn_Peer_get_simSet(peer) : nullptr;
                if (IsSanePtr(sim)) {
                    fn_Sim_set_enabled(sim, curLag);
                    if (curLag) {
                        if (fn_Sim_set_outLag)  fn_Sim_set_outLag(sim, s_FakeLagMs.Get());
                        if (fn_Sim_set_outLoss) fn_Sim_set_outLoss(sim, 15);
                    }
                    s_PrevLag = curLag;
                }
            }
        }
    }

        static void UpdateEspBuffer() {
        bool needEnemies = s_EspBox.Get() || s_EspBox3D.Get() || s_EspLine.Get()
                        || s_EspHealth.Get() || s_EspName.Get() || s_EspDistance.Get()
                        || s_EspSkeleton.Get() || s_EspLookDir.Get() || s_EspTrail.Get();
        bool needBullets = s_EspBulletTrace.Get();

        if (!needEnemies && !needBullets) {
            std::lock_guard<std::mutex> lk(g_EspMutex);
            if (!g_EspLines.empty()) g_EspLines.clear();
            if (!g_EnemyTracks.empty()) g_EnemyTracks.clear();
            return;
        }

        void* bcs = GetBCSInstance();
        void* localPs = GetLocalPlayer();
        if (!bcs || !fn_BCS_GetCamera || !fn_Cam_WorldToScreen ||
            !fn_Screen_width || !fn_Screen_height) {
            std::lock_guard<std::mutex> lk(g_EspMutex);
            g_EspLines.clear();
            return;
        }

        void* cam = fn_BCS_GetCamera(bcs);
        if (!IsUnityObjAlive(cam)) {
            std::lock_guard<std::mutex> lk(g_EspMutex);
            g_EspLines.clear();
            return;
        }

        int32_t sw = fn_Screen_width();
        int32_t sh = fn_Screen_height();
        if (sw <= 0 || sh <= 0) return;

        Vec3 camPos = GetObjPos(cam);
        Vec3 camFwd = GetObjForward(cam);
        double now = NowSec();

        std::vector<std::string> lines;
        lines.reserve(96);

        // HumanBodyBones
        static const int32_t kHumanBones[16] = {
            10, 9, 7, 0,       // Head, Neck, Spine, Hips
            13, 15, 17,        // LShoulder/UpperArm, LElbow/LowerArm, LHand
            14, 16, 18,        // RShoulder/UpperArm, RElbow/LowerArm, RHand
            1, 3, 5,           // LHip/UpperLeg, LKnee/LowerLeg, LFoot
            2, 4, 6            // RHip/UpperLeg, RKnee/LowerLeg, RFoot
        };

        if (needEnemies && fn_BCS_GetPawnTargets && fn_Pawn_GetHealth) {
            void** targetsArr = fn_BCS_GetPawnTargets(bcs);
            if (IsSanePtr(targetsArr)) {
                Vec3 myPos = localPs ? GetObjPos(localPs) : camPos;
                int32_t myTeam = (localPs && fn_Pawn_getTeam) ? fn_Pawn_getTeam(localPs) : -1;

                uint32_t len = AutoUpdate::array_length ? AutoUpdate::array_length(targetsArr)
                                                        : *(uint32_t*)((uintptr_t)targetsArr + 0x18);
                if (len > 128) len = 128;
                void** elems = (void**)((uintptr_t)targetsArr + 0x20);

                std::unordered_set<uintptr_t> aliveKeys;
                aliveKeys.reserve(len);

                bool want3d   = s_EspBox3D.Get();
                bool wantSkel = s_EspSkeleton.Get();
                bool wantLook = s_EspLookDir.Get();
                bool wantTrail = s_EspTrail.Get();

                for (uint32_t i = 0; i < len; ++i) {
                    void* pawn = elems[i];
                    if (!IsUnityObjAlive(pawn) || pawn == localPs) continue;
                    int32_t hp = fn_Pawn_GetHealth(pawn);
                    if (hp <= 0) continue;
                    int32_t team = fn_Pawn_getTeam ? fn_Pawn_getTeam(pawn) : -1;
                    if (myTeam != 0 && team == myTeam) continue;

                    bool isPlayerScript = false;
                    int kind = 0;
                    std::string pname = "Enemy";
                    Il2CppClass* pCls = AutoUpdate::object_get_class ? AutoUpdate::object_get_class(pawn) : nullptr;
                    if (pCls && cls_PlayerScript && AutoUpdate::class_is_subclass_of) {
                        isPlayerScript = AutoUpdate::class_is_subclass_of(pCls, cls_PlayerScript, false);
                    }
                    if (isPlayerScript && fn_PS_get_playerName) {
                        std::string parsed = AutoUpdate::ReadIl2CppString(fn_PS_get_playerName(pawn));
                        if (!parsed.empty()) pname = parsed;
                    } else if (pCls && AutoUpdate::class_get_name) {
                        const char* cn = AutoUpdate::class_get_name(pCls);
                        if (cn && cn[0]) {
                            pname = cn;
                            size_t sc = pname.find("Script");
                            if (sc != std::string::npos) pname.erase(sc);
                            if (pname != "Enemy" && pname != "Bot") kind = 1;
                        }
                    }
                    for (size_t c = 0; c < pname.size(); ++c) {
                        if (pname[c] == '|' || pname[c] == '\n' || pname[c] == '\r') pname[c] = ' ';
                    }

                    Vec3 foot = GetObjPos(pawn);
                    uintptr_t pKey = reinterpret_cast<uintptr_t>(pawn);
                    aliveKeys.insert(pKey);
                    UpdateEnemyTrack(pKey, pawn, foot, kind, now);
                    EnemyTrack& tr = g_EnemyTracks[pKey];

                    if (wantTrail && tr.points.size() >= 2) {
                        std::string trailStr;
                        trailStr.reserve(tr.points.size() * 16 + 16);
                        char hdr[16];
                        std::snprintf(hdr, sizeof(hdr), "P|%d|", kind);
                        trailStr += hdr;
                        int validSegs = 0;
                        char ptBuf[32];
                        for (size_t k = 0; k < tr.points.size(); ++k) {
                            float nx = -9.f, ny = -9.f;
                            if (ProjectWorldNorm(cam, sw, sh, tr.points[k].pos, nx, ny)) {
                                ++validSegs;
                            }
                            if (k > 0) trailStr.push_back(',');
                            std::snprintf(ptBuf, sizeof(ptBuf), "%.4f,%.4f", nx, ny);
                            trailStr += ptBuf;
                        }
                        if (validSegs >= 2) {
                            lines.push_back(std::move(trailStr));
                        }
                    }

                    float aimH = fn_Pawn_getAimHeight ? fn_Pawn_getAimHeight(pawn) : 1.55f;
                    if (aimH < 0.6f || aimH > 3.2f) aimH = 1.55f;
                    float totalH = aimH + 0.24f;
                    Vec3 headPos{foot.x, foot.y + totalH, foot.z};

                    float fx = 0.f, fy = 0.f, hx = 0.f, hy = 0.f;
                    bool footOk = ProjectWorldNorm(cam, sw, sh, foot, fx, fy);
                    bool headOk = ProjectWorldNorm(cam, sw, sh, headPos, hx, hy);
                    if (!footOk || !headOk) continue;

                    float boxH = std::max(0.015f, fy - hy);
                    float boxW = boxH * 0.50f * ((float)sh / (float)sw);
                    float cx = (hx + fx) * 0.5f;
                    float distM = VLen(VSub(foot, myPos));
                    int32_t maxHp = fn_Pawn_GetMaxHealth ? fn_Pawn_GetMaxHealth(pawn) : 100;

                    Vec3 fwd = GetObjForward(pawn);
                    Vec3 right = GetObjRight(pawn);
                    Vec3 up = Vec3{0.f, 1.f, 0.f};

                    // 3D Oriented Bounding Box (8 углов)
                    int has3d = 0;
                    std::string cornersStr;
                    if (want3d) {
                        float hw = 0.42f, hd = 0.42f;
                        Vec3 rOff = VMul(right, hw);
                        Vec3 fOff = VMul(fwd, hd);
                        Vec3 uOff = VMul(up, totalH);
                        Vec3 c3d[8] = {
                            VAdd(VSub(foot, rOff), fOff),
                            VAdd(VAdd(foot, rOff), fOff),
                            VSub(VAdd(foot, rOff), fOff),
                            VSub(VSub(foot, rOff), fOff),
                            VAdd(VAdd(VSub(foot, rOff), fOff), uOff),
                            VAdd(VAdd(VAdd(foot, rOff), fOff), uOff),
                            VAdd(VSub(VAdd(foot, rOff), fOff), uOff),
                            VAdd(VSub(VSub(foot, rOff), fOff), uOff)
                        };
                        bool allOk = true;
                        char cbuf[32];
                        cornersStr.reserve(200);
                        for (int ci = 0; ci < 8; ++ci) {
                            float cxn = 0.f, cyn = 0.f;
                            if (!ProjectWorldNorm(cam, sw, sh, c3d[ci], cxn, cyn)) {
                                allOk = false;
                                break;
                            }
                            if (ci > 0) cornersStr.push_back(',');
                            std::snprintf(cbuf, sizeof(cbuf), "%.4f,%.4f", cxn, cyn);
                            cornersStr += cbuf;
                        }
                        if (allOk) has3d = 1;
                        else cornersStr.clear();
                    }

                    // Animated Skeleton (реальные кости Animator или процедурная анимация шага)
                    int hasSkel = 0;
                    std::string skelStr;
                    Vec3 headBonePos = Vec3{foot.x, foot.y + aimH, foot.z};
                    void* headBoneTr = nullptr;

                    if (wantSkel) {
                        Vec3 jWorld[16];
                        bool jValid[16] = {false};
                        int validCount = 0;

                        if (tr.isHumanoid && IsUnityObjAlive(tr.cachedAnimator) && fn_Anim_GetBoneTransform && fn_Trans_get_position) {
                            for (int bi = 0; bi < 16; ++bi) {
                                void* btr = fn_Anim_GetBoneTransform(tr.cachedAnimator, kHumanBones[bi]);
                                if (IsUnityObjAlive(btr)) {
                                    jWorld[bi] = fn_Trans_get_position(btr);
                                    jValid[bi] = true;
                                    ++validCount;
                                    if (bi == 0) {
                                        headBonePos = jWorld[0];
                                        headBoneTr = btr;
                                    }
                                }
                            }
                        }

                        if (validCount < 8) {
                            float swAmp = std::min(1.0f, tr.smoothSpeed * 0.22f);
                            float swing = std::sin(tr.walkPhase) * swAmp;
                            float liftL = std::max(0.0f,  std::cos(tr.walkPhase)) * 0.14f * swAmp;
                            float liftR = std::max(0.0f, -std::cos(tr.walkPhase)) * 0.14f * swAmp;

                            float hHips  = totalH * 0.50f;
                            float hSpine = totalH * 0.67f;
                            float hNeck  = totalH * 0.81f;
                            float hHead  = totalH * 0.90f;

                            jWorld[0]  = VAdd(foot, VMul(up, hHead));
                            jWorld[1]  = VAdd(foot, VMul(up, hNeck));
                            jWorld[2]  = VAdd(foot, VMul(up, hSpine));
                            jWorld[3]  = VAdd(foot, VMul(up, hHips));

                            jWorld[4]  = VAdd(jWorld[1], VMul(right, -0.22f));
                            jWorld[5]  = VAdd(VAdd(jWorld[4], VMul(up, -totalH * 0.16f)), VMul(fwd, -swing * 0.18f + 0.08f));
                            jWorld[6]  = VAdd(VAdd(jWorld[5], VMul(up, -totalH * 0.12f)), VMul(fwd, -swing * 0.20f + 0.18f));
                            jWorld[7]  = VAdd(jWorld[1], VMul(right,  0.22f));
                            jWorld[8]  = VAdd(VAdd(jWorld[7], VMul(up, -totalH * 0.16f)), VMul(fwd,  swing * 0.18f + 0.08f));
                            jWorld[9]  = VAdd(VAdd(jWorld[8], VMul(up, -totalH * 0.12f)), VMul(fwd,  swing * 0.20f + 0.18f));
                            jWorld[10] = VAdd(jWorld[3], VMul(right, -0.13f));
                            jWorld[11] = VAdd(VAdd(foot, VMul(up, totalH * 0.25f + liftL * 0.5f)), VAdd(VMul(right, -0.14f), VMul(fwd, swing * 0.22f)));
                            jWorld[12] = VAdd(VAdd(foot, VMul(up, liftL)),                        VAdd(VMul(right, -0.14f), VMul(fwd, swing * 0.34f)));
                            jWorld[13] = VAdd(jWorld[3], VMul(right,  0.13f));
                            jWorld[14] = VAdd(VAdd(foot, VMul(up, totalH * 0.25f + liftR * 0.5f)), VAdd(VMul(right,  0.14f), VMul(fwd, -swing * 0.22f)));
                            jWorld[15] = VAdd(VAdd(foot, VMul(up, liftR)),                        VAdd(VMul(right,  0.14f), VMul(fwd, -swing * 0.34f)));

                            for (int bi = 0; bi < 16; ++bi) jValid[bi] = true;
                            validCount = 16;
                        }

                        skelStr.reserve(380);
                        char sbuf[32];
                        int projOk = 0;
                        for (int bi = 0; bi < 16; ++bi) {
                            float jx = -9.f, jy = -9.f;
                            if (jValid[bi] && ProjectWorldNorm(cam, sw, sh, jWorld[bi], jx, jy)) {
                                ++projOk;
                            }
                            if (bi > 0) skelStr.push_back(',');
                            std::snprintf(sbuf, sizeof(sbuf), "%.4f,%.4f", jx, jy);
                            skelStr += sbuf;
                        }
                        if (projOk >= 4) hasSkel = 1;
                        else skelStr.clear();
                    }

                    // Enemy Look Direction
                    int hasLook = 0;
                    std::string lookStr;
                    if (wantLook) {
                        Vec3 lookDir = fwd;
                        if (IsUnityObjAlive(headBoneTr) && fn_Trans_get_forward) {
                            lookDir = VNorm(fn_Trans_get_forward(headBoneTr));
                        } else if (isPlayerScript && off_PS_rotationY) {
                            float pitchDeg = *(float*)((uintptr_t)pawn + off_PS_rotationY);
                            if (std::isfinite(pitchDeg) && pitchDeg >= -85.f && pitchDeg <= 85.f) {
                                float rad = pitchDeg * (3.14159265f / 180.0f);
                                float cp = std::cos(rad);
                                float sp = std::sin(rad);
                                lookDir = VNorm(Vec3{fwd.x * cp, sp, fwd.z * cp});
                            }
                        }
                        Vec3 eyePt = headBonePos;
                        Vec3 endPt = VAdd(eyePt, VMul(lookDir, 4.5f));
                        float lx1 = 0.f, ly1 = 0.f, lx2 = 0.f, ly2 = 0.f;
                        bool endBehind = false;
                        if (ProjectClippedSegment(cam, camPos, camFwd, sw, sh, eyePt, endPt, lx1, ly1, lx2, ly2, endBehind)) {
                            char lbuf[64];
                            std::snprintf(lbuf, sizeof(lbuf), "%.4f,%.4f,%.4f,%.4f", lx1, ly1, lx2, ly2);
                            lookStr = lbuf;
                            hasLook = 1;
                        }
                    }


                    char headBuf[192];
                    std::snprintf(headBuf, sizeof(headBuf),
                                  "E|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.1f|%d|%d|%d|%d|",
                                  cx, hy, fy, boxW, fx, fy, distM, hp, maxHp, kind, has3d);
                    std::string rowStr(headBuf);
                    rowStr += cornersStr;
                    rowStr += (hasSkel ? "|1|" : "|0|");
                    rowStr += skelStr;
                    rowStr += (hasLook ? "|1|" : "|0|");
                    rowStr += lookStr;
                    rowStr += "|";
                    rowStr += pname;
                    lines.push_back(std::move(rowStr));
                }


                for (auto it = g_EnemyTracks.begin(); it != g_EnemyTracks.end(); ) {
                    if (aliveKeys.find(it->first) == aliveKeys.end() && (now - it->second.lastSeen) > 1.2) {
                        it = g_EnemyTracks.erase(it);
                    } else {
                        ++it;
                    }
                }
            }
        }

        if (needBullets) {
            std::lock_guard<std::mutex> lk(g_TracerMutex);
            char bbuf[128];
            for (auto it = g_BulletTracers.begin(); it != g_BulletTracers.end(); ) {
                double age = now - it->spawnTime;
                if (age < 0.0 || age >= kBulletTraceLifetime) {
                    it = g_BulletTracers.erase(it);
                    continue;
                }
                float tNorm = (float)(age / kBulletTraceLifetime);
                float alpha = std::pow(1.0f - tNorm, 1.35f);
                float flight = std::min(1.0f, (float)(age / 0.09));
                float headFrac = 1.0f - (1.0f - flight) * (1.0f - flight);
                float tailFrac = std::max(0.0f, (tNorm - 0.35f) / 0.65f) * 0.45f;
                if (tailFrac > headFrac - 0.02f) tailFrac = std::max(0.0f, headFrac - 0.02f);

                Vec3 pTail = VLerp(it->start, it->end, tailFrac);
                Vec3 pHead = VLerp(it->start, it->end, headFrac);

                float bx1 = 0.f, by1 = 0.f, bx2 = 0.f, by2 = 0.f;
                bool endBehind = false;
                if (ProjectClippedSegment(cam, camPos, camFwd, sw, sh, pTail, pHead, bx1, by1, bx2, by2, endBehind)) {
                    std::snprintf(bbuf, sizeof(bbuf), "B|%.4f|%.4f|%.4f|%.4f|%.3f|%.3f|%d",
                                  bx1, by1, bx2, by2, headFrac, alpha, endBehind ? 0 : 1);
                    lines.emplace_back(bbuf);
                }
                ++it;
            }
        }

        std::lock_guard<std::mutex> lk(g_EspMutex);
        g_EspLines.swap(lines);
    }


    static void OnMainThreadTick() {
        if (req_StopDetectors.exchange(false)) {
            if (fn_ACT_StopObscured) fn_ACT_StopObscured();
            if (fn_ACT_StopSpeed)    fn_ACT_StopSpeed();
            if (fn_ACT_StopWall)     fn_ACT_StopWall();
            if (fn_ACT_StopInj)      fn_ACT_StopInj();
            MDBG("AutoProtect: ACTk detectors stopped on UnityMain");
        }

        UpdatePlayerConfigAndFields();
        UpdateEspBuffer();

        if (req_TeleportUp.exchange(false)) {
            void* ps = GetLocalPlayer();
            if (ps && fn_PS_Teleport) {
                Vec3 p = GetObjPos(ps);
                p.y += 10.0f;
                fn_PS_Teleport(ps, p, Vec3{0.f, 0.f, 0.f});
            }
        }

        if (req_ThirdPersonToggle.exchange(false)) {
            void* ps = GetLocalPlayer();
            if (ps && fn_PS_SetView) {
                fn_PS_SetView(ps, s_ThirdPerson.Get());
            }
        }

        if (req_ExecCmd.exchange(false)) {
            std::string cmd;
            { std::lock_guard<std::mutex> lk(s_TextMutex); cmd = s_DevInputText; }
            if (!cmd.empty() && cls_Kube && fn_Console_Execute) {
                void* con = AutoUpdate::GetStaticFieldPtr(cls_Kube, H64("console"));
                if (IsUnityObjAlive(con)) fn_Console_Execute(con, AutoUpdate::NewString(cmd.c_str()));
            }
        }

        if (req_ExecLua.exchange(false)) {
            std::string code;
            { std::lock_guard<std::mutex> lk(s_TextMutex); code = s_DevInputText; }
            if (!code.empty() && fn_ZEval_Exec) {
                fn_ZEval_Exec(AutoUpdate::NewString(code.c_str()), nullptr);
            }
        }

        if (req_ClaimMaster.exchange(false)) {
            if (fn_Mun_get_player && fn_Mun_SetMaster) {
                void* me = fn_Mun_get_player();
                if (IsSanePtr(me)) fn_Mun_SetMaster(me);
            }
        }

        if (req_RestartRound.exchange(false)) {
            void* bcs = GetBCSInstance();
            void* no = (bcs && off_BCS_NO) ? *(void**)((uintptr_t)bcs + off_BCS_NO) : nullptr;
            if (IsSanePtr(no) && fn_NO_RoundRestart) fn_NO_RoundRestart(no, 0);
        }

        if (req_AddScore.exchange(false)) {
            void* bcs = GetBCSInstance();
            void* no = (bcs && off_BCS_NO) ? *(void**)((uintptr_t)bcs + off_BCS_NO) : nullptr;
            if (IsSanePtr(no) && fn_NO_ChangeTeamScore) fn_NO_ChangeTeamScore(no, 10, 0);
        }

        if (req_SpawnMonster.exchange(false)) {
            void* bcs = GetBCSInstance();
            void* ps  = GetLocalPlayer();
            void* no  = (bcs && off_BCS_NO) ? *(void**)((uintptr_t)bcs + off_BCS_NO) : nullptr;
            if (IsSanePtr(no) && ps && fn_NO_SpawnMonster) {
                Vec3 pos = GetObjPos(ps);
                pos.z += 3.0f;
                fn_NO_SpawnMonster(no, AutoUpdate::NewString("Zombie"), pos);
            }
        }
    }

    static void ReKeySecVars() {
        s_AntiBan.ReKey(); s_BarkDogBypass.ReKey(); s_LuaMonitor.ReKey(); s_AntiKick.ReKey();
        s_Aimbot.ReKey(); s_AimFov.ReKey(); s_AutoFire.ReKey(); s_SilentAim.ReKey(); s_SilentFov.ReKey();
        s_Wallbang.ReKey(); s_NoRecoil.ReKey(); s_NoSpread.ReKey(); s_NoShake.ReKey();
        s_FireRateMult.ReKey(); s_DamageMult.ReKey(); s_FastReload.ReKey(); s_InfAmmo.ReKey();
        s_ShotgunPellets.ReKey(); s_BurstShots.ReKey(); s_AlwaysShoot.ReKey(); s_GrenadeMod.ReKey();
        s_GodMode.ReKey(); s_AntiFlash.ReKey(); s_AntiFreezeSlow.ReKey(); s_NoFall.ReKey();
        s_SpeedMult.ReKey(); s_JumpMult.ReKey(); s_AllPerks.ReKey(); s_InfStamina.ReKey();
        s_AirJump.ReKey(); s_InstantBomb.ReKey();
                s_EspBox.ReKey(); s_EspBox3D.ReKey(); s_EspLine.ReKey(); s_EspLinePos.ReKey();
        s_EspHealth.ReKey(); s_EspName.ReKey(); s_EspDistance.ReKey();
        s_EspSkeleton.ReKey(); s_EspLookDir.ReKey(); s_EspTrail.ReKey(); s_EspBulletTrace.ReKey();
        s_WallNames.ReKey();

        s_RadarAll.ReKey(); s_RevealHidden.ReKey(); s_NoFog.ReKey(); s_FovVal.ReKey(); s_ThirdPerson.ReKey();
        s_PvePacify.ReKey(); s_PveOneHit.ReKey(); s_LabSafeLimit.ReKey();
        s_NoAds.ReKey(); s_InstantRewarded.ReKey(); s_UnlockAll.ReKey(); s_FreeBombShop.ReKey(); s_LocalVip.ReKey();
        s_DevConsole.ReKey(); s_FakeLag.ReKey(); s_FakeLagMs.ReKey();
    }

    static void HandleChange(int feat, int val, bool b, const std::string& text) {
        switch (feat) {
            case FEAT_LUA_MONITOR:      s_LuaMonitor.Set(b); break;
            case FEAT_ANTIKICK:         s_AntiKick.Set(b); break;

            case FEAT_AIMBOT:           s_Aimbot.Set(b); break;
            case FEAT_AIM_FOV:          s_AimFov.Set(static_cast<float>(val)); break;
            case FEAT_AUTOFIRE:         s_AutoFire.Set(b); break;
            case FEAT_SILENT_AIM:       s_SilentAim.Set(b); break;
            case FEAT_SILENT_FOV:       s_SilentFov.Set(static_cast<float>(val)); break;
            case FEAT_WALLBANG:         s_Wallbang.Set(b); break;
            case FEAT_NO_RECOIL:        s_NoRecoil.Set(b); break;
            case FEAT_NO_SPREAD:        s_NoSpread.Set(b); break;
            case FEAT_NO_SHAKE:         s_NoShake.Set(b); break;
            case FEAT_FIRE_RATE:        s_FireRateMult.Set(static_cast<float>(val) / 10.0f); break;
            case FEAT_DAMAGE_MULT:      s_DamageMult.Set(static_cast<float>(val) / 10.0f); break;
            case FEAT_FAST_RELOAD:      s_FastReload.Set(b); break;
            case FEAT_INF_AMMO:         s_InfAmmo.Set(b); break;
            case FEAT_SHOTGUN_PELLETS:  s_ShotgunPellets.Set(val); break;
            case FEAT_BURST_SHOTS:      s_BurstShots.Set(val); break;
            case FEAT_ALWAYS_SHOOT:     s_AlwaysShoot.Set(b); break;
            case FEAT_GRENADE_MOD:      s_GrenadeMod.Set(b); break;

            case FEAT_GODMODE:          s_GodMode.Set(b); break;
            case FEAT_ANTI_FLASH:       s_AntiFlash.Set(b); break;
            case FEAT_ANTI_FREEZE_SLOW: s_AntiFreezeSlow.Set(b); break;
            case FEAT_NO_FALL:          s_NoFall.Set(b); break;
            case FEAT_SPEED_MULT:       s_SpeedMult.Set(static_cast<float>(val) / 10.0f); break;
            case FEAT_JUMP_MULT:        s_JumpMult.Set(static_cast<float>(val) / 10.0f); break;
            case FEAT_ALL_PERKS:        s_AllPerks.Set(b); break;
            case FEAT_INF_STAMINA:      s_InfStamina.Set(b); break;
            case FEAT_AIR_JUMP:         s_AirJump.Set(b); break;
            case FEAT_TELEPORT_UP:      req_TeleportUp.store(true); break;
            case FEAT_INSTANT_BOMB:     s_InstantBomb.Set(b); break;

                        case FEAT_ESP_BOX:          s_EspBox.Set(b); break;
            case FEAT_ESP_BOX3D:        s_EspBox3D.Set(b); break;
            case FEAT_ESP_LINE:         s_EspLine.Set(b); break;
            case FEAT_ESP_LINE_POS:     s_EspLinePos.Set(val); break;
            case FEAT_ESP_HEALTH:       s_EspHealth.Set(b); break;
            case FEAT_ESP_NAME:         s_EspName.Set(b); break;
            case FEAT_ESP_DISTANCE:     s_EspDistance.Set(b); break;
            case FEAT_ESP_SKELETON:     s_EspSkeleton.Set(b); break;
            case FEAT_ESP_LOOK_DIR:     s_EspLookDir.Set(b); break;
            case FEAT_ESP_TRAIL:        s_EspTrail.Set(b); break;
            case FEAT_ESP_BULLET_TRACE: s_EspBulletTrace.Set(b); break;
            case FEAT_ESP_OFF_X:
            case FEAT_ESP_OFF_Y:        break;

            case FEAT_WALL_NAMES:       s_WallNames.Set(b); break;
            case FEAT_RADAR_ALL:        s_RadarAll.Set(b); break;
            case FEAT_REVEAL_HIDDEN:    s_RevealHidden.Set(b); break;
            case FEAT_NO_FOG:           s_NoFog.Set(b); break;
            case FEAT_FOV_VAL:          s_FovVal.Set(static_cast<float>(val)); break;
            case FEAT_THIRD_PERSON:     s_ThirdPerson.Set(b); req_ThirdPersonToggle.store(true); break;

            case FEAT_PVE_PACIFY:       s_PvePacify.Set(b); break;
            case FEAT_PVE_ONEHIT:       s_PveOneHit.Set(b); break;
            case FEAT_LAB_SAFE_LIMIT:   s_LabSafeLimit.Set(b); break;

            case FEAT_NO_ADS:           s_NoAds.Set(b); break;
            case FEAT_INSTANT_REWARDED: s_InstantRewarded.Set(b); break;
            case FEAT_UNLOCK_ALL:       s_UnlockAll.Set(b); break;
            case FEAT_FREE_BOMB_SHOP:   s_FreeBombShop.Set(b); break;
            case FEAT_LOCAL_VIP:        s_LocalVip.Set(b); break;

            case FEAT_DEV_CONSOLE:      s_DevConsole.Set(b); break;
            case FEAT_EXEC_CMD_BTN:     req_ExecCmd.store(true); break;
            case FEAT_EXEC_LUA_BTN:     req_ExecLua.store(true); break;
            case FEAT_DEV_INPUT_TEXT: {
                std::lock_guard<std::mutex> lk(s_TextMutex);
                s_DevInputText = text;
                break;
            }
            case FEAT_FAKE_LAG:         s_FakeLag.Set(b); break;
            case FEAT_FAKE_LAG_MS:      s_FakeLagMs.Set(val); break;
            case FEAT_CLAIM_MASTER:     req_ClaimMaster.store(true); break;
            case FEAT_RESTART_ROUND:    req_RestartRound.store(true); break;
            case FEAT_ADD_SCORE:        req_AddScore.store(true); break;
            case FEAT_SPAWN_MONSTER:    req_SpawnMonster.store(true); break;
            default: break;
        }
    }

    static void ResolveAndInstall() {

        cls_Kube         = AutoUpdate::GetClassHash(H64("kube"), H64("Kube"));
        cls_PlayerConfig = AutoUpdate::GetClassHash(H64(""), H64("PlayerConfig"));
        cls_PlayerScript = AutoUpdate::GetClassHash(H64(""), H64("PlayerScript"));
        cls_BCS          = AutoUpdate::GetClassHash(H64(""), H64("BattleControllerScript"));
        cls_Pawn         = AutoUpdate::GetClassHash(H64("kube"), H64("Pawn"));
        cls_Laboratory   = AutoUpdate::GetClassHash(H64(""), H64("Laboratory"));
        cls_MunityNet    = AutoUpdate::GetClassHash(H64(""), H64("MunityNetwork"));
        cls_NetObj       = AutoUpdate::GetClassHash(H64(""), H64("NetworkObject"));
        cls_GUIConsole   = AutoUpdate::GetClassHash(H64(""), H64("GUIConsole"));
        cls_ZEvalEngine  = AutoUpdate::GetClassHash(H64(""), H64("ZEvalEngine"));


        off_PC_autoaimAngle     = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("autoaimAngle"));
        off_PC_autoaimForce     = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("autoaimForce"));
        off_PC_autoaimHeli      = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("autoaimAngleHelicopter"));
        off_PC_spreadSize       = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("spreadSize"));
        off_PC_additionalSpread = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("additionalSpread"));
        off_PC_sniperNoAim      = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("sniperNoAimAccuracy"));
        off_PC_accuracyOnJump   = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("accuracyOnJump"));
        off_PC_autoFireDist     = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("autoFireDist"));
        off_PC_autoFireDistAim  = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("autoFireDistAim"));
        off_PC_fullShotDelay    = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("fullShotDelay"));
        off_PC_regenDelta       = AutoUpdate::GetFieldOffHash(cls_PlayerConfig, H64("regenerationDelta"));

        off_PS_fallDamage       = AutoUpdate::GetFieldOffHash(cls_PlayerScript, H64("fallDamage"));
        off_PS_saveFallVel      = AutoUpdate::GetFieldOffHash(cls_PlayerScript, H64("saveFallVelocity"));
        off_PS_jumpSpeed        = AutoUpdate::GetFieldOffHash(cls_PlayerScript, H64("jumpSpeed"));
        off_PS_rotationY        = AutoUpdate::GetFieldOffHash(cls_PlayerScript, H64("rotationY"));

        off_BCS_gravity         = AutoUpdate::GetFieldOffHash(cls_BCS, H64("gravity"));
        off_BCS_ps              = AutoUpdate::GetFieldOffHash(cls_BCS, H64("ps"));
        off_BCS_NO              = AutoUpdate::GetFieldOffHash(cls_BCS, H64("NO"));

        Il2CppClass* clsBullet  = AutoUpdate::GetClassHash(H64(""), H64("BulletScript"));
        off_Bullet_dist         = AutoUpdate::GetFieldOffHash(clsBullet, H64("distance"));
        off_Bullet_fatalDist    = AutoUpdate::GetFieldOffHash(clsBullet, H64("fatalDistance"));
        off_Bullet_falloffEnd   = AutoUpdate::GetFieldOffHash(clsBullet, H64("damageFalloffEndDistance"));
        off_Bullet_canDmgDist   = AutoUpdate::GetFieldOffHash(clsBullet, H64("canDmgdistance"));

        off_Shotgun_rounds      = AutoUpdate::GetFieldOffHash(H64(""), H64("ShotgunBulletScript"), H64("rounds"));
        Il2CppClass* clsBurst   = AutoUpdate::GetClassHash(H64(""), H64("BurstWeaponScript"));
        off_Burst_numShots      = AutoUpdate::GetFieldOffHash(clsBurst, H64("numBurstShots"));
        off_Burst_deltaShot     = AutoUpdate::GetFieldOffHash(clsBurst, H64("deltaBurstShot"));

        Il2CppClass* clsGren    = AutoUpdate::GetClassHash(H64(""), H64("NetGrenadeScript"));
        off_Gren_selfGuided     = AutoUpdate::GetFieldOffHash(clsGren, H64("is_self_guided"));
        off_Gren_homingSens     = AutoUpdate::GetFieldOffHash(clsGren, H64("_homingSensitivity"));
        off_Gren_maxDist        = AutoUpdate::GetFieldOffHash(clsGren, H64("_maxDistance"));
        off_Gren_maxAngle       = AutoUpdate::GetFieldOffHash(clsGren, H64("_maxAngle"));
        off_Gren_colAct         = AutoUpdate::GetFieldOffHash(clsGren, H64("isCollisionActivate"));
        off_Gren_colTimeout     = AutoUpdate::GetFieldOffHash(clsGren, H64("_collisionActivateTimeout"));
        off_Gren_expRadius      = AutoUpdate::GetFieldOffHash(clsGren, H64("explosionRadius"));
        off_Exp_radius          = AutoUpdate::GetFieldOffHash(H64(""), H64("ExplosionScript"), H64("explosionRadius"));

        off_Hold_holdTime       = AutoUpdate::GetFieldOffHash(H64(""), H64("ItemActivateByHold"), H64("_holdTime"));
        Il2CppClass* clsTerm    = AutoUpdate::GetClassHash(H64(""), H64("TerminalScript"));
        off_Term_minHack        = AutoUpdate::GetFieldOffHash(clsTerm, H64("minHackTim"));
        off_Term_maxHack        = AutoUpdate::GetFieldOffHash(clsTerm, H64("maxHackTim"));
        Il2CppClass* clsHoldPt  = AutoUpdate::GetClassHash(H64(""), H64("HoldPointScript"));
        off_HoldPt_holdTime     = AutoUpdate::GetFieldOffHash(clsHoldPt, H64("holdTime"));
        off_HoldPt_delay        = AutoUpdate::GetFieldOffHash(clsHoldPt, H64("delay"));

        Il2CppClass* clsTrapVis = AutoUpdate::GetClassHash(H64(""), H64("TrapVisibility"));
        off_Trap_startDist      = AutoUpdate::GetFieldOffHash(clsTrapVis, H64("startDistance"));
        off_Trap_fullDist       = AutoUpdate::GetFieldOffHash(clsTrapVis, H64("fullVisibleDistance"));
        off_FPSCam_fov          = AutoUpdate::GetFieldOffHash(H64(""), H64("FPSCamera"), H64("_fov"));

        off_Monster_health      = AutoUpdate::GetFieldOffHash(H64(""), H64("MonsterScript"), H64("health"));
        off_Enemy_health        = AutoUpdate::GetFieldOffHash(H64(""), H64("EnemyScript"), H64("_health"));
        off_Lab_config          = AutoUpdate::GetFieldOffHash(cls_Laboratory, H64("config"));
        off_Lab_tempSecret      = AutoUpdate::GetFieldOffHash(cls_Laboratory, H64("_tempSecret"));
        off_Console_show        = AutoUpdate::GetFieldOffHash(cls_GUIConsole, H64("show"));


        fn_ACT_StopObscured     = (ActStop_t)AutoUpdate::GetMethodPtrHash(H64("CodeStage.AntiCheat.Detectors"), H64("ObscuredCheatingDetector"), H64("StopDetection"), 0);
        fn_ACT_StopSpeed        = (ActStop_t)AutoUpdate::GetMethodPtrHash(H64("CodeStage.AntiCheat.Detectors"), H64("SpeedHackDetector"),        H64("StopDetection"), 0);
        fn_ACT_StopWall         = (ActStop_t)AutoUpdate::GetMethodPtrHash(H64("CodeStage.AntiCheat.Detectors"), H64("WallHackDetector"),         H64("StopDetection"), 0);
        fn_ACT_StopInj          = (ActStop_t)AutoUpdate::GetMethodPtrHash(H64("CodeStage.AntiCheat.Detectors"), H64("InjectionDetector"),        H64("StopDetection"), 0);

        fn_PC_get_playerConfig  = (PC_get_playerConfig_t)AutoUpdate::GetMethodPtrHash(cls_PlayerConfig, H64("get_playerConfig"), 0);
        fn_PS_get_islocal       = (PS_get_islocal_t)AutoUpdate::GetMethodPtrHash(cls_PlayerScript, H64("get_islocal"), 0);
        fn_Pawn_getTeam         = (Pawn_getTeam_t)AutoUpdate::GetMethodPtrHash(cls_Pawn, H64("getTeam"), 0);
        fn_Pawn_GetHealth       = (Pawn_GetHealth_t)AutoUpdate::GetMethodPtrHash(cls_Pawn, H64("GetHealth"), 0);
        fn_Pawn_GetMaxHealth    = (Pawn_GetMaxHealth_t)AutoUpdate::GetMethodPtrHash(cls_Pawn, H64("GetMaxHealth"), 0);
        fn_Pawn_getAimHeight    = (Pawn_getAimHeight_t)AutoUpdate::GetMethodPtrHash(cls_Pawn, H64("getAimHeight"), 0);
        fn_Pawn_getCollider     = (Pawn_getCollider_t)AutoUpdate::GetMethodPtrHash(cls_Pawn, H64("getCollider"), 0);
        fn_BCS_GetPawnTargets   = (BCS_GetPawnTargets_t)AutoUpdate::GetMethodPtrHash(cls_BCS, H64("GetPawnTargets"), 0);
        fn_BCS_GetCamera        = (BCS_GetCamera_t)AutoUpdate::GetMethodPtrHash(cls_BCS, H64("GetCamera"), 0);
        fn_Comp_get_transform   = (Comp_get_transform_t)AutoUpdate::GetMethodPtrHash(H64("UnityEngine"), H64("Component"), H64("get_transform"), 0);
        fn_Trans_get_position   = (Trans_get_position_t)AutoUpdate::GetMethodPtrHash(H64("UnityEngine"), H64("Transform"), H64("get_position"), 0);
		        Il2CppClass* clsTrans     = AutoUpdate::GetClassHash(H64("UnityEngine"), H64("Transform"));
        fn_Trans_get_forward      = (Trans_get_vec3_t)AutoUpdate::GetMethodPtrHash(clsTrans, H64("get_forward"), 0);
        fn_Trans_get_right        = (Trans_get_vec3_t)AutoUpdate::GetMethodPtrHash(clsTrans, H64("get_right"), 0);
        fn_Trans_get_up           = (Trans_get_vec3_t)AutoUpdate::GetMethodPtrHash(clsTrans, H64("get_up"), 0);
        fn_Comp_GetCompInChildren = (Comp_GetCompInChildren_t)AutoUpdate::GetMethodPtrHash(
            H64("UnityEngine"), H64("Component"), H64("GetComponentInChildren"), 1, 0x12);
        Il2CppClass* clsAnim      = AutoUpdate::GetClassHash(H64("UnityEngine"), H64("Animator"));
        fn_Anim_get_isHuman       = (Anim_get_isHuman_t)AutoUpdate::GetMethodPtrHash(clsAnim, H64("get_isHuman"), 0);
        fn_Anim_GetBoneTransform  = (Anim_GetBoneTransform_t)AutoUpdate::GetMethodPtrHash(clsAnim, H64("GetBoneTransform"), 1);
        if (clsAnim && AutoUpdate::class_get_type && AutoUpdate::type_get_object) {
            const Il2CppType* at = AutoUpdate::class_get_type(clsAnim);
            if (at) obj_AnimatorType = AutoUpdate::type_get_object(at);
        }

        fn_Cam_WorldToScreen    = (Cam_WorldToScreen_t)AutoUpdate::GetMethodPtrHash(H64("UnityEngine"), H64("Camera"), H64("WorldToScreenPoint"), 1);
        fn_Screen_width         = (Screen_get_int_t)AutoUpdate::GetMethodPtrHash(H64("UnityEngine"), H64("Screen"), H64("get_width"), 0);
        fn_Screen_height        = (Screen_get_int_t)AutoUpdate::GetMethodPtrHash(H64("UnityEngine"), H64("Screen"), H64("get_height"), 0);
        fn_Col_Raycast          = (Col_Raycast_t)AutoUpdate::GetMethodPtrHash(H64("UnityEngine"), H64("Collider"), H64("Raycast"), 3);
        fn_PS_Teleport          = (PS_Teleport_t)AutoUpdate::GetMethodPtrHash(cls_PlayerScript, H64("Teleport"), 2);
        fn_PS_SetView           = (PS_SetView_t)AutoUpdate::GetMethodPtrHash(cls_PlayerScript, H64("SetView"), 1);
        fn_PS_SetFogMode        = (PS_SetFogMode_t)AutoUpdate::GetMethodPtrHash(cls_PlayerScript, H64("set_fogMode"), 1);
        fn_Weapon_AddClips      = (Weapon_AddClips_t)AutoUpdate::GetMethodPtrHash(H64(""), H64("WeaponScript"), H64("AddClips"), 0);
        fn_LabCfg_GetMaxSecret  = (LabCfg_GetMaxSecret_t)AutoUpdate::GetMethodPtrHash(H64(""), H64("LaboratoryConfigObj"), H64("GetMaxSecretFromDay"), 0);
        fn_Console_Execute      = (Console_Execute_t)AutoUpdate::GetMethodPtrHash(cls_GUIConsole, H64("Execute"), 1);
        fn_ZEval_Exec           = (ZEval_Exec_t)AutoUpdate::GetMethodPtrHash(cls_ZEvalEngine, H64("Exec"), 2, 0x0E);
        fn_Mun_get_player       = (Mun_get_player_t)AutoUpdate::GetMethodPtrHash(cls_MunityNet, H64("get_player"), 0);
        fn_Mun_SetMaster        = (Mun_SetMaster_t)AutoUpdate::GetMethodPtrHash(cls_MunityNet, H64("SetMasterClient"), 1);
        fn_Mun_get_netPeer      = (Mun_get_netPeer_t)AutoUpdate::GetMethodPtrHash(cls_MunityNet, H64("get_networkingPeer"), 0);
        fn_Peer_get_simSet      = (Peer_get_simSet_t)AutoUpdate::GetMethodPtrHash(H64(""), H64("NetworkingPeerBase"), H64("get_NetworkSimulationSettings"), 0);
        Il2CppClass* clsSimSet  = AutoUpdate::GetClassHash(H64("ExitGames.Client.Photon"), H64("NetworkSimulationSet"));
        fn_Sim_set_enabled      = (Sim_set_enabled_t)AutoUpdate::GetMethodPtrHash(clsSimSet, H64("set_IsSimulationEnabled"), 1);
        fn_Sim_set_outLag       = (Sim_set_outLag_t)AutoUpdate::GetMethodPtrHash(clsSimSet, H64("set_OutgoingLag"), 1);
        fn_Sim_set_outLoss      = (Sim_set_outLoss_t)AutoUpdate::GetMethodPtrHash(clsSimSet, H64("set_OutgoingLossPercentage"), 1);
        fn_NO_RoundRestart      = (NO_RoundRestart_t)AutoUpdate::GetMethodPtrHash(cls_NetObj, H64("RoundRestart"), 1);
        fn_NO_ChangeTeamScore   = (NO_ChangeTeamScore_t)AutoUpdate::GetMethodPtrHash(cls_NetObj, H64("ChangeTeamScore"), 2);
        fn_NO_SpawnMonster      = (NO_SpawnMonster_t)AutoUpdate::GetMethodPtrHash(cls_NetObj, H64("SpawnMonster"), 2);
        fn_PS_get_playerName    = (PS_get_playerName_t)AutoUpdate::GetMethodPtrHash(cls_PlayerScript, H64("get_playerName"), 0);


        AutoUpdate::HookHash(H64("kube"), H64("Kube"), H64("Ban"), 1, STAT_STATIC, RET_VOID, (void*)hk_Kube_Ban, (void**)&orig_Kube_Ban);
        AutoUpdate::HookHash(H64(""), H64("ObjectsHolderScript"), H64("Banned"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_OH_Banned, (void**)&orig_OH_Banned);
        AutoUpdate::HookHash(H64(""), H64("GameParamsScript"), H64("BanPlayer"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_GPS_BanPlayer, (void**)&orig_GPS_BanPlayer);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64(""), H64("GameParamsScript"), H64("DetectCopy"), 0, STAT_INSTANCE, (void*)hk_GPS_DetectCopy, (void**)&orig_GPS_DetectCopy);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64(""), H64("BattleControllerScript"), H64("invSpeedHack"), 0, STAT_INSTANCE, (void*)hk_BCS_invSpeedHack, (void**)&orig_BCS_invSpeedHack);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("DuelController"), H64("AnticheatShouldDie"), 1, STAT_INSTANCE, false, (void*)hk_Duel_ACDie, (void**)&orig_Duel_ACDie);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("PlayerScript"), H64("DuelExtrnalKillHack"), 1, STAT_INSTANCE, false, (void*)hk_PS_DuelKillHack, (void**)&orig_PS_DuelKillHack);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("PlayerScript"), H64("IsValidKillerAndWeapon"), 2, STAT_INSTANCE, true, (void*)hk_PS_ValidKiller, (void**)&orig_PS_ValidKiller);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("PlayerScript"), H64("CheckValidDamageVector"), 4, STAT_INSTANCE, true, (void*)hk_PS_CheckDmgVec, (void**)&orig_PS_CheckDmgVec);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("PlayerScript"), H64("ValidatePVEDamage"), 2, STAT_INSTANCE, true, (void*)hk_PS_ValidPVE, (void**)&orig_PS_ValidPVE);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("BattleControllerScript"), H64("ValidateItemDamage"), 5, STAT_INSTANCE, true, (void*)hk_BCS_ValidItemDmg, (void**)&orig_BCS_ValidItemDmg);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("InventoryScript"), H64("get_isOk"), 0, STAT_INSTANCE, true, (void*)hk_IS_get_isOk, (void**)&orig_IS_get_isOk);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIBAN, H64(""), H64("RevarderVideoConfig"), H64("get_isOk"), 0, STAT_INSTANCE, true, (void*)hk_RVC_get_isOk, (void**)&orig_RVC_get_isOk);

        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64(""), H64("ACMON"), H64("SlowUpdate"), 0, STAT_INSTANCE, (void*)hk_ACMON_Slow, (void**)&orig_ACMON_Slow);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64(""), H64("ACMON"), H64("MyUpdate"), 0, STAT_INSTANCE, (void*)hk_ACMON_My, (void**)&orig_ACMON_My);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64(""), H64("ACMON"), H64("StaticUpdate"), 0, STAT_STATIC, (void*)hk_ACMON_Static, (void**)&orig_ACMON_Static);

        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("ObscuredCheatingDetector"), H64("StartDetectionInternal"), 1, STAT_INSTANCE, (void*)hk_ACT_Obscured, (void**)&orig_ACT_Obscured);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("SpeedHackDetector"), H64("StartDetectionInternal"), 4, STAT_INSTANCE, (void*)hk_ACT_Speed, (void**)&orig_ACT_Speed);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("WallHackDetector"), H64("StartDetectionInternal"), 2, STAT_INSTANCE, (void*)hk_ACT_Wall, (void**)&orig_ACT_Wall);
                AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("InjectionDetector"), H64("StartDetectionInternal"), 1, STAT_INSTANCE, (void*)hk_ACT_Inj, (void**)&orig_ACT_Inj);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("ObscuredCheatingDetector"), H64("OnCheatingDetected"), 0, STAT_INSTANCE, (void*)hk_ACT_OnCheat, (void**)&orig_ACT_OnCheat);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("InjectionDetector"), H64("OnInjectionDetected"), 0, STAT_INSTANCE, (void*)hk_ACT_OnInj, (void**)&orig_ACT_OnInj);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTIBAN, H64("CodeStage.AntiCheat.Detectors"), H64("WallHackDetector"), H64("Detect"), 0, STAT_INSTANCE, (void*)hk_ACT_WallDetect, (void**)&orig_ACT_WallDetect);

        // BarkDog Lua Monitor Anti-Kick (0x0E = System.String ZEvalEngine.Exec)
        AutoUpdate::HookOrPatchBoolHash(FEAT_BARKDOG_BYPASS, H64("com.nbsh"), H64("BarkDog"), H64("Eat"), 0, STAT_STATIC, true, (void*)hk_BarkDog_Eat, (void**)&orig_BarkDog_Eat);
        AutoUpdate::HookHash(H64(""), H64("ObjectsHolderScript"), H64("GetSignatureHash"), 0, STAT_INSTANCE, RET_ANY, (void*)hk_OH_GetSigHash, (void**)&orig_OH_GetSigHash);
        AutoUpdate::HookHash(H64(""), H64("PlatformMobile"), H64("GetSignatureHash"), 0, STAT_INSTANCE, RET_ANY, (void*)hk_PM_GetSigHash, (void**)&orig_PM_GetSigHash);
        AutoUpdate::HookHash(H64(""), H64("ZEvalEngine"), H64("Exec"), 2, STAT_STATIC, RET_ANY, (void*)hk_ZEval_Exec, (void**)&orig_ZEval_Exec, 0x0E);

        AutoUpdate::HookHash(H64(""), H64("NetworkObject"), H64("_KickPlayer"), 2, STAT_INSTANCE, RET_VOID, (void*)hk_NO_KickPlayer, (void**)&orig_NO_KickPlayer);
        AutoUpdate::HookHash(H64(""), H64("NetworkObject"), H64("_BanPlayer"), 2, STAT_INSTANCE, RET_VOID, (void*)hk_NO_BanPlayer, (void**)&orig_NO_BanPlayer);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ANTIKICK, H64(""), H64("MunityNetwork"), H64("CloseConnection"), 1, STAT_STATIC, false, (void*)hk_Mun_CloseConn, (void**)&orig_Mun_CloseConn);


        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("calcShotPoint"), 3, STAT_INSTANCE, RET_ANY, (void*)hk_PS_calcShotPoint, (void**)&orig_PS_calcShotPoint);
        AutoUpdate::HookHash(H64(""), H64("BulletScript"), H64("SetDamageParam"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_Bullet_SetDamageParam, (void**)&orig_Bullet_SetDamageParam);
        AutoUpdate::HookHash(H64(""), H64("BulletScript"), H64("Raycast"), 4, STAT_INSTANCE, RET_BOOL, (void*)hk_Bullet_Raycast, (void**)&orig_Bullet_Raycast);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_RECOIL, H64(""), H64("FPSCamera"), H64("Recoil"), 1, STAT_INSTANCE, (void*)hk_FPSCam_Recoil, (void**)&orig_FPSCam_Recoil);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_RECOIL, H64(""), H64("FPSCamera"), H64("CalculateRecoil"), 0, STAT_INSTANCE, (void*)hk_FPSCam_CalcRecoil, (void**)&orig_FPSCam_CalcRecoil);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_RECOIL, H64(""), H64("RecoilMotion"), H64("Tick"), 1, STAT_INSTANCE, (void*)hk_RecoilMotion_Tick, (void**)&orig_RecoilMotion_Tick);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_RECOIL, H64(""), H64("PlayerScript"), H64("CalculateRecoilForCamera"), 0, STAT_INSTANCE, (void*)hk_PS_CalcRecoilCam, (void**)&orig_PS_CalcRecoilCam);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_RECOIL, H64(""), H64("PlayerScript"), H64("SetRecoilAndAccuracy"), 0, STAT_INSTANCE, (void*)hk_PS_SetRecoilAcc, (void**)&orig_PS_SetRecoilAcc);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("get_CurrentAccuracy"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_PS_get_CurAcc, (void**)&orig_PS_get_CurAcc);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_SHAKE, H64(""), H64("SmoothFollow"), H64("ShakeCamera"), 4, STAT_INSTANCE, (void*)hk_Smooth_Shake, (void**)&orig_Smooth_Shake);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_SHAKE, H64(""), H64("SwayMotion"), H64("Tick"), 2, STAT_INSTANCE, (void*)hk_Sway_Tick, (void**)&orig_Sway_Tick);
        AutoUpdate::HookHash(H64(""), H64("WeaponParamsObj"), H64("DeltaShotArrayMod"), 1, STAT_INSTANCE, RET_FLOAT, (void*)hk_WPO_DeltaShotMod, (void**)&orig_WPO_DeltaShotMod);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("get_getDamageMul"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_PS_get_DamageMul, (void**)&orig_PS_get_DamageMul);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("get_getReloadMul"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_PS_get_ReloadMul, (void**)&orig_PS_get_ReloadMul);
        AutoUpdate::HookOrPatchBoolHash(FEAT_INF_AMMO, H64(""), H64("PlayerScript"), H64("NeedAmmo"), 0, STAT_INSTANCE, false, (void*)hk_PS_NeedAmmo, (void**)&orig_PS_NeedAmmo);
        AutoUpdate::HookHash(H64(""), H64("WeaponScript"), H64("WeaponEmptyClip"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Weapon_EmptyClip, (void**)&orig_Weapon_EmptyClip);
        AutoUpdate::HookHash(H64(""), H64("ShotgunBulletScript"), H64("DoTraceDamage"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Shotgun_DoTrace, (void**)&orig_Shotgun_DoTrace);
        AutoUpdate::HookHash(H64(""), H64("BurstWeaponScript"), H64("WeaponShot"), 3, STAT_INSTANCE, RET_VOID, (void*)hk_Burst_WeaponShot, (void**)&orig_Burst_WeaponShot);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ALWAYS_SHOOT, H64(""), H64("WeaponScript"), H64("canShoot"), 0, STAT_INSTANCE, true, (void*)hk_Weapon_canShoot, (void**)&orig_Weapon_canShoot);
        AutoUpdate::HookOrPatchBoolHash(FEAT_ALWAYS_SHOOT, H64(""), H64("WeaponScript"), H64("IsValidAnimationForShooting"), 0, STAT_INSTANCE, true, (void*)hk_Weapon_isValidAnim, (void**)&orig_Weapon_isValidAnim);
        AutoUpdate::HookHash(H64(""), H64("NetGrenadeScript"), H64("InternalStart"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Gren_InternalStart, (void**)&orig_Gren_InternalStart);
        AutoUpdate::HookHash(H64(""), H64("ExplosionScript"), H64("DoExplosion"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Exp_DoExplosion, (void**)&orig_Exp_DoExplosion);


        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("_RealApplyDamage"), 6, STAT_INSTANCE, RET_VOID, (void*)hk_PS_RealApplyDmg, (void**)&orig_PS_RealApplyDmg);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTI_FLASH, H64(""), H64("PlayerScript"), H64("ApplyFlash"), 1, STAT_INSTANCE, (void*)hk_PS_ApplyFlash, (void**)&orig_PS_ApplyFlash);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTI_FLASH, H64(""), H64("PlayerScript"), H64("DrawFlash"), 0, STAT_INSTANCE, (void*)hk_PS_DrawFlash, (void**)&orig_PS_DrawFlash);
        AutoUpdate::HookOrPatchVoidHash(FEAT_ANTI_FREEZE_SLOW, H64(""), H64("PlayerScript"), H64("_Freeze"), 2, STAT_INSTANCE, (void*)hk_PS_Freeze, (void**)&orig_PS_Freeze);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("SetSpeed"), 4, STAT_INSTANCE, RET_VOID, (void*)hk_PS_SetSpeed, (void**)&orig_PS_SetSpeed);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("get_realRunSpeed"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_PS_get_realRunSpeed, (void**)&orig_PS_get_realRunSpeed);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("HasPerk"), 1, STAT_INSTANCE, RET_BOOL, (void*)hk_PS_HasPerk, (void**)&orig_PS_HasPerk);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("get_stamina"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_PS_get_stamina, (void**)&orig_PS_get_stamina);
        AutoUpdate::HookOrPatchBoolHash(FEAT_AIR_JUMP, H64(""), H64("PlayerScript"), H64("get__groundedByTime"), 0, STAT_INSTANCE, true, (void*)hk_PS_get_grounded, (void**)&orig_PS_get_grounded);
        AutoUpdate::HookHash(H64(""), H64("BombScript"), H64("get_reloadTime"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_Bomb_get_reloadTime, (void**)&orig_Bomb_get_reloadTime);
        AutoUpdate::HookHash(H64(""), H64("ItemActivateByHold"), H64("Update"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Hold_Update, (void**)&orig_Hold_Update);
        AutoUpdate::HookHash(H64(""), H64("TerminalScript"), H64("Update"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Term_Update, (void**)&orig_Term_Update);
        AutoUpdate::HookHash(H64(""), H64("HoldPointScript"), H64("Update"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_HoldPt_Update, (void**)&orig_HoldPt_Update);


        AutoUpdate::HookOrPatchBoolHash(FEAT_WALL_NAMES, H64(""), H64("GameTypeControllerBase"), H64("get_alwaysShowNames"), 0, STAT_STATIC, true, (void*)hk_GT_alwaysShowNames, (void**)&orig_GT_alwaysShowNames);
        AutoUpdate::HookOrPatchBoolHash(FEAT_WALL_NAMES, H64("kube"), H64("Pawn"), H64("ShowUiName"), 0, STAT_INSTANCE, true, (void*)hk_Pawn_ShowUiName, (void**)&orig_Pawn_ShowUiName);
        AutoUpdate::HookOrPatchBoolHash(FEAT_RADAR_ALL, H64(""), H64("GameTypeControllerBase"), H64("get_showMiniMap"), 0, STAT_INSTANCE, true, (void*)hk_GT_showMiniMap, (void**)&orig_GT_showMiniMap);
        AutoUpdate::HookHash(H64("kube"), H64("Pawn"), H64("SetVisible"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_Pawn_SetVisible, (void**)&orig_Pawn_SetVisible);
        AutoUpdate::HookHash(H64(""), H64("DreadspawnScript"), H64("SwitchSmoke"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_Dread_SwitchSmoke, (void**)&orig_Dread_SwitchSmoke);
        AutoUpdate::HookHash(H64(""), H64("TrapVisibility"), H64("Update"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_TrapVis_Update, (void**)&orig_TrapVis_Update);
        AutoUpdate::HookHash(H64(""), H64("PlayerScript"), H64("FogUpdate"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_PS_FogUpdate, (void**)&orig_PS_FogUpdate);
        AutoUpdate::HookHash(H64(""), H64("FPSCamera"), H64("AnimateFOV"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_FPSCam_AnimateFOV, (void**)&orig_FPSCam_AnimateFOV);


        AutoUpdate::HookOrPatchBoolHash(FEAT_PVE_PACIFY, H64(""), H64("BotScript"), H64("FireToTarget"), 1, STAT_INSTANCE, false, (void*)hk_Bot_FireToTarget, (void**)&orig_Bot_FireToTarget);
        AutoUpdate::HookOrPatchBoolHash(FEAT_PVE_PACIFY, H64(""), H64("EnemyScript"), H64("FireToTarget"), 1, STAT_INSTANCE, false, (void*)hk_Enemy_FireToTarget, (void**)&orig_Enemy_FireToTarget);
        AutoUpdate::HookOrPatchVoidHash(FEAT_PVE_PACIFY, H64(""), H64("MonsterScript"), H64("CreateHit"), 0, STAT_INSTANCE, (void*)hk_Monster_CreateHit, (void**)&orig_Monster_CreateHit);
        AutoUpdate::HookHash(H64(""), H64("MonsterScript"), H64("Init"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Monster_Init, (void**)&orig_Monster_Init);
        AutoUpdate::HookHash(H64(""), H64("EnemyScript"), H64("InternalRespawn"), 0, STAT_INSTANCE, RET_VOID, (void*)hk_Enemy_IntRespawn, (void**)&orig_Enemy_IntRespawn);
        AutoUpdate::HookHash(H64(""), H64("Laboratory"), H64("AddSecretResources"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_Lab_AddSecret, (void**)&orig_Lab_AddSecret);


        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_ADS, H64(""), H64("InterstitialsADS"), H64("ShowInter"), 1, STAT_INSTANCE, (void*)hk_Inter_Show, (void**)&orig_Inter_Show);
        AutoUpdate::HookOrPatchBoolHash(FEAT_NO_ADS, H64(""), H64("XADS"), H64("IsTime"), 0, STAT_STATIC, false, (void*)hk_XADS_IsTime, (void**)&orig_XADS_IsTime);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_ADS, H64(""), H64("MaxSdkAndroid"), H64("ShowInterstitial"), 3, STAT_STATIC, (void*)hk_Max_ShowInter, (void**)&orig_Max_ShowInter);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_ADS, H64(""), H64("MaxSdkAndroid"), H64("ShowAppOpenAd"), 3, STAT_STATIC, (void*)hk_Max_ShowAppOpen, (void**)&orig_Max_ShowAppOpen);
        AutoUpdate::HookOrPatchVoidHash(FEAT_NO_ADS, H64(""), H64("MaxSdkAndroid"), H64("ShowBanner"), 1, STAT_STATIC, (void*)hk_Max_ShowBanner, (void**)&orig_Max_ShowBanner);

        orig_AnyAds_OnReward = (decltype(orig_AnyAds_OnReward))AutoUpdate::GetMethodPtrHash(H64(""), H64("AnyAds"), H64("OnAdReceivedRewardEvent"), 2);
        AutoUpdate::HookOrPatchBoolHash(FEAT_INSTANT_REWARDED, H64(""), H64("RewardedADS"), H64("IsReady"), 0, STAT_INSTANCE, true, (void*)hk_Rew_IsReady, (void**)&orig_Rew_IsReady);
        AutoUpdate::HookOrPatchBoolHash(FEAT_INSTANT_REWARDED, H64(""), H64("MaxSdkAndroid"), H64("IsRewardedAdReady"), 1, STAT_STATIC, true, (void*)hk_Max_IsRewReady, (void**)&orig_Max_IsRewReady);
        AutoUpdate::HookHash(H64(""), H64("RewardedADS"), H64("ShowRewarded"), 2, STAT_INSTANCE, RET_VOID, (void*)hk_Rew_ShowRewarded, (void**)&orig_Rew_ShowRewarded);
        AutoUpdate::HookHash(H64(""), H64("GameParamsScript"), H64("GetAdsDelayByKey"), 1, STAT_INSTANCE, RET_FLOAT, (void*)hk_GPS_GetAdsDelay, (void**)&orig_GPS_GetAdsDelay);
        AutoUpdate::HookHash(H64(""), H64("RewardedBoxesDialog"), H64("get__adsDelay"), 0, STAT_INSTANCE, RET_FLOAT, (void*)hk_RewBox_getDelay, (void**)&orig_RewBox_getDelay);

        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("InventoryScript"), H64("IsWeaponAvailable"), 1, STAT_INSTANCE, true, (void*)hk_IS_IsWpnAvail, (void**)&orig_IS_IsWpnAvail);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("InventoryScript"), H64("IsWeaponHasSkin"), 1, STAT_INSTANCE, true, (void*)hk_IS_IsWpnSkin, (void**)&orig_IS_IsWpnSkin);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("InventoryScript"), H64("CanUseSpecificItem"), 2, STAT_INSTANCE, true, (void*)hk_IS_CanUseSpec, (void**)&orig_IS_CanUseSpec);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64("kube.data"), H64("WeaponRang"), H64("needUnlock"), 1, STAT_STATIC, false, (void*)hk_WR_needUnlock, (void**)&orig_WR_needUnlock);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64("kube.data"), H64("WeaponRang"), H64("needCareer"), 1, STAT_STATIC, false, (void*)hk_WR_needCareer, (void**)&orig_WR_needCareer);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64("kube.data"), H64("WeaponRang"), H64("upgradeLocked"), 1, STAT_STATIC, false, (void*)hk_WR_upgLocked, (void**)&orig_WR_upgLocked);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("SkinDescObj"), H64("get_hasItem"), 0, STAT_INSTANCE, true, (void*)hk_Skin_hasItem, (void**)&orig_Skin_hasItem);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("ProfileItemDescObj"), H64("get_hasItem"), 0, STAT_INSTANCE, true, (void*)hk_Prof_hasItem, (void**)&orig_Prof_hasItem);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("AvatarItem"), H64("get_canUse"), 0, STAT_INSTANCE, true, (void*)hk_Ava_canUse, (void**)&orig_Ava_canUse);
        AutoUpdate::HookOrPatchBoolHash(FEAT_UNLOCK_ALL, H64(""), H64("PlayerScript"), H64("IsWeaponSkinValid"), 1, STAT_INSTANCE, true, (void*)hk_PS_IsWpnSkinValid, (void**)&orig_PS_IsWpnSkinValid);

        AutoUpdate::HookHash(H64(""), H64("BattleControllerScript"), H64("get_ShopMoney"), 0, STAT_INSTANCE, RET_ANY, (void*)hk_BCS_get_ShopMoney, (void**)&orig_BCS_get_ShopMoney);
        AutoUpdate::HookHash(H64(""), H64("WeaponShopMenu"), H64("RecalculatePrice"), 1, STAT_INSTANCE, RET_VOID, (void*)hk_WpnShop_RecalcPrice, (void**)&orig_WpnShop_RecalcPrice);
        AutoUpdate::HookOrPatchBoolHash(FEAT_LOCAL_VIP, H64(""), H64("GameParamsScript"), H64("get_isVIP"), 0, STAT_INSTANCE, true, (void*)hk_GPS_get_isVIP, (void**)&orig_GPS_get_isVIP);
    }

    static void ActivateAutoProtect() {
        if (Security::IsTampered()) return;
        s_AntiBan.Set(true);
        s_BarkDogBypass.Set(true);
        g_ToggleState[FEAT_ANTIBAN]        = true;
        g_ToggleState[FEAT_BARKDOG_BYPASS] = true;
        ApplyFeaturePatches(FEAT_ANTIBAN, true);
        ApplyFeaturePatches(FEAT_BARKDOG_BYPASS, true);
        req_StopDetectors.store(true);
        MDBG("AutoProtect: AntiBan + BarkDog ENABLED");
    }
}

static void ReKeyAllSecVars() {
    Kuboom::ReKeySecVars();
}

static void SyncAllPendingPatches() {
    if (Security::IsTampered()) return;
    for (int f = 1; f < MAX_FEAT_NUM; ++f) {
        if (g_ToggleState[f]) ApplyFeaturePatches(f, true);
    }
}

static void RunMainFrameTick() {
    if (Security::IsTampered()) return;
    static int s_SecTick = 0;
    if (++s_SecTick >= 30) {
        s_SecTick = 0;
        ReKeyAllSecVars();
    }
    Kuboom::OnMainThreadTick();
}

static void (*orig_OH_Update)(void*, const void*) = nullptr;
static void hk_OH_Update(void* self, const void* m) {
    orig_OH_Update(self, m);
    RunMainFrameTick();
}

static std::atomic<bool> g_AutoProtectScheduled(false);

static void* AutoProtectThread(void*) {
    MDBG("AutoProtect: sleeping %ds before enabling...", Kuboom::kAutoProtectDelaySec);
    sleep(Kuboom::kAutoProtectDelaySec);
    if (!Security::IsTampered() && g_Ready) {
        Kuboom::ActivateAutoProtect();
    }
    return nullptr;
}

static void ScheduleAutoProtect() {
    if (g_AutoProtectScheduled.exchange(true)) return;
    pthread_t pt;
    if (pthread_create(&pt, nullptr, AutoProtectThread, nullptr) == 0) {
        pthread_detach(pt);
    }
}

static void ResolveAndInstallAll() {
    AutoUpdate::RefreshBase();
    AutoUpdate::BuildClassHashCache();
    AutoUpdate::InitObjectFinder();

    g_HooksOk = g_HooksTotal = g_PatchOk = g_PatchTotal = 0;
    g_ErrClass = g_ErrMethod = g_ErrAddr = g_ErrHook = 0;

    Kuboom::ResolveAndInstall();           MDBG("R: Kuboom");


    AutoUpdate::HookHash(H64(""), H64("ObjectsHolderScript"), H64("Update"), 0,
                         STAT_INSTANCE, RET_VOID, (void*)hk_OH_Update, (void**)&orig_OH_Update);

    g_ToggleState[Kuboom::FEAT_ANTIBAN]        = true;
    g_ToggleState[Kuboom::FEAT_BARKDOG_BYPASS] = true;
    g_ToggleState[Kuboom::FEAT_ANTIKICK]       = true;
    g_ToggleState[Kuboom::FEAT_LAB_SAFE_LIMIT] = true;
    Kuboom::req_StopDetectors.store(true);

    SyncAllPendingPatches();

    AutoUpdate::ClearClassHashCache();

    LOGI(OBFUSCATE("AutoUpdate: Hooks %d/%d | Patches %d/%d | Err C:%d M:%d A:%d H:%d"),
         g_HooksOk, g_HooksTotal, g_PatchOk, g_PatchTotal,
         g_ErrClass, g_ErrMethod, g_ErrAddr, g_ErrHook);
}
void hack_thread() {
    MDBG("1: thread start");
    while (!isLibraryLoaded(targetLibName)) usleep(20000);
    MDBG("2: libil2cpp loaded");

#if defined(__aarch64__)
    int tries = 0;
    while (!AutoUpdate::ResolveExportsAndHookInit()) {
        if (++tries >= 80) {
            MDBG("FAIL: ResolveExportsAndHookInit timeout");
            return;
        }
        usleep(100000);
    }
    MDBG("3: exports ok (tries=%d)", tries);

    int waitedMs = 0;
    while (!g_Il2CppInitDone && waitedMs < 10000) {
        usleep(100000);
        waitedMs += 100;
    }
    MDBG("4: initDone=%d waited=%dms", (int)g_Il2CppInitDone, waitedMs);
    sleep(g_Il2CppInitDone ? 2 : 3);

    int attachTries = 0;
    while (!AutoUpdate::AttachThreadSafe()) {
        if (++attachTries >= 40) {
            MDBG("FAIL: AttachThreadSafe timeout");
            return;
        }
        usleep(250000);
    }
    MDBG("5: attached (tries=%d)", attachTries);

    int waitCls = 0;
    while (true) {
        AutoUpdate::BuildClassHashCache();
        if (AutoUpdate::GetClassHash(H64("UnityEngine"), H64("Object"))) break;
        if (++waitCls >= 40) {
            MDBG("WARN: UnityEngine.Object not found");
            break;
        }
        usleep(250000);
    }

    MDBG("6: entering ResolveAndInstallAll");
    ResolveAndInstallAll();
    g_Ready = true;
    MDBG("7: DONE hooks=%d/%d patch=%d/%d", g_HooksOk, g_HooksTotal, g_PatchOk, g_PatchTotal);

    if ((g_HooksOk + g_PatchOk) < (g_HooksTotal + g_PatchTotal)) {
        sleep(3);
        ResolveAndInstallAll();
        MDBG("8: RETRY hooks=%d/%d patch=%d/%d", g_HooksOk, g_HooksTotal, g_PatchOk, g_PatchTotal);
    }

    ScheduleAutoProtect();

    LOGI(OBFUSCATE("Done"));

    while (true) {
        if (g_RetryReq) {
            g_RetryReq = false;
            if (!Security::IsTampered()) {
                AutoUpdate::AttachThreadSafe();
                ResolveAndInstallAll();
                MDBG("RETRY manual hooks=%d/%d patch=%d/%d", g_HooksOk, g_HooksTotal, g_PatchOk, g_PatchTotal);
            }
        }
        usleep(300000);
    }
#endif
}

static void* hack_thread_entry(void*) {
    hack_thread();
    return nullptr;
}

static const struct { int menu; int ref; } kMenuRefMap[] = {
        {64, 5},
        {65, 6},
        {66, 7},
        {67, 8},
        {68, 9},
        {69, 10},
        {70, 11},
        {71, 12},
        {72, 13},
        {73, 14},
        {74, 15},
        {75, 16},
        {76, 17},
        {77, 18},
        {78, 19},
        {79, 20},
        {80, 21},
        {81, 3},
        {82, 4},
        {84, 33},
        {85, 61},
        {86, 34},
        {87, 62},
        {88, 35},
        {89, 63},
        {90, 64},
        {91, 65},
        {92, 68},
        {93, 66},
        {94, 67},
        {95, 69},
        {96, 70},
        {97, 36},
        {98, 37},
        {99, 38},
        {100, 39},
        {101, 40},
        {102, 41},
        {104, 47},
        {105, 48},
        {106, 49},
        {107, 28},
        {108, 45},
        {109, 46},
        {111, 26},
        {112, 27},
        {113, 30},
        {114, 31},
        {115, 32},
        {117, 22},
        {118, 23},
        {119, 24},
        {120, 25},
        {121, 29},
        {122, 42},
        {123, 43},
        {124, 44},
        {126, 50},
        {127, 53},
        {128, 51},
        {129, 52},
        {130, 54},
        {131, 55},
        {132, 56},
        {133, 57},
        {134, 58},
        {135, 59},
        {136, 60},
};

int mapFeature(int feature) {
    switch (feature) {
        case 0: return Kuboom::FEAT_GODMODE;
        case 1: return Kuboom::FEAT_INF_AMMO;
        case 2: return Kuboom::FEAT_NO_RECOIL;
        case 3: return Kuboom::FEAT_NO_SPREAD;
        case 4: return Kuboom::FEAT_FAST_RELOAD;
        case 5: return Kuboom::FEAT_NO_FALL;
        case 6: return Kuboom::FEAT_JUMP_MULT;
        case 7: return Kuboom::FEAT_SPEED_MULT;
        case 8: return Kuboom::FEAT_DAMAGE_MULT;
        case 11: return Kuboom::FEAT_AIMBOT;
        case 12: return Kuboom::FEAT_AUTOFIRE;
        case 16: return Kuboom::FEAT_AIR_JUMP;
        case 22: return Kuboom::FEAT_ANTIBAN;
        case 23: return Kuboom::FEAT_UNLOCK_ALL;
        case 26: return Kuboom::FEAT_AUTOFIRE;
        case 29: return Kuboom::FEAT_ESP_DISTANCE;
        case 32: return Kuboom::FEAT_JUMP_MULT;
        case 35: return Kuboom::FEAT_ESP_LINE;
        case 36: return Kuboom::FEAT_ESP_BOX;
        case 37: return Kuboom::FEAT_SILENT_AIM;
        case 38: return Kuboom::FEAT_SILENT_AIM;
        case 39: return Kuboom::FEAT_WALLBANG;
        case 40: return Kuboom::FEAT_AIM_FOV;
        case 41: return Kuboom::FEAT_SILENT_FOV;
        case 42: return Kuboom::FEAT_ESP_NAME;
        case 43: return Kuboom::FEAT_ESP_HEALTH;
        case 45: return Kuboom::FEAT_ESP_SKELETON;
        case 46: return Kuboom::FEAT_ESP_DISTANCE;
        case 47: return Kuboom::FEAT_RADAR_ALL;
        case 50: return Kuboom::FEAT_NO_FOG;
        case 54: return Kuboom::FEAT_ESP_LINE_POS;
        case 61: return Kuboom::FEAT_FOV_VAL;
        default: break;
    }
    for (const auto &entry : kMenuRefMap) {
        if (entry.menu == feature) return entry.ref;
    }
    return 0;
}

static std::atomic<bool> gStarted(false);

void start(JavaVM *vm) {
    (void)vm;
    if (gStarted.exchange(true)) return;
    Security::StartWatchdog();
    pthread_t pt;
    if (pthread_create(&pt, nullptr, hack_thread_entry, nullptr) == 0) {
        pthread_detach(pt);
    }
}

void applyFeatureChange(int feature, bool enabled, int value, const std::string &text) {
    if (Security::IsTampered()) return;
    if (feature <= 0 || feature >= MAX_FEAT_NUM) return;
    if (feature == Kuboom::FEAT_ANTIBAN || feature == Kuboom::FEAT_BARKDOG_BYPASS) return;

    g_ToggleState[feature] = enabled;
    if (feature == Kuboom::FEAT_RETRY) {
        g_RetryReq = true;
        return;
    }
    Kuboom::HandleChange(feature, value, enabled, text);
    if (g_Ready && isLibraryLoaded(targetLibName)) {
        ApplyFeaturePatches(feature, enabled);
    }
}

bool getFeatureBool(int feature) {
    if (feature <= 0 || feature >= MAX_FEAT_NUM) return false;
    return g_ToggleState[feature];
}

std::vector<std::string> getEspData() {
    std::lock_guard<std::mutex> lock(Kuboom::g_EspMutex);
    return Kuboom::g_EspLines;
}

bool isReady() {
    return g_Ready;
}

}
}
