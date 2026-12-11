// SPDX-FileCopyrightText: 2026 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>
#include <libCZIApi.h>
#include <limits>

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

TEST(CZIAPI_Utility, UpdateCoordinate)
{
    CoordinateInterop coordinate{};
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    ASSERT_EQ(libCZI_Utility_SetCoordinateValue(&coordinate, kDimensionT, 7), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(libCZI_Utility_SetCoordinateValue(&coordinate, kDimensionZ, minimum), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(libCZI_Utility_SetCoordinateValue(&coordinate, kDimensionT, 9), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(coordinate.dimensions_valid, kValidDimensionsTandZ);
    EXPECT_EQ(coordinate.value[0], minimum);
    EXPECT_EQ(coordinate.value[1], 9);

    std::int32_t value = 0;
    ASSERT_EQ(libCZI_Utility_GetCoordinateValue(&coordinate, kDimensionZ, &value), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(value, minimum);
    EXPECT_EQ(libCZI_Utility_GetCoordinateValue(&coordinate, kDimensionInvalid, &value), LibCZIApi_ErrorCode_InvalidArgument);

    ASSERT_EQ(libCZI_Utility_ClearCoordinateDimension(&coordinate, kDimensionZ), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(libCZI_Utility_ClearCoordinateDimension(&coordinate, kDimensionZ), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(libCZI_Utility_GetCoordinateValue(&coordinate, kDimensionZ, &value), LibCZIApi_ErrorCode_DimensionNotPresent);
    EXPECT_EQ(value, minimum);
    EXPECT_EQ(coordinate.value[0], 9);
    ASSERT_EQ(libCZI_Utility_GetCoordinateValue(&coordinate, kDimensionT, &value), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(value, 9);
}

TEST(CZIAPI_Utility, UpdateDimBounds)
{
    DimBoundsInterop bounds{};
    ASSERT_EQ(libCZI_Utility_ParseDimBounds("T7:4 Z-2:3", &bounds), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(libCZI_Utility_SetDimBoundsInterval(&bounds, kDimensionC, 2, 5), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(libCZI_Utility_SetDimBoundsInterval(&bounds, kDimensionT, 9, 6), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(bounds.start[1], 2);
    EXPECT_EQ(bounds.size[1], 5);
    EXPECT_EQ(bounds.start[2], 9);
    EXPECT_EQ(bounds.size[2], 6);

    ASSERT_EQ(libCZI_Utility_ClearDimBoundsDimension(&bounds, kDimensionC), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(libCZI_Utility_ClearDimBoundsDimension(&bounds, kDimensionC), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(bounds.dimensions_valid, kValidDimensionsTandZ);
    EXPECT_EQ(bounds.start[1], 9);
    EXPECT_EQ(bounds.size[1], 6);

    std::int32_t start = 0;
    std::int32_t size = 0;
    ASSERT_EQ(libCZI_Utility_GetDimBoundsInterval(&bounds, kDimensionT, &start, &size), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(libCZI_Utility_GetDimBoundsInterval(&bounds, kDimensionC, &start, &size), LibCZIApi_ErrorCode_DimensionNotPresent);
    EXPECT_EQ(start, 9);
    EXPECT_EQ(size, 6);
}

TEST(CZIAPI_Utility, GetValidDimensions)
{
    std::uint32_t dimensions[2]{};
    std::uint32_t count = 0;
    ASSERT_EQ(libCZI_Utility_GetValidDimensions(kValidDimensionsTandZ, dimensions, 2, &count), LibCZIApi_ErrorCode_OK);
    ASSERT_EQ(count, 2u);
    EXPECT_EQ(dimensions[0], kDimensionZ);
    EXPECT_EQ(dimensions[1], kDimensionT);

    ASSERT_EQ(libCZI_Utility_GetValidDimensions(0, dimensions, 0, &count), LibCZIApi_ErrorCode_OK);
    EXPECT_EQ(count, 0u);
    EXPECT_EQ(libCZI_Utility_GetValidDimensions(1u << kMaxDimensionCount, dimensions, 2, &count), LibCZIApi_ErrorCode_InvalidArgument);
    EXPECT_EQ(count, 0u);
}

TEST(CZIAPI_Utility, GetValidDimensionsLeavesOutputsUntouchedWhenCapacityIsTooSmall)
{
    std::uint32_t dimensions[2] = {kDimensionC, kDimensionS};
    std::uint32_t count = 99;

    EXPECT_EQ(libCZI_Utility_GetValidDimensions(kValidDimensionsTandZ, dimensions, 1, &count), LibCZIApi_ErrorCode_InvalidArgument);
    EXPECT_EQ(dimensions[0], kDimensionC);
    EXPECT_EQ(dimensions[1], kDimensionS);
    EXPECT_EQ(count, 99u);
}
