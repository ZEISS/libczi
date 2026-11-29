// SPDX-FileCopyrightText: 2017-2022 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "include_gtest.h"
#include "inc_libCZI.h"
#include "MemInputOutputStream.h"
#include "MemOutputStream.h"
#include "testczidata.h"
#include "utils.h"
#include <array>
#include <thread>
#include <vector>

using namespace libCZI;
using namespace std;

class DimensionSwapReaderTest : public ::testing::TestWithParam<tuple<bool, bool>>
{
};

namespace
{
    tuple<shared_ptr<void>, size_t> CreateCziDocumentOneSubblock4x4Gray8()
    {
        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 4, 4);
        ScopedBitmapLockerSP lockBm{ bitmap };
        AddSubBlockInfoStridedBitmap addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = bitmap->GetWidth();
        addSbBlkInfo.logicalHeight = bitmap->GetHeight();
        addSbBlkInfo.physicalWidth = bitmap->GetWidth();
        addSbBlkInfo.physicalHeight = bitmap->GetHeight();
        addSbBlkInfo.PixelType = bitmap->GetPixelType();
        addSbBlkInfo.ptrBitmap = lockBm.ptrDataRoi;
        addSbBlkInfo.strideBitmap = lockBm.stride;
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockWhichIsTooShort()
    {
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;
        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);

        uint8_t data_too_short[11] = { 0,1,2,3,4,5,6,7,8,9,10 };
        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = data_too_short;
        addSbBlkInfo.dataSize = sizeof(data_too_short);
        addSbBlkInfo.SetCompressionMode(CompressionMode::UnCompressed);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockJpgXrCompressedWhichIsTooSmall()
    {
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 2, 3);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            bitmap_pointer[0 + 0 * lockBm.stride] = 1;
            bitmap_pointer[1 + 0 * lockBm.stride] = 2;
            bitmap_pointer[0 + 1 * lockBm.stride] = 3;
            bitmap_pointer[1 + 1 * lockBm.stride] = 4;
            bitmap_pointer[0 + 2 * lockBm.stride] = 5;
            bitmap_pointer[1 + 2 * lockBm.stride] = 6;
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = JxrLibCompress::Compress(
                bitmap->GetPixelType(),
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::JpgXr);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockJpgXrCompressedWhichIsTooLarge()
    {
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 5, 5);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            for (int y = 0; y < 5; ++y)
            {
                for (int x = 0; x < 5; ++x)
                {
                    bitmap_pointer[x + y * lockBm.stride] = static_cast<uint8_t>(1 + x + y * 5);
                }
            }
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = JxrLibCompress::Compress(
                bitmap->GetPixelType(),
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::JpgXr);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockJpgXrCompressedWrongPixelType()
    {
        // We create a CZI containing a subblock which contains a JpgXr-compressed bitmap of type Gray8, but the
        //  subblock info says that it is a Gray16 bitmap.
        constexpr int kBitmapWidth = 5;
        constexpr int kBitmapHeight = 5;
        constexpr PixelType kBitmapPixelType = PixelType::Gray16;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 5, 5);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            for (int y = 0; y < 5; ++y)
            {
                for (int x = 0; x < 5; ++x)
                {
                    bitmap_pointer[x + y * lockBm.stride] = static_cast<uint8_t>(1 + x + y * 5);
                }
            }
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = JxrLibCompress::Compress(
                bitmap->GetPixelType(),
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::JpgXr);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooLarge()
    {
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 5, 5);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            for (int y = 0; y < 5; ++y)
            {
                for (int x = 0; x < 5; ++x)
                {
                    bitmap_pointer[x + y * lockBm.stride] = static_cast<uint8_t>(1 + x + y * 5);
                }
            }
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = ZstdCompress::CompressZStd0Alloc(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::Zstd0);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooSmall()
    {
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 2, 3);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            bitmap_pointer[0 + 0 * lockBm.stride] = 1;
            bitmap_pointer[1 + 0 * lockBm.stride] = 2;
            bitmap_pointer[0 + 1 * lockBm.stride] = 3;
            bitmap_pointer[1 + 1 * lockBm.stride] = 4;
            bitmap_pointer[0 + 2 * lockBm.stride] = 5;
            bitmap_pointer[1 + 2 * lockBm.stride] = 6;
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = ZstdCompress::CompressZStd0Alloc(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::Zstd0);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooLarge()
    {
        // this creates a one-subblock CZI file, with a Zstd1-compressed subblock of characteristics "4x4, Gray8";
        //  where the actual bitmap is only 5x5, and the subblock info says that it is 4x4.
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 5, 5);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            for (int y = 0; y < 5; ++y)
            {
                for (int x = 0; x < 5; ++x)
                {
                    bitmap_pointer[x + y * lockBm.stride] = static_cast<uint8_t>(1 + x + y * 5);
                }
            }
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = ZstdCompress::CompressZStd1Alloc(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::Zstd1);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooSmall()
    {
        // this creates a one-subblock CZI file, with a Zstd1-compressed subblock of characteristics "4x4, Gray8";
        //  where the actual bitmap is only 2x3, and the subblock info says that it is 4x4.
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray8;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray8, 2, 3);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint8_t* bitmap_pointer = static_cast<uint8_t*>(lockBm.ptrDataRoi);
            bitmap_pointer[0 + 0 * lockBm.stride] = 1;
            bitmap_pointer[1 + 0 * lockBm.stride] = 2;
            bitmap_pointer[0 + 1 * lockBm.stride] = 3;
            bitmap_pointer[1 + 1 * lockBm.stride] = 4;
            bitmap_pointer[0 + 2 * lockBm.stride] = 5;
            bitmap_pointer[1 + 2 * lockBm.stride] = 6;
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = ZstdCompress::CompressZStd1Alloc(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::Zstd1);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooSmallWithHiLoBytePack()
    {
        // this creates a one-subblock CZI file, with a Zstd1-compressed subblock of characteristics "4x4, Gray16";
        //  where the actual bitmap is only 2x3, and the subblock info says that it is 4x4.
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray16;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray16, 2, 3);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint16_t* bitmap_pointer = static_cast<uint16_t*>(lockBm.ptrDataRoi);
            bitmap_pointer[0] = 1;
            bitmap_pointer[1] = 2;
            bitmap_pointer = reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(lockBm.ptrDataRoi) + lockBm.stride);
            bitmap_pointer[0] = 3;
            bitmap_pointer[1] = 4;
            bitmap_pointer = reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(lockBm.ptrDataRoi) + static_cast<size_t>(2) * lockBm.stride);
            bitmap_pointer[0] = 5;
            bitmap_pointer[1] = 6;
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            CompressParametersOnMap compression_parameters;
            compression_parameters.map[static_cast<int>(CompressionParameterKey::ZSTD_PREPROCESS_DOLOHIBYTEPACKING)] = CompressParameter(true);
            encodedData = ZstdCompress::CompressZStd1Alloc(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                &compression_parameters);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::Zstd1);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooLargeWithHiLoBytePack()
    {
        // this creates a one-subblock CZI file, with a Zstd1-compressed subblock of characteristics "4x4, Gray16";
        //  where the actual bitmap is 5x5, and the subblock info says that it is 4x4.
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray16;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray16, 5, 5);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            for (int y = 0; y < 5; ++y)
            {
                uint16_t* bitmap_pointer = reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(lockBm.ptrDataRoi) + static_cast<size_t>(y) * lockBm.stride);
                for (int x = 0; x < 5; ++x)
                {
                    bitmap_pointer[x] = static_cast<uint16_t>(1 + x + y * 5);
                }
            }
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = ZstdCompress::CompressZStd1Alloc(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::Zstd1);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockChunkedCompressedWhichIsTooSmallWithHiLoBytePack()
    {
        // this creates a one-subblock CZI file, with a ChunkedExtensible-compressed subblock of characteristics "4x4, Gray16";
        //  where the actual bitmap is only 2x3, and the subblock info says that it is 4x4.
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray16;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray16, 2, 3);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            uint16_t* bitmap_pointer = static_cast<uint16_t*>(lockBm.ptrDataRoi);
            bitmap_pointer[0] = 1;
            bitmap_pointer[1] = 2;
            bitmap_pointer = reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(lockBm.ptrDataRoi) + lockBm.stride);
            bitmap_pointer[0] = 3;
            bitmap_pointer[1] = 4;
            bitmap_pointer = reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(lockBm.ptrDataRoi) + static_cast<size_t>(2) * lockBm.stride);
            bitmap_pointer[0] = 5;
            bitmap_pointer[1] = 6;
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            CompressParametersOnMap compression_parameters;
            compression_parameters.map[static_cast<int>(CompressionParameterKey::CHUNKEDCOMPRESSION_DOLOHIBYTEUNPACKING)] = CompressParameter(true);
            encodedData = ChunkedCompress::CompressToMemoryBlock(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                &compression_parameters);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::ChunkedExtensible);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }
