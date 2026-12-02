// SPDX-FileCopyrightText: 2025 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "include_gtest.h"
#include <gmock/gmock.h>
#include "inc_libCZI.h"
#include "MemOutputStream.h"
#include "utils.h"
#include <codecvt>
#include <locale>

using namespace libCZI;
using namespace std;

namespace
{
    class MockSubBlockOnlyAttachment : public ISubBlock
    {
    public:
        const SubBlockInfo& GetSubBlockInfo() const override
        {
            ADD_FAILURE() << "GetSubBlockInfo() must not be called on MockSubBlockOnlyAttachment.";
            return dummy_info_;
        }

        std::shared_ptr<const void> GetRawData(MemBlkType type, size_t* ptrSize) const override
        {
            auto buffer_and_size = this->BufferFor(type);
            if (ptrSize)
            {
                *ptrSize = std::get<1>(buffer_and_size);
            }

            return get<0>(buffer_and_size);
        }

        void DangerousGetRawData(MemBlkType type, const void*& ptr, size_t& size) const override
        {
            auto buffer_and_size = this->BufferFor(type);
            ptr = get<0>(buffer_and_size).get();
            size = get<1>(buffer_and_size);
        }

        std::shared_ptr<IBitmapData> CreateBitmap(const CreateBitmapOptions* /*options*/) override
        {
            ADD_FAILURE() << "CreateBitmap() must not be called on MockSubBlockOnlyAttachment.";
            return {}; // nullptr
        }

        void SetBuffer(MemBlkType t, const vector<std::uint8_t>& bytes)
        {
            auto buffer = shared_ptr<void>(malloc(bytes.size()), free);
            memcpy(buffer.get(), bytes.data(), bytes.size());
            switch (t)
            {
            case Metadata:
                this->metadata_ = buffer;
                this->size_metadata_ = bytes.size();
                break;
            case Data:
                this->data_ = buffer;
                this->size_data_ = bytes.size();
                break;
            case Attachment:
                this->attachment_ = buffer;
                this->size_attachment_ = bytes.size();
                break;
            default:
                throw runtime_error("invalid memory block type");
            }
        }
    private:
        tuple<shared_ptr<const void>, size_t> BufferFor(MemBlkType t) const
        {
            switch (t)
            {
            case Metadata:   return make_tuple(this->metadata_, this->size_metadata_);
            case Data:       return make_tuple(this->data_, this->size_data_);
            case Attachment: return make_tuple(this->attachment_, this->size_attachment_);
            }

            throw runtime_error("invalid memory block type");
        }

        shared_ptr<const void> metadata_;
        size_t size_metadata_{ 0 };
        shared_ptr<const void> data_;
        size_t size_data_{ 0 };
        shared_ptr<const void> attachment_;
        size_t size_attachment_{ 0 };
        SubBlockInfo dummy_info_{}; // used only to satisfy reference return when erroring
    };
}

TEST(SubBlockAttachment, BasicTest)
{
    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
            1, 0, 0, 0,
            42
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);

    vector<ISubBlockAttachmentAccessor::ChunkInfo> chunks;
    sub_block_metadata_accessor->EnumerateChunksInChunkContainer(
        [&chunks](int index, const ISubBlockAttachmentAccessor::ChunkInfo& info)
        {
            (void)index;
            chunks.push_back(info);
            return true; // continue enumeration
        });

    ASSERT_EQ(chunks.size(), 1);
    ASSERT_EQ(chunks[0].offset, 20);
    const GUID g{ 0x04030201, 0x0605, 0x0807, { 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10 } };
    ASSERT_EQ(chunks[0].guid, g);
}

