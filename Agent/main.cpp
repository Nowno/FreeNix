#include <iostream>
#include <filesystem>
#include "Loader/Loader.hpp"
#include "ETW/ETW.hpp"

namespace fs = std::filesystem;
int main()
{
    wchar_t exe_path[MAX_PATH]{};
    if (const auto len = GetModuleFileNameW(nullptr, exe_path, MAX_PATH); !len || len == MAX_PATH)
    {
        printf("Failed to get exe path\n");
        return 1;
    }

    fs::path hook_path = fs::path(exe_path).parent_path() / "Freenix.Hook.dll";
    if (!fs::exists(hook_path))
    {
        printf("Failed to find hook dll\n");
        return 1;
    }

    auto& inst = ETW::GetInstance();
    const ETW::ETWCallbacks callbacks =
    {
        .OnImageLoad = [](void* ctx, const ImageLoadInfo& info)
        {
            if (info.file_name.ends_with(L"discord_media_core.dll"))
                Loader::Inject(info.process_id, static_cast<const fs::path*>(ctx)->wstring());
        },
        .image_load_ctx = &hook_path,
    };

    inst.Start(callbacks);
    Sleep(INFINITE);
    return 0;
}
