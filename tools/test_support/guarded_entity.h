#pragma once

#include <Windows.h>
#include <cstdlib>

// Real memory boundary for x86 entity reads. The following page stays reserved
// and inaccessible, even when the last byte of the committed page is readable.
struct GuardedEntity {
    unsigned char* data;
    int end;

    GuardedEntity() {
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        end = static_cast<int>(info.dwPageSize);
        data = static_cast<unsigned char*>(VirtualAlloc(nullptr, 2 * end, MEM_RESERVE, PAGE_NOACCESS));
        if (!data || !VirtualAlloc(data, end, MEM_COMMIT, PAGE_READWRITE)) std::abort();
    }

    ~GuardedEntity() { VirtualFree(data, 0, MEM_RELEASE); }
    GuardedEntity(const GuardedEntity&) = delete;
    GuardedEntity& operator=(const GuardedEntity&) = delete;
};
