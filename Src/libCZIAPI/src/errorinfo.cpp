// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#include "errorinfo.h"
#include "parameterhelpers.h"

#include <algorithm>
#include <cstring>
#include <new>
#include <libCZI_exceptions.h>

namespace
{
    // Records are plain data allocated with the same allocator as other libCZI_Free outputs.
    // Placement new starts the record's lifetime in that storage.
    template<typename Record>
    Record* AllocateRecord(const Record& record) noexcept
    {
        void* storage = ParameterHelpers::AllocateMemory(sizeof(Record));
        return storage != nullptr ? new (storage) Record(record) : nullptr;
    }

    CziParseExceptionReason ConvertParseReason(libCZI::LibCZICZIParseException::ErrorCode code) noexcept
    {
        // Keep the interop values independent of the C++ enum's numbering.
        using Code = libCZI::LibCZICZIParseException::ErrorCode;
        switch (code)
        {
        case Code::NotEnoughData: return CziParseExceptionReason::NotEnoughData;
        case Code::CorruptedData: return CziParseExceptionReason::CorruptedData;
        case Code::NonConformingSubBlockDimensionEntry: return CziParseExceptionReason::NonConformingSubBlockDimensionEntry;
        case Code::SubBlockDirectoryToSubBlockHeaderMismatch: return CziParseExceptionReason::SubBlockDirectoryToSubBlockHeaderMismatch;
        case Code::InternalError: return CziParseExceptionReason::InternalError;
        }

        return CziParseExceptionReason::Unknown;
    }

    ExceptionInfoInterop* CreateExceptionInfo(const std::exception& exception) noexcept
    {
        // Try the specific exception types before the LibCZIException base class.
        // Each typed record starts with its header, so the returned pointer is also
        // the allocation address that the caller passes to libCZI_Free.
        if (const auto* io = dynamic_cast<const libCZI::LibCZIIOException*>(&exception))
        {
            auto* record = AllocateRecord(IoExceptionInfoInterop{
                {ExceptionInfoKind::Io, sizeof(IoExceptionInfoInterop)}, io->GetOffset(), io->GetSize()});
            return record != nullptr ? &record->header : nullptr;
        }

        if (const auto* parse = dynamic_cast<const libCZI::LibCZICZIParseException*>(&exception))
        {
            auto* record = AllocateRecord(CziParseExceptionInfoInterop{
                {ExceptionInfoKind::CziParse, sizeof(CziParseExceptionInfoInterop)}, ConvertParseReason(parse->GetErrorCode())});
            return record != nullptr ? &record->header : nullptr;
        }

        if (dynamic_cast<const libCZI::LibCZISegmentNotPresent*>(&exception))
        {
            return AllocateRecord(ExceptionInfoInterop{ExceptionInfoKind::SegmentNotPresent, sizeof(ExceptionInfoInterop)});
        }

        if (dynamic_cast<const libCZI::LibCZIException*>(&exception))
        {
            return AllocateRecord(ExceptionInfoInterop{ExceptionInfoKind::LibCZI, sizeof(ExceptionInfoInterop)});
        }

        return nullptr;
    }
}

void ErrorInfo::Reset(ErrorInfoInterop* info) noexcept
{
    if (info == nullptr)
    {
        return;
    }

    info->message_length = 0;
    if (info->message_buffer != nullptr && info->message_capacity != 0)
    {
        info->message_buffer[0] = '\0';
    }

    if (info->allocated_message != nullptr)
    {
        *info->allocated_message = nullptr;
    }

    if (info->exception_info != nullptr)
    {
        *info->exception_info = nullptr;
    }
}

void ErrorInfo::ReportException(ErrorInfoInterop* info, const std::exception& exception) noexcept
{
    if (info == nullptr)
    {
        return;
    }

    const char* message = exception.what();
    const std::size_t length = std::strlen(message);
    info->message_length = length;

    // A null buffer has no usable capacity even if the caller supplied a nonzero size.
    const std::size_t capacity = info->message_buffer != nullptr ? info->message_capacity : 0;
    if (capacity != 0)
    {
        const auto copied = (std::min)(length, capacity - 1);
        std::memcpy(info->message_buffer, message, copied);
        info->message_buffer[copied] = '\0';
    }

    if (info->allocated_message != nullptr && length != 0 && length >= capacity)
    {
        // A message needs one byte beyond its length for the terminator.
        // The caller buffer and full length are already available if allocation fails.
        auto* copy = static_cast<char*>(ParameterHelpers::AllocateMemory(length + 1));
        if (copy != nullptr)
        {
            std::memcpy(copy, message, length + 1);
            *info->allocated_message = copy;
        }
    }

    // A caller can request a record independently of either message destination.
    if (info->exception_info != nullptr)
    {
        *info->exception_info = CreateExceptionInfo(exception);
    }
}
