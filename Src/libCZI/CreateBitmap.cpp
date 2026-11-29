// SPDX-FileCopyrightText: 2017-2022 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "bitmapData.h"
#include "Site.h"
#include "libCZI.h"
#include "libCZI_exceptions.h"
#include "BitmapOperations.h"
#include "libCZI_Config_Internal.h"
#include "CziSubBlock.h"
#include "decoder_chunkedcompression.h"

#include "decoder_zstd.h"

#include <limits>
#include <string>
#include <stdexcept>

using namespace libCZI;
using namespace libCZI::detail;

namespace
{
    /// Calculate the row stride in bytes for uncompressed bitmap data and validate its dimensions.
    /// Rows in the source data have no padding, so the stride is width times bytes per pixel.
    /// Compute this product in size_t arithmetic and check that it fits the bitmap's uint32_t
    /// stride field. For example, Bgr48 uses six bytes per pixel: a width of 715827883 requires
    /// 4294967298 bytes per row, whereas a 32-bit multiplication would wrap to 2. Using that
    /// wrapped stride would produce a bitmap whose reported width exceeds its backing storage,
    /// allowing subsequent pixel operations to read or write beyond the buffer.
    ///
    /// As in the zstd and chunked-compression decoders, reject zero dimensions and unrepresentable
    /// strides. Also check that height times stride fits size_t before callers calculate the total
    /// source data size. These checks run before creating a bitmap descriptor, allocating memory,
    /// or copying pixels.
    ///
    /// \param  pixel_type  The pixel type of the bitmap.
    /// \param  width       The width of the bitmap, in pixels.
    /// \param  height      The height of the bitmap, in pixels.
    ///
    /// \exception  LibCZICZIParseException  Thrown (with ErrorCode::CorruptedData) if the dimensions
    ///                                      and pixel-type describe an invalid or out-of-range
    ///                                      bitmap geometry.
    ///
    /// \returns    The validated row-stride in bytes, guaranteed to be in the range [1, UINT32_MAX].
    std::uint32_t CalculateUncompressedStrideAndValidate(libCZI::PixelType pixel_type, std::uint32_t width, std::uint32_t height)
    {
        if (width == 0 || height == 0)
        {
            throw LibCZICZIParseException("width and height must be greater than zero.", LibCZICZIParseException::ErrorCode::CorruptedData);
        }

        // GetBytesPerPel throws std::invalid_argument for an unsupported pixel type;
        // all supported pixel types have a nonzero byte count.
        const std::size_t bytes_per_pixel = CziUtils::GetBytesPerPel(pixel_type);

        // Compute the line-size in size_t-wide arithmetic. Guard the multiply itself so it cannot
        // overflow size_t on platforms whose size_t is only 32-bit wide.
        if (static_cast<std::size_t>(width) > (std::numeric_limits<std::size_t>::max)() / bytes_per_pixel)
        {
            throw LibCZICZIParseException("Invalid bitmap width/pixel type: size overflow.", LibCZICZIParseException::ErrorCode::CorruptedData);
        }

        const std::size_t stride = static_cast<std::size_t>(width) * bytes_per_pixel;

        // Bitmap strides are stored as uint32_t. Reject values that would be truncated
        // and make the descriptor's row width inconsistent with its backing storage.
        if (stride == 0 || stride > (std::numeric_limits<std::uint32_t>::max)())
        {
            throw LibCZICZIParseException("Invalid stride calculated from width and pixel type (overflows uint32_t).", LibCZICZIParseException::ErrorCode::CorruptedData);
        }

        // Callers multiply the validated stride by height to obtain the source data size.
        if (static_cast<std::size_t>(height) > (std::numeric_limits<std::size_t>::max)() / stride)
        {
            throw LibCZICZIParseException("Invalid bitmap height/stride: size overflow.", LibCZICZIParseException::ErrorCode::CorruptedData);
        }

        return static_cast<std::uint32_t>(stride);
    }

