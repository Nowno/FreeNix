//
// Created by Nono on 11/12/2026.
//

#ifndef FREENIX_EVENTDATA_HPP
#define FREENIX_EVENTDATA_HPP

inline void DbgPrintf(const char* fmt, ...)
{
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    _vsnprintf_s(buf, _countof(buf), _TRUNCATE, fmt, args);
    va_end(args);
    OutputDebugStringA(buf);
}

#define DBG(...) DbgPrintf(__VA_ARGS__)


#include <numbers>
#include <string>


//https://learn.microsoft.com/en-us/windows/win32/etw/image-load
// MOF class: Image_Load  (Image, EventVersion 3)
// GUID: {2cb15d1d-5fc1-11d2-abe1-00a0c911f518}
// EventType: 10=Load, 2=Unload, 3=DCStart, 4=DCEnd
// Layout: fixed fields, then FileName (wchar_t, NUL-terminated).constexpr GUID PE_IMAGE_GUID  = { 0x2cb15d1d, 0x5fc1, 0x11d2, { 0xab,0xe1,0x00,0xa0,0xc9,0x11,0xf5,0x18 } };

// ttps://learn.microsoft.com/en-us/windows/win32/etw/nt-kernel-logger-constants
constexpr GUID PE_IMAGE_GUID  = { 0x2cb15d1d, 0x5fc1, 0x11d2, { 0xab,0xe1,0x00,0xa0,0xc9,0x11,0xf5,0x18 } };

// Image_Load — GUID {2cb15d1d-5fc1-11d2-abe1-00a0c911f518}
constexpr uint8_t OPCODE_IMAGE_LOAD    = 10;
constexpr uint8_t OPCODE_IMAGE_UNLOAD  = 2;
constexpr uint8_t OPCODE_IMAGE_DCSTART = 3;
constexpr uint8_t OPCODE_IMAGE_DCEND   = 4;



#pragma pack(push, 1)
struct ImageLoadEvent64
{
    uint64_t image_base;
    uint64_t image_size;
    uint32_t process_id;
    uint32_t image_checksum;
    uint32_t timestamp;
    uint32_t reserved0;
    uint64_t default_base;
    uint32_t reserved1;
    uint32_t reserved2;
    uint32_t reserved3;
    uint32_t reserved4;
    wchar_t file_name[1];
};
#pragma pack(pop)

struct ImageLoadInfo
{
    uint32_t process_id;
    uint64_t image_base;
    uint64_t image_size;
    uint32_t image_checksum;
    uint32_t timestamp;
    uint64_t default_base;
    std::wstring file_name;
    bool is_32bit;

    static ImageLoadInfo FromRaw(const ImageLoadEvent64& d, size_t data_len)
    {
        static constexpr auto NAME_OFFSET = offsetof(ImageLoadEvent64, file_name);

        const auto name_size = (data_len - NAME_OFFSET) / sizeof(wchar_t);
        const std::wstring name(d.file_name, name_size - 1);

        return { d.process_id, d.image_base, d.image_size, d.image_checksum, d.timestamp, d.default_base, name, false};
    }
};


#endif //FREENIX_EVENTDATA_HPP
