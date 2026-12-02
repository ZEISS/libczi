# SPDX-FileCopyrightText: 2017-2022 Carl Zeiss Microscopy GmbH
#
# SPDX-License-Identifier: LGPL-3.0-or-later

include(FetchContent)
include(CheckIncludeFiles)
include(CheckSymbolExists)
include(CMakePackageConfigHelpers)

set(LIBCZISRCFILES 
            BitmapOperations.cpp
            CreateBitmap.cpp
            CziAttachment.cpp
            CziAttachmentsDirectory.cpp
            CziDimensionInfo.cpp
            CziDisplaySettings.cpp
            CziMetadata.cpp
            CziMetadataBuilder.cpp
            CziMetadataDocumentInfo.cpp
            CziMetadataDocumentInfo2.cpp
            CziMetadataSegment.cpp
            CziParse.cpp
            CZIReader.cpp
            CziReaderCommon.cpp
            CziReaderWriter.cpp
            CziStructs.cpp
            CziSubBlock.cpp
            CziSubBlockDirectory.cpp
            CziUtils.cpp
            CziWriter.cpp
            decoder.cpp
            decoder_wic.cpp
            decoder_zstd.cpp
            DimCoordinate.cpp
            IndexSet.cpp
            libCZI_Lib.cpp
            libCZI_Site.cpp
            libCZI_Utilities.cpp
            MD5Sum.cpp
            MultiChannelCompositor.cpp
            pugixml.cpp
            SingleChannelAccessorBase.cpp
            SingleChannelPyramidLevelTileAccessor.cpp
            SingleChannelScalingTileAccessor.cpp
            SingleChannelTileAccessor.cpp
            SingleChannelTileCompositor.cpp
            splines.cpp
            stdAllocator.cpp
            StreamImpl.cpp
            utilities.cpp
            utilities_simd.cpp
            zstdCompress.cpp
            bitmapData.h
            BitmapOperations.h
            CziAttachment.h
            CziAttachmentsDirectory.h
            CziDimensionInfo.h
            CziDisplaySettings.h
            CziMetadata.h
            CziMetadataBuilder.h
            CziMetadataDocumentInfo.h
            CziMetadataDocumentInfo2.h
            CziMetadataSegment.h
            CziParse.h
            CziReaderCommon.h
            CZIReader.h
            CziReaderWriter.h
            CziStructs.h
            CziSubBlock.h
            CziSubBlockDirectory.h
            CziUtils.h
            CziWriter.h
            decoder.h
            decoder_wic.h
            decoder_zstd.h
            FileHeaderSegmentData.h
            ImportExport.h
            IndexSet.h
            libCZI.h
            libCZI_Compositor.h
            libCZI_compress.h
            libCZI_DimCoordinate.h
            libCZI_exceptions.h
            libCZI_Helpers.h
            libCZI_Metadata.h
            libCZI_Metadata2.h
            libCZI_Pixels.h
            libCZI_Pixels.cpp
            libCZI_ReadWrite.h
            libCZI_Site.h
            libCZI_Utilities.h
            libCZI_Write.h
            libCZI_StreamsLib.h
            libCZI_SubBlock.h
            MD5Sum.h
            MultiChannelCompositor.h
            SingleChannelAccessorBase.h
            SingleChannelPyramidLevelTileAccessor.h
            SingleChannelScalingTileAccessor.h
            SingleChannelTileAccessor.h
            SingleChannelTileCompositor.h
            Site.h
            splines.h
            stdAllocator.h
            StreamImpl.h
            utilities.h
            XmlNodeWrapper.h
            BitmapOperations.hpp
            pugiconfig.hpp
            pugixml.hpp
            jxrlibcompress.cpp
            jpgcompress.cpp
            StreamsLib/streamsFactory.cpp
            StreamsLib/curlhttpinputstream.cpp
            StreamsLib/curlhttpinputstream.h
            StreamsLib/windowsfileinputstream.cpp
            StreamsLib/windowsfileinputstream.h
            StreamsLib/uwpfileinputstream.cpp
            StreamsLib/uwpfileinputstream.h
            StreamsLib/simplefileinputstream.cpp
            StreamsLib/simplefileinputstream.h
            StreamsLib/preadfileinputstream.cpp
            StreamsLib/preadfileinputstream.h
            StreamsLib/azureblobinputstream.h
            StreamsLib/azureblobinputstream.cpp
            subblock_cache.h
            subblock_cache.cpp
            SubblockMetadata.h
            SubblockMetadata.cpp
            SubblockAttachmentAccessor.h
            SubblockAttachmentAccessor.cpp
            BitmapOperationsBitonal.h
            BitmapOperationsBitonal.cpp
            chunkedCompress.cpp
            decoder_chunkedcompression.h
            decoder_chunkedcompression.cpp
            compresscommon.h
            compresscommon.cpp
)

