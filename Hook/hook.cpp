#include "MinHook/MinHook.h"
#include <windows.h>
#include <thread>

using SendTo = int32_t(__stdcall*)(SOCKET socket, const char* data, int32_t len, int32_t flags,const sockaddr* dest, int32_t dest_len);
static SendTo og_SendTo = nullptr;

constexpr char P1 = 0x00, P2 = 0x01;

int32_t __stdcall hk_SendTo(SOCKET socket, const char* data, int32_t len, int32_t flags, const sockaddr* dest, int32_t dest_len)
{
    if (len == 74 && std::memcmp(data, "\x00\x01\x00\x46", 4) == 0)
    {
        og_SendTo(socket, &P1, 1, flags, dest, dest_len);
        og_SendTo(socket, &P2, 1, flags, dest, dest_len);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    
    return og_SendTo(socket, data, len, flags, dest, dest_len);
}


void InstallHook()
{
    if (MH_Initialize() != MH_OK)
        return;

    const auto hook_address = GetProcAddress(GetModuleHandleW(L"ws2_32.dll"), "sendto");

    if (MH_CreateHook(hook_address, &hk_SendTo, reinterpret_cast<void**>(&og_SendTo)) == MH_OK)
        MH_EnableHook(hook_address);
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;

    DisableThreadLibraryCalls(module);
    std::thread(InstallHook).detach();

    return TRUE;
}
