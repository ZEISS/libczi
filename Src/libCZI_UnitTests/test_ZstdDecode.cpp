// SPDX-FileCopyrightText: 2017-2022 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "include_gtest.h"
#include "inc_libCZI.h"
#include "testImage.h"
#include "../libCZI/decoder_zstd.h"
#include <vector>

using namespace libCZI;
using namespace libCZI::detail;
using namespace std;

TEST(ZstdDecode, Decode1)
{
    auto dec = CZstd1Decoder::Create();
    size_t sizeEncoded; int expectedWidth, expectedHeight;
    auto ptrEncodedData = CTestImage::GetZStd1CompressedImage(&sizeEncoded, &expectedWidth, &expectedHeight);
    auto bmDecoded = dec->Decode(ptrEncodedData, sizeEncoded, PixelType::Gray8, 1024, 1024);
    EXPECT_EQ(static_cast<uint32_t>(expectedWidth), bmDecoded->GetWidth()) << "Width is expected to be equal";
    EXPECT_EQ(static_cast<uint32_t>(expectedHeight), bmDecoded->GetHeight()) << "Height is expected to be equal";
    EXPECT_EQ(bmDecoded->GetPixelType(), PixelType::Gray8) << "Not the correct pixeltype.";

    uint8_t hash[16] = { 0 };
    Utils::CalcMd5SumHash(bmDecoded.get(), hash, sizeof(hash));

    static const uint8_t expectedResult[16] = { 0xCF, 0x93, 0xFC, 0xB8, 0xEB, 0x24, 0xA1, 0x6F, 0xAE, 0x76, 0xA6, 0x26, 0xB2, 0x70, 0x95, 0x16 };
    EXPECT_TRUE(memcmp(hash, expectedResult, 16) == 0) << "Incorrect result";
}

TEST(ZstdDecode, TryDecodeInvalidData)
{
    auto dec = CZstd1Decoder::Create();
    static const uint8_t invalidData[] = { 10,20,30,40,50,60,70,80,90,100 };
    EXPECT_THROW(
        auto bmDecoded = dec->Decode(invalidData, sizeof(invalidData), libCZI::PixelType::Gray8, 10, 10),
        exception);
}

TEST(ZstdDecode, DecodeAndHiLoBytePacking)
{
    auto dec = CZstd1Decoder::Create();
    size_t sizeEncoded; int expectedWidth, expectedHeight;
    auto ptrEncodedData = CTestImage::GetZStd1CompressedImageWithHiLoPacking(&sizeEncoded, &expectedWidth, &expectedHeight);
    auto bmDecoded = dec->Decode(ptrEncodedData, sizeEncoded, PixelType::Gray16, 32, 32);
    EXPECT_EQ(static_cast<uint32_t>(expectedWidth), bmDecoded->GetWidth()) << "Width is expected to be equal";
    EXPECT_EQ(static_cast<uint32_t>(expectedHeight), bmDecoded->GetHeight()) << "Height is expected to be equal";
    EXPECT_EQ(bmDecoded->GetPixelType(), PixelType::Gray16) << "Not the correct pixeltype.";

    uint8_t hash[16] = { 0 };
    Utils::CalcMd5SumHash(bmDecoded.get(), hash, sizeof(hash));

    static const uint8_t expectedResult[16] = { 0x9b, 0xe3, 0x65, 0x99, 0x9a, 0xce, 0xcc, 0xb8, 0xa7, 0xc6, 0x2f, 0x0b, 0xa4, 0xd9, 0xce, 0x90 };
    EXPECT_TRUE(memcmp(hash, expectedResult, 16) == 0) << "Incorrect result";
}

TEST(ZstdDecode, DecodeRejectsStrideExceedingUint32)
{
    // Exercises image geometry whose computed row stride exceeds the uint32_t range.
    // Bgr48 uses 6 bytes per pixel, so a width of 715827883 yields a stride of 4294967298
    // (UINT32_MAX + 3). The small payload keeps the test focused on handling this geometry.

    auto dec = CZstd0Decoder::Create();
    const uint32_t width = 715827883u;   // 715827883 * 6 (Bgr48) == 4294967298 > UINT32_MAX
    const uint32_t height = 1u;
    static const uint8_t dummy_payload[] = { 0, 0, 0, 0, 0, 0, 0, 0 };

    EXPECT_THROW(
        dec->Decode(dummy_payload, sizeof(dummy_payload), PixelType::Bgr48, width, height),
        LibCZICZIParseException);

    // Additionally verify the specific error-code reported by the guard.
    bool threw_corrupted_data = false;
    try
    {
        dec->Decode(dummy_payload, sizeof(dummy_payload), PixelType::Bgr48, width, height);
    }
    catch (const LibCZICZIParseException& exception)
    {
        threw_corrupted_data = (exception.GetErrorCode() == LibCZICZIParseException::ErrorCode::CorruptedData);
    }

    EXPECT_TRUE(threw_corrupted_data) << "Expected LibCZICZIParseException with ErrorCode::CorruptedData for the oversized stride.";
}

