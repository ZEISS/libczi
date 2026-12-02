// SPDX-FileCopyrightText: 2025 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: MIT

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <libCZI.h>

// The handle type tags. In the flat C ABI a handle is just an integer, and the
// magic value stored in the wrapper is the only type tag the ABI has (see
// IsValid() below). For live wrapper storage, distinct non-zero tags allow a
// getter/release function to reject a handle of the wrong kind.
// Two identical tags let a handle of one kind validate as another and be
// dispatched through the wrong vtable. These tags do not make checking an
// arbitrary or released handle safe: IsValid() reads the wrapper storage, which
// must still be alive. Invalidating a wrapper before deletion does not make later
// reads safe.
constexpr uint32_t kMagicInvalid = 0;
constexpr uint32_t kMagicICziReader = 0x48EE87D2u;
constexpr uint32_t kMagicISubBlock = 0x27AD4774u;
constexpr uint32_t kMagicIStream = 0xF2BB50D4u;
constexpr uint32_t kMagicIBitmapData = 0x9155FC95u;
constexpr uint32_t kMagicIMetadataSegment = 0x7A3D4A3Au;
constexpr uint32_t kMagicIAttachment = 0x3A4A3D7Au;
constexpr uint32_t kMagicIOutputStream = 0x8020FAA3u;
constexpr uint32_t kMagicICziWriter = 0xF8384829u;
constexpr uint32_t kMagicISingleChannelScalingTileAccessor = 0xE34C94D7u;
constexpr uint32_t kMagicICziMultiDimensionDocumentInfo = 0xFD2990A6u;
constexpr uint32_t kMagicIDisplaySettings = 0xE67C5A4Cu;
constexpr uint32_t kMagicIChannelDisplaySetting = 0x88265932u;

namespace handle_magic_detail
{
    // All 12 handle type tags. kMagicInvalid is deliberately excluded: it is the
    // sentinel a wrapper is set to on destruction, and every type tag must differ
    // from it (checked below).
    constexpr uint32_t kAllHandleMagics[] = {
        kMagicICziReader,
        kMagicISubBlock,
        kMagicIStream,
        kMagicIBitmapData,
        kMagicIMetadataSegment,
        kMagicIAttachment,
        kMagicIOutputStream,
        kMagicICziWriter,
        kMagicISingleChannelScalingTileAccessor,
        kMagicICziMultiDimensionDocumentInfo,
        kMagicIDisplaySettings,
        kMagicIChannelDisplaySetting,
    };

    constexpr std::size_t kHandleMagicCount = sizeof(kAllHandleMagics) / sizeof(kAllHandleMagics[0]);

    // Returns true if every handle magic is non-zero and no two are equal.
    constexpr bool AllHandleMagicsAreDistinctAndNonZero()
    {
        for (std::size_t i = 0; i < kHandleMagicCount; ++i)
        {
            if (kAllHandleMagics[i] == kMagicInvalid)
            {
                return false;
            }

            for (std::size_t j = i + 1; j < kHandleMagicCount; ++j)
            {
                if (kAllHandleMagics[i] == kAllHandleMagics[j])
                {
                    return false;
                }
            }
        }

        return true;
    }
}  // namespace handle_magic_detail

// Compile-time check that each handle type has a distinct, non-zero magic value.
static_assert(
    handle_magic_detail::AllHandleMagicsAreDistinctAndNonZero(),
    "Handle magic constants must be pairwise distinct and non-zero.");

// In this file we define generic wrappers used to provide handles to objects.
// The magic value is a limited type/consistency check, not a safe liveness test
// for arbitrary or released handles.

/// This class wraps a shared pointer used by an API handle. Its magic value is a limited type/consistency check only:
/// checking it reads this wrapper's storage, which must still be alive. It does not establish that an arbitrary or
/// released handle is safe to inspect.
/// We use template specialization to set the magic value for each type of object, and we need to use some template magic
/// to make this work. We use partial template specialization to set the magic value for each type of object. 
///
/// \typeparam  ClassT      The type of the object to be stored here.
/// \typeparam  MagicValueN The magic value to be used for this type of object.
template <typename ClassT, std::uint32_t MagicValueN>
struct SharedPtrWrapperBase
{
    explicit SharedPtrWrapperBase(std::shared_ptr<ClassT> shared_ptr) : magic_(MagicValueN), shared_ptr_(std::move(shared_ptr)) {}

    ~SharedPtrWrapperBase()
    {
        this->Invalidate();
    }

    /// Compare the stored magic value with the expected type tag. This reads wrapper storage and is not a safe
    /// validity test for arbitrary or released handles.
    ///
    /// \returns    True if this live wrapper's tag matches; false otherwise.
    [[nodiscard]] bool IsValid() const { return this->magic_ == MagicValueN; }

    /// Invalidates the magic value. This is used when the handle is destroyed.
    void Invalidate() { this->magic_ = kMagicInvalid; }

    std::uint32_t magic_;
    std::shared_ptr<ClassT> shared_ptr_;
};

/// This class wraps a pointer used by an API handle. Its magic value is a limited type/consistency check only:
/// checking it reads this wrapper's storage, which must still be alive. It does not establish that an arbitrary or
/// released handle is safe to inspect.
/// We use template specialization to set the magic value for each type of object, and we need to use some template magic
/// to make this work. We use partial template specialization to set the magic value for each type of object. 
/// Note that the pointer is deleted when the handle is destroyed, so there is a transfer of ownership of the pointer/object.
///
/// \typeparam  ClassT      The type of the object to be stored here.
/// \typeparam  MagicValueN The magic value to be used for this type of object.
template <typename ClassT, std::uint32_t MagicValueN>
struct PtrWrapperBase
{
    explicit PtrWrapperBase(ClassT* ptr) : magic_(MagicValueN), ptr_(ptr) {}

