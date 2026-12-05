// SPDX-FileCopyrightText: 2025 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "SubblockAttachmentAccessor.h"
#include "libCZI.h"
#include "libCZI_Config_Internal.h"
#include "stdAllocator.h"
#include "utilities.h"
#include "bitmapData.h"

using namespace libCZI;
using namespace libCZI::detail;
using namespace std;

static const libCZI::GUID kGuidValidPixelMask{ 0xCBE3EA67, 0x5BFC, 0x492B, { 0xA1, 0x6A, 0xEC, 0xE3, 0x78, 0x03, 0x14, 0x48 } };

SubblockAttachmentAccessor::SubblockAttachmentAccessor(std::shared_ptr<libCZI::ISubBlock> sub_block, std::shared_ptr<libCZI::ISubBlockMetadata> sub_block_metadata)
    : sub_block_(std::move(sub_block)),
    sub_block_metadata_(std::move(sub_block_metadata))
{
    if (sub_block_metadata_->IsXmlValid())
    {
        std::wstring attachment_data_format;
        if (sub_block_metadata_->TryGetAttachmentDataFormat(&attachment_data_format) &&
            attachment_data_format == L"CHUNKCONTAINER")
        {
            has_chunk_container_ = true;
        }
    }
}

std::shared_ptr<libCZI::ISubBlockMetadata> SubblockAttachmentAccessor::GetSubBlockMetadata()
{
    return this->sub_block_metadata_;
}

bool SubblockAttachmentAccessor::HasChunkContainer() const
{
    return this->has_chunk_container_;
}

bool SubblockAttachmentAccessor::EnumerateChunksInChunkContainer(const std::function<bool(int index, const ChunkInfo& info)>& functor_enum) const
{
    if (!this->has_chunk_container_)
    {
        throw LibCZIException("Subblock does not have a chunk container.");
    }

    // the minimal size is 21 bytes: Guid (16 bytes) + size (4 bytes) + 1 byte payload
    const std::uint8_t* attachment_data;
    size_t size_attachment_data;
    this->sub_block_->DangerousGetRawData(ISubBlock::MemBlkType::Attachment, attachment_data, size_attachment_data);
    if (attachment_data == nullptr || size_attachment_data < 21)
    {
        throw LibCZIException("Invalid attachment data in sub-block or no attachment present.");
    }

    // 'offset' is deliberately 64-bit: every offset/size computation below must be evaluated in
    // 64-bit arithmetic so that a file-supplied 'chunk_info.size' close to UINT32_MAX cannot make
    // the bounds arithmetic wrap around before it is compared against 'size_attachment_data'.
    std::uint64_t offset = 0;
    bool chunk_delivered = false;

    for (int index = 0;;++index)
    {
        ChunkInfo chunk_info;

        // Read the GUID (16 bytes)
        memcpy(&chunk_info.guid, attachment_data, 16);
        Utilities::ConvertGuidToHostByteOrder(&chunk_info.guid);
        attachment_data += 16;

        // Read the size (4 bytes)
        memcpy(&chunk_info.size, attachment_data, 4);
        Utilities::ConvertUint32ToHostByteOrder(&chunk_info.size);
        attachment_data += 4;

        // is sufficient data available?
        if (size_attachment_data < offset + 20 + chunk_info.size)
        {
            throw LibCZICZIParseException("Corrupted chunk data.", LibCZICZIParseException::ErrorCode::CorruptedData);
        }

        // The check above guarantees offset + 20 <= size_attachment_data <= INT32_MAX, so the cast cannot truncate.
        chunk_info.offset = static_cast<std::uint32_t>(offset + 20);

        chunk_delivered = true;
        const bool b = functor_enum(index, chunk_info);
        if (b == false)
        {
            break;
        }

        offset += static_cast<std::uint64_t>(chunk_info.size) + 20;

        // if there are not at least 21 bytes left, we are done (note that we require at least 1 byte of payload!)
        if (size_attachment_data < offset + 21)
        {
            break;
        }

        attachment_data += chunk_info.size; // pointer is already past the 20-byte header
    }

    return chunk_delivered;
}

