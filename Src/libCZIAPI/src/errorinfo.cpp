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

    StringParseExceptionReason ConvertReason(libCZI::LibCZIStringParseException::ErrorType code) noexcept
    {
        using Code = libCZI::LibCZIStringParseException::ErrorType;
        switch (code)
        {
        case Code::InvalidSyntax: return StringParseExceptionReason::InvalidSyntax;
        case Code::DuplicateDimension: return StringParseExceptionReason::DuplicateDimension;
        case Code::FromGreaterThanTo: return StringParseExceptionReason::FromGreaterThanTo;
        case Code::Unspecified: return StringParseExceptionReason::Unspecified;
        }

        return StringParseExceptionReason::Unknown;
    }

    AccessorExceptionReason ConvertReason(libCZI::LibCZIAccessorException::ErrorType code) noexcept
    {
        using Code = libCZI::LibCZIAccessorException::ErrorType;
        switch (code)
        {
        case Code::CouldntDeterminePixelType: return AccessorExceptionReason::CouldntDeterminePixelType;
        case Code::InternalInconsistency: return AccessorExceptionReason::InternalInconsistency;
        case Code::Unspecified: return AccessorExceptionReason::Unspecified;
        }

        return AccessorExceptionReason::Unknown;
    }

    WriteExceptionReason ConvertReason(libCZI::LibCZIWriteException::ErrorType code) noexcept
    {
        using Code = libCZI::LibCZIWriteException::ErrorType;
        switch (code)
        {
        case Code::AddCoordinateContainsUnexpectedDimension: return WriteExceptionReason::AddCoordinateContainsUnexpectedDimension;
        case Code::AddCoordinateAlreadyExisting: return WriteExceptionReason::AddCoordinateAlreadyExisting;
        case Code::AddAttachmentAlreadyExisting: return WriteExceptionReason::AddAttachmentAlreadyExisting;
        case Code::NotEnoughDataWritten: return WriteExceptionReason::NotEnoughDataWritten;
        case Code::GetDataCallError: return WriteExceptionReason::GetDataCallError;
        case Code::SubBlockCoordinateOutOfBounds: return WriteExceptionReason::SubBlockCoordinateOutOfBounds;
        case Code::SubBlockCoordinateInsufficient: return WriteExceptionReason::SubBlockCoordinateInsufficient;
        }

        return WriteExceptionReason::Unknown;
    }

    ReaderWriteExceptionReason ConvertReason(libCZI::LibCZIReaderWriteException::ErrorType code) noexcept
    {
        using Code = libCZI::LibCZIReaderWriteException::ErrorType;
        switch (code)
        {
        case Code::InvalidSubBlkId: return ReaderWriteExceptionReason::InvalidSubBlkId;
        case Code::InvalidAttachmentId: return ReaderWriteExceptionReason::InvalidAttachmentId;
        case Code::AddCoordinateAlreadyExisting: return ReaderWriteExceptionReason::AddCoordinateAlreadyExisting;
        case Code::AddAttachmentAlreadyExisting: return ReaderWriteExceptionReason::AddAttachmentAlreadyExisting;
        }

        return ReaderWriteExceptionReason::Unknown;
    }

    MetadataBuilderExceptionReason ConvertReason(libCZI::LibCZIMetadataBuilderException::ErrorType code) noexcept
    {
        using Code = libCZI::LibCZIMetadataBuilderException::ErrorType;
        switch (code)
        {
        case Code::InvalidPath: return MetadataBuilderExceptionReason::InvalidPath;
        case Code::CannotSetValueToNode: return MetadataBuilderExceptionReason::CannotSetValueToNode;
        }

        return MetadataBuilderExceptionReason::Unknown;
    }

    MetadataExceptionReason ConvertReason(libCZI::LibCZIMetadataException::ErrorType code) noexcept
    {
        using Code = libCZI::LibCZIMetadataException::ErrorType;
        switch (code)
        {
        case Code::InvalidPath: return MetadataExceptionReason::InvalidPath;
        }

        return MetadataExceptionReason::Unknown;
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

        if (const auto* typed = dynamic_cast<const libCZI::LibCZIStringParseException*>(&exception))
        {
            auto* record = AllocateRecord(StringParseExceptionInfoInterop{
                {ExceptionInfoKind::StringParse, sizeof(StringParseExceptionInfoInterop)}, ConvertReason(typed->GetErrorType()), typed->GetNumberOfCharsParsedOk()});
            return record != nullptr ? &record->header : nullptr;
        }

        if (const auto* typed = dynamic_cast<const libCZI::LibCZIAccessorException*>(&exception))
        {
            auto* record = AllocateRecord(AccessorExceptionInfoInterop{
                {ExceptionInfoKind::Accessor, sizeof(AccessorExceptionInfoInterop)}, ConvertReason(typed->GetErrorType())});
            return record != nullptr ? &record->header : nullptr;
        }

        if (const auto* typed = dynamic_cast<const libCZI::LibCZIWriteException*>(&exception))
        {
            auto* record = AllocateRecord(WriteExceptionInfoInterop{
                {ExceptionInfoKind::Write, sizeof(WriteExceptionInfoInterop)}, ConvertReason(typed->GetErrorType())});
            return record != nullptr ? &record->header : nullptr;
        }

        if (const auto* typed = dynamic_cast<const libCZI::LibCZIReaderWriteException*>(&exception))
        {
            auto* record = AllocateRecord(ReaderWriteExceptionInfoInterop{
                {ExceptionInfoKind::ReaderWrite, sizeof(ReaderWriteExceptionInfoInterop)}, ConvertReason(typed->GetErrorType())});
            return record != nullptr ? &record->header : nullptr;
        }

        if (const auto* typed = dynamic_cast<const libCZI::LibCZIMetadataBuilderException*>(&exception))
        {
            auto* record = AllocateRecord(MetadataBuilderExceptionInfoInterop{
                {ExceptionInfoKind::MetadataBuilder, sizeof(MetadataBuilderExceptionInfoInterop)}, ConvertReason(typed->GetErrorType())});
            return record != nullptr ? &record->header : nullptr;
        }

        if (const auto* typed = dynamic_cast<const libCZI::LibCZIMetadataException*>(&exception))
        {
            auto* record = AllocateRecord(MetadataExceptionInfoInterop{
                {ExceptionInfoKind::Metadata, sizeof(MetadataExceptionInfoInterop)}, ConvertReason(typed->GetErrorType())});
            return record != nullptr ? &record->header : nullptr;
        }

        if (dynamic_cast<const libCZI::LibCZIInvalidPlaneCoordinateException*>(&exception))
        {
            return AllocateRecord(ExceptionInfoInterop{ExceptionInfoKind::InvalidPlaneCoordinate, sizeof(ExceptionInfoInterop)});
        }

        if (dynamic_cast<const libCZI::LibCZIXmlParseException*>(&exception))
        {
            return AllocateRecord(ExceptionInfoInterop{ExceptionInfoKind::XmlParse, sizeof(ExceptionInfoInterop)});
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

LibCZIApiErrorCode ErrorInfo::TranslateCurrentException(ErrorInfoInterop* info) noexcept
{
    if (info != nullptr)
    {
        try
        {
            throw;
        }
        catch (const std::exception& exception)
        {
            ReportException(info, exception);
        }
        catch (...)
        {
            // The active exception does not expose a std::exception diagnostic.
        }
    }

    return LibCZIApi_ErrorCode_UnspecifiedError;
}