#endif

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
    tuple<shared_ptr<void>, size_t> CreateCziDocumentContainingOneSubblockChunkedCompressedWhichIsTooLargeWithHiLoBytePack()
    {
        // this creates a one-subblock CZI file, with a ChunkedExtensible-compressed subblock of characteristics "4x4, Gray16";
        //  where the actual bitmap is 5x5, and the subblock info says that it is 4x4.
        constexpr int kBitmapWidth = 4;
        constexpr int kBitmapHeight = 4;
        constexpr PixelType kBitmapPixelType = PixelType::Gray16;

        auto writer = CreateCZIWriter();
        auto outStream = make_shared<CMemOutputStream>(0);
        auto spWriterInfo = make_shared<CCziWriterInfo >(GUID{ 0x1234567,0x89ab,0xcdef,{ 1,2,3,4,5,6,7,8 } });
        writer->Create(outStream, spWriterInfo);
        auto bitmap = CreateTestBitmap(PixelType::Gray16, 5, 5);
        {
            ScopedBitmapLockerSP lockBm{ bitmap };
            for (int y = 0; y < 5; ++y)
            {
                uint16_t* bitmap_pointer = reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(lockBm.ptrDataRoi) + static_cast<size_t>(y) * lockBm.stride);
                for (int x = 0; x < 5; ++x)
                {
                    bitmap_pointer[x] = static_cast<uint16_t>(1 + x + y * 5);
                }
            }
        }

        shared_ptr<IMemoryBlock> encodedData;
        {
            const ScopedBitmapLockerSP lck{ bitmap };
            encodedData = ChunkedCompress::CompressToMemoryBlock(
                bitmap->GetWidth(),
                bitmap->GetHeight(),
                lck.stride,
                bitmap->GetPixelType(),
                lck.ptrDataRoi,
                nullptr);
        }

        AddSubBlockInfoMemPtr addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate = CDimCoordinate::Parse("C0");
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = 0;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = kBitmapWidth;
        addSbBlkInfo.logicalHeight = kBitmapHeight;
        addSbBlkInfo.physicalWidth = kBitmapWidth;
        addSbBlkInfo.physicalHeight = kBitmapHeight;
        addSbBlkInfo.PixelType = kBitmapPixelType;
        addSbBlkInfo.ptrData = encodedData->GetPtr();
        addSbBlkInfo.dataSize = encodedData->GetSizeOfData();
        addSbBlkInfo.SetCompressionMode(CompressionMode::ChunkedExtensible);
        writer->SyncAddSubBlock(addSbBlkInfo);
        writer->Close();

        size_t size_data;
        const auto data = outStream->GetCopy(&size_data);
        return make_tuple(data, size_data);
    }
#endif
}

TEST(CziReader, ReaderException)
{
    class MyException : public std::exception
    {
    private:
        std::string exception_text_;
        std::error_code code_;
    public:
        MyException(std::string exceptionText, std::error_code code) :exception_text_(std::move(exceptionText)), code_(code) {}

        const char* what() const noexcept override
        {
            return this->exception_text_.c_str();
        }

        std::error_code code() const noexcept
        {
            return this->code_;
        }
    };

    class CTestStreamImp :public libCZI::IStream
    {
    private:
        std::string exceptionText;
        std::error_code code;
    public:
        CTestStreamImp(std::string exceptionText, std::error_code code) :exceptionText(std::move(exceptionText)), code(code)
        {
        }

        void Read(std::uint64_t offset, void* pv, std::uint64_t size, std::uint64_t* ptrBytesRead) override
        {
            (void)offset;
            (void)pv;
            (void)size;
            (void)ptrBytesRead;
            throw MyException(this->exceptionText, this->code);
        }
    };

    static const char* ExceptionText = "Test-1";
    static std::error_code ErrorCode = error_code(42, generic_category());
    auto stream = std::make_shared<CTestStreamImp>(ExceptionText, ErrorCode);
    auto spReader = libCZI::CreateCZIReader();
    bool exceptionCorrect = false;
    try
    {
        spReader->Open(stream);
    }
    catch (LibCZIIOException& excp)
    {
        try
        {
            excp.rethrow_nested();
        }
        catch (MyException& innerExcp)
        {
            // according to standard, the content of the what()-test is implementation-specific,
            // so it is not suited for checking - but it seems that the code goes unaltered
            error_code errCode = innerExcp.code();
            if (errCode == ErrorCode)
            {
                exceptionCorrect = true;
            }
        }
    }

    EXPECT_TRUE(exceptionCorrect) << "Incorrect result";
}

TEST(CziReader, ReaderException2)
{
    class CTestStreamImp :public libCZI::IStream
    {
    public:
        virtual void Read(std::uint64_t offset, void* pv, std::uint64_t size, std::uint64_t* ptrBytesRead) override
        {
            if (offset != 0 || size < 16)
            {
                throw std::ios_base::failure("UNEXPECTED");
            }

            static const std::uint8_t FILEHDRMAGIC[16] = { 'Z','I','S','R','A','W','F','I','L' + 1,'E','\0','\0','\0','\0','\0','\0' };
            memset(pv, 0, (size_t)size);
            memcpy(pv, FILEHDRMAGIC, 16);
            *ptrBytesRead = size;
        }
    };

    auto stream = std::make_shared<CTestStreamImp>();
    auto spReader = libCZI::CreateCZIReader();
    bool exceptionCorrect = false;
    try
    {
        spReader->Open(stream);
    }
    catch (LibCZICZIParseException& excp)
    {
        auto errCode = excp.GetErrorCode();
        if (errCode == LibCZICZIParseException::ErrorCode::CorruptedData)
        {
            exceptionCorrect = true;
        }
    }

    EXPECT_TRUE(exceptionCorrect) << "Incorrect result";
}

TEST(CziReader, ReaderStateException)
{
    bool expectedExceptionCaught = false;
    auto spReader = libCZI::CreateCZIReader();
    try
    {
        spReader->GetStatistics();
    }
    catch (const logic_error&)
    {
        expectedExceptionCaught = true;
    }

    EXPECT_TRUE(expectedExceptionCaught) << "Incorrect behavior";
}

