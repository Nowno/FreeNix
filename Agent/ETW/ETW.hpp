//
// Created by Nono on 11/12/2026.
//

#ifndef FREENIX_ETW_HPP
#define FREENIX_ETW_HPP

#include <atomic>
#include <memory>
#include <Windows.h>
#include <evntrace.h>
#include <thread>

#include "EventData.hpp"
class ETW
{
    public:
    struct ETWCallbacks
    {
        void (*OnImageLoad)(void* ctx, const ImageLoadInfo&) = nullptr;
        void* image_load_ctx = nullptr;
    };

    static ETW& GetInstance()
    {
        static ETW instance;
        return instance;
    }
    ETW(const ETW&) = delete;
    ETW& operator=(const ETW&) = delete;

    bool Start(const ETWCallbacks& cb);
    void Stop();

    private:
    ETW();

    static void WINAPI EtwCallback(PEVENT_RECORD record);

    static void StopExisting();
    static std::unique_ptr<std::byte[]> MakeEtwProperties(ULONG& size_out);
    void ConsumerLoop();

    static constexpr WCHAR FREENIX_ETW_NAME[] = L"FreeNixAgent";
    TRACEHANDLE session_handle = 0;
    TRACEHANDLE trace_handle = INVALID_PROCESSTRACE_HANDLE;
    std::unique_ptr<std::byte[]> etw_props;

    ULONG etw_size = 0;
    std::atomic<bool> etw_running{ false };
    std::jthread etw_consumer_thread;
    ETWCallbacks callbacks;
};



#endif //FREENIX_ETW_HPP