TEST(SubBlockAttachment, InvalidChunkContainer1Test)
{
    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            // this is too short to be a valid chunk container
            1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
            1 , 0 , 0 ,0
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);

    vector<ISubBlockAttachmentAccessor::ChunkInfo> chunks;

    EXPECT_THROW(
        sub_block_metadata_accessor->EnumerateChunksInChunkContainer(
        [&chunks](int index, const ISubBlockAttachmentAccessor::ChunkInfo& info)
        {
            (void)index;
            chunks.push_back(info);
            return true; // continue enumeration
        }),
        libCZI::LibCZIException
    );
}

TEST(SubBlockAttachment, ChunkSizeUint32WraparoundIsRejectedTest)
{
    // Verifies that chunk bounds validation rejects a payload size that would wrap
    // the bounds calculation in 32-bit unsigned arithmetic.
    //
    // For a declared size of 0xFFFFFFF0, the expression
    // 'offset + 20 + chunk_info.size' evaluates to 4 when offset is zero. A check
    // against that wrapped value could accept a buffer larger than 4 bytes, even
    // though the chunk claims a payload of nearly 4 GiB. The chunk must be rejected
    // before it is delivered to the enumeration callback.
    //
    // The buffer is the minimum legal chunk-container size (21 bytes) and does not
    // contain the declared payload. This keeps the test focused on rejecting the
    // invalid size without requiring a large allocation or reading beyond the buffer.
    // Without the bounds check, the callback would be invoked and the test would fail.

    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            // arbitrary (non-mask) chunk GUID (16 bytes)
            1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
            // declared chunk payload size = 0xFFFFFFF0 (the value that wraps the 32-bit bounds check)
            0xF0, 0xFF, 0xFF, 0xFF,
            // one payload byte -> total buffer is exactly the 21-byte minimum
            0x00,
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);

    // The invalid chunk size must be rejected before the callback is invoked.
    bool functor_called = false;
    EXPECT_THROW(
        sub_block_metadata_accessor->EnumerateChunksInChunkContainer(
        [&functor_called](int /*index*/, const ISubBlockAttachmentAccessor::ChunkInfo& /*info*/)
        {
            functor_called = true;
            return true; // continue enumeration
        }),
        libCZI::LibCZICZIParseException
    );

    // The fix rejects the corrupt chunk size before ever delivering a chunk.
    EXPECT_FALSE(functor_called);
}

TEST(SubBlockAttachment, TruncatedValidPixelMaskHeaderIsRejected)
{
    // A declared payload shorter than the 12-byte mask header (width, height, representation)
    // must be rejected before those fields are read. The attachment ends at the declared
    // payload, so reading the header without this check would run past the buffer and the
    // subsequent size subtraction would underflow.
    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            0x67, 0xea, 0xe3, 0xcb, 0xfc, 0x5b, 0x2b, 0x49, 0xA1, 0x6A, 0xEC, 0xE3, 0x78, 0x03, 0x14, 0x48,
            4, 0, 0, 0, // declared payload size, less than the 12-byte header
            1, 2, 3, 4  // four payload bytes; the attachment ends here
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);
    EXPECT_THROW(sub_block_metadata_accessor->GetValidPixelMaskFromChunkContainer(), LibCZIException);
    EXPECT_THROW(sub_block_metadata_accessor->CreateBitonalBitmapFromMaskInfo(), LibCZIException);
}

TEST(SubBlockAttachment, GetValidPixelMaskFromChunkContainerScenario1Test)
{
    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            0x67, 0xea, 0xe3, 0xcb, 0xfc, 0x5b, 0x2b, 0x49, 0xA1, 0x6A, 0xEC, 0xE3, 0x78, 0x03, 0x14, 0x48,
            12, 0, 0, 0,
            22, 0, 0, 0, // width
            23, 0, 0, 0, // height
            0,  0, 0, 0, // type of representation 
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);

    const auto mask_info = sub_block_metadata_accessor->GetValidPixelMaskFromChunkContainer();

    ASSERT_EQ(mask_info.width, 22u);
    ASSERT_EQ(mask_info.height, 23u);
    ASSERT_EQ(mask_info.type_of_representation, 0u);
    ASSERT_EQ(mask_info.size_data, 0u);
    ASSERT_FALSE(mask_info.data);
}

