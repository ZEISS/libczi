Version history
============

 version            |  PR                                                  | comment
 ------------------ | ---------------------------------------------------- | ---------------------------------------------------
 0.53.0             | [67](https://github.com/ZEISS/libczi/pull/67)        | refactoring of the JPGXR-codec, making JPGXR-encoding accessible
 0.53.1             | [68](https://github.com/ZEISS/libczi/pull/68)        | preserve the order of entries in attachment-directory (as they were added to the writer)
 0.53.2             | [70](https://github.com/ZEISS/libczi/pull/70)        | add option to write 'duplicate' subblocks
 0.54.0             | [71](https://github.com/ZEISS/libczi/pull/71)        | introduce 'streamsLib', add curl-based stream class
 0.54.2             | [74](https://github.com/ZEISS/libczi/pull/74)        | minor bug fix
 0.54.3             | [79](https://github.com/ZEISS/libczi/pull/79)        | add option _kCurlHttp_FollowLocation_ to follow HTTP redirects tp curl_http_inputstream
 0.55.0             | [78](https://github.com/ZEISS/libczi/pull/78)        | optimization: for multi-tile-composition, check relevant tiles for visibility before loading them (and do not load/decode non-visible tiles)
 0.55.1             | [80](https://github.com/ZEISS/libczi/pull/80)        | bugfix for above optimization
 0.56.0             | [82](https://github.com/ZEISS/libczi/pull/82)        | add option "kCurlHttp_CaInfo" & "kCurlHttp_CaInfoBlob", allow to retrieve properties from a stream-class
 0.57.0             | [84](https://github.com/ZEISS/libczi/pull/84)        | add caching for accessors, update CLI11 to version 2.3.2
 0.57.1             | [86](https://github.com/ZEISS/libczi/pull/86)        | small improvement for CMake-build: allow to use an apt-provided CURL-package
 0.57.2             | [90](https://github.com/ZEISS/libczi/pull/90)        | improve thread-safety of CziReader
 0.57.3             | [91](https://github.com/ZEISS/libczi/pull/91)        | improve error-message
 0.58.0             | [92](https://github.com/ZEISS/libczi/pull/92)        | export a list with properties for streams-property-bag
 0.58.1             | [95](https://github.com/ZEISS/libczi/pull/95)        | some fixes for CziReaderWriter
 0.58.2             | [96](https://github.com/ZEISS/libczi/pull/96)        | small fixes for deficiencies reported by CodeQL
 0.58.3             | [97](https://github.com/ZEISS/libczi/pull/97)        | update zstd to [version 1.5.6](https://github.com/facebook/zstd/releases/tag/v1.5.6)
 0.58.4             | [99](https://github.com/ZEISS/libczi/pull/99)        | fix a rare issue with curl_http_inputstream which would fail to read CZIs with an attachment-directory containing zero entries
 0.59.0             | [99](https://github.com/ZEISS/libczi/pull/103)       | add a check for physical size for dimensions other than X,Y,M, they must not be >1, active for strict parsing.
 0.60.0             | [106](https://github.com/ZEISS/libczi/pull/106)      | with metadata-builder, by default copy the attributes "Id" and "Name" from the channel-node; allow to control the behavior fine-grained
 0.61.0             | [109](https://github.com/ZEISS/libczi/pull/109)      | fix behaviour of `IXmlNodeRead::GetChildNodeReadonly` (for non-existing nodes), new method `ICziWriter::GetStatistics` added
 0.61.1             | [110](https://github.com/ZEISS/libczi/pull/110)      | some code cleanup
 0.61.2             | [111](https://github.com/ZEISS/libczi/pull/111)      | update libcurl to 8.9.1 (for build with `LIBCZI_BUILD_PREFER_EXTERNALPACKAGE_LIBCURL=OFF`), enable SChannel (on Windows) by default
 0.62.0             | [112](https://github.com/ZEISS/libczi/pull/112)      | add Azure-SDK based reader for reading from Azure Blob Storage, raise requirement to C++14 for building libCZI (previously C++11 was sufficient) because Azure-SDK requires C++14
 0.62.1             | [114](https://github.com/ZEISS/libczi/pull/114)      | improve build system fixing issues with msys2 and mingw-w64, cosmetic changes
 0.62.2             | [115](https://github.com/ZEISS/libczi/pull/115)      | enabling building with clang on windows
 0.62.3             | [116](https://github.com/ZEISS/libczi/pull/116)      | enable long paths on Windows for CZIcmd, add Windows-ARM64 build
 0.62.4             | [117](https://github.com/ZEISS/libczi/pull/117)      | fix build with private RapidJSON library
 0.62.5             | [119](https://github.com/ZEISS/libczi/pull/119)      | fix a discrepancy between code and documentation
 0.62.6             | [120](https://github.com/ZEISS/libczi/pull/120)      | fix workload identity in the azure blob inputstream
 0.62.7             | [122](https://github.com/ZEISS/libczi/pull/122)      | documentation update
 0.63.0             | [123](https://github.com/ZEISS/libczi/pull/123)      | introduce "frames-of-reference"
 0.63.1             | [128](https://github.com/ZEISS/libczi/pull/128)      | fix for CZICmd (command "ExtractAttachment"), improve UTF8-handling (on Windows)
 0.63.2             | [129](https://github.com/ZEISS/libczi/pull/129)      | update zstd to [version 1.5.7](https://github.com/facebook/zstd/releases/tag/v1.5.7)
 0.64.0             | [130](https://github.com/ZEISS/libczi/pull/130)      | define & implement "Resolution Protocol for Ambiguous or Contradictory Information"
 0.65.0             | [134](https://github.com/ZEISS/libczi/pull/134)      | introduce "libCZIAPI", use Sphinx for documentation
 0.65.1             | [136](https://github.com/ZEISS/libczi/pull/136)      | improve error handling in libCZIAPI (for "external streams")
 0.66.0             | [138](https://github.com/ZEISS/libczi/pull/138)      | add TryGetSubBlockInfoForIndex in libCZIAPI
 0.66.1             | [142](https://github.com/ZEISS/libczi/pull/142)      | update on CMake build system for vcpkg support
 0.66.2             | [143](https://github.com/ZEISS/libczi/pull/143)      | additional updates on CMake build system towards vcpkg support
 0.66.3             | [144](https://github.com/ZEISS/libczi/pull/144)      | add (initial and experimental) support for building for UWP (Universal Windows Platform)
 0.66.4             | [145](https://github.com/ZEISS/libczi/pull/145)      | have embedded pugixml in its own namespace, replace md5sum implementation, update 3rd-party license texts
 0.66.5             | [146](https://github.com/ZEISS/libczi/pull/146)      | have jxrlib-symbols mangled to prevent conflicts with other libraries
 0.66.6             | [149](https://github.com/ZEISS/libczi/pull/149)      | prepare for vcpkg features
 0.66.7             | [151](https://github.com/ZEISS/libczi/pull/151)      | fix for missing tiles with scaling compositor in rare circumstances
 0.67.0             | [153](https://github.com/ZEISS/libczi/pull/153)      | add mask support
 0.67.1             | [157](https://github.com/ZEISS/libczi/pull/157)      | fix compilation issue on macOS
 0.67.2             | [155](https://github.com/ZEISS/libczi/pull/155)      | code cleanup
 0.67.3             | [158](https://github.com/ZEISS/libczi/pull/158)      | have all internal code in its own namespace `libCZI::detail`, update vendored pugixml to version 1.15, fix issue with big-endian-machines
 0.67.4             | [159](https://github.com/ZEISS/libczi/pull/159)      | remove version requirement for external eigen3 package
 0.67.5             | [168](https://github.com/ZEISS/libczi/pull/168)      | fix bug with zstd1-decoding in case of pixeltype BGR48
 0.67.6             | [169](https://github.com/ZEISS/libczi/pull/169)      | fix CI/CD build
 0.68.0             | [171](https://github.com/ZEISS/libczi/pull/171)      | add bitmap creation from compressed subblock data and attachment statistics APIs; improve test integration and CI workflow
 0.69.0             | [172](https://github.com/ZEISS/libczi/pull/172)      | add EXPERIMENTAL chunked-compression
 0.69.1             | [174](https://github.com/ZEISS/libczi/pull/174)      | fix CMake package export for external LZ4 and document vcpkg overlay ports
 0.69.2             | [177](https://github.com/ZEISS/libczi/pull/177)      | fix EOF-behavior of Windows-stream-implementations
 0.70.0             | [180](https://github.com/ZEISS/libczi/pull/180)      | add fractional-seconds to `XmlDateTime`, add new method `ISubBlockMetadataMetadataView::TryGetTagAsXmlDateTime`
 0.71.0             | [181](https://github.com/ZEISS/libczi/pull/181)      | add opt-in XT/XZ dimension mapping, reader open-options string conversion and CZIcmd `--open-options`; see [Reader compatibility options](reader_compatibility.html)
 0.72.0             | [182](https://github.com/ZEISS/libczi/pull/182)      | fix composition of `Bgr96Float` tiles, including mask-aware composition
 0.73.0             | [185](https://github.com/ZEISS/libczi/pull/185)      | add JPEG subblock encoding and decoding with static libjpeg-turbo
 0.73.1             | [189](https://github.com/ZEISS/libczi/pull/189)      | Fix crashes when reading malformed CZI data, reject truncated valid-pixel-mask headers, prevent hangs when parsing numeric metadata, and improve C API validation of handle types and missing display settings.
 0.73.2             | [192](https://github.com/ZEISS/libczi/pull/192)      | a few fixes improving robustness, update zstd to [version 1.6.0](https://github.com/facebook/zstd/releases/tag/v1.6.0)
 0.73.3             | [GHSA-5gqc-v8q8-4294](https://github.com/ZEISS/libczi/security/advisories/GHSA-5gqc-v8q8-4294) | reject a JPEG XR subblock whose container pixel format does not match the codestream color format or bit depth, fixing a heap buffer overflow when decoding such data