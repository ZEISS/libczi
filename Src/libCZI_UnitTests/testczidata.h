// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include <cstdint>

// Provides CZI file blobs used as fixtures in unit tests.
class TestCziData
{
public:
    // CZI with a negative DimensionCount in a DV sub-block header. Used to
    // verify that ReadSubBlock rejects the malformed sub-block as corrupted data.
    static const std::uint8_t czi_with_negative_dimension_count[3712];
};
