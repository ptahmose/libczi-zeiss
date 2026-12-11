// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#pragma once

#include "../inc/error_info_interop.h"
#include "../inc/errorcodes.h"
#include <exception>

namespace ErrorInfo
{
    /// Clear the diagnostic outputs at the start of an API call.
    ///
    /// Call before validation so early returns and successful calls both leave empty outputs.
    /// The caller remains responsible for releasing allocations from previous calls.
    ///
    /// \param [in,out] info  The diagnostic destinations to reset. Passing nullptr has no effect.
    void Reset(ErrorInfoInterop* info) noexcept;

    /// Write the message and any available exception record to the requested destinations.
    ///
    /// Call after Reset while the exception is still alive. Allocation failures leave the
    /// affected outputs empty and allow the entry point to return its original error code.
    ///
    /// \param [in,out] info       The diagnostic destinations. Passing nullptr skips reporting.
    /// \param [in]     exception  The exception to report.
    void ReportException(ErrorInfoInterop* info, const std::exception& exception) noexcept;

    /// Report the active exception using the fallback status mapping.
    ///
    /// \pre Call from an active catch block after Reset.
    /// \param [in,out] info  The diagnostic destinations. Passing nullptr skips reporting.
    /// \returns LibCZIApi_ErrorCode_UnspecifiedError.
    LibCZIApiErrorCode TranslateCurrentException(ErrorInfoInterop* info) noexcept;
}