# prepare the configuration-file "libCZI_Config.h"
if (IS_BIG_ENDIAN)
 set(libCZI_ISBIGENDIANHOST 1)
else()
 set(libCZI_ISBIGENDIANHOST 0)
endif()

if (HAVE_ALIGNED_ALLOC)
 set(libCZI_HAVE_ALIGNED_ALLOC 1)
else()
 set(libCZI_HAVE_ALIGNED_ALLOC 0)
endif()
if (HAVE__ALIGNED_MALLOC)
 set(libCZI_HAVE__ALIGNED_MALLOC 1)
else()
 set(libCZI_HAVE__ALIGNED_MALLOC 0)
endif()

set(libCZI_HAVE_ENDIAN_H ${HAVE_ENDIAN_H})

if (LIBCZI_BUILDCONFIG_HAS_BUILTIN_BSWAP32)
	set (libCZI_Has_builtin_bswap32 1)
else()	
	set (libCZI_Has_builtin_bswap32 0)	
endif()
if (LIBCZI_BUILDCONFIG_HAS_BYTESWAP_IN_STDLIB_BSWAP32)
	set (libCZI_Has_byteswap_long_in_stdlib 1)
else()	
	set (libCZI_Has_byteswap_long_in_stdlib 0)
endif()
if (LIBCZI_BUILDCONFIG_HAS_BSWAP_IN_SYS_ENDIAN)
	set (libCZI_Has_bswap_long_in_sys_endian 1)
else()	
	set (libCZI_Has_bswap_long_in_sys_endian 0)
endif()

if (CRASH_ON_UNALIGNED_ACCESS)
  set (libCZI_CrashOnUnalignedIntegers 1)
else()
  set (libCZI_CrashOnUnalignedIntegers 0)
endif()

if(NOT WIN32 AND HAVE_FCNTL_H_OPEN AND HAVE_UNISTD_H_PREAD AND HAVE_UNISTD_H_PWRITE)
  set(libCZI_UsePreadPwriteBasedStreamImplementation 1)
else()
  set(libCZI_UsePreadPwriteBasedStreamImplementation 0)
endif()

string(CONCAT libCZI_CompilerIdentification ${CMAKE_CXX_COMPILER_ID} " " ${CMAKE_CXX_COMPILER_VERSION} )