TEST_P(DimensionSwapReaderTest, SwapsDirectoryAndHeaderDimensions)
{
    const bool swap_t = get<0>(GetParam());
    const bool header_precedence = get<1>(GetParam());
    const auto dimension = swap_t ? DimensionIndex::T : DimensionIndex::Z;
    auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    auto* bytes = static_cast<uint8_t*>(get<0>(test_czi).get());

    // Replace Y with T/Z and C with Y in both DV records. Keep the original
    // four bitmap rows, and give the replacement Y coordinate a distinct value.
    // The fixture writes dimension entries in X, Y, M, C order. Each DV entry
    // has a 32-byte fixed part followed by 20-byte dimension entries (little endian).
    size_t records_changed = 0;
    for (size_t i = 0; i + 112 <= get<1>(test_czi); ++i)
    {
        if (bytes[i] == 'D' && bytes[i + 1] == 'V' &&
            bytes[i + 32] == 'X' && bytes[i + 52] == 'Y' &&
            bytes[i + 72] == 'M' && bytes[i + 92] == 'C')
        {
            bytes[i + 52] = swap_t ? 'T' : 'Z';
            bytes[i + 56] = 7;  // vertical start
            bytes[i + 92] = 'Y';
            bytes[i + 96] = 3;  // original Y coordinate, mapped back to T/Z
            ++records_changed;
        }
    }

    ASSERT_EQ(records_changed, 2u);
    const auto input = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    ICZIReader::OpenOptions options;
    options.lax_subblock_coordinate_checks = false;
    options.dimension_swap_workaround = swap_t ?
        ICZIReader::OpenOptions::DimensionSwapWorkaround::XtSubblocks :
        ICZIReader::OpenOptions::DimensionSwapWorkaround::XzSubblocks;
    if (header_precedence)
    {
        options.subBlockDirectoryInfoPolicy = ICZIReader::OpenOptions::SubBlockDirectoryInfoPolicy::SubBlockHeaderPrecedence;
    }

    const auto reader = CreateCZIReader();
    reader->Open(input, &options);
    const auto bounds = reader->GetStatistics().boundingBox;
    EXPECT_EQ(bounds.y, 7);
    EXPECT_EQ(bounds.h, 4);

    // Default discrepancy checking also verifies that both parsing paths agree.
    const auto sub_block = reader->ReadSubBlock(0);
    const auto info = sub_block->GetSubBlockInfo();
    EXPECT_EQ(info.logicalRect.y, 7);
    EXPECT_EQ(info.logicalRect.h, 4);
    EXPECT_EQ(info.physicalSize.h, 4u);
    int coordinate = -1;
    ASSERT_TRUE(info.coordinate.TryGetPosition(dimension, &coordinate));
    EXPECT_EQ(coordinate, 3);
    const auto bitmap = sub_block->CreateBitmap();
    EXPECT_EQ(bitmap->GetWidth(), 4u);
    EXPECT_EQ(bitmap->GetHeight(), 4u);

    // Without the workaround, strict validation rejects the multi-row T/Z entry.
    const auto default_reader = CreateCZIReader();
    options.dimension_swap_workaround = ICZIReader::OpenOptions::DimensionSwapWorkaround::None;
    EXPECT_THROW(default_reader->Open(input, &options), LibCZICZIParseException);
}

TEST_P(DimensionSwapReaderTest, RejectsMissingDirectoryDimensionsWithLaxChecks)
{
    const bool swap_t = get<0>(GetParam());
    const bool missing_x = get<1>(GetParam());
    auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    auto* bytes = static_cast<uint8_t*>(get<0>(test_czi).get());
    if (missing_x)
    {
        size_t records_changed = 0;
        for (size_t i = 0; i + 112 <= get<1>(test_czi); ++i)
        {
            if (bytes[i] == 'D' && bytes[i + 1] == 'V' &&
                bytes[i + 32] == 'X' && bytes[i + 52] == 'Y' &&
                bytes[i + 72] == 'M' && bytes[i + 92] == 'C')
            {
                bytes[i + 32] = 'R';  // no X, but supply the mapped row dimension
                bytes[i + 52] = swap_t ? 'T' : 'Z';
                ++records_changed;
            }
        }
        ASSERT_EQ(records_changed, 2u);
    }
    // Otherwise leave the ordinary XY fixture unchanged: it has no T or Z.
    const auto input = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    ICZIReader::OpenOptions options;  // retain default lax size checks
    options.dimension_swap_workaround = swap_t ?
        ICZIReader::OpenOptions::DimensionSwapWorkaround::XtSubblocks :
        ICZIReader::OpenOptions::DimensionSwapWorkaround::XzSubblocks;
    const auto reader = CreateCZIReader();
    EXPECT_THROW(reader->Open(input, &options), LibCZICZIParseException);
}

TEST_P(DimensionSwapReaderTest, MissingMappedHeaderDimensionRespectsPolicy)
{
    const bool swap_t = get<0>(GetParam());
    const bool header_precedence = get<1>(GetParam());
    auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    auto* bytes = static_cast<uint8_t*>(get<0>(test_czi).get());
    size_t records_changed = 0;
    for (size_t i = 0; i + 112 <= get<1>(test_czi); ++i)
    {
        if (bytes[i] == 'D' && bytes[i + 1] == 'V' &&
            bytes[i + 32] == 'X' && bytes[i + 52] == 'Y' &&
            bytes[i + 72] == 'M' && bytes[i + 92] == 'C')
        {
            bytes[i + 52] = swap_t ? 'T' : 'Z';
            bytes[i + 56] = 7;
            bytes[i + 92] = 'Y';
            bytes[i + 96] = 3;
            ++records_changed;
        }
    }
    ASSERT_EQ(records_changed, 2u);

    // Remove only the header's row entry, leaving X, M and original Y.
    // The header has reserved space, so the bitmap payload stays in place.
    auto* header = bytes + 0x250;
    ASSERT_EQ(header[0], 'D');
    ASSERT_EQ(header[1], 'V');
    ASSERT_EQ(header[28], 4);
    ASSERT_EQ(header[52], swap_t ? 'T' : 'Z');
    memmove(header + 52, header + 72, 40);
    memset(header + 92, 0, 20);
    header[28] = 3;

    const auto input = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    using Policy = ICZIReader::OpenOptions::SubBlockDirectoryInfoPolicy;
    using Error = LibCZICZIParseException::ErrorCode;
    for (bool ignore_discrepancy : {false, true})
    {
        ICZIReader::OpenOptions options;
        options.dimension_swap_workaround = swap_t ?
            ICZIReader::OpenOptions::DimensionSwapWorkaround::XtSubblocks :
            ICZIReader::OpenOptions::DimensionSwapWorkaround::XzSubblocks;
        options.subBlockDirectoryInfoPolicy = header_precedence ?
            Policy::SubBlockHeaderPrecedence : Policy::SubBlockDirectoryPrecedence;
        if (ignore_discrepancy)
        {
            options.subBlockDirectoryInfoPolicy = options.subBlockDirectoryInfoPolicy | Policy::IgnoreDiscrepancy;
        }
        const auto reader = CreateCZIReader();
        reader->Open(input, &options);
        if (ignore_discrepancy && !header_precedence)
        {
            const auto sub_block = reader->ReadSubBlock(0);
            const auto info = sub_block->GetSubBlockInfo();
            EXPECT_EQ(info.logicalRect.y, 7);
            EXPECT_EQ(info.logicalRect.h, 4);
            EXPECT_EQ(info.physicalSize.h, 4u);
            EXPECT_EQ(sub_block->CreateBitmap()->GetHeight(), 4u);
        }
        else
        {
            try
            {
                reader->ReadSubBlock(0);
                FAIL() << "Expected missing header geometry to be rejected";
            }
            catch (const LibCZICZIParseException& exception)
            {
                EXPECT_EQ(exception.GetErrorCode(), ignore_discrepancy ?
                    Error::NonConformingSubBlockDimensionEntry : Error::SubBlockDirectoryToSubBlockHeaderMismatch);
            }
        }
    }
}

