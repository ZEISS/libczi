// SPDX-FileCopyrightText: 2025 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

// Exercises handle type checking through the public C ABI using valid objects.
// The test builds an in-memory CZI with a subblock, attachment, and metadata,
// obtains attachment and document-info handles, then passes each handle to a
// getter for the other type. Mismatched handles must return
// LibCZIApi_ErrorCode_InvalidHandle, while getters receiving the correct handle
// type must continue to succeed.

#include <gtest/gtest.h>
#include <libCZIApi.h>
#include <libCZI.h>

#include <cstdint>
#include <memory>
#include <tuple>

#include "MemoryInputStream.h"
#include "MemoryOutputStream.h"
#include "utilities.h"

using namespace std;
using namespace libCZI;

namespace
{
    // Build an in-memory CZI that legitimately contains one subblock, one
    // attachment and a metadata segment. Uses the ordinary libCZI writer - no
    // hand-crafted bytes.
    tuple<shared_ptr<void>, size_t> CreateCziWithSubBlockAttachmentAndMetadata()
    {
        auto writer = libCZI::CreateCZIWriter();
        auto mem_output_stream = make_shared<MemoryOutputStream>(0);

        auto writer_info = make_shared<CCziWriterInfo>(
            GUID{ 0x1234567, 0x89ab, 0xcdef, {1, 2, 3, 4, 5, 6, 7, 8} },
            CDimBounds{ {DimensionIndex::C, 0, 1} },
            0, 0);  // M: 0<=m<=0
        writer->Create(mem_output_stream, writer_info);

        // one subblock (C=0)
        auto bitmap = Utilities::CreateGray8BitmapAndFill(4, 4, 42);
        AddSubBlockInfoStridedBitmap add_sub_block_info;
        add_sub_block_info.Clear();
        add_sub_block_info.coordinate.Set(DimensionIndex::C, 0);
        add_sub_block_info.mIndexValid = true;
        add_sub_block_info.mIndex = 0;
        add_sub_block_info.x = 0;
        add_sub_block_info.y = 0;
        add_sub_block_info.logicalWidth = static_cast<int>(bitmap->GetWidth());
        add_sub_block_info.logicalHeight = static_cast<int>(bitmap->GetHeight());
        add_sub_block_info.physicalWidth = static_cast<int>(bitmap->GetWidth());
        add_sub_block_info.physicalHeight = static_cast<int>(bitmap->GetHeight());
        add_sub_block_info.PixelType = bitmap->GetPixelType();
        {
            const ScopedBitmapLockerSP lock_bitmap{ bitmap };
            add_sub_block_info.ptrBitmap = lock_bitmap.ptrDataRoi;
            add_sub_block_info.strideBitmap = lock_bitmap.stride;
            writer->SyncAddSubBlock(add_sub_block_info);
        }

        // one attachment (benign payload)
        static const uint8_t attachment_payload[] = { 1, 2, 3, 4, 5, 6, 7, 8 };
        AddAttachmentInfo add_attachment_info;
        add_attachment_info.Clear();
        add_attachment_info.contentGuid = GUID{ 0x11223344, 0x5566, 0x7788, {8, 7, 6, 5, 4, 3, 2, 1} };
        add_attachment_info.SetContentFileType("TESTTYPE");
        add_attachment_info.SetName("test-attachment");
        add_attachment_info.ptrData = attachment_payload;
        add_attachment_info.dataSize = static_cast<uint32_t>(sizeof(attachment_payload));
        writer->SyncAddAttachment(add_attachment_info);

        // metadata segment (so a document-info handle can be obtained)
        const PrepareMetadataInfo prepare_metadata_info;
        auto metadata_builder = writer->GetPreparedMetadata(prepare_metadata_info);
        WriteMetadataInfo write_metadata_info;
        write_metadata_info.Clear();
        const auto& metadata_xml = metadata_builder->GetXml();
        write_metadata_info.szMetadata = metadata_xml.c_str();
        write_metadata_info.szMetadataSize = metadata_xml.size() + 1;
        write_metadata_info.ptrAttachment = nullptr;
        write_metadata_info.attachmentSize = 0;
        writer->SyncWriteMetadata(write_metadata_info);

        writer->Close();
        writer.reset();

        size_t czi_document_size = 0;
        shared_ptr<void> czi_document_data = mem_output_stream->GetCopy(&czi_document_size);
        return make_tuple(czi_document_data, czi_document_size);
    }
}  // namespace