    std::shared_ptr<IDecoder> GetRequiredDecoder(ImageDecoderType type, const char* codec_name)
    {
        auto decoder = GetSite()->GetDecoder(type, nullptr);
        if (!decoder)
        {
            throw std::runtime_error(std::string("The site does not provide a decoder for ") + codec_name + ".");
        }

        return decoder;
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_Generic(
            const void* pv,
            size_t size,
            libCZI::PixelType pixelType,
            std::uint32_t width,
            std::uint32_t height,
            bool handle_bitmap_mismatch,
            ImageDecoderType decoder_type,
            const char* codec_name)
    {
        auto dec = GetRequiredDecoder(decoder_type, codec_name);
        if (!handle_bitmap_mismatch)
        {
            return dec->Decode(pv, size, pixelType, width, height);
        }
        else
        {
            // Decode using the dimensions and pixel type stored in the JPEG or JPEG XR payload.
            // The subblock metadata determines the final dimensions and pixel type.
            auto decoded_bitmap = dec->Decode(pv, size, nullptr, nullptr, nullptr);
            if (decoded_bitmap->GetWidth() == width &&
                decoded_bitmap->GetHeight() == height &&
                decoded_bitmap->GetPixelType() == pixelType)
            {
                return decoded_bitmap;
            }
            else
            {
                // Preserve the top-left origin when cropping or padding.
                auto adjusted_bitmap = CStdBitmapData::Create(pixelType, width, height);
                CBitmapOperations::Fill(adjusted_bitmap.get(), RgbFloatColor{ 0,0,0 });
                const ScopedBitmapLockerSP adjusted_bitmap_lock{ adjusted_bitmap };
                const ScopedBitmapLockerSP decoded_bitmap_lock{ decoded_bitmap };
                CBitmapOperations::CopyWithOffsetInfo copy_info;
                copy_info.xOffset = 0;
                copy_info.yOffset = 0;
                copy_info.srcPixelType = decoded_bitmap->GetPixelType();
                copy_info.srcPtr = decoded_bitmap_lock.ptrDataRoi;
                copy_info.srcStride = decoded_bitmap_lock.stride;
                copy_info.srcWidth = decoded_bitmap->GetWidth();
                copy_info.srcHeight = decoded_bitmap->GetHeight();
                copy_info.dstPixelType = pixelType;
                copy_info.dstPtr = adjusted_bitmap_lock.ptrDataRoi;
                copy_info.dstStride = adjusted_bitmap_lock.stride;
                copy_info.dstWidth = adjusted_bitmap->GetWidth();
                copy_info.dstHeight = adjusted_bitmap->GetHeight();
                copy_info.drawTileBorder = false;
                // The copy also converts to the declared pixel type when needed.
                // An unsupported conversion raises an exception.
                CBitmapOperations::CopyWithOffset(copy_info);
                return adjusted_bitmap;
            }
        }
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_JpgXr(
            const void* pv,
            size_t size,
            libCZI::PixelType pixelType,
            std::uint32_t width,
            std::uint32_t height,
            bool handle_jxr_bitmap_mismatch)
    {
        return CreateBitmapFromSubBlockData_Generic(
            pv,
            size,
            pixelType,
            width,
            height,
            handle_jxr_bitmap_mismatch,
            ImageDecoderType::JPXR_JxrLib,
            "JPEG XR");
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlock_JpgXr(ISubBlock* subBlk, bool handle_jxr_bitmap_mismatch)
    {
        const void* ptr;
        size_t size;
        subBlk->DangerousGetRawData(ISubBlock::MemBlkType::Data, ptr, size);
        const SubBlockInfo& sub_block_info = subBlk->GetSubBlockInfo();

        return CreateBitmapFromSubBlockData_JpgXr(ptr, size, sub_block_info.pixelType, sub_block_info.physicalSize.w, sub_block_info.physicalSize.h, handle_jxr_bitmap_mismatch);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_Jpg(
            const void* pv,
            size_t size,
            libCZI::PixelType pixelType,
            std::uint32_t width,
            std::uint32_t height,
            bool handle_jpg_bitmap_mismatch)
    {
        return CreateBitmapFromSubBlockData_Generic(
            pv,
            size,
            pixelType,
            width,
            height,
            handle_jpg_bitmap_mismatch,
            ImageDecoderType::Jpg,
            "JPEG");
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlock_Jpg(ISubBlock* subBlk, bool handle_jpg_bitmap_mismatch)
    {
        const void* ptr;
        size_t size;
        subBlk->DangerousGetRawData(ISubBlock::MemBlkType::Data, ptr, size);
        const SubBlockInfo& sub_block_info = subBlk->GetSubBlockInfo();

        return CreateBitmapFromSubBlockData_Jpg(ptr, size, sub_block_info.pixelType, sub_block_info.physicalSize.w, sub_block_info.physicalSize.h, handle_jpg_bitmap_mismatch);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_ZStd0(
            const void* pv,
            size_t size,
            libCZI::PixelType pixelType,
            std::uint32_t width,
            std::uint32_t height,
            bool handle_zstd_data_size_mismatch)
    {
        auto dec = GetRequiredDecoder(ImageDecoderType::ZStd0, "ZStd0");
        return dec->Decode(
                        pv,
                        size,
                        pixelType,
                        width,
                        height,
                        handle_zstd_data_size_mismatch ? CZstd0Decoder::kOption_handle_data_size_mismatch : nullptr);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlock_ZStd0(ISubBlock* subBlk, bool handle_zstd_data_size_mismatch)
    {
        const void* ptr;
        size_t size;
        subBlk->DangerousGetRawData(ISubBlock::MemBlkType::Data, ptr, size);
        return CreateBitmapFromSubBlockData_ZStd0(ptr, size, subBlk->GetSubBlockInfo().pixelType, subBlk->GetSubBlockInfo().physicalSize.w, subBlk->GetSubBlockInfo().physicalSize.h, handle_zstd_data_size_mismatch);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_ZStd1(
            const void* pv,
            size_t size,
            libCZI::PixelType pixelType,
            std::uint32_t width,
            std::uint32_t height,
            bool handle_zstd_data_size_mismatch)
    {
        auto dec = GetRequiredDecoder(ImageDecoderType::ZStd1, "ZStd1");
        return dec->Decode(
                        pv,
                        size,
                        pixelType,
                        width,
                        height,
                        handle_zstd_data_size_mismatch ? CZstd1Decoder::kOption_handle_data_size_mismatch : nullptr);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlock_ZStd1(ISubBlock* subBlk, bool handle_zstd_data_size_mismatch)
    {
        const void* ptr;
        size_t size;
        subBlk->DangerousGetRawData(ISubBlock::MemBlkType::Data, ptr, size);
        return CreateBitmapFromSubBlockData_ZStd1(ptr, size, subBlk->GetSubBlockInfo().pixelType, subBlk->GetSubBlockInfo().physicalSize.w, subBlk->GetSubBlockInfo().physicalSize.h, handle_zstd_data_size_mismatch);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_Uncompressed(
                                            const void* pv,
                                            size_t size,
                                            libCZI::PixelType pixelType,
                                            std::uint32_t width,
                                            std::uint32_t height,
                                            bool handle_uncompressed_data_size_mismatch)
    {
        // Uncompressed source rows have no padding. Validate their stride and total size
        // before allocating a destination bitmap or copying pixels.
        const std::uint32_t source_stride = CalculateUncompressedStrideAndValidate(pixelType, width, height);
        const size_t expected_size = static_cast<size_t>(source_stride) * height;

        if (expected_size <= size)
        {
            auto bitmap = CStdBitmapData::Create(pixelType, width, height);
            ScopedBitmapLockerSP locked_bitmap{ bitmap };
#if LIBCZI_ISBIGENDIANHOST
            if (CziUtils::IsPixelTypeEndianessAgnostic(pixelType))
            {
                CBitmapOperations::Copy(pixelType, pv, source_stride, pixelType, locked_bitmap.ptrDataRoi, locked_bitmap.stride, width, height, false);
            }
            else
            {
                CBitmapOperations::CopyConvertBigEndian(pixelType, pv, source_stride, locked_bitmap.ptrDataRoi, locked_bitmap.stride, width, height);
            }
#else
            CBitmapOperations::Copy(pixelType, pv, source_stride, pixelType, locked_bitmap.ptrDataRoi, locked_bitmap.stride, width, height, false);
#endif
            return bitmap;
        }
        else
        {
            if (!handle_uncompressed_data_size_mismatch)
            {
                throw std::logic_error("insufficient size of subblock");
            }

            // ok - according to the "resolution protocol" the bitmap is to be filled with zeroes
            auto bitmap = CStdBitmapData::Create(pixelType, width, height);
            auto lock = bitmap->Lock();
            size_t remaining_size = size;
            for (uint32_t y = 0; y < height; ++y)
            {
                uint8_t* destination = static_cast<uint8_t*>(lock.ptrDataRoi) + y * static_cast<size_t>(lock.stride);
                if (remaining_size > 0)
                {
                    const uint8_t* source = static_cast<const uint8_t*>(pv) + y * static_cast<size_t>(source_stride);
                    size_t copy_size = std::min(remaining_size, static_cast<size_t>(source_stride));
                    memcpy(destination, source, copy_size);
                    remaining_size -= copy_size;
                    if (remaining_size == 0)
                    {
                        std::memset(destination + copy_size, 0, static_cast<size_t>(source_stride) - copy_size);
                    }
                }
                else
                {
                    std::memset(destination, 0, source_stride);
                }
            }

            bitmap->Unlock();

#if LIBCZI_ISBIGENDIANHOST
            if (!CziUtils::IsPixelTypeEndianessAgnostic(pixelType))
            {
                return CBitmapOperations::ConvertToBigEndian(bitmap.get());
            }
#endif

            return bitmap;
        }
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlock_Uncompressed(ISubBlock* subBlk, bool handle_uncompressed_data_size_mismatch)
    {
        const auto& sub_block_info = subBlk->GetSubBlockInfo();

        // Uncompressed source rows have no padding. Validate their stride and total size
        // before exposing the source buffer through a bitmap descriptor or copying its pixels.
        const std::uint32_t stride = CalculateUncompressedStrideAndValidate(sub_block_info.pixelType, sub_block_info.physicalSize.w, sub_block_info.physicalSize.h);
        const size_t expected_size = static_cast<size_t>(stride) * sub_block_info.physicalSize.h;

        size_t size;
        auto sub_block_data = subBlk->GetRawData(ISubBlock::MemBlkType::Data, &size);

        if (expected_size <= size
#if LIBCZI_ISBIGENDIANHOST
            && CziUtils::IsPixelTypeEndianessAgnostic(subBlk->GetSubBlockInfo().pixelType)
#endif
            )
        {
            // only in this case (data is >= expected size, and on a big-endian host if the pixel type is endianness-agnostic)
            // we can directly use the data as bitmap data without copying or conversion
            CSharedPtrAllocator sharedPtrAllocator(sub_block_data);
            auto sb = CBitmapData<CSharedPtrAllocator>::Create(
                sharedPtrAllocator,
                sub_block_info.pixelType,
                sub_block_info.physicalSize.w,
                sub_block_info.physicalSize.h,
                stride);
            return sb;
        }
        else
        {
            return CreateBitmapFromSubBlockData_Uncompressed(
                sub_block_data.get(),
                size,
                sub_block_info.pixelType,
                sub_block_info.physicalSize.w,
                sub_block_info.physicalSize.h,
                handle_uncompressed_data_size_mismatch);
        }
    }

#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlockData_ChunkedExtensible(
                                                            const void* pv,
                                                            size_t size,
                                                            libCZI::PixelType pixelType,
                                                            std::uint32_t width,
                                                            std::uint32_t height,
                                                            bool handle_chunked_compression_data_size_mismatch)
    {
        auto dec = GetRequiredDecoder(ImageDecoderType::ChunkedCompression, "chunked compression");
        return dec->Decode(
                        pv,
                        size,
                        pixelType,
                        width,
                        height,
                        handle_chunked_compression_data_size_mismatch ? CChunkedCompressionDecoder::kOption_handle_data_size_mismatch : nullptr);
    }

    std::shared_ptr<libCZI::IBitmapData> CreateBitmapFromSubBlock_ChunkedExtensible(ISubBlock* subBlk, bool handle_chunked_compression_data_size_mismatch)
    {
        const void* ptr;
        size_t size;
        subBlk->DangerousGetRawData(ISubBlock::MemBlkType::Data, ptr, size);
        return CreateBitmapFromSubBlockData_ChunkedExtensible(ptr, size, subBlk->GetSubBlockInfo().pixelType, subBlk->GetSubBlockInfo().physicalSize.w, subBlk->GetSubBlockInfo().physicalSize.h, handle_chunked_compression_data_size_mismatch);
    }
#endif
}

std::shared_ptr<libCZI::IBitmapData> libCZI::CreateBitmapFromSubBlock(ISubBlock* subBlk, const CreateBitmapOptions* options)
{
    switch (subBlk->GetSubBlockInfo().GetCompressionMode())
    {
    case CompressionMode::Jpg:
        return CreateBitmapFromSubBlock_Jpg(subBlk, options != nullptr ? options->handle_jpg_bitmap_mismatch : true);
    case CompressionMode::JpgXr:
        return CreateBitmapFromSubBlock_JpgXr(subBlk, options != nullptr ? options->handle_jpgxr_bitmap_mismatch : true);
    case CompressionMode::Zstd0:
        return CreateBitmapFromSubBlock_ZStd0(subBlk, options != nullptr ? options->handle_zstd_data_size_mismatch : true);
    case CompressionMode::Zstd1:
        return CreateBitmapFromSubBlock_ZStd1(subBlk, options != nullptr ? options->handle_zstd_data_size_mismatch : true);
    case CompressionMode::UnCompressed:
        return CreateBitmapFromSubBlock_Uncompressed(subBlk, options != nullptr ? options->handle_uncompressed_data_size_mismatch : true);
#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
    case CompressionMode::ChunkedExtensible:
        return CreateBitmapFromSubBlock_ChunkedExtensible(subBlk, options != nullptr ? options->handle_chunked_compression_data_size_mismatch : true);
#endif
    default:    // silence warnings
        throw std::logic_error("The method or operation is not implemented.");
    }
}

std::shared_ptr<libCZI::IBitmapData> libCZI::CreateBitmapFromSubBlockData(
        libCZI::CompressionMode compression_mode,
        const void* pv,
        size_t size,
        libCZI::PixelType pixelType,
        std::uint32_t width,
        std::uint32_t height,
        const CreateBitmapOptions* options)
{
    if (pv == nullptr)
    {
        throw std::invalid_argument("The input data pointer is null.");
    }

    switch (compression_mode)
    {
    case CompressionMode::Jpg:
        return CreateBitmapFromSubBlockData_Jpg(pv, size, pixelType, width, height, options != nullptr ? options->handle_jpg_bitmap_mismatch : true);
    case CompressionMode::JpgXr:
        return CreateBitmapFromSubBlockData_JpgXr(pv, size, pixelType, width, height, options != nullptr ? options->handle_jpgxr_bitmap_mismatch : true);
    case CompressionMode::Zstd0:
        return CreateBitmapFromSubBlockData_ZStd0(pv, size, pixelType, width, height, options != nullptr ? options->handle_zstd_data_size_mismatch : true);
    case CompressionMode::Zstd1:
        return CreateBitmapFromSubBlockData_ZStd1(pv, size, pixelType, width, height, options != nullptr ? options->handle_zstd_data_size_mismatch : true);
    case CompressionMode::UnCompressed:
        return CreateBitmapFromSubBlockData_Uncompressed(pv, size, pixelType, width, height, options != nullptr ? options->handle_uncompressed_data_size_mismatch : true);
#if LIBCZI_EXPERIMENTAL_CHUNKED_COMPRESSION_AVAILABLE
    case CompressionMode::ChunkedExtensible:
        return CreateBitmapFromSubBlockData_ChunkedExtensible(pv, size, pixelType, width, height, options != nullptr ? options->handle_chunked_compression_data_size_mismatch : true);
#endif
    default:
        throw std::logic_error("The specified compression mode is not supported or implemented.");
    }
}