INSTANTIATE_TEST_SUITE_P(XtAndXz, DimensionSwapReaderTest,
    ::testing::Combine(::testing::Bool(), ::testing::Bool()));

TEST(CziReader, CheckThatSubBlockInfoFromSubBlockDirectoryIsAuthorativeByDefaultNoException)
{
    // with this test we verify that the information in the subblock-directory is used, not
    //  the information in the subblock-header.

    // now, we modify the information in the sub-block-header
    auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    uint8_t* p = static_cast<uint8_t*>(get<0>(test_czi).get());
    ASSERT_TRUE(*(p + 0x250) == 'D' && *(p + 0x251) == 'V') << "The CZI-document does not have the expected content.";
    ASSERT_TRUE(*(p + 0x2ac) == 'C') << "The CZI-document does not have the expected content.";

    *(p + 0x252) = static_cast<uint8_t>(PixelType::Gray16); // change pixel type
    *(p + 0x2b0) = 0x01;    // set the C-coordinate to '1'
    *(p + 0x278) = *(p + 0x280) = 0x05;    // set  Size-X to '5'
    *(p + 0x28c) = *(p + 0x294) = 0x06;    // set  Size-Y to '6'

    // act
    auto inputStream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    auto reader = CreateCZIReader();
    ICZIReader::OpenOptions openOptions;
    // instruct to "ignore" a discrepancy between the sub-block-header and the sub-block-directory, and use default for "which information
    //  takes precedence", where default is "sub-block-directory"
    openOptions.subBlockDirectoryInfoPolicy = openOptions.subBlockDirectoryInfoPolicy | ICZIReader::OpenOptions::SubBlockDirectoryInfoPolicy::IgnoreDiscrepancy;
    reader->Open(inputStream, &openOptions);
    auto sub_block = reader->ReadSubBlock(0);

    // assert

    // now, we expect that we get the information from the subblock-directory
    const auto sub_block_info = sub_block->GetSubBlockInfo();
    EXPECT_EQ(sub_block_info.pixelType, PixelType::Gray8) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
    EXPECT_EQ(sub_block_info.physicalSize.w, 4) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
    EXPECT_EQ(sub_block_info.physicalSize.h, 4) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
    EXPECT_EQ(sub_block_info.logicalRect.w, 4) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
    EXPECT_EQ(sub_block_info.logicalRect.h, 4) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
    int c_index = -1;
    const bool b = sub_block_info.coordinate.TryGetPosition(DimensionIndex::C, &c_index);
    EXPECT_TRUE(b) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
    EXPECT_EQ(c_index, 0) << "Incorrect behavior, this information is to be retrieved from sub-block directory";
}

TEST(CziReader, CheckThatSubBlockInfoFromSubBlockHeaderIsUsedIfConfiguredNoException)
{
    // With this test we verify that the information in the subblock-header is used, not
    //  the information from the subblock-directory. Note that this is *not* the default behavior,
    //  and not the recommended behavior.

    // now, we modify the information in the sub-block-header
    auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    uint8_t* p = static_cast<uint8_t*>(get<0>(test_czi).get());
    ASSERT_TRUE(*(p + 0x250) == 'D' && *(p + 0x251) == 'V') << "The CZI-document does not have the expected content.";
    ASSERT_TRUE(*(p + 0x2ac) == 'C') << "The CZI-document does not have the expected content.";

    *(p + 0x252) = static_cast<uint8_t>(PixelType::Gray16); // change pixel type
    *(p + 0x2b0) = 0x01;    // set the C-coordinate to '1'
    *(p + 0x278) = *(p + 0x280) = 0x05;    // set  Size-X to '5'
    *(p + 0x28c) = *(p + 0x294) = 0x06;    // set  Size-Y to '6'

    // act
    auto inputStream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    auto reader = CreateCZIReader();
    ICZIReader::OpenOptions openOptions;
    // instruct to "ignore" a discrepancy between the sub-block-header and the sub-block-directory, and give precedence to the sub-block-header
    openOptions.subBlockDirectoryInfoPolicy = ICZIReader::OpenOptions::SubBlockDirectoryInfoPolicy::SubBlockHeaderPrecedence | ICZIReader::OpenOptions::SubBlockDirectoryInfoPolicy::IgnoreDiscrepancy;
    reader->Open(inputStream, &openOptions);
    auto sub_block = reader->ReadSubBlock(0);

    // assert

    // now, we expect that we get the information from the sub-block header
    const auto sub_block_info = sub_block->GetSubBlockInfo();
    EXPECT_EQ(sub_block_info.pixelType, PixelType::Gray16) << "Incorrect behavior, this information is to be retrieved from sub-block header";
    EXPECT_EQ(sub_block_info.physicalSize.w, 5) << "Incorrect behavior, this information is to be retrieved from sub-block header";
    EXPECT_EQ(sub_block_info.physicalSize.h, 6) << "Incorrect behavior, this information is to be retrieved from sub-block header";
    EXPECT_EQ(sub_block_info.logicalRect.w, 5) << "Incorrect behavior, this information is to be retrieved from sub-block header";
    EXPECT_EQ(sub_block_info.logicalRect.h, 6) << "Incorrect behavior, this information is to be retrieved from sub-block header";
    int c_index = -1;
    const bool b = sub_block_info.coordinate.TryGetPosition(DimensionIndex::C, &c_index);
    EXPECT_TRUE(b) << "Incorrect behavior, this information is to be retrieved from sub-block header";
    EXPECT_EQ(c_index, 1) << "Incorrect behavior, this information is to be retrieved from sub-block header";
}

TEST(CziReader, CheckThatExceptionIsThrownWhenEnabledIfSubBlockDirectoryAndSubblockHeaderDiffer)
{
    // arrange
    auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    uint8_t* p = static_cast<uint8_t*>(get<0>(test_czi).get());
    ASSERT_TRUE(*(p + 0x250) == 'D' && *(p + 0x251) == 'V') << "The CZI-document does not have the expected content.";
    ASSERT_TRUE(*(p + 0x2ac) == 'C') << "The CZI-document does not have the expected content.";

    *(p + 0x252) = static_cast<uint8_t>(PixelType::Gray16);     // change pixel type
    *(p + 0x2b0) = 0x01;                                        // set the C-coordinate to '1'
    *(p + 0x278) = *(p + 0x280) = 0x05;                         // set  Size-X to '5'
    *(p + 0x28c) = *(p + 0x294) = 0x06;                         // set  Size-Y to '6'

    // act
    auto inputStream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    auto reader = CreateCZIReader();

    // use default options
    reader->Open(inputStream);
    try
    {
        auto sub_block = reader->ReadSubBlock(0);
        FAIL() << "Expected LibCZICZIParseException to be thrown";
    }
    catch (const LibCZICZIParseException& exception)
    {
        EXPECT_EQ(exception.GetErrorCode(), LibCZICZIParseException::ErrorCode::SubBlockDirectoryToSubBlockHeaderMismatch) << "not the correct errorcode";
    }
    catch (...)
    {
        FAIL() << "Expected LibCZICZIParseException";
    }
}

