//
// Created by Nono on 11/12/2026.
//
#include "ETW.hpp"

#include <thread>
#include <evntcons.h>
#include <evntrace.h>

ETW::ETW()
{
    etw_props = MakeEtwProperties(etw_size);
}

void ETW::EtwCallback(PEVENT_RECORD record)
{
    const auto* self = static_cast<ETW*>(record->UserContext);

    if (!self)
        return;

    auto& ctx = *self;

    const auto opcode = record->EventHeader.EventDescriptor.Opcode;
    const auto& guid = record->EventHeader.ProviderId;

    const auto data = static_cast<uint8_t*>(record->UserData);
    const size_t data_len = record->UserDataLength;

    if (!data || record->EventHeader.Flags & EVENT_HEADER_FLAG_32_BIT_HEADER)
        return;

    if (ctx.callbacks.OnImageLoad && IsEqualGUID(guid, PE_IMAGE_GUID) && opcode == 10)
    {
        const auto info = ImageLoadInfo::FromRaw(*reinterpret_cast<const ImageLoadEvent64*>(data), data_len);
        ctx.callbacks.OnImageLoad(ctx.callbacks.image_load_ctx, info);
    }
}

std::unique_ptr<std::byte[]> ETW::MakeEtwProperties(ULONG& size_out)
{
    size_out = sizeof(EVENT_TRACE_PROPERTIES) + sizeof(FREENIX_ETW_NAME) + 256;
    auto buf = std::make_unique<std::byte[]>(size_out);
    std::memset(buf.get(), 0, size_out);
    auto* p = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.get());

    p->Wnode.BufferSize    = size_out;
    p->Wnode.Flags         = WNODE_FLAG_TRACED_GUID;
    p->Wnode.ClientContext = 1;

    // Make sure to dsiable per-CPU buffering
    p->LogFileMode         = EVENT_TRACE_REAL_TIME_MODE
                           | EVENT_TRACE_NO_PER_PROCESSOR_BUFFERING
                           | EVENT_TRACE_SYSTEM_LOGGER_MODE;
    p->LoggerNameOffset    = sizeof(EVENT_TRACE_PROPERTIES);
    p->EnableFlags         = 0;

    p->BufferSize          = 4;
    p->MinimumBuffers      = 2;
    p->MaximumBuffers      = 16;
    
    p->FlushTimer          = 0;

    return buf;
}

bool ETW::Start(const ETWCallbacks& cb)
{
    if (etw_running.exchange(true))
        return true;

    DBG("[FREENIX][ETW] Starting...\n");

    StopExisting();

    auto* p = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(etw_props.get());
    this->callbacks = cb;

    p->EnableFlags = 0;
    p->EnableFlags |= this->callbacks.OnImageLoad ? EVENT_TRACE_FLAG_IMAGE_LOAD : 0;

    if (const auto result = StartTraceW(&session_handle, FREENIX_ETW_NAME, p); result != ERROR_SUCCESS)
    {
        etw_running.store(false);
        DBG("[FREENIX][ETW] Failed to start session code %d\n", result);
        return false;
    }

    EVENT_TRACE_LOGFILEW log{};
    log.LoggerName          = const_cast<LPWSTR>(FREENIX_ETW_NAME);
    log.ProcessTraceMode    = PROCESS_TRACE_MODE_EVENT_RECORD | PROCESS_TRACE_MODE_REAL_TIME;
    log.EventRecordCallback = EtwCallback;
    log.Context             = this;

    trace_handle = OpenTraceW(&log);
    if (trace_handle == INVALID_PROCESSTRACE_HANDLE)
    {
        ControlTraceW(session_handle, FREENIX_ETW_NAME, p, EVENT_TRACE_CONTROL_STOP);
        etw_running.store(false);
        return false;
    }

    etw_consumer_thread = std::jthread(&ETW::ConsumerLoop, this);
    DBG("[FREENIX][ETW] Monitoring started successfully\n");
    return true;
}

void ETW::Stop()
{
    if (!etw_running.exchange(false))
        return;

    DBG("[FREENIX][ETW] Stopping ETW monitoring...\n");

    if (etw_props && session_handle)
        ControlTraceW(session_handle, FREENIX_ETW_NAME, reinterpret_cast<PEVENT_TRACE_PROPERTIES>(etw_props.get()), EVENT_TRACE_CONTROL_STOP);

    if (trace_handle != INVALID_PROCESSTRACE_HANDLE)
    {
        CloseTrace(trace_handle);
        trace_handle = INVALID_PROCESSTRACE_HANDLE;
    }

    if (etw_consumer_thread.joinable())
        etw_consumer_thread.join();

    session_handle = 0;
    DBG("[FREENIX][ETW] Monitoring stopped\n");
}

void ETW::ConsumerLoop()
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
    ProcessTrace(&trace_handle, 1, nullptr, nullptr);
}

void ETW::StopExisting()
{
    static constexpr auto BUFFER_SIZE = sizeof(EVENT_TRACE_PROPERTIES) + sizeof(FREENIX_ETW_NAME) + 256;
    const auto buf = std::make_unique<std::byte[]>(BUFFER_SIZE);

    for (uint16_t attempt = 0; attempt < 5; attempt++)
    {
        std::memset(buf.get(), 0, BUFFER_SIZE);
        auto* p = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.get());

        p->Wnode.BufferSize = BUFFER_SIZE;
        p->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);

        auto* name_dst = reinterpret_cast<WCHAR*>(reinterpret_cast<std::byte*>(p) + p->LoggerNameOffset);
        wcscpy_s(name_dst, (BUFFER_SIZE - p->LoggerNameOffset) / sizeof(WCHAR), FREENIX_ETW_NAME);

        const auto r = ControlTraceW(0, FREENIX_ETW_NAME, p, EVENT_TRACE_CONTROL_STOP);
        if (r == ERROR_SUCCESS || r == ERROR_WMI_INSTANCE_NOT_FOUND)
            break;
    }

    // Sleeps to deal with etw being asychronous, giev windows time to shut it down.
    Sleep(300);
}