    ~PtrWrapperBase()
    {
        this->Invalidate();
        delete this->ptr_;
        this->ptr_ = nullptr;
    }

    /// Compare the stored magic value with the expected type tag. This reads wrapper storage and is not a safe
    /// validity test for arbitrary or released handles.
    ///
    /// \returns    True if this live wrapper's tag matches; false otherwise.
    [[nodiscard]] bool IsValid() const { return this->magic_ == MagicValueN; }

    /// Invalidates the magic value. This is used when the handle is destroyed.
    void Invalidate() { this->magic_ = kMagicInvalid; }

    std::uint32_t magic_;
    ClassT* ptr_;
};

/// SharedPtrWrapper is a generic template class that inherits from SharedPtrWrapperBase.
/// This uses an invalid magic value of 0 for all types, and we use partial template specialization to set the magic value
/// for each type of object we want to support.
/// Note that the constructor is private, so that we can only create partial specialization of this class.
///
/// \typeparam  t   Generic type parameter.
template <typename t>
struct SharedPtrWrapper :public SharedPtrWrapperBase<t, 0>
{
private:
    explicit SharedPtrWrapper(std::shared_ptr<t> shared_ptr) : SharedPtrWrapperBase<t, 0>(std::move(shared_ptr)) {}
};

/// PtrWrapper is a generic template class that inherits from PtrWrapperBase.
/// This uses an invalid magic value of 0 for all types, and we use partial template specialization to set the magic value
/// for each type of object we want to support.
/// Note that the constructor is private, so that we can only create partial specialization of this class.
///
/// \typeparam  t   Generic type parameter.
template <typename t>
struct PtrWrapper :public PtrWrapperBase<t, 0>
{
private:
    explicit PtrWrapper(t* ptr) : PtrWrapperBase<t, 0>(ptr) {}
};

/// Partial template specialization for ICZIReader objects.
template <>
struct SharedPtrWrapper<libCZI::ICZIReader> : SharedPtrWrapperBase<libCZI::ICZIReader, kMagicICziReader>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::ICZIReader> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for ISubBlock objects.
template <>
struct SharedPtrWrapper<libCZI::ISubBlock> : SharedPtrWrapperBase<libCZI::ISubBlock, kMagicISubBlock>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::ISubBlock> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for IStream objects (i.e. input stream objects).
template <>
struct SharedPtrWrapper<libCZI::IStream> : SharedPtrWrapperBase<libCZI::IStream, kMagicIStream>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IStream> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for IBitmapData objects.
template <>
struct SharedPtrWrapper<libCZI::IBitmapData> : SharedPtrWrapperBase<libCZI::IBitmapData, kMagicIBitmapData>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IBitmapData> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for IMetadataSegment objects.
template <>
struct SharedPtrWrapper<libCZI::IMetadataSegment> : SharedPtrWrapperBase<libCZI::IMetadataSegment, kMagicIMetadataSegment>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IMetadataSegment> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for IAttachment objects.
template <>
struct SharedPtrWrapper<libCZI::IAttachment> : SharedPtrWrapperBase<libCZI::IAttachment, kMagicIAttachment>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IAttachment> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for IOutputStream objects (i.e. output stream objects).
template <>
struct SharedPtrWrapper<libCZI::IOutputStream> : SharedPtrWrapperBase<libCZI::IOutputStream, kMagicIOutputStream>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IOutputStream> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for CziWriter objects
template <>
struct SharedPtrWrapper<libCZI::ICziWriter> : SharedPtrWrapperBase<libCZI::ICziWriter, kMagicICziWriter>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::ICziWriter> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {}
};

/// Partial template specialization for ISingleChannelScalingTileAccessor objects
template <>
struct SharedPtrWrapper<libCZI::ISingleChannelScalingTileAccessor> : SharedPtrWrapperBase<libCZI::ISingleChannelScalingTileAccessor, kMagicISingleChannelScalingTileAccessor>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::ISingleChannelScalingTileAccessor> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {
    }
};

/// Partial template specialization for ICziMultiDimensionDocumentInfo objects
template <>
struct SharedPtrWrapper<libCZI::ICziMultiDimensionDocumentInfo> : SharedPtrWrapperBase<libCZI::ICziMultiDimensionDocumentInfo, kMagicICziMultiDimensionDocumentInfo>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::ICziMultiDimensionDocumentInfo> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {
    }
};

/// Partial template specialization for IDisplaySettings objects.
template <>
struct SharedPtrWrapper<libCZI::IDisplaySettings> : SharedPtrWrapperBase<libCZI::IDisplaySettings, kMagicIDisplaySettings>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IDisplaySettings> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {
    }
};

/// Partial template specialization for IChannelDisplaySetting objects.
template <>
struct SharedPtrWrapper<libCZI::IChannelDisplaySetting> : SharedPtrWrapperBase<libCZI::IChannelDisplaySetting, kMagicIChannelDisplaySetting>
{
    explicit SharedPtrWrapper(std::shared_ptr<libCZI::IChannelDisplaySetting> shared_ptr) :
        SharedPtrWrapperBase(std::move(shared_ptr)) {
    }
};