static tuple<shared_ptr<void>, size_t> CreateTestCzi()
{
    const auto writer = CreateCZIWriter();
    const auto outStream = make_shared<CMemOutputStream>(0);

    const auto spWriterInfo = make_shared<CCziWriterInfo>(
        GUID{ 0,0,0,{ 0,0,0,0,0,0,0,0 } },
        CDimBounds{ { DimensionIndex::T, 0, 1 }, { DimensionIndex::C, 0, 1 } });

    writer->Create(outStream, spWriterInfo);

    int count = 0;
    for (count = 0; count < 10; ++count)
    {
        ++count;
        constexpr size_t size_of_bitmap = 100 * 100;
        unique_ptr<uint8_t[]> bitmap(new uint8_t[size_of_bitmap]);
        memset(bitmap.get(), count, size_of_bitmap);
        AddSubBlockInfoStridedBitmap addSbBlkInfo;
        addSbBlkInfo.Clear();
        addSbBlkInfo.coordinate.Set(DimensionIndex::C, 0);
        addSbBlkInfo.coordinate.Set(DimensionIndex::T, 0);
        addSbBlkInfo.mIndexValid = true;
        addSbBlkInfo.mIndex = count;
        addSbBlkInfo.x = 0;
        addSbBlkInfo.y = 0;
        addSbBlkInfo.logicalWidth = 100;
        addSbBlkInfo.logicalHeight = 100;
        addSbBlkInfo.physicalWidth = 100;
        addSbBlkInfo.physicalHeight = 100;
        addSbBlkInfo.PixelType = PixelType::Gray8;
        addSbBlkInfo.ptrBitmap = bitmap.get();
        addSbBlkInfo.strideBitmap = 100;
        writer->SyncAddSubBlock(addSbBlkInfo);
    }

    const auto metaDataBuilder = writer->GetPreparedMetadata(PrepareMetadataInfo{});

    WriteMetadataInfo write_metadata_info;
    const auto& strMetadata = metaDataBuilder->GetXml();
    write_metadata_info.szMetadata = strMetadata.c_str();
    write_metadata_info.szMetadataSize = strMetadata.size() + 1;
    write_metadata_info.ptrAttachment = nullptr;
    write_metadata_info.attachmentSize = 0;
    writer->SyncWriteMetadata(write_metadata_info);

    writer->Close();

    return make_tuple(outStream->GetCopy(nullptr), outStream->GetDataSize());
}

TEST(CziReader, Concurrency)
{
    // arrange
    auto czi_document_as_blob = CreateTestCzi();
    const auto memory_stream = make_shared<CMemInputOutputStream>(get<0>(czi_document_as_blob).get(), get<1>(czi_document_as_blob));
    const auto reader = CreateCZIReader();
    reader->Open(memory_stream);

    constexpr int numThreads = 5; // Number of threads to create
    std::array<thread, numThreads> threads; // Static array to store threads
    bool read_sub_block_problem_occurred = false;
    for (int i = 0; i < 5; ++i)
    {
        threads[i] = thread([reader, i, &read_sub_block_problem_occurred]()
        {
            try
            {
                reader->ReadSubBlock(i);
            }
            catch (logic_error&)
            {
                // Depending on the timing, we expect that either the operations succeeds (if the ReadSubBlock() call
                //  happens before the Close() call) or that it fails (if the ReadSubBlock() call happens after the Close() call).
                //  In the latter case, we expect a logic_error exception. Everything else is considered a problem.
                return;
            }
            catch (...)
            {
                read_sub_block_problem_occurred = true;
            }
        });
    }

    reader->Close();

    for (thread& thread : threads)
    {
        thread.join();
    }

    EXPECT_FALSE(read_sub_block_problem_occurred) << "Incorrect behavior";
}

TEST(CziReader, ReadSubBlockThatHasTooShortPayloadAndCheckResolutionProtocol)
{
    // arrange
    auto test_czi = CreateCziDocumentContainingOneSubblockWhichIsTooShort();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_uncompressed_data_size_mismatch = true;
    auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";
    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0 + 0 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[1 + 0 * locked_bitmap.stride], 1);
    EXPECT_EQ(bitmap_pointer[2 + 0 * locked_bitmap.stride], 2);
    EXPECT_EQ(bitmap_pointer[3 + 0 * locked_bitmap.stride], 3);
    EXPECT_EQ(bitmap_pointer[0 + 1 * locked_bitmap.stride], 4);
    EXPECT_EQ(bitmap_pointer[1 + 1 * locked_bitmap.stride], 5);
    EXPECT_EQ(bitmap_pointer[2 + 1 * locked_bitmap.stride], 6);
    EXPECT_EQ(bitmap_pointer[3 + 1 * locked_bitmap.stride], 7);
    EXPECT_EQ(bitmap_pointer[0 + 2 * locked_bitmap.stride], 8);
    EXPECT_EQ(bitmap_pointer[1 + 2 * locked_bitmap.stride], 9);
    EXPECT_EQ(bitmap_pointer[2 + 2 * locked_bitmap.stride], 10);
    EXPECT_EQ(bitmap_pointer[3 + 2 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[0 + 3 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[1 + 3 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[2 + 3 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[3 + 3 * locked_bitmap.stride], 0);
}

TEST(CziReader, ReadSubBlockThatHasTooLargePayloadAndCheckResolutionProtocol)
{
    // arrange
    auto test_czi = CreateCziDocumentContainingOneSubblockJpgXrCompressedWhichIsTooLarge();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_uncompressed_data_size_mismatch = true;
    auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";
    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0 + 0 * locked_bitmap.stride], 1);
    EXPECT_EQ(bitmap_pointer[1 + 0 * locked_bitmap.stride], 2);
    EXPECT_EQ(bitmap_pointer[2 + 0 * locked_bitmap.stride], 3);
    EXPECT_EQ(bitmap_pointer[3 + 0 * locked_bitmap.stride], 4);
    EXPECT_EQ(bitmap_pointer[0 + 1 * locked_bitmap.stride], 6);
    EXPECT_EQ(bitmap_pointer[1 + 1 * locked_bitmap.stride], 7);
    EXPECT_EQ(bitmap_pointer[2 + 1 * locked_bitmap.stride], 8);
    EXPECT_EQ(bitmap_pointer[3 + 1 * locked_bitmap.stride], 9);
    EXPECT_EQ(bitmap_pointer[0 + 2 * locked_bitmap.stride], 11);
    EXPECT_EQ(bitmap_pointer[1 + 2 * locked_bitmap.stride], 12);
    EXPECT_EQ(bitmap_pointer[2 + 2 * locked_bitmap.stride], 13);
    EXPECT_EQ(bitmap_pointer[3 + 2 * locked_bitmap.stride], 14);
    EXPECT_EQ(bitmap_pointer[0 + 3 * locked_bitmap.stride], 16);
    EXPECT_EQ(bitmap_pointer[1 + 3 * locked_bitmap.stride], 17);
    EXPECT_EQ(bitmap_pointer[2 + 3 * locked_bitmap.stride], 18);
    EXPECT_EQ(bitmap_pointer[3 + 3 * locked_bitmap.stride], 19);
}

TEST(CziReader, ReadSubBlockWithJpxrCompressionTooSmallAndCheckResolutionProtocol)
{
    // arrange
    auto test_czi = CreateCziDocumentContainingOneSubblockJpgXrCompressedWhichIsTooSmall();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_jpgxr_bitmap_mismatch = true;
    auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";
    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0 + 0 * locked_bitmap.stride], 1);
    EXPECT_EQ(bitmap_pointer[1 + 0 * locked_bitmap.stride], 2);
    EXPECT_EQ(bitmap_pointer[2 + 0 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[3 + 0 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[0 + 1 * locked_bitmap.stride], 3);
    EXPECT_EQ(bitmap_pointer[1 + 1 * locked_bitmap.stride], 4);
    EXPECT_EQ(bitmap_pointer[2 + 1 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[3 + 1 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[0 + 2 * locked_bitmap.stride], 5);
    EXPECT_EQ(bitmap_pointer[1 + 2 * locked_bitmap.stride], 6);
    EXPECT_EQ(bitmap_pointer[2 + 2 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[3 + 2 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[0 + 3 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[1 + 3 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[2 + 3 * locked_bitmap.stride], 0);
    EXPECT_EQ(bitmap_pointer[3 + 3 * locked_bitmap.stride], 0);
}

TEST(CziReader, ReadSubBlockWithJpxrCompressionTooSmallDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockJpgXrCompressedWhichIsTooSmall();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_jpgxr_bitmap_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), logic_error);
}

TEST(CziReader, ReadSubBlockWithJpxrCompressionTooLargeDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockJpgXrCompressedWhichIsTooLarge();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_jpgxr_bitmap_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), logic_error);
}

TEST(CziReader, ReadSubBlockWithJpxrCompressionWhichHasWrongPixeltypeAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockJpgXrCompressedWrongPixelType();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_jpgxr_bitmap_mismatch = true;
    const auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 5) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 5) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray16) << "Incorrect pixel type";

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    for (int y = 0; y < 5; ++y)
    {
        const uint16_t* bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride);
        for (int x = 0; x < 5; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], static_cast<uint16_t>(1 + x + y * 5));
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd0CompressionTooSmallDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooSmall();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}