# get the URL and the hash of the source code we are building
# the strategy is:
# 1. allow for the information to be externally provided (via the variable LIBCZI_REPOSITORY_REMOTE, LIBCZI_REPOSITORY_BRANCH, LIBCZI_REPOSITORY_HASH)
# 2. if not provided, try to get the information by trying to run git commands
# 3. if that fails, set the information to "unknown"
# Use values from cache if set by portfile or other means
set(libCZI_REPOSITORYREMOTEURL "${LIBCZI_REPOSITORY_REMOTE}" CACHE STRING "")
set(libCZI_REPOSITORYBRANCH "${LIBCZI_REPOSITORY_BRANCH}" CACHE STRING "")
set(libCZI_REPOSITORYHASH "${LIBCZI_REPOSITORY_HASH}" CACHE STRING "")
# Fallback to git commands if not already set
if (NOT libCZI_REPOSITORYREMOTEURL)
  execute_process(
    COMMAND git remote get-url origin
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE libCZI_REPOSITORYREMOTEURL
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
endif()
if (NOT libCZI_REPOSITORYBRANCH)
  execute_process(
    COMMAND git name-rev --name-only HEAD
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE libCZI_REPOSITORYBRANCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
endif()
if (NOT libCZI_REPOSITORYHASH)
  execute_process(
    COMMAND git log -1 --format=%H
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT_VARIABLE libCZI_REPOSITORYHASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
endif()
# Final fallback
if (NOT libCZI_REPOSITORYREMOTEURL)
  set(libCZI_REPOSITORYREMOTEURL "unknown")
endif()
if (NOT libCZI_REPOSITORYBRANCH)
  set(libCZI_REPOSITORYBRANCH "unknown")
endif()
if (NOT libCZI_REPOSITORYHASH)
  set(libCZI_REPOSITORYHASH "unknown")
endif()

# check whether we can use AVX2-intrinsics (on x86/x64) -> we check for the presence of the file "immintrin.h"
# (note that checking for presence of "immintrin.h" is not sufficient, as there seem to be different versions of this file, and
#  e.g. _mm256_storeu2_m128i is not available with older GCC-versions)
check_symbol_exists( _mm256_storeu2_m128i immintrin.h IMMINTRINFOUND)
if (IMMINTRINFOUND)
 set(libCZI_HAS_AVXINTRINSICS 1)
else()
 set(libCZI_HAS_AVXINTRINSICS 0)
endif()

# check whether we can use NEON-intrinsics (on ARM) -> 
set(libCZI_HAS_NEOININTRINSICS 0)
if (NOT libCZI_HAS_AVXINTRINSICS)
  CHECK_INCLUDE_FILES(arm_neon.h ARMNEONFOUND)
  if (ARMNEONFOUND)
    if (MSVC)
      # for Windows, we can safely assume that Neon is supported
      set(libCZI_HAS_NEOININTRINSICS 1)
    else()
      include (check_can_use_neon_intrinsics)
      CHECK_CAN_USE_NEON_INTRINSICS(NEON_INTRINSICS_CAN_BE_USED)
      if (NEON_INTRINSICS_CAN_BE_USED)
        set(libCZI_HAS_NEOININTRINSICS 1)
      endif()
    endif()
  endif()
endif()

if (libCZI_HAS_AVXINTRINSICS)
  IF(CMAKE_COMPILER_IS_GNUCC OR CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    # for GCC/Clang, we need to enable avx-support for the file with AVX-code
    set_source_files_properties(utilities_simd.cpp PROPERTIES COMPILE_OPTIONS "-mavx2")
  ENDIF()
endif()

if (LIBCZI_BUILD_CURL_BASED_STREAM)
  set(libCZI_libcurl_available 1)
else()
  set(libCZI_libcurl_available 0)
endif()

if (LIBCZI_BUILD_AZURESDK_BASED_STREAM)
  set(libCZI_AzureStorage_available 1)
  set(libCZI_AzureStorage_SDK_Version_Info "${LIBCZI_AZURESDK_VERSION_STRING}")
else()
  set(libCZI_AzureStorage_available 0)
  set(libCZI_AzureStorage_SDK_Version_Info "not available")
endif()


if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_ZSTD)
  find_package(zstd CONFIG REQUIRED)
  if (TARGET zstd::libzstd_static)               # static triplet
    set(LIBCZI_ZSTD_LINK_TARGET "zstd::libzstd_static")
  elseif (TARGET zstd::libzstd_shared)           # shared triplet
    set(LIBCZI_ZSTD_LINK_TARGET "zstd::libzstd_shared")
  else()
    message(FATAL_ERROR "No suitable zstd target found")
  endif()
else()
  FetchContent_Declare(
    zstd
    GIT_REPOSITORY https://github.com/facebook/zstd.git
    GIT_TAG "v1.6.0"
  )

  message(STATUS "Fetching zstd...")
  set(ZSTD_BUILD_PROGRAMS  OFF CACHE BOOL "" FORCE)
  set(ZSTD_BUILD_SHARED    OFF CACHE BOOL "" FORCE)
  set(ZSTD_BUILD_TESTS     OFF CACHE BOOL "" FORCE)
  set(ZSTD_BUILD_CONTRIB   OFF CACHE BOOL "" FORCE)

  # v1.6.0's root CMakeLists.txt already adds build/cmake. A second
  # add_subdirectory into ${zstd_BINARY_DIR} would fail because FetchContent
  # has claimed that binary directory.
  FetchContent_MakeAvailable(zstd)
endif()

# libCZI uses the TurboJPEG API (turbojpeg.h). The bundled build is static.
# For installed packages, prefer static linkage and accept a shared target.
if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_JPEGTURBO)
  find_package(libjpeg-turbo 3.0 CONFIG REQUIRED)
  if (TARGET libjpeg-turbo::turbojpeg-static)
    set(LIBCZI_JPEG_LINK_TARGET libjpeg-turbo::turbojpeg-static)
  elseif (TARGET libjpeg-turbo::turbojpeg)
    set(LIBCZI_JPEG_LINK_TARGET libjpeg-turbo::turbojpeg)
  else()
    message(FATAL_ERROR "The installed libjpeg-turbo package must provide libjpeg-turbo::turbojpeg-static or libjpeg-turbo::turbojpeg")
  endif()
else()
  # Upstream requires a standalone CMake build. ExternalProject downloads the
  # pinned release and builds it with the parent build's compiler and settings.
  include(ExternalProject)

  set(_jpeg_source_dir "${CMAKE_CURRENT_BINARY_DIR}/jpeg-turbo-src")
  set(_jpeg_binary_dir "${CMAKE_CURRENT_BINARY_DIR}/jpeg-turbo-build")

  # PIC lets the same archive link into shared libCZI on platforms that need it.
  set(_jpeg_cmake_args
      "-DCMAKE_C_COMPILER:FILEPATH=${CMAKE_C_COMPILER}"
      "-DCMAKE_BUILD_TYPE:STRING=${CMAKE_BUILD_TYPE}"
      "-DCMAKE_POSITION_INDEPENDENT_CODE:BOOL=ON"
      "-DENABLE_SHARED:BOOL=OFF"
      "-DENABLE_STATIC:BOOL=ON"
      "-DWITH_TURBOJPEG:BOOL=ON"
      "-DWITH_TOOLS:BOOL=OFF"
      "-DWITH_TESTS:BOOL=OFF"
      "-DWITH_SYSTEM_SPNG:BOOL=OFF"
      "-DWITH_SYSTEM_ZLIB:BOOL=OFF")

  # The standalone build needs the same C flags, including ABI switches.
  set(_jpeg_flag_configs Debug Release RelWithDebInfo MinSizeRel
      ${CMAKE_CONFIGURATION_TYPES} ${CMAKE_BUILD_TYPE})
  set(_jpeg_c_flag_vars CMAKE_C_FLAGS)
  foreach(_config IN LISTS _jpeg_flag_configs)
    string(TOUPPER "${_config}" _config_upper)
    list(APPEND _jpeg_c_flag_vars "CMAKE_C_FLAGS_${_config_upper}")
  endforeach()
  list(REMOVE_DUPLICATES _jpeg_c_flag_vars)
  foreach(_flag_var IN LISTS _jpeg_c_flag_vars)
    if (DEFINED ${_flag_var})
      string(REPLACE ";" "|" _jpeg_flags "${${_flag_var}}")
      list(APPEND _jpeg_cmake_args "-D${_flag_var}:STRING=${_jpeg_flags}")
    endif()
  endforeach()

  if (CMAKE_TOOLCHAIN_FILE)
    list(APPEND _jpeg_cmake_args
         "-DCMAKE_TOOLCHAIN_FILE:FILEPATH=${CMAKE_TOOLCHAIN_FILE}")
  endif()

  if (MSVC OR CMAKE_C_SIMULATE_ID STREQUAL "MSVC")
    set(_jpeg_archive_name "${CMAKE_STATIC_LIBRARY_PREFIX}turbojpeg-static${CMAKE_STATIC_LIBRARY_SUFFIX}")
    set(_jpeg_msvc_runtime "${CMAKE_MSVC_RUNTIME_LIBRARY}")
    if (NOT DEFINED CMAKE_MSVC_RUNTIME_LIBRARY)
      set(_jpeg_msvc_runtime "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    endif()
    # Keep the expressions literal in the external configure command so that
    # the child evaluates them separately for each configuration.
    string(REPLACE "$<" "$<1:$><" _jpeg_msvc_runtime "${_jpeg_msvc_runtime}")
    # WITH_CRT_DLL prevents TurboJPEG from overriding the supplied runtime.
    list(APPEND _jpeg_cmake_args
         "-DCMAKE_MSVC_RUNTIME_LIBRARY:STRING=${_jpeg_msvc_runtime}"
         "-DWITH_CRT_DLL:BOOL=ON")
  else()
    set(_jpeg_archive_name "${CMAKE_STATIC_LIBRARY_PREFIX}turbojpeg${CMAKE_STATIC_LIBRARY_SUFFIX}")
  endif()

  # Use the archive directly from the external build tree. Multi-config
  # generators put each configuration's archive in its own directory.
  get_property(_jpeg_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  set(_jpeg_library "${_jpeg_binary_dir}/${_jpeg_archive_name}")
  if (_jpeg_multi_config)
    set(_jpeg_library "${_jpeg_binary_dir}/$<CONFIG>/${_jpeg_archive_name}")
    set(_jpeg_build_config --config $<CONFIG>)
    string(REPLACE ";" "|" _jpeg_configurations "${CMAKE_CONFIGURATION_TYPES}")
    list(APPEND _jpeg_cmake_args "-DCMAKE_CONFIGURATION_TYPES:STRING=${_jpeg_configurations}")
  endif()
  if (APPLE)
    string(REPLACE ";" "|" _jpeg_osx_architectures "${CMAKE_OSX_ARCHITECTURES}")
    list(APPEND _jpeg_cmake_args
         "-DCMAKE_OSX_ARCHITECTURES:STRING=${_jpeg_osx_architectures}"
         "-DCMAKE_OSX_DEPLOYMENT_TARGET:STRING=${CMAKE_OSX_DEPLOYMENT_TARGET}"
         "-DCMAKE_OSX_SYSROOT:STRING=${CMAKE_OSX_SYSROOT}")
    # TurboJPEG's SIMD build supports only one architecture per build tree.
    list(LENGTH CMAKE_OSX_ARCHITECTURES _jpeg_arch_count)
    if (_jpeg_arch_count GREATER 1)
      list(APPEND _jpeg_cmake_args "-DWITH_SIMD:BOOL=OFF")
    else()
      list(APPEND _jpeg_cmake_args "-DWITH_SIMD:BOOL=ON")
    endif()
  endif()

  # Older CMake versions cannot use generator expressions in BUILD_BYPRODUCTS.
  set(_jpeg_byproducts "${_jpeg_library}")
  if (_jpeg_multi_config AND CMAKE_VERSION VERSION_LESS 3.20)
    set(_jpeg_byproducts "")
    foreach(_config IN LISTS CMAKE_CONFIGURATION_TYPES)
      list(APPEND _jpeg_byproducts "${_jpeg_binary_dir}/${_config}/${_jpeg_archive_name}")
    endforeach()
  endif()

  ExternalProject_Add(libjpeg_turbo_external
    GIT_REPOSITORY https://github.com/libjpeg-turbo/libjpeg-turbo.git
    # 3.2.1 plus the upstream fix for a z_errmsg clash with external zlib.
    GIT_TAG        fa224ebee479046c179605a7070e02f81910c786
    SOURCE_DIR     "${_jpeg_source_dir}"
    BINARY_DIR     "${_jpeg_binary_dir}"
    LIST_SEPARATOR "|"
    CMAKE_ARGS     ${_jpeg_cmake_args}
    BUILD_COMMAND  "${CMAKE_COMMAND}" --build <BINARY_DIR> ${_jpeg_build_config} --target turbojpeg-static
    BUILD_BYPRODUCTS ${_jpeg_byproducts}
    INSTALL_COMMAND ""
  )

  # CMake validates imported include directories at generation time, before
  # the download runs. The imported target also orders the download and build
  # before consumers compile against turbojpeg.h.
  file(MAKE_DIRECTORY "${_jpeg_source_dir}/src")
  add_library(libczi_turbojpeg STATIC IMPORTED)
  if (_jpeg_multi_config)
    foreach(_config IN LISTS CMAKE_CONFIGURATION_TYPES)
      string(TOUPPER "${_config}" _config_upper)
      set_property(TARGET libczi_turbojpeg APPEND PROPERTY IMPORTED_CONFIGURATIONS "${_config}")
      set_property(TARGET libczi_turbojpeg PROPERTY "IMPORTED_LOCATION_${_config_upper}"
                   "${_jpeg_binary_dir}/${_config}/${_jpeg_archive_name}")
    endforeach()
  else()
    set_property(TARGET libczi_turbojpeg PROPERTY IMPORTED_LOCATION "${_jpeg_library}")
  endif()
  target_include_directories(libczi_turbojpeg INTERFACE "${_jpeg_source_dir}/src")
  add_dependencies(libczi_turbojpeg libjpeg_turbo_external)
  set(LIBCZI_JPEG_LINK_TARGET libczi_turbojpeg)
endif()

if (LIBCZI_BUILD_EXPERIMENTAL_CHUNKED_COMPRESSION)
    if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_LZ4)
      find_package(lz4 CONFIG REQUIRED)
      if (TARGET LZ4::lz4_static)
        set(LIBCZI_LZ4_LINK_TARGET "LZ4::lz4_static")
      elseif (TARGET LZ4::lz4_shared)
        set(LIBCZI_LZ4_LINK_TARGET "LZ4::lz4_shared")
      else()
        message(FATAL_ERROR "No suitable lz4 target found")
      endif()
    else()
      FetchContent_Declare(
        lz4
        GIT_REPOSITORY https://github.com/lz4/lz4.git
        GIT_TAG "v1.10.0"
        SOURCE_SUBDIR "build/cmake"
        PATCH_COMMAND # raises cmake_minimum_required to VERSION 3.10 (silences CMake 4.x deprecation warning)
          "${CMAKE_COMMAND}"
          -DFILE=<SOURCE_DIR>/build/cmake/CMakeLists.txt
          -P "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/patch_cmake_minimum_version.cmake"
      )

      message(STATUS "Fetching lz4...")
      set(LZ4_BUILD_CLI           OFF CACHE BOOL "" FORCE)
      set(LZ4_BUILD_LEGACY_LZ4C   OFF CACHE BOOL "" FORCE)

      FetchContent_MakeAvailable(lz4)
      set(LIBCZI_LZ4_LINK_TARGET "lz4_static")
    endif()
endif()

if (LIBCZI_HAVE_WIN32_API)
  set(libCZI_WINDOWSAPIAVAILABLE 1)
else()
  set(libCZI_WINDOWSAPIAVAILABLE 0)
endif()

if (LIBCZI_HAVE_WIN32UWP_API)
  set(libCZI_WINDOWSAPI_UWP_AVAILABLE 1)
else()
  set(libCZI_WINDOWSAPI_UWP_AVAILABLE 0)
endif()

# Export the experimental chunked-compression availability into libCZI_Config.h.
# Public headers use this macro to expose or hide experimental API declarations
# consistently with the way the library was built.
if (LIBCZI_BUILD_EXPERIMENTAL_CHUNKED_COMPRESSION)
  set(libCZI_Experimental_Chunked_Compression_Available 1)
else()
  set(libCZI_Experimental_Chunked_Compression_Available 0)
endif()

configure_file (
  "${CMAKE_CURRENT_SOURCE_DIR}/libCZI_Config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/libCZI_Config.h"
  ESCAPE_QUOTES @ONLY)

configure_file (
  "${CMAKE_CURRENT_SOURCE_DIR}/libCZI_Config_Internal.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/libCZI_Config_Internal.h"
  ESCAPE_QUOTES @ONLY)


#  Define headers for this library. PUBLIC headers are used for compiling the library, and will be added to consumers' build paths.
set(libCZIPublicHeaders "ImportExport.h" "libCZI.h" "libCZI_Compositor.h" "libCZI_DimCoordinate.h" "libCZI_exceptions.h"
               "libCZI_Helpers.h" "libCZI_Metadata.h" "libCZI_Metadata2.h" "libCZI_Pixels.h" "libCZI_ReadWrite.h"
               "libCZI_Site.h" "libCZI_Utilities.h" "libCZI_Write.h" "libCZI_compress.h" "libCZI_StreamsLib.h" "libCZI_SubBlock.h"
               "${CMAKE_CURRENT_BINARY_DIR}/libCZI_Config.h")

#
#define the shared libCZI - library
#
if (LIBCZI_BUILD_DYNLIB)
  add_library(libCZI SHARED ${LIBCZISRCFILES} $<TARGET_OBJECTS:JxrDecodeStatic>)
 
  set_target_properties(libCZI PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED YES) # https://crascit.com/2015/03/28/enabling-cxx11-in-cmake/
  SET_TARGET_PROPERTIES (libCZI PROPERTIES DEFINE_SYMBOL  "LIBCZI_EXPORTS" )
  set_target_properties(libCZI PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
  # add the binary tree to the search path for include files so that we will find libCZI_Config.h
  target_link_libraries(libCZI PRIVATE ${ADDITIONAL_LIBS_REQUIRED_FOR_ATOMIC} ${LIBCZI_JPEG_LINK_TARGET})
  set_target_properties(libCZI PROPERTIES DEBUG_POSTFIX "d")
  if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_ZSTD)
   target_link_libraries(libCZI PRIVATE ${LIBCZI_ZSTD_LINK_TARGET})
  else()
   target_link_libraries(libCZI PRIVATE libzstd_static)
   target_include_directories(libCZI PRIVATE ${zstd_SOURCE_DIR}/lib)
  endif()
  if (LIBCZI_BUILD_EXPERIMENTAL_CHUNKED_COMPRESSION)
    target_link_libraries(libCZI PRIVATE ${LIBCZI_LZ4_LINK_TARGET})
    if (NOT LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_LZ4)
      target_include_directories(libCZI PRIVATE ${lz4_SOURCE_DIR}/lib)
    endif()
  endif()
  if (LIBCZI_BUILD_CURL_BASED_STREAM)
    target_link_libraries(libCZI PRIVATE CURL::libcurl)
  endif()
  if (LIBCZI_BUILD_AZURESDK_BASED_STREAM)
    target_link_libraries(libCZI PRIVATE Azure::azure-identity Azure::azure-storage-blobs)
  endif()
  if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_EIGEN3)
   target_link_libraries(libCZI PRIVATE Eigen3::Eigen)
  else()
   add_dependencies(libCZI eigen_ext)
  endif()
  IF(UNIX)
    target_compile_options(libCZI PRIVATE -D_FILE_OFFSET_BITS=64)
  ENDIF(UNIX)
  if(LIBCZI_HAVE_WIN32_API)
    target_link_libraries(libCZI PRIVATE ole32 Windowscodecs)
  endif()
    target_include_directories(libCZI
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
            $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>      # add the binary tree to the search path for include files so that we will find libCZI_Config.h
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
        PRIVATE
            ${EIGEN3_INCLUDE_DIR})
endif(LIBCZI_BUILD_DYNLIB)

#
#define the static libCZI - library
#
# Notes: -we use JxrDecode as an "object-library" in order have it "embedded" into libCZI.a
add_library(libCZIStatic STATIC ${LIBCZISRCFILES} $<TARGET_OBJECTS:JxrDecodeStatic>)
set_target_properties(libCZIStatic PROPERTIES CXX_STANDARD 14)
target_compile_definitions(libCZIStatic PRIVATE _LIBCZISTATICLIB)
set_target_properties(libCZIStatic PROPERTIES VERSION ${PROJECT_VERSION})
# add the binary tree to the search path for include files so that we will find libCZI_Config.h
target_link_libraries(libCZIStatic PRIVATE  ${ADDITIONAL_LIBS_REQUIRED_FOR_ATOMIC})
set_target_properties(libCZIStatic PROPERTIES DEBUG_POSTFIX "d")
if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_ZSTD)
  target_link_libraries(libCZIStatic PUBLIC ${LIBCZI_ZSTD_LINK_TARGET})
else()
  target_link_libraries(libCZIStatic PRIVATE libzstd_static)
  target_include_directories(libCZIStatic PRIVATE ${zstd_SOURCE_DIR}/lib)
endif()
if (LIBCZI_BUILD_EXPERIMENTAL_CHUNKED_COMPRESSION)
  if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_LZ4)
    target_link_libraries(libCZIStatic PUBLIC ${LIBCZI_LZ4_LINK_TARGET})
  else()
    target_link_libraries(libCZIStatic PUBLIC ${LIBCZI_LZ4_LINK_TARGET})
    target_include_directories(libCZIStatic PRIVATE ${lz4_SOURCE_DIR}/lib)
  endif()