// Mismatched handle types must be rejected by the corresponding C ABI getters.
TEST(CZIAPI_HandleTypeSafety, WrongKindHandleIsRejectedWithTypedError)
{
    auto czi_data = CreateCziWithSubBlockAttachmentAndMetadata();
    auto memory_input_stream_handler_object = new MemoryInputStream(get<0>(czi_data).get(), get<1>(czi_data));

    int input_stream_release_call_count = 0;
    ExternalInputStreamStructInterop external_input_stream_struct;
    external_input_stream_struct.opaque_handle1 = reinterpret_cast<uintptr_t>(memory_input_stream_handler_object);
    external_input_stream_struct.opaque_handle2 = reinterpret_cast<uintptr_t>(&input_stream_release_call_count);
    external_input_stream_struct.read_function = [](uintptr_t opaque_handle1, uintptr_t opaque_handle2, uint64_t offset, void* pv, uint64_t size, uint64_t* ptrBytesRead, ExternalStreamErrorInfoInterop* error_info) -> int32_t
        {
            (void)opaque_handle2;
            auto memory_input_stream_handler = reinterpret_cast<MemoryInputStream*>(opaque_handle1);
            return memory_input_stream_handler->Read(offset, pv, size, ptrBytesRead, error_info);
        };
    external_input_stream_struct.close_function = [](uintptr_t opaque_handle1, uintptr_t opaque_handle2) -> void
        {
            auto memory_input_stream_handler = reinterpret_cast<MemoryInputStream*>(opaque_handle1);
            delete memory_input_stream_handler;
            auto input_stream_release_call_count = reinterpret_cast<int*>(opaque_handle2);
            ++(*input_stream_release_call_count);
        };

    InputStreamObjectHandle stream_object;
    LibCZIApiErrorCode error_code = libCZI_CreateInputStreamFromExternal(&external_input_stream_struct, &stream_object);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    CziReaderObjectHandle reader_object;
    error_code = libCZI_CreateReader(&reader_object);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    ReaderOpenInfoInterop reader_open_info;
    reader_open_info.streamObject = stream_object;
    error_code = libCZI_ReaderOpen(reader_object, &reader_open_info);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    error_code = libCZI_ReleaseInputStream(stream_object);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    // Obtain a real attachment handle.
    int32_t attachment_count = 0;
    error_code = libCZI_ReaderGetAttachmentCount(reader_object, &attachment_count);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    ASSERT_GE(attachment_count, 1) << "the constructed CZI is expected to contain at least one attachment";

    AttachmentObjectHandle attachment_object = kInvalidObjectHandle;
    error_code = libCZI_ReaderReadAttachment(reader_object, 0, &attachment_object);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    ASSERT_NE(attachment_object, kInvalidObjectHandle);

    // Obtain a real document-info handle (via the metadata segment).
    MetadataSegmentObjectHandle metadata_segment_object = kInvalidObjectHandle;
    error_code = libCZI_ReaderGetMetadataSegment(reader_object, &metadata_segment_object);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    ASSERT_NE(metadata_segment_object, kInvalidObjectHandle);

    CziDocumentInfoHandle czi_document_info = kInvalidObjectHandle;
    error_code = libCZI_MetadataSegmentGetCziDocumentInfo(metadata_segment_object, &czi_document_info);
    ASSERT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    ASSERT_NE(czi_document_info, kInvalidObjectHandle);

    // Passing a handle to a getter for a different object type must be rejected.
    ScalingInfoInterop scaling_info;
    error_code = libCZI_CziDocumentInfoGetScalingInfo(attachment_object, &scaling_info);
    EXPECT_EQ(LibCZIApi_ErrorCode_InvalidHandle, error_code)
        << "an attachment handle passed to a document-info getter must be rejected as an invalid handle";

    AttachmentInfoInterop attachment_info;
    error_code = libCZI_AttachmentGetInfo(czi_document_info, &attachment_info);
    EXPECT_EQ(LibCZIApi_ErrorCode_InvalidHandle, error_code)
        << "a document-info handle passed to an attachment getter must be rejected as an invalid handle";

    // Wrong-kind release must reject the handle without consuming the object.
    ASSERT_EQ(LibCZIApi_ErrorCode_InvalidHandle,
        libCZI_ReleaseCziDocumentInfo(attachment_object));
    ASSERT_EQ(LibCZIApi_ErrorCode_InvalidHandle,
        libCZI_ReleaseAttachment(czi_document_info));

    // Correctly typed handles remain usable.
    error_code = libCZI_CziDocumentInfoGetScalingInfo(czi_document_info, &scaling_info);
    EXPECT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    error_code = libCZI_AttachmentGetInfo(attachment_object, &attachment_info);
    EXPECT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    // --- Cleanup ----------------------------------------------------------
    error_code = libCZI_ReleaseCziDocumentInfo(czi_document_info);
    EXPECT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    error_code = libCZI_ReleaseMetadataSegment(metadata_segment_object);
    EXPECT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    error_code = libCZI_ReleaseAttachment(attachment_object);
    EXPECT_EQ(LibCZIApi_ErrorCode_OK, error_code);
    error_code = libCZI_ReleaseReader(reader_object);
    EXPECT_EQ(LibCZIApi_ErrorCode_OK, error_code);

    EXPECT_EQ(1, input_stream_release_call_count) << "the 'external input-stream-object' is not released as expected.";
}
