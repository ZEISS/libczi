libCZI API
==========

The main goal is to support bindings for more languages and language-ecosystems.
The C-API itself acts as a bridge between the native (C++) implementation of libCZI and other languages that can establish a foreign-function interface based on a shared library that contains C-style (without name mangling etc.) function definitions. libCZI opens up for arbitrary interfacing languages in that way.

It features:
	- Reading and writing metadata.
	- Reading and writing image data (subblocks).
	- Reading subblocks which are compressed with JPEG, JPEG-XR and ZStd.
	- Reading and writing attachments.
	- Works with tiled images and pyramid images.
	- Composing multi-channel images with tinting and gradation curves.

.. image:: ../../_static/images/libczi_api_1_architecture.PNG
   :alt: CZI - architecture overview

General Overview
----------------
At its core, the architecture consists of three main components:

1. libCZI (C++): This is the native implementation of the libCZI (you can find more detail in the :doc:`libCZI  documentation <../mainpage.rst>`), written in C++. It contains the core functionalities and performance-critical components of the library.

2. libCZI-API (C++): Acting as a bridge, the API layer exposes the functionalities of the libCZI to other, external languages. This layer translates calls from external languages into corresponding calls to the native C++ functions.

3. External Language Bindings: This layer consists of bindings for various external languages such as C#, Python, Java, and others. These bindings allow developers to interact with the libCZI API using the syntax and idioms of their chosen language.

Handle ownership and lifetime
-----------------------------
An object handle returned by the API represents one API-owned handle. Release it with the corresponding release function when it is no longer needed. Copying the integer handle value does not create another owned handle or extend its lifetime.

After a successful release, do not use the handle or any copy of it, including by releasing it again. Callers must synchronize release with any other use of the handle, including uses from other threads. Language bindings should clear their stored handle when disposing it and coordinate finalization with explicit disposal so that the handle is not released or used concurrently.

The API's handle checks are limited diagnostics; they are not a guarantee that arbitrary, stale, or previously released handle values can be rejected safely. In particular, do not rely on an error return when using a handle after release.

Working with coordinates and dimension bounds
---------------------------------------------

``CoordinateInterop`` stores a coordinate value for each present dimension.
``DimBoundsInterop`` stores a start and size for each present dimension. Both
structures use a ``dimensions_valid`` bitmask and pack the entries in ascending
dimension ID order. An entry's array index depends on which lower-numbered
dimensions are present. For example, when only Z and T are present, Z is at
index 0 and T is at index 1. Adding or removing a dimension can shift later
entries, so editing the arrays directly requires keeping them in sync with
the mask.

The libCZI API provides utilities for common operations on these structures.

- Use ``libCZI_Utility_ParseCoordinate`` or ``libCZI_Utility_ParseDimBounds`` to
  construct a structure from text, such as ``T7 Z-2`` for a coordinate or
  ``T7:4 Z-2:3`` for bounds.
- Use ``libCZI_Utility_GetCoordinateValue`` or
  ``libCZI_Utility_GetDimBoundsInterval`` to read an entry by dimension ID,
  such as ``kDimensionT``. The getters return
  ``LibCZIApi_ErrorCode_DimensionNotPresent`` when a valid dimension is absent.
- To build a structure from individual values, start with a zero-initialized
  structure and call ``libCZI_Utility_SetCoordinateValue`` or
  ``libCZI_Utility_SetDimBoundsInterval`` in any order. The setters insert or
  replace entries. Use ``libCZI_Utility_ClearCoordinateDimension`` or
  ``libCZI_Utility_ClearDimBoundsDimension`` to remove them.
- Use ``libCZI_Utility_GetValidDimensions`` to list the present dimension IDs
  from either structure's mask. Pass a caller-owned array and its capacity
  in entries. An array with ``kMaxDimensionCount`` entries can hold any valid
  result. The function returns the number of IDs written in ascending order.

Binding authors can choose whether to call these utilities or implement the
bitmask and packed-array operations directly in their target language. Either
approach can sit behind a wrapper that provides dimension-keyed access and
iteration and represents an absent dimension using the language's
optional-value convention.

Versioning of API
^^^^^^^^^^^^^^^^^
To ensure consistency and reliability, the libCZI API uses semantic versioning scheme 2.0. This approach provides a structured method for version control, allowing developers to understand the nature of changes and updates made to the API. The version number is meticulously maintained in the top-level VersionNumber.txt file, which serves as the definitive source for the API's version information. It is crucial that any modifications to the API are accompanied by an appropriate update to this version number, reflecting the scope and impact of the changes.
The version statement allows for four numbers: ``<major>.<minor>.<patch>.<tweak>``. The number for ``<tweak>`` has no semantic meaning.

Errors Codes in LibCZI API
^^^^^^^^^^^^^^^^^^^^^^^^^^
Each function in the API returns an LibCZIApiErrorCode. In general, values greater than zero indicate an error condition; and values less or equal to zero indicate proper operation.
You can find all error codes below:

+-------------------------------------------+-------------------------------------------+
| Error                                     | Description                               |
+===========================================+===========================================+
| LibCZIApi_ErrorCode_OK                    | The operation completed successfully.     |
+-------------------------------------------+-------------------------------------------+
| LibCZIApi_ErrorCode_InvalidArgument       | An invalid argument was supplied to the   |
|                                           | function.                                 |
+-------------------------------------------+-------------------------------------------+
| LibCZIApi_ErrorCode_InvalidHandle         | An invalid handle was supplied to the     |
|                                           | function because it did not pass the      |
|                                           | API's handle checks. These checks do not  |
|                                           | guarantee safe rejection of arbitrary or  |
|                                           | previously released handles; see Handle   |
|                                           | ownership and lifetime above.             |
+-------------------------------------------+-------------------------------------------+
| LibCZIApi_ErrorCode_OutOfMemory           | The operation failed due to an            |
|                                           | out-of-memory condition.                  |
+-------------------------------------------+-------------------------------------------+
| LibCZIApi_ErrorCode_IndexOutOfRange       | A supplied index was out of range.        |
+-------------------------------------------+-------------------------------------------+
| LibCZIApi_ErrorCode_DimensionNotPresent   | The requested dimension is valid but      |
|                                           | absent from the coordinate or bounds.     |
+-------------------------------------------+-------------------------------------------+
| LibCZIApi_ErrorCode_UnspecifiedError      | An unspecified error occurred.            |
+-------------------------------------------+-------------------------------------------+