endif()

if (LIBCZI_BUILD_CURL_BASED_STREAM)
  target_link_libraries(libCZIStatic PRIVATE CURL::libcurl)
endif()
if (LIBCZI_BUILD_AZURESDK_BASED_STREAM)
  target_link_libraries(libCZIStatic PRIVATE Azure::azure-identity Azure::azure-storage-blobs)
endif()

if (LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_EIGEN3)
  target_link_libraries(libCZIStatic PUBLIC Eigen3::Eigen)
else()
  add_dependencies(libCZIStatic eigen_ext)
endif()
IF(UNIX)
  target_compile_options(libCZIStatic PRIVATE -D_FILE_OFFSET_BITS=64)
  set_property(TARGET libCZIStatic PROPERTY POSITION_INDEPENDENT_CODE ON)
ENDIF(UNIX)
if(LIBCZI_HAVE_WIN32_API)
    target_link_libraries(libCZIStatic PUBLIC ole32 Windowscodecs)
endif()
target_compile_definitions(libCZIStatic PUBLIC _LIBCZISTATICLIB)    # make sure that users of the static library get the correct definition

target_link_libraries(libCZIStatic PRIVATE ${LIBCZI_JPEG_LINK_TARGET})

# Static library include directories
target_include_directories(libCZIStatic
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${EIGEN3_INCLUDE_DIR})