TEST(SubBlockAttachment, GetValidPixelMaskFromChunkContainerScenario2Test)
{
    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            0x67, 0xea, 0xe3, 0xcb, 0xfc, 0x5b, 0x2b, 0x49, 0xA1, 0x6A, 0xEC, 0xE3, 0x78, 0x03, 0x14, 0x48,
            15, 0, 0, 0,
            22, 0, 0, 0,        // width
            23, 0, 0, 0,        // height
            0,  0, 0, 0,        // type of representation
            0x50, 0x51, 0x53,   // some data
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);

    const auto mask_info = sub_block_metadata_accessor->GetValidPixelMaskFromChunkContainer();

    ASSERT_EQ(mask_info.width, 22u);
    ASSERT_EQ(mask_info.height, 23u);
    ASSERT_EQ(mask_info.type_of_representation, 0u);
    ASSERT_EQ(mask_info.size_data, 3u);
    ASSERT_TRUE(mask_info.data);
    ASSERT_EQ(static_cast<const uint8_t*>(mask_info.data.get())[0], 0x50);
    ASSERT_EQ(static_cast<const uint8_t*>(mask_info.data.get())[1], 0x51);
    ASSERT_EQ(static_cast<const uint8_t*>(mask_info.data.get())[2], 0x53);
}

TEST(SubBlockAttachment, CreateBitonalBitmapFromMaskInfoScenario1Test)
{
    string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const auto mockSubBlock = make_shared<MockSubBlockOnlyAttachment>();
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Metadata, metadata);
    mockSubBlock->SetBuffer(libCZI::ISubBlock::MemBlkType::Attachment,
        {
            0x67, 0xea, 0xe3, 0xcb, 0xfc, 0x5b, 0x2b, 0x49, 0xA1, 0x6A, 0xEC, 0xE3, 0x78, 0x03, 0x14, 0x48,
            18, 0, 0, 0,
            3, 0, 0, 0,        // width
            2, 0, 0, 0,        // height
            0, 0, 0, 0,        // type of representation
            1, 0, 0, 0,        // stride
            0x55, 0x56,        // some data
        });

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mockSubBlock.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto sub_block_metadata_accessor = CreateSubBlockAttachmentAccessor(mockSubBlock, sub_block_metadata);

    const auto mask_bitonal_bitmap = sub_block_metadata_accessor->CreateBitonalBitmapFromMaskInfo();

    ASSERT_EQ(mask_bitonal_bitmap->GetSize().w, 3);
    ASSERT_EQ(mask_bitonal_bitmap->GetSize().h, 2);
}

TEST(SubBlockAttachment, EnumerateMultipleChunksUsesCumulativeOffsetTest)
{
    const string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    // Chunk 1: 20-byte header + 1-byte payload.
    // Chunk 2: 20-byte header + 3-byte payload.
    const vector<uint8_t> attachment{
        // First chunk GUID
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
        // First chunk payload size and payload
        1, 0, 0, 0,
        0xA5,

        // Second chunk GUID
        0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
        0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30,
        // Second chunk payload size and payload
        3, 0, 0, 0,
        0xD1, 0xD2, 0xD3,
    };

    auto mock_sub_block = make_shared<MockSubBlockOnlyAttachment>();
    mock_sub_block->SetBuffer(ISubBlock::MemBlkType::Metadata, metadata);
    mock_sub_block->SetBuffer(ISubBlock::MemBlkType::Attachment, attachment);

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mock_sub_block.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto accessor = CreateSubBlockAttachmentAccessor(mock_sub_block, sub_block_metadata);
    vector<ISubBlockAttachmentAccessor::ChunkInfo> chunks;

    EXPECT_NO_THROW(accessor->EnumerateChunksInChunkContainer(
        [&chunks](int /*index*/, const ISubBlockAttachmentAccessor::ChunkInfo& info)
        {
            chunks.push_back(info);
            return true;
        }));

    ASSERT_EQ(chunks.size(), 2);

    EXPECT_EQ(chunks[0].size, 1u);
    EXPECT_EQ(chunks[0].offset, 20u);

    const GUID expected_second_guid{
        0x24232221, 0x2625, 0x2827,
        { 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30 }
    };
    EXPECT_EQ(chunks[1].guid, expected_second_guid);
    EXPECT_EQ(chunks[1].size, 3u);
    EXPECT_EQ(chunks[1].offset, 41u);
    ASSERT_LE(chunks[1].offset + chunks[1].size, attachment.size());
    EXPECT_EQ(attachment[chunks[1].offset], 0xD1);
    EXPECT_EQ(attachment[chunks[1].offset + 1], 0xD2);
    EXPECT_EQ(attachment[chunks[1].offset + 2], 0xD3);
}

