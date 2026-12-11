// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#pragma once

#include "../inc/error_info_interop.h"
#include <exception>

namespace ErrorInfo
{
    // Call at entry so early returns and successful calls have empty outputs.
    // The caller remains responsible for releasing allocations from previous calls.
    void Reset(ErrorInfoInterop* info) noexcept;

    // Call from a catch block after Reset. Allocations are best-effort so the
    // entry point can return the status for the original failure.
    void ReportException(ErrorInfoInterop* info, const std::exception& exception) noexcept;
}