TEST(CziReader, ReadSubBlockWithZstd0CompressionTooLargeDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooLarge();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}

TEST(CziReader, ReadSubBlockWithZstd0CompressionTooSmallEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooSmall();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;
    const auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<uint8_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0 + 0 * locked_bitmap.stride], 1);
    EXPECT_EQ(bitmap_pointer[1 + 0 * locked_bitmap.stride], 2);
    EXPECT_EQ(bitmap_pointer[2 + 0 * locked_bitmap.stride], 3);
    EXPECT_EQ(bitmap_pointer[3 + 0 * locked_bitmap.stride], 4);
    EXPECT_EQ(bitmap_pointer[0 + 1 * locked_bitmap.stride], 5);
    EXPECT_EQ(bitmap_pointer[1 + 1 * locked_bitmap.stride], 6);

    // and the remainder has to be zero-filled
    for (int y = 1; y < 4; ++y)
    {
        bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride;
        for (int x = y == 1 ? 2 : 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], 0);
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd0CompressionTooLargeEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooLarge();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;
    const auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    for (int y = 0; y < 4; ++y)
    {
        const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride;
        for (int x = 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], y * 4 + x + 1);
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionTooSmallDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooSmall();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionTooLargeDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooLarge();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionTooSmallEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooSmall();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;
    const auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<uint8_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0 + 0 * locked_bitmap.stride], 1);
    EXPECT_EQ(bitmap_pointer[1 + 0 * locked_bitmap.stride], 2);
    EXPECT_EQ(bitmap_pointer[2 + 0 * locked_bitmap.stride], 3);
    EXPECT_EQ(bitmap_pointer[3 + 0 * locked_bitmap.stride], 4);
    EXPECT_EQ(bitmap_pointer[0 + 1 * locked_bitmap.stride], 5);
    EXPECT_EQ(bitmap_pointer[1 + 1 * locked_bitmap.stride], 6);

    // and the remainder has to be zero-filled
    for (int y = 1; y < 4; ++y)
    {
        bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride;
        for (int x = y == 1 ? 2 : 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], 0);
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionTooLargeEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooLarge();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;
    auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8) << "Incorrect pixel type";

    const ScopedBitmapLockerSP locked_bitmap{ bitmap };
    for (int y = 0; y < 4; ++y)
    {
        const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride;
        for (int x = 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], y * 4 + x + 1);
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionWithHiLoBytePackTooSmallEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooSmallWithHiLoBytePack();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;
    auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray16) << "Incorrect pixel type";

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint16_t* bitmap_pointer = static_cast<const uint16_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0], 1);
    EXPECT_EQ(bitmap_pointer[1], 2);
    EXPECT_EQ(bitmap_pointer[2], 3);
    EXPECT_EQ(bitmap_pointer[3], 4);
    bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + locked_bitmap.stride);
    EXPECT_EQ(bitmap_pointer[0], 5);
    EXPECT_EQ(bitmap_pointer[1], 6);

    // and the remainder has to be zero-filled
    for (int y = 1; y < 4; ++y)
    {
        bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride);
        for (int x = y == 1 ? 2 : 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], 0);
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionWithHiLoBytePackTooLargeEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooLargeWithHiLoBytePack();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;
    const auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray16) << "Incorrect pixel type";


    const ScopedBitmapLockerSP locked_bitmap{ bitmap };
    for (int y = 0; y < 4; ++y)
    {
        const uint16_t* bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride);
        for (int x = 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], y * 4 + x + 1);
        }
    }
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionWithHiLoBytePackTooSmallDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooSmallWithHiLoBytePack();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}

TEST(CziReader, ReadSubBlockWithZstd1CompressionWithHiLoBytePackTooLargeDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd1CompressedWhichIsTooLargeWithHiLoBytePack();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}

TEST(CziReader, CreateBitmapFromSubBlockDataUncompressedMatchesCreateBitmapFromSubBlock)
{
    // arrange
    const auto test_czi = CreateCziDocumentOneSubblock4x4Gray8();
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    const auto sub_block = reader->ReadSubBlock(0);
    const auto& sub_block_info = sub_block->GetSubBlockInfo();

    size_t data_size = 0;
    const auto raw_data = sub_block->GetRawData(ISubBlock::MemBlkType::Data, &data_size);

    // act
    const auto bitmap_from_sub_block = sub_block->CreateBitmap();
    const auto bitmap_from_data = CreateBitmapFromSubBlockData(
        sub_block_info.GetCompressionMode(),
        raw_data.get(),
        data_size,
        sub_block_info.pixelType,
        sub_block_info.physicalSize.w,
        sub_block_info.physicalSize.h);

    // assert
    EXPECT_TRUE(AreBitmapDataEqual(bitmap_from_sub_block, bitmap_from_data));
}

TEST(CziReader, CreateBitmapFromSubBlockDataUncompressedTooShortEnableResolutionAndCheckZeroFill)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockWhichIsTooShort();
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    const auto sub_block = reader->ReadSubBlock(0);
    const auto& sub_block_info = sub_block->GetSubBlockInfo();

    size_t data_size = 0;
    const auto raw_data = sub_block->GetRawData(ISubBlock::MemBlkType::Data, &data_size);

    CreateBitmapOptions options;
    options.handle_uncompressed_data_size_mismatch = true;

    // act
    const auto bitmap = CreateBitmapFromSubBlockData(
        sub_block_info.GetCompressionMode(),
        raw_data.get(),
        data_size,
        sub_block_info.pixelType,
        sub_block_info.physicalSize.w,
        sub_block_info.physicalSize.h,
        &options);

    // assert
    ASSERT_EQ(bitmap->GetWidth(), 4);
    ASSERT_EQ(bitmap->GetHeight(), 4);
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8);

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi);

    for (int y = 0; y < 4; ++y)
    {
        for (int x = 0; x < 4; ++x)
        {
            const int linear_index = x + y * 4;
            const uint8_t expected_value = linear_index <= 10 ? static_cast<uint8_t>(linear_index) : 0;
            EXPECT_EQ(bitmap_pointer[x + static_cast<size_t>(y) * locked_bitmap.stride], expected_value);
        }
    }
}

