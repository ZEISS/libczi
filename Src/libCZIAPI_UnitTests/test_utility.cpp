// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>
#include <libCZIApi.h>

namespace
{
    constexpr std::uint32_t kValidDimensionsTandZ =
        (1u << (kDimensionZ - kDimensionMinValue)) |
        (1u << (kDimensionT - kDimensionMinValue));
}

TEST(CZIAPI_Utility, ParseCoordinate)
{
    CoordinateInterop coordinate{};
    ASSERT_EQ(libCZI_Utility_ParseCoordinate("T7 Z-2", &coordinate), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(coordinate.dimensions_valid, kValidDimensionsTandZ);
    EXPECT_EQ(coordinate.value[0], -2);
    EXPECT_EQ(coordinate.value[1], 7);
}

TEST(CZIAPI_Utility, ParseDimBounds)
{
    DimBoundsInterop bounds{};
    ASSERT_EQ(libCZI_Utility_ParseDimBounds("T7:4 Z-2:3", &bounds), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(bounds.dimensions_valid, kValidDimensionsTandZ);
    EXPECT_EQ(bounds.start[0], -2);
    EXPECT_EQ(bounds.size[0], 3);
    EXPECT_EQ(bounds.start[1], 7);
    EXPECT_EQ(bounds.size[1], 4);
}