libCZI::SubBlockAttachmentMaskInfoGeneral SubblockAttachmentAccessor::GetValidPixelMaskFromChunkContainer() const
{
    if (!this->HasChunkContainer())
    {
        throw LibCZIException("Subblock does not have a chunk container.");
    }

    ChunkInfo chunk_info_valid_pixel_mask{};
    this->EnumerateChunksInChunkContainer(
        [&chunk_info_valid_pixel_mask](int /*index*/, const ChunkInfo& info)
        {
            if (info.guid == kGuidValidPixelMask)
            {
                chunk_info_valid_pixel_mask = info;
                return false; // stop enumeration
            }

            return true; // continue enumeration
        });

    // The mask payload starts with width, height and representation type. Reject a missing or
    // short chunk before those fields are read, so a truncated header cannot underflow
    // 'size_data' or be read past the attachment.
    constexpr std::uint32_t kValidPixelMaskHeaderSize = 3 * sizeof(std::uint32_t);
    if (chunk_info_valid_pixel_mask.guid != kGuidValidPixelMask ||
        chunk_info_valid_pixel_mask.size < kValidPixelMaskHeaderSize)
    {
        throw LibCZIException("Valid pixel mask chunk is missing or truncated.");
    }

    SubBlockAttachmentMaskInfoGeneral mask_info_general;
    size_t attachment_size = 0;
    shared_ptr<const void> spData = this->sub_block_->GetRawData(ISubBlock::MemBlkType::Attachment, &attachment_size);
    const std::uint64_t header_end = static_cast<std::uint64_t>(chunk_info_valid_pixel_mask.offset) + kValidPixelMaskHeaderSize;
    if (spData == nullptr || header_end > attachment_size)
    {
        throw LibCZIException("Valid pixel mask chunk header extends past the attachment.");
    }

    memcpy(&mask_info_general.width, static_cast<const uint8_t*>(spData.get()) + chunk_info_valid_pixel_mask.offset, sizeof(mask_info_general.width));
    Utilities::ConvertUint32ToHostByteOrder(&mask_info_general.width);
    memcpy(&mask_info_general.height, static_cast<const uint8_t*>(spData.get()) + chunk_info_valid_pixel_mask.offset + sizeof(uint32_t), sizeof(mask_info_general.height));
    Utilities::ConvertUint32ToHostByteOrder(&mask_info_general.height);
    memcpy(&mask_info_general.type_of_representation, static_cast<const uint8_t*>(spData.get()) + chunk_info_valid_pixel_mask.offset + 2 * sizeof(uint32_t), sizeof(mask_info_general.type_of_representation));
    Utilities::ConvertUint32ToHostByteOrder(&mask_info_general.type_of_representation);

    // create an aliasing shared_ptr that points to the correct offset
    mask_info_general.size_data = chunk_info_valid_pixel_mask.size - kValidPixelMaskHeaderSize;
    if (mask_info_general.size_data > 0)
    {
        mask_info_general.data = shared_ptr<const void>(spData, static_cast<const uint8_t*>(spData.get()) + chunk_info_valid_pixel_mask.offset + 3 * sizeof(uint32_t));
    }

    return mask_info_general;
}

/*static*/SubBlockAttachmentMaskInfoUncompressedBitonalBitmap ISubBlockAttachmentAccessor::GetValidPixelMaskAsUncompressedBitonalBitmap(const ISubBlockAttachmentAccessor* accessor)
{
    const auto mask_info_general = accessor->GetValidPixelMaskFromChunkContainer();
    if (mask_info_general.type_of_representation != 0)
    {
        throw LibCZIException("Valid pixel mask is not an uncompressed bitonal bitmap.");
    }

    SubBlockAttachmentMaskInfoUncompressedBitonalBitmap mask_info_uncompressed_bitonal_bitmap;
    mask_info_uncompressed_bitonal_bitmap.width = mask_info_general.width;
    mask_info_uncompressed_bitonal_bitmap.height = mask_info_general.height;
    if (mask_info_general.size_data < 4)
    {
        throw LibCZIException("Invalid uncompressed bitonal bitmap pixel mask ");
    }

    // The stride may follow an odd-sized preceding chunk, so it is not necessarily aligned.
#if LIBCZI_SIGBUS_ON_UNALIGNEDINTEGERS
    memcpy(&mask_info_uncompressed_bitonal_bitmap.stride, mask_info_general.data.get(), sizeof(mask_info_uncompressed_bitonal_bitmap.stride));
#else
    mask_info_uncompressed_bitonal_bitmap.stride = *reinterpret_cast<const std::uint32_t*>(static_cast<const uint8_t*>(mask_info_general.data.get()));
#endif
    Utilities::ConvertUint32ToHostByteOrder(&mask_info_uncompressed_bitonal_bitmap.stride);
    mask_info_uncompressed_bitonal_bitmap.size_data = mask_info_general.size_data - sizeof(uint32_t);
    if (mask_info_uncompressed_bitonal_bitmap.size_data > 0)
    {
        mask_info_uncompressed_bitonal_bitmap.data = shared_ptr<const void>(mask_info_general.data,static_cast<const uint8_t*>(mask_info_general.data.get()) +  sizeof(uint32_t));
    }

    return mask_info_uncompressed_bitonal_bitmap;
}

/*static*/std::shared_ptr<libCZI::IBitonalBitmapData> ISubBlockAttachmentAccessor::CreateBitonalBitmapFromMaskInfo(const ISubBlockAttachmentAccessor* accessor)
{
    const SubBlockAttachmentMaskInfoUncompressedBitonalBitmap mask_info = accessor->GetValidPixelMaskAsUncompressedBitonalBitmap();

    if (mask_info.width == 0 || mask_info.height == 0)
    {
        throw LibCZIException("Invalid dimensions for uncompressed bitonal bitmap.");
    }

    const uint32_t minimal_stride = mask_info.width / 8 + (mask_info.width % 8 != 0); // ceil(width / 8) without wrapping when width is near UINT32_MAX
    if (mask_info.stride < minimal_stride)
    {
        throw LibCZIException("Invalid stride for uncompressed bitonal bitmap.");
    }

    uint64_t minimal_size = (mask_info.height - 1) * static_cast<uint64_t>(mask_info.stride) + minimal_stride;
    if (mask_info.size_data < minimal_size)
    {
        throw LibCZIException("Insufficient size of uncompressed bitonal bitmap pixel mask data.");
    }
    
    // Create a new bitonal bitmap data object (but using the existing data buffer!).
    CSharedPtrAllocator sharedPtrAllocator(mask_info.data); 
    auto bitonal_bitmap = CBitonalBitmapData<CSharedPtrAllocator>::Create(
                                                                    sharedPtrAllocator,
                                                                    mask_info.width,
                                                                    mask_info.height,
                                                                    mask_info.stride);
    return bitonal_bitmap;
}
