// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>

/// Identifies the libCZI exception represented by an exception information record.
enum class ExceptionInfoKind : std::uint32_t
{
    LibCZI = 1,           ///< A libCZI exception without a more specific record.
    Io = 2,               ///< A LibCZIIOException with an IoExceptionInfoInterop record.
    CziParse = 3,         ///< A LibCZICZIParseException with a CziParseExceptionInfoInterop record.
    SegmentNotPresent = 4 ///< A LibCZISegmentNotPresent with only the common header.
};

/// Identifies the reason for a CZI parsing failure.
enum class CziParseExceptionReason : std::uint32_t
{
    Unknown = 0,                                ///< No recognized reason.
    NotEnoughData = 1,                          ///< The stream provided fewer bytes than expected.
    CorruptedData = 2,                          ///< The stream contained invalid data.
    NonConformingSubBlockDimensionEntry = 3,    ///< A sub-block dimension entry did not conform to the format.
    SubBlockDirectoryToSubBlockHeaderMismatch = 4, ///< The directory and sub-block header disagreed.
    InternalError = 5                           ///< The parser detected an internal error.
};

#pragma pack(push, 4)

/// Common header at the start of every exception record. Inspect kind and size before
/// reading a specific record type. Unrecognized kinds can be released without inspecting their payload.
struct ExceptionInfoInterop
{
    ExceptionInfoKind kind; ///< The type of exception this record describes.
    std::uint32_t size;     ///< The total record size in bytes, including this header.
};

/// Information about a stream I/O exception.
struct IoExceptionInfoInterop
{
    ExceptionInfoInterop header;      ///< Common header with kind ExceptionInfoKind::Io.
    std::uint64_t stream_offset;      ///< Offset in bytes at which the I/O error occurred.
    std::uint64_t attempted_read_size; ///< Number of bytes the operation attempted to read.
};

/// Information about a CZI parsing exception.
struct CziParseExceptionInfoInterop
{
    ExceptionInfoInterop header;    ///< Common header with kind ExceptionInfoKind::CziParse.
    CziParseExceptionReason reason; ///< The parser's reason for rejecting the data.
};

/// Optional diagnostics for one libCZIAPI call. Pass nullptr to skip diagnostics.
/// Otherwise, zero-initialize this structure and configure the desired outputs.
///
/// The function's return code describes the outcome of the operation. Diagnostic
/// truncation and allocation failures leave that code intact. A failure can
/// provide a message, an exception record, both, or neither. On success all
/// enabled outputs are set to their empty values.
///
/// The structure and all supplied output storage must be writable and must
/// not overlap. The API does not retain pointers to caller-provided storage.
struct ErrorInfoInterop
{
    /// Input. Optional caller-owned buffer. Enabled when non-null and
    /// message_capacity is greater than zero. When enabled, it must have
    /// room for message_capacity bytes. The function writes up to
    /// message_capacity - 1 message bytes and a null terminator. It writes
    /// an empty string when no message is available.
    char* message_buffer;

    /// Input. Buffer capacity in bytes, including room for the terminator.
    /// Ignored when message_buffer is nullptr.
    std::size_t message_capacity;

    /// Output. Full message length in bytes, excluding the terminator.
    /// Zero means no message is available. The length is reported even when
    /// no buffer is supplied or allocation fails. In an enabled buffer,
    /// message_length >= message_capacity indicates truncation.
    /// The encoding is unspecified. Truncation may split a multibyte character.
    std::size_t message_length;

    /// Input. Optional address of a writable char* for an allocated fallback.
    /// The API attempts to allocate a full, null-terminated copy only if a message
    /// is available and it does not fit in the caller buffer or no buffer is enabled.
    /// If this output is supplied, the API assigns nullptr when the message fits,
    /// no message is available, or allocation fails.
    ///
    /// Release a returned copy with libCZI_Free. The API does not release a
    /// previous copy before overwriting the output pointer.
    char** allocated_message;

    /// Input. Optional address of a writable pointer for a library-allocated
    /// exception record. If supplied, the API assigns nullptr when no record is
    /// available or allocation fails. The record describes the outer exception.
    ///
    /// Release a returned record with libCZI_Free. The API does
    /// not release a previous record before overwriting the output pointer.
    ExceptionInfoInterop** exception_info;
};

#pragma pack(pop)