TEST(CziReader, CreateBitmapFromSubBlockDataUncompressedTooShortDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockWhichIsTooShort();
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    const auto sub_block = reader->ReadSubBlock(0);
    const auto& sub_block_info = sub_block->GetSubBlockInfo();

    size_t data_size = 0;
    const auto raw_data = sub_block->GetRawData(ISubBlock::MemBlkType::Data, &data_size);

    CreateBitmapOptions options;
    options.handle_uncompressed_data_size_mismatch = false;

    // act/assert
    EXPECT_THROW(
        CreateBitmapFromSubBlockData(
        sub_block_info.GetCompressionMode(),
        raw_data.get(),
        data_size,
        sub_block_info.pixelType,
        sub_block_info.physicalSize.w,
        sub_block_info.physicalSize.h,
        &options),
        logic_error);
}

// Reject a row size that cannot fit the bitmap's uint32_t stride field. Bgr48 uses six
// bytes per pixel, so width 715827883 requires 4294967298 bytes per row. A 32-bit
// multiplication would wrap this to 2, allowing the small payload below to pass the
// data-size check and produce a bitmap whose width exceeds its backing storage.
// Subsequent pixel operations, such as checksum calculation, could then access data
// beyond that buffer. Validation must reject the dimensions with CorruptedData before
// allocation or copying; the test needs only a small payload and does not access pixels.
TEST(CziReader, CreateBitmapFromSubBlockDataUncompressedRejectsStrideExceedingUint32)
{
    // arrange
    const uint32_t width = 715827883u;   // 715827883 * 6 (Bgr48) == 4294967298 > UINT32_MAX
    const uint32_t height = 1u;
    static const uint8_t dummy_payload[] = { 0, 0, 0, 0, 0, 0, 0, 0 };

    // act/assert
    EXPECT_THROW(
        CreateBitmapFromSubBlockData(
        CompressionMode::UnCompressed,
        dummy_payload,
        sizeof(dummy_payload),
        PixelType::Bgr48,
        width,
        height),
        LibCZICZIParseException);

    // additionally verify the specific error-code reported by the guard.
    bool threw_corrupted_data = false;
    try
    {
        CreateBitmapFromSubBlockData(
            CompressionMode::UnCompressed,
            dummy_payload,
            sizeof(dummy_payload),
            PixelType::Bgr48,
            width,
            height);
    }
    catch (const LibCZICZIParseException& exception)
    {
        threw_corrupted_data = (exception.GetErrorCode() == LibCZICZIParseException::ErrorCode::CorruptedData);
    }

    EXPECT_TRUE(threw_corrupted_data) << "Expected LibCZICZIParseException with ErrorCode::CorruptedData for the oversized stride.";
}

// Zero width or height must be rejected as corrupted data before calculating the
// data size or copying pixels, consistently with the compressed bitmap paths.
TEST(CziReader, CreateBitmapFromSubBlockDataUncompressedRejectsZeroDimensions)
{
    static const uint8_t dummy_payload[] = { 0, 0, 0, 0, 0, 0, 0, 0 };

    EXPECT_THROW(
        CreateBitmapFromSubBlockData(
        CompressionMode::UnCompressed, dummy_payload, sizeof(dummy_payload), PixelType::Gray8, 0, 16),
        LibCZICZIParseException);
    EXPECT_THROW(
        CreateBitmapFromSubBlockData(
        CompressionMode::UnCompressed, dummy_payload, sizeof(dummy_payload), PixelType::Gray8, 16, 0),
        LibCZICZIParseException);
}

namespace
{
    class UncompressedGeometrySubBlock : public ISubBlock
    {
    public:
        SubBlockInfo info{};
        shared_ptr<array<uint8_t, 8>> bytes = make_shared<array<uint8_t, 8>>(
            array<uint8_t, 8>{{1, 2, 3, 4, 5, 6, 7, 8}});
        size_t data_size;

        UncompressedGeometrySubBlock(PixelType type, uint32_t width, uint32_t height, size_t size = 8)
            : data_size(size)
        {
            info.compressionModeRaw = 0;
            info.pixelType = type;
            info.physicalSize = IntSize{ width, height };
        }

        const SubBlockInfo& GetSubBlockInfo() const override { return info; }
        shared_ptr<const void> GetRawData(MemBlkType, size_t* size) const override
        {
            if (size != nullptr) *size = data_size;
            return shared_ptr<const void>(bytes, bytes->data());
        }
        void DangerousGetRawData(MemBlkType, const void*& ptr, size_t& size) const override
        {
            ptr = bytes->data();
            size = data_size;
        }
        shared_ptr<IBitmapData> CreateBitmap(const CreateBitmapOptions* options = nullptr) override
        {
            return libCZI::CreateBitmapFromSubBlock(this, options);
        }
    };
}

TEST(CziReader, UncompressedInvalidGeometryAcrossEntryPoints)
{
    struct Geometry { uint32_t width; uint32_t height; };
    vector<Geometry> geometries{ {715827883u, 1u}, {0u, 16u}, {16u, 0u} };
    if (sizeof(size_t) == 4) geometries.push_back({ 65536u, 65536u });
    for (const auto& geometry : geometries)
    {
        SCOPED_TRACE(geometry.width);
        SCOPED_TRACE(geometry.height);
        UncompressedGeometrySubBlock block(PixelType::Bgr48, geometry.width, geometry.height);
        for (bool handle_mismatch : {false, true})
        {
            SCOPED_TRACE(handle_mismatch);
            CreateBitmapOptions options;
            options.handle_uncompressed_data_size_mismatch = handle_mismatch;
            for (bool from_sub_block : {false, true})
            {
                SCOPED_TRACE(from_sub_block);
                try
                {
                    if (from_sub_block) block.CreateBitmap(&options);
                    else CreateBitmapFromSubBlockData(CompressionMode::UnCompressed,
                        block.bytes->data(), block.data_size, block.info.pixelType,
                        geometry.width, geometry.height, &options);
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

TEST(CziReader, UncompressedSmallBitmapAcrossEntryPoints)
{
    for (size_t size : {4u, 6u, 8u})
    {
        SCOPED_TRACE(size);
        UncompressedGeometrySubBlock block(PixelType::Gray8, 3, 2, size);
        for (bool handle_mismatch : {false, true})
        {
            SCOPED_TRACE(handle_mismatch);
            CreateBitmapOptions options;
            options.handle_uncompressed_data_size_mismatch = handle_mismatch;
            for (bool from_sub_block : {false, true})
            {
                SCOPED_TRACE(from_sub_block);
                auto decode = [&]()
                    {
                        return from_sub_block ? block.CreateBitmap(&options) :
                            CreateBitmapFromSubBlockData(CompressionMode::UnCompressed,
                                block.bytes->data(), size, PixelType::Gray8, 3, 2, &options);
                    };
                if (size < 6 && !handle_mismatch)
                {
                    EXPECT_THROW(decode(), logic_error);
                    continue;
                }

                auto bitmap = decode();
                ASSERT_TRUE(bitmap);
                EXPECT_EQ(bitmap->GetWidth(), 3u);
                EXPECT_EQ(bitmap->GetHeight(), 2u);
                const ScopedBitmapLockerSP lock(bitmap);
                const auto bytes = static_cast<const uint8_t*>(lock.ptrDataRoi);
                for (size_t y = 0; y < 2; ++y)
                    for (size_t x = 0; x < 3; ++x)
                    {
                        const auto index = y * 3 + x;
                        EXPECT_EQ(bytes[y * lock.stride + x], index < size ? index + 1 : 0);
                    }
            }
        }
    }
}

TEST(CziReader, CreateBitmapFromSubBlockDataZstd0TooSmallEnableResolutionAndCheckZeroFill)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockZstd0CompressedWhichIsTooSmall();
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    const auto sub_block = reader->ReadSubBlock(0);
    const auto& sub_block_info = sub_block->GetSubBlockInfo();

    size_t data_size = 0;
    const auto raw_data = sub_block->GetRawData(ISubBlock::MemBlkType::Data, &data_size);

    CreateBitmapOptions options;
    options.handle_zstd_data_size_mismatch = true;

    // act
    const auto bitmap = CreateBitmapFromSubBlockData(
        sub_block_info.GetCompressionMode(),
        raw_data.get(),
        data_size,
        sub_block_info.pixelType,
        sub_block_info.physicalSize.w,
        sub_block_info.physicalSize.h,
        &options);

    // assert
    ASSERT_EQ(bitmap->GetWidth(), 4);
    ASSERT_EQ(bitmap->GetHeight(), 4);
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray8);

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint8_t* bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi);

    EXPECT_EQ(bitmap_pointer[0 + 0 * locked_bitmap.stride], 1);
    EXPECT_EQ(bitmap_pointer[1 + 0 * locked_bitmap.stride], 2);
    EXPECT_EQ(bitmap_pointer[2 + 0 * locked_bitmap.stride], 3);
    EXPECT_EQ(bitmap_pointer[3 + 0 * locked_bitmap.stride], 4);
    EXPECT_EQ(bitmap_pointer[0 + 1 * locked_bitmap.stride], 5);
    EXPECT_EQ(bitmap_pointer[1 + 1 * locked_bitmap.stride], 6);

    for (int y = 1; y < 4; ++y)
    {
        bitmap_pointer = static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride;
        for (int x = y == 1 ? 2 : 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], 0);
        }
    }
}

