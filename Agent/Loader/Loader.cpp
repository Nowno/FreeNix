//
// Created by Nono on 11/12/2026.
//

#include "Loader.hpp"

#include <iostream>
#include <Windows.h>
#include <string>

bool Loader::Inject(uint32_t pid, std::wstring_view dll_path)
{
    void* process_handle = nullptr;
    void* path_address   = nullptr;

    auto Cleanup = [&](bool status, std::string_view log = "") -> bool
    {
        if (process_handle && path_address)  VirtualFreeEx(process_handle, path_address, 0, MEM_RELEASE);
        if (process_handle)                  CloseHandle(process_handle);
        if (!log.empty())                    printf("%s\n", log.data());

        return status;
    };

    process_handle = OpenProcess(PROCESS_ACCESS_MASK, FALSE, pid);

    if (!process_handle)
        return Cleanup(false, "Failed to obtain process handle");

    const auto alloc_size = (dll_path.size() + 1) * sizeof(wchar_t);
    path_address = VirtualAllocEx(process_handle, nullptr, alloc_size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

    if (!path_address)
        return Cleanup(false, "Failed to allocate memory in the target process.");

    if (size_t bytes_written; !WriteProcessMemory(process_handle, path_address, dll_path.data(), alloc_size, &bytes_written) || bytes_written != alloc_size)
        return Cleanup(false, "Failed to write in the process memory.");

    void* load_library_w = GetProcAddress(GetModuleHandleW(L"KernelBase.dll"), "LoadLibraryW");
    void* thread_handle  = CreateRemoteThread(process_handle, nullptr, 0, static_cast<LPTHREAD_START_ROUTINE>(load_library_w), path_address, 0, nullptr);

    if (!thread_handle)
        return Cleanup(false, "Failed to create remote thread.");

    if (WaitForSingleObject(thread_handle, 10000) != WAIT_OBJECT_0)
        return Cleanup(false, "Remote thread timed out");

    CloseHandle(thread_handle);

    return Cleanup(true);
}