TEST(SubBlockAttachment, MaskStrideFollowingOddSizedChunkIsReadable)
{
    // A one-byte preceding chunk leaves the mask stride at attachment offset 53, which is not
    // 4-byte aligned. Reading it through a uint32_t* is undefined and can fault on
    // alignment-sensitive platforms.
    const string xml_string =
        "<METADATA>\n"
        "  <AttachmentSchema>\n"
        "    <DataFormat>CHUNKCONTAINER</DataFormat>\n"
        "  </AttachmentSchema>\n"
        "</METADATA>";
    const vector<uint8_t> metadata(xml_string.begin(), xml_string.end());

    const vector<uint8_t> attachment{
        // Preceding chunk: 20-byte header + 1-byte payload.
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
        1, 0, 0, 0,
        0xA5,

        // Valid-pixel-mask chunk. Payload is the 12-byte header, a 4-byte stride and one data byte.
        0x67, 0xea, 0xe3, 0xcb, 0xfc, 0x5b, 0x2b, 0x49, 0xA1, 0x6A, 0xEC, 0xE3, 0x78, 0x03, 0x14, 0x48,
        17, 0, 0, 0,
        8, 0, 0, 0, // width
        1, 0, 0, 0, // height
        0, 0, 0, 0, // uncompressed bitonal bitmap
        1, 0, 0, 0, // stride, at offset 53
        0xFF,
    };
    ASSERT_EQ(attachment.size(), 58u);
    ASSERT_NE(53u % alignof(std::uint32_t), 0u);

    const auto mock_sub_block = make_shared<MockSubBlockOnlyAttachment>();
    mock_sub_block->SetBuffer(ISubBlock::MemBlkType::Metadata, metadata);
    mock_sub_block->SetBuffer(ISubBlock::MemBlkType::Attachment, attachment);

    const auto sub_block_metadata = CreateSubBlockMetadataFromSubBlock(mock_sub_block.get());
    ASSERT_NE(sub_block_metadata, nullptr);

    const auto accessor = CreateSubBlockAttachmentAccessor(mock_sub_block, sub_block_metadata);
    const auto mask_info = accessor->GetValidPixelMaskAsUncompressedBitonalBitmap();

    EXPECT_EQ(mask_info.width, 8u);
    EXPECT_EQ(mask_info.height, 1u);
    EXPECT_EQ(mask_info.stride, 1u);
    ASSERT_EQ(mask_info.size_data, 1u);
    ASSERT_NE(mask_info.data, nullptr);
    EXPECT_EQ(static_cast<const uint8_t*>(mask_info.data.get())[0], 0xFF);

    const auto mask_bitmap = accessor->CreateBitonalBitmapFromMaskInfo();
    ASSERT_NE(mask_bitmap, nullptr);
    EXPECT_EQ(mask_bitmap->GetSize().w, 8);
    EXPECT_EQ(mask_bitmap->GetSize().h, 1);
}