TEST(CziReader, ReadSubBlockWithNegativeDimensionCountIsRejectedCleanly)
{
    // Verifies that a sub-block with a negative DimensionCount is rejected.
    // The value is read as a signed 32-bit integer. If it bypasses the upper-bound
    // check and is used to calculate the byte count for a read into the fixed-size
    // stack buffer 'subBlckSegment', conversion to size_t can produce a count that
    // exceeds the buffer.
    //
    // The test uses a malformed binary fixture stored with the test data and
    // exercises the reader through its public API. Opening the file should succeed;
    // reading the malformed sub-block should throw LibCZICZIParseException with the
    // CorruptedData error code.

    // CreateStreamFromMemory expects a shared_ptr, but this fixture has static
    // storage duration and must not be deleted. The no-op deleter leaves its
    // lifetime independent of the shared_ptr.
    auto buffer = shared_ptr<const void>(TestCziData::czi_with_negative_dimension_count, [](const void*) {});
    auto stream = CreateStreamFromMemory(buffer, 3712);

    // act: opening the reader on the untrusted bytes must succeed - the
    // vulnerable code is reached only per sub-block, in ReadSubBlock.
    auto reader = CreateCZIReader();
    ASSERT_NO_THROW(reader->Open(stream));

    vector<int> sub_block_indices;
    reader->EnumerateSubBlocks([&](int index, const SubBlockInfo&) -> bool
        {
            sub_block_indices.push_back(index);
            return true;
        });
    ASSERT_FALSE(sub_block_indices.empty()) << "fixture is expected to declare at least one sub-block";

    // assert: reading the malformed sub-block(s) is rejected with the typed
    // parse exception, and never crashes / corrupts the stack.
    bool rejected_with_parse_exception = false;
    for (const int index : sub_block_indices)
    {
        try
        {
            reader->ReadSubBlock(index);
        }
        catch (const LibCZICZIParseException& exception)
        {
            EXPECT_EQ(exception.GetErrorCode(), LibCZICZIParseException::ErrorCode::CorruptedData);
            rejected_with_parse_exception = true;
        }
    }

    EXPECT_TRUE(rejected_with_parse_exception)
        << "expected the negative-DimensionCount sub-block to be rejected with a LibCZICZIParseException";
}

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
TEST(CziReader, ReadSubBlockWithChunkedCompressionWithHiLoBytePackTooLargeEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockChunkedCompressedWhichIsTooLargeWithHiLoBytePack();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_chunked_compression_data_size_mismatch = true;
    const auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray16) << "Incorrect pixel type";


    const ScopedBitmapLockerSP locked_bitmap{ bitmap };
    for (int y = 0; y < 4; ++y)
    {
        const uint16_t* bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride);
        for (int x = 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], y * 4 + x + 1);
        }
    }
}
#endif

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
TEST(CziReader, ReadSubBlockWithChunkedCompressionWithHiLoBytePackTooSmallEnableResolutionAndCheckResolutionProtocol)
{
    // arrange
    auto test_czi = CreateCziDocumentContainingOneSubblockChunkedCompressedWhichIsTooSmallWithHiLoBytePack();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_chunked_compression_data_size_mismatch = true;
    auto bitmap = sub_block->CreateBitmap(&options);
    ASSERT_EQ(bitmap->GetWidth(), 4) << "Incorrect width";
    ASSERT_EQ(bitmap->GetHeight(), 4) << "Incorrect height";
    ASSERT_EQ(bitmap->GetPixelType(), PixelType::Gray16) << "Incorrect pixel type";

    ScopedBitmapLockerSP locked_bitmap{ bitmap };
    const uint16_t* bitmap_pointer = static_cast<const uint16_t*>(locked_bitmap.ptrDataRoi);
    EXPECT_EQ(bitmap_pointer[0], 1);
    EXPECT_EQ(bitmap_pointer[1], 2);
    EXPECT_EQ(bitmap_pointer[2], 3);
    EXPECT_EQ(bitmap_pointer[3], 4);
    bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + locked_bitmap.stride);
    EXPECT_EQ(bitmap_pointer[0], 5);
    EXPECT_EQ(bitmap_pointer[1], 6);

    // and the remainder has to be zero-filled
    for (int y = 1; y < 4; ++y)
    {
        bitmap_pointer = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(locked_bitmap.ptrDataRoi) + static_cast<size_t>(y) * locked_bitmap.stride);
        for (int x = y == 1 ? 2 : 0; x < 4; ++x)
        {
            EXPECT_EQ(bitmap_pointer[x], 0);
        }
    }
}
#endif

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
TEST(CziReader, ReadSubBlockWithChunkedCompressionWithHiLoBytePackTooLargeDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockChunkedCompressedWhichIsTooLargeWithHiLoBytePack();

    // act
    auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_chunked_compression_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}
#endif

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
TEST(CziReader, ReadSubBlockWithChunkedCompressionWithHiLoBytePackTooSmallDisableResolutionAndCheckException)
{
    // arrange
    const auto test_czi = CreateCziDocumentContainingOneSubblockChunkedCompressedWhichIsTooSmallWithHiLoBytePack();

    // act
    const auto input_stream = CreateStreamFromMemory(get<0>(test_czi), get<1>(test_czi));
    const auto reader = CreateCZIReader();
    reader->Open(input_stream);

    // assert
    const auto sub_block = reader->ReadSubBlock(0);

    CreateBitmapOptions options;
    options.handle_chunked_compression_data_size_mismatch = false;
    EXPECT_THROW(sub_block->CreateBitmap(&options), exception);
}
#endif