if(LIBCZI_ENABLE_INSTALL)

    string(TOLOWER "${PROJECT_NAME}" PROJECT_NAME_LOWERCASE)
    set(INSTALL_CMAKEDIR "${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME_LOWERCASE}")

    # Shared lib install
    if(LIBCZI_BUILD_DYNLIB)
        install(TARGETS libCZI
                EXPORT libCZITargets
                ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
                LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
                PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}
                CONFIGURATIONS Release RelWithDebInfo MinSizeRel)

    else()
        # Static libCZI consumers link the TurboJPEG archive separately.
        # Ship the bundled archive alongside libCZI so the installed package
        # can resolve it after relocation. System packages are found by the
        # installed libCZI config.
        if(NOT LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_JPEGTURBO)
            install(FILES "${_jpeg_library}"
                    DESTINATION "${CMAKE_INSTALL_LIBDIR}/libczi"
                    CONFIGURATIONS Release RelWithDebInfo MinSizeRel)
        endif()
        install(TARGETS libCZIStatic
                EXPORT libCZITargets
                ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
                LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
                PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}
                CONFIGURATIONS Release RelWithDebInfo MinSizeRel)
    endif()

    # Manual install of public headers and generated public configuration header
    install(FILES ${libCZIPublicHeaders}
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/libCZI)

    # Export target definitions
    if(TARGET libCZI)
        set(_libczi_target libCZI)
    elseif(TARGET libCZIStatic)
        set(_libczi_target libCZIStatic)
    endif()
    if(DEFINED _libczi_target)
        install(EXPORT libCZITargets
                NAMESPACE libczi::
                DESTINATION ${INSTALL_CMAKEDIR}
                FILE libCZITargets.cmake
                EXPORT_LINK_INTERFACE_LIBRARIES)
    endif()

    # Generate and install libcziConfig.cmake and version file
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/${PROJECT_NAME}Config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
        INSTALL_DESTINATION ${INSTALL_CMAKEDIR}
        PATH_VARS CMAKE_INSTALL_LIBDIR
    )

    # Ship the FlatCC workaround alongside the package config so installed static
    # libCZI consumers can resolve the affected Azure/nanoarrow dependency too.
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/WorkaroundNanoarrowFlatcc.cmake"
        DESTINATION ${INSTALL_CMAKEDIR}
    )

endif()