TEST(ZstdDecode, DecodeRejectsZeroDimensions)
{
    // Exercises image geometry with a zero width or height.

    auto dec = CZstd0Decoder::Create();
    static const uint8_t dummy_payload[] = { 0, 0, 0, 0, 0, 0, 0, 0 };

    EXPECT_THROW(
        dec->Decode(dummy_payload, sizeof(dummy_payload), PixelType::Gray8, 0, 16),
        LibCZICZIParseException);
    EXPECT_THROW(
        dec->Decode(dummy_payload, sizeof(dummy_payload), PixelType::Gray8, 16, 0),
        LibCZICZIParseException);
}

TEST(ZstdDecode, InvalidGeometryAcrossDecoderModes)
{
    struct Geometry { uint32_t width; uint32_t height; };
    std::vector<Geometry> geometries{ {715827883u, 1u}, {0u, 16u}, {16u, 0u} };
    if (sizeof(size_t) == 4)
    {
        // The stride fits uint32_t, but the total byte count does not fit size_t.
        geometries.push_back({65536u, 65536u});
    }

    for (int mode : {0, 1, 2})
    {
        SCOPED_TRACE(mode);
        std::shared_ptr<IDecoder> decoder = mode == 0
            ? std::static_pointer_cast<IDecoder>(CZstd0Decoder::Create())
            : std::static_pointer_cast<IDecoder>(CZstd1Decoder::Create());
        std::vector<uint8_t> payload;
        if (mode == 1) payload = {1};
        if (mode == 2) payload = {3, 1, 1};
        payload.insert(payload.end(), 8, 0); // Deliberately invalid zstd data: geometry must fail first.
        const PixelType pixel_type = PixelType::Bgr48;
        for (const char* options : {"", "handle_data_size_mismatch"})
        {
            SCOPED_TRACE(options);
            for (const auto& geometry : geometries)
            {
                SCOPED_TRACE(geometry.width);
                SCOPED_TRACE(geometry.height);
                try
                {
                    decoder->Decode(payload.data(), payload.size(), &pixel_type,
                        &geometry.width, &geometry.height, options);
                    FAIL() << "Invalid geometry was accepted";
                }
                catch (const LibCZICZIParseException& error)
                {
                    EXPECT_EQ(error.GetErrorCode(), LibCZICZIParseException::ErrorCode::CorruptedData);
                }
            }
        }
    }
}

TEST(ZstdDecode, SmallBitmapAcrossDecoderModes)
{
    // Valid zstd frame containing one raw block with the four bytes 1,2,3,4.
    const std::vector<uint8_t> frame{0x28, 0xb5, 0x2f, 0xfd, 0x20, 4, 0x21, 0, 0, 1, 2, 3, 4};
    for (int mode : {0, 1, 2})
    {
        SCOPED_TRACE(mode);
        std::shared_ptr<IDecoder> decoder = mode == 0
            ? std::static_pointer_cast<IDecoder>(CZstd0Decoder::Create())
            : std::static_pointer_cast<IDecoder>(CZstd1Decoder::Create());
        std::vector<uint8_t> payload;
        if (mode == 1) payload = {1};
        if (mode == 2) payload = {3, 1, 1};
        payload.insert(payload.end(), frame.begin(), frame.end());
        const PixelType pixel_type = PixelType::Gray16;
        const uint32_t width = 1, height = 2;
        for (const char* options : {"", "handle_data_size_mismatch"})
        {
            SCOPED_TRACE(options);
            auto bitmap = decoder->Decode(payload.data(), payload.size(), &pixel_type, &width, &height, options);
            ASSERT_TRUE(bitmap);
            EXPECT_EQ(bitmap->GetWidth(), width);
            EXPECT_EQ(bitmap->GetHeight(), height);
            const ScopedBitmapLockerSP lock(bitmap);
            const auto bytes = static_cast<const uint8_t*>(lock.ptrDataRoi);
            EXPECT_EQ(bytes[0], 1);
            EXPECT_EQ(bytes[1], mode == 2 ? 3 : 2);
            EXPECT_EQ(bytes[lock.stride], mode == 2 ? 2 : 3);
            EXPECT_EQ(bytes[lock.stride + 1], 4);
        }
    }
}
