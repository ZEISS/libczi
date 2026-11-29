// SPDX-FileCopyrightText: 2017-2022 Carl Zeiss Microscopy GmbH
//
// SPDX-License-Identifier: LGPL-3.0-or-later

#include "include_gtest.h"
#include "inc_libCZI.h"
#include "MockMetadataSegment.h"
#include "utils.h"
#include <codecvt>
#include <locale>
#include <stdexcept>
#include <string>
#include <utility>

using namespace libCZI;
using namespace std;

TEST(MetadataReading, Test1)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto docInfo = md->GetDocumentInfo();

    GeneralDocumentInfo generalDocInfo = docInfo->GetGeneralDocumentInfo();
    EXPECT_TRUE(generalDocInfo.userName_valid && generalDocInfo.userName == L"zeiss") << "userName not as expected.";
    EXPECT_TRUE(generalDocInfo.creationDateTime_valid && generalDocInfo.creationDateTime == L"2013-09-12T11:18:12.2152881-04:00") << "creationDateTime not as expected.";

    auto scalingInfo = docInfo->GetScalingInfo();

    EXPECT_DOUBLE_EQ(scalingInfo.scaleX, 1.6432520108980473e-07);
    EXPECT_DOUBLE_EQ(scalingInfo.scaleY, 1.6432520108980473e-07);

    vector<DimensionIndex> dimensions = docInfo->GetDimensions();
    EXPECT_TRUE(std::find(dimensions.cbegin(), dimensions.cend(), DimensionIndex::C) != dimensions.cend()) << "expected to find C-dimension";
    EXPECT_TRUE(std::find(dimensions.cbegin(), dimensions.cend(), DimensionIndex::T) != dimensions.cend()) << "expected to find T-dimension";
    EXPECT_TRUE(std::find(dimensions.cbegin(), dimensions.cend(), DimensionIndex::S) != dimensions.cend()) << "expected to find S-dimension";
    EXPECT_TRUE(std::find(dimensions.cbegin(), dimensions.cend(), DimensionIndex::B) != dimensions.cend()) << "expected to find B-dimension";
}

TEST(MetadataReading, ScalingInfoExTest)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    const auto docInfo = md->GetDocumentInfo();

    const auto scalingInfo = docInfo->GetScalingInfoEx();

    EXPECT_TRUE(scalingInfo.IsScaleXValid());
    EXPECT_DOUBLE_EQ(scalingInfo.scaleX, 1.6432520108980473e-07);
    EXPECT_TRUE(scalingInfo.IsScaleYValid());
    EXPECT_DOUBLE_EQ(scalingInfo.scaleY, 1.6432520108980473e-07);
    EXPECT_FALSE(scalingInfo.IsScaleZValid());

    EXPECT_STREQ(scalingInfo.defaultUnitFormatX.c_str(), L"um");
    EXPECT_STREQ(scalingInfo.defaultUnitFormatY.c_str(), L"um");
    EXPECT_TRUE(scalingInfo.defaultUnitFormatZ.empty());
}

TEST(MetadataReading, InvalidDataTest1)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::InvalidData);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_FALSE(md->IsXmlValid()) << "Expected invalid XML.";

    EXPECT_THROW(md->GetDocumentInfo(), LibCZIXmlParseException);

    EXPECT_THROW(md->GetXml(), LibCZIXmlParseException);
}

TEST(MetadataReading, InvalidPathTest1)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Document/UserNameX");
    EXPECT_TRUE(!node) << "Not expecting to find this node.";

    EXPECT_THROW(auto node = md->GetChildNodeReadonly("ImageDocument[dd]"), LibCZIMetadataException);
}

TEST(MetadataReading, Test2)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    wstring value;
    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Document/UserName");
    node->TryGetValue(&value);
    EXPECT_STREQ(value.c_str(), L"zeiss");

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/AcquisitionDuration");
    node->TryGetValue(&value);
    EXPECT_STREQ(value.c_str(), L"7761956.9586000005");
}

TEST(MetadataReading, Test3)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    wstring value;
    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/Channels/Channel[Id=Channel:1]");
    bool b = node->TryGetValue(&value);
    EXPECT_FALSE(b) << "not expecting a value for this node";

    node = node->GetChildNodeReadonly("DyeId");
    b = node->TryGetValue(&value);
    EXPECT_TRUE(b) << "expecting a value for this node";
    EXPECT_STREQ(value.c_str(), L"McNamara-Boswell-0434");
}

TEST(MetadataReading, Test4)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    auto cnt = md.use_count();
    EXPECT_EQ(cnt, 1);

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    wstring value;
    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/Channels/Channel[Id=Channel:1]");

    cnt = md.use_count();
    EXPECT_EQ(cnt, 2);

    bool b = node->TryGetValue(&value);
    EXPECT_FALSE(b) << "not expecting a value for this node";

    node.reset();
    EXPECT_EQ(md.use_count(), 1);

    md.reset();
    EXPECT_EQ(md.use_count(), 0);
}

TEST(MetadataReading, Test5)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/SizeX");
    EXPECT_TRUE(!!node) << "this node should exists";

    int32_t value;
    bool b = node->TryGetValueAsInt32(&value);
    EXPECT_TRUE(b && value == 139758) << "not the expected information";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/PixelType");
    b = node->TryGetValueAsInt32(&value);
    EXPECT_FALSE(b) << "did not expected that we can get an int";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/AcquisitionDuration");
    b = node->TryGetValueAsInt32(&value);
    EXPECT_FALSE(b) << "did not expected that we can get an int";
}

TEST(MetadataReading, Test6)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/Channels/Channel[Id=Channel:2]/ExposureTime");
    EXPECT_TRUE(!!node) << "this node should exists";

    uint64_t value;
    bool b = node->TryGetValueAsUInt64(&value);
    EXPECT_TRUE(b && value == 100000000) << "not the expected information";

    int64_t value2;
    b = node->TryGetValueAsInt64(&value2);
    EXPECT_TRUE(b && value2 == 100000000) << "not the expected information";
}

TEST(MetadataReading, Test7)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/AcquisitionDuration");
    EXPECT_TRUE(!!node) << "this node should exists";

    double value;
    bool b = node->TryGetValueAsDouble(&value);
    EXPECT_TRUE(b) << "not the expected information";
    EXPECT_DOUBLE_EQ(value, 7761956.9586000005) << "not the expected information";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/AcquisitionDateAndTime");
    EXPECT_TRUE(!!node) << "this node should exists";

    b = node->TryGetValueAsDouble(&value);
    EXPECT_FALSE(b) << "this should not parse as float";
}

TEST(MetadataReading, Test8)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/HardwareSetting/MicroscopeManager/IsCondenserFocusingAvailable");
    EXPECT_TRUE(!!node) << "this node should exists";

    bool value;
    bool b = node->TryGetValueAsBool(&value);
    EXPECT_TRUE(b && value == false) << "not the expected information";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/HardwareSetting/MicroscopeManager/HasSoftKeyLabeling");
    EXPECT_TRUE(!!node) << "this node should exists";

    b = node->TryGetValueAsBool(&value);
    EXPECT_TRUE(b && value == true) << "not the expected information";
}

TEST(MetadataReading, Test9)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    ASSERT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/S/Scenes/Scene[Index=3]/RegionId");
    ASSERT_TRUE(!!node) << "this node should exists";

    uint64_t value;
    bool b = node->TryGetValueAsUInt64(&value);
    EXPECT_TRUE(b && value == 635145958921364056ULL) << "not the expected information";

    uint32_t value32;
    b = node->TryGetValueAsUInt32(&value32);
    EXPECT_FALSE(b) << "not the expected information";
}

TEST(MetadataReading, NonExistingTest)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/MetadataX/Information/Image");

    EXPECT_TRUE(!node) << "the requested node should not be present";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/Channels/Channel[Id=Channel:X]");
    EXPECT_TRUE(!node) << "the requested node should not be present";
}

static void EnumAllRecursively(IXmlNodeRead* node, std::function<bool(std::shared_ptr<IXmlNodeRead>)> func)
{
    node->EnumChildren(
        [&](std::shared_ptr<IXmlNodeRead> n)->bool
        {
            if (!func(n))
            {
                return false;
            }

            EnumAllRecursively(n.get(), func);
            return true;
        });
}

TEST(MetadataReading, WalkChildrenTest1)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());
    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8_conv;
    vector<string> names;
    EnumAllRecursively(md.get(),
        [&](std::shared_ptr<IXmlNodeRead> n)->bool
        {
            names.push_back(utf8_conv.to_bytes(n->Name()));
            return true;
        });

    auto cnt = md.use_count();
    EXPECT_EQ(cnt, 1);

    uint8_t hash[16];
    CalcHash(hash, names.cbegin(), names.cend());

    static const uint8_t expectedHash[16] = { 0x46,0x3b,0x14,0xa7,0xfc,0xdb,0x39,0xcb,0x01,0x5e,0x31,0x7e,0x75,0xb2,0x50,0xff };
    EXPECT_TRUE(memcmp(hash, expectedHash, 16) == 0) << "hash-code of the result is not as expected";
}

TEST(MetadataReading, WalkChildrenTest2)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());
    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8_conv;
    vector<string> namesAndAttributes;
    EnumAllRecursively(md.get(),
        [&](std::shared_ptr<IXmlNodeRead> n)->bool
        {
            string s(utf8_conv.to_bytes(n->Name()));

            n->EnumAttributes(
                [&](const std::wstring& attribName, const std::wstring& attribValue)->bool
                {
                    s += ":" + utf8_conv.to_bytes(attribName) + "=" + utf8_conv.to_bytes(attribValue);
                    return true;
                });

            namesAndAttributes.push_back(s);
            return true;
        });

    auto cnt = md.use_count();
    EXPECT_EQ(cnt, 1);

    uint8_t hash[16];
    CalcHash(hash, namesAndAttributes.cbegin(), namesAndAttributes.cend());

    static const uint8_t expectedHash[16] = { 0x0a,	0x5a, 0x1a,	0xcd, 0xa0,	0x9b, 0x6d,	0x4d, 0xf1,	0xe7, 0x27,	0x7a, 0x8e,	0xcc, 0xe6,	0xb1 };
    EXPECT_TRUE(memcmp(hash, expectedHash, 16) == 0) << "hash-code of the result is not as expected";
}

TEST(MetadataReading, WalkChildrenTest3)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());
    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    std::wstring_convert<std::codecvt_utf8<wchar_t>> utf8_conv;
    vector<string> namesAndValue;
    EnumAllRecursively(md.get(),
        [&](std::shared_ptr<IXmlNodeRead> n)->bool
        {
            string s(utf8_conv.to_bytes(n->Name()));
            wstring value;
            if (n->TryGetValue(&value))
            {
                s += " -> " + utf8_conv.to_bytes(value);
            }

            namesAndValue.push_back(s);
            return true;
        });

    auto cnt = md.use_count();
    EXPECT_EQ(cnt, 1);

    uint8_t hash[16];
    CalcHash(hash, namesAndValue.cbegin(), namesAndValue.cend());

    static const uint8_t expectedHash[16] = { 0x35,0x84,0x1e,0x9a,0xdf,0xb6,0xce,0x1a,0x88,0x1f,0x7d,0x42,0x1e,0x36,0xd4,0x0f };
    EXPECT_TRUE(memcmp(hash, expectedHash, 16) == 0) << "hash-code of the result is not as expected";
}

TEST(MetadataReading, DimensionInfo1Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data3);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto docInfo = md->GetDocumentInfo();

    vector<DimensionIndex> dimIndices;
    docInfo->EnumDimensions([&](DimensionIndex dimInd)->bool {dimIndices.push_back(dimInd); return true; });

    auto dimInfo = docInfo->GetDimensionInfo(DimensionIndex::Z);

    int start, end;
    dimInfo->GetInterval(&start, &end);

    EXPECT_TRUE(start == 0 && end == 20) << "start or size was not as expected";

    auto dimZ = docInfo->GetDimensionZInfo();

    double offset, increment;
    bool b = dimZ->TryGetIntervalDefinition(&offset, &increment);
    ASSERT_TRUE(b) << "Was expecting an interval definition.";

    EXPECT_DOUBLE_EQ(offset, 0) << "Not the expected result.";
    EXPECT_DOUBLE_EQ(increment, 9.525) << "Not the expected result.";
}

TEST(MetadataReading, DimensionInfo2Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data4);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto docInfo = md->GetDocumentInfo();

    vector<DimensionIndex> dimIndices;
    docInfo->EnumDimensions([&](DimensionIndex dimInd)->bool {dimIndices.push_back(dimInd); return true; });

    auto dimInfo = docInfo->GetDimensionInfo(DimensionIndex::Z);

    int start, end;
    dimInfo->GetInterval(&start, &end);

    EXPECT_TRUE(start == 0 && end == 20) << "start or size was not as expected";

    bool startExplicitlyStated, endExplicitlyStated;
    dimInfo->GetIntervalIsExplicitlyStated(&startExplicitlyStated, &endExplicitlyStated);
    EXPECT_FALSE(startExplicitlyStated) << "startExplicitlyStated expected to be 'false'";
    EXPECT_TRUE(endExplicitlyStated) << "sizeExplicitlyStated expected to be 'true'";

    auto dimZ = docInfo->GetDimensionZInfo();

    double offset, increment;
    bool b = dimZ->TryGetIntervalDefinition(&offset, &increment);
    ASSERT_FALSE(b) << "Was not expecting an interval definition.";

    vector<double> values;
    b = dimZ->TryGetPositionList(&values);
    ASSERT_TRUE(b) << "Was expecting a list definition.";

    vector<double> expected = { 0, 0.5, 1, 1.5 ,2, 2.5, 3, 3.8, 4.2 };
    ASSERT_TRUE(values.size() == expected.size()) << "Was expecting a list of 9 doubles.";

    for (size_t i = 0; i < values.size(); ++i)
    {
        EXPECT_DOUBLE_EQ(values[i], expected[i]) << "Not the expected result.";
    }

    double d;
    ASSERT_TRUE(dimZ->TryGetReferencePosition(&d)) << "Was expecting to have a start-position.";
    EXPECT_DOUBLE_EQ(d, -11.25) << "Not the expected result.";

    ASSERT_FALSE(dimZ->TryGetXyzHandedness(nullptr)) << "Was not expecting to get a true result here.";
    ASSERT_FALSE(dimZ->TryGetZAxisDirection(nullptr)) << "Was not expecting to get a true result here.";
    ASSERT_FALSE(dimZ->TryGetZDriveMode(nullptr)) << "Was not expecting to get a true result here.";
    ASSERT_FALSE(dimZ->TryZDriveSpeed(nullptr)) << "Was not expecting to get a true result here.";

    auto dimT = docInfo->GetDimensionTInfo();
    XmlDateTime startDateTime;
    b = dimT->TryGetStartTime(&startDateTime);
    ASSERT_TRUE(dimZ->TryGetReferencePosition(&d)) << "Was expecting to have a start-time.";
    EXPECT_EQ(startDateTime.year, 1);
    EXPECT_EQ(startDateTime.mon, 1);
    EXPECT_EQ(startDateTime.mday, 1);
    EXPECT_EQ(startDateTime.hour, 0);
    EXPECT_EQ(startDateTime.min, 0);
    EXPECT_EQ(startDateTime.sec, 0);
    EXPECT_EQ(startDateTime.isUTC, false);
    EXPECT_EQ(startDateTime.HasTimeZoneOffset(), false);
}

TEST(MetadataReading, DateTimeParse1Test)
{
    XmlDateTime dt;
    bool b = XmlDateTime::TryParse("2008-08-30T01:45:36.123Z", &dt);
    EXPECT_TRUE(b) << "Expecting a valid parsing.";
    EXPECT_EQ(dt.year, 2008);
    EXPECT_EQ(dt.mon, 8);
    EXPECT_EQ(dt.mday, 30);
    EXPECT_EQ(dt.hour, 1);
    EXPECT_EQ(dt.min, 45);
    EXPECT_EQ(dt.sec, 36);
    EXPECT_EQ(dt.isUTC, true);

    b = XmlDateTime::TryParse("2004-04-12T13:20:00+05:30", &dt);
    EXPECT_TRUE(b) << "Expecting a valid parsing.";
    EXPECT_EQ(dt.year, 2004);
    EXPECT_EQ(dt.mon, 4);
    EXPECT_EQ(dt.mday, 12);
    EXPECT_EQ(dt.hour, 13);
    EXPECT_EQ(dt.min, 20);
    EXPECT_EQ(dt.sec, 0);
    EXPECT_EQ(dt.isUTC, false);
    EXPECT_EQ(dt.HasTimeZoneOffset(), true);
    EXPECT_EQ(dt.offsetHours, 5);
    EXPECT_EQ(dt.offsetMinutes, 30);

    b = XmlDateTime::TryParse("20044-044-12", &dt);
    EXPECT_FALSE(b) << "Not expecting a valid parsing.";

    b = XmlDateTime::TryParse("2002-05-30T09:00:00", &dt);
    EXPECT_TRUE(b) << "Expecting a valid parsing.";
    EXPECT_EQ(dt.year, 2002);
    EXPECT_EQ(dt.mon, 5);
    EXPECT_EQ(dt.mday, 30);
    EXPECT_EQ(dt.hour, 9);
    EXPECT_EQ(dt.min, 0);
    EXPECT_EQ(dt.sec, 0);
    EXPECT_EQ(dt.isUTC, false);
    EXPECT_EQ(dt.HasTimeZoneOffset(), false);

    b = XmlDateTime::TryParse("20044-044-12T13:20:00+05:30", &dt);
    EXPECT_FALSE(b) << "Not expecting a valid parsing.";
}

TEST(MetadataReading, DateTimeFractionParsingTests)
{
    XmlDateTime dt;

    // no fractional part -> 0
    bool b = XmlDateTime::TryParse("2008-08-30T01:45:36Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.sec, 36);
    EXPECT_EQ(dt.fractionalNanoseconds, 0);

    // simple fractional -> padded to nanoseconds
    b = XmlDateTime::TryParse("2008-08-30T01:45:36.123Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.fractionalNanoseconds, 123000000);

    // fractional with trailing zeros -> treated as zero if all zeros
    b = XmlDateTime::TryParse("2008-08-30T01:45:36.000Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.fractionalNanoseconds, 0);

    // example from SubBlockMetadata test: 7 digits padded to 9
    b = XmlDateTime::TryParse("2019-11-15T08:00:43.6707018Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.fractionalNanoseconds, 670701800);

    // truncation (no rounding) when extra digits less than rounding threshold
    b = XmlDateTime::TryParse("2008-08-30T01:45:36.1234567894Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.fractionalNanoseconds, 123456789);

    // truncation (no rounding) when the first discarded digit >= '5'
    b = XmlDateTime::TryParse("2008-08-30T01:45:36.1234567895Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.fractionalNanoseconds, 123456789);

    // truncation (no rounding) that would overflow nanoseconds: clamp to 999,999,999 (no carry into seconds)
    b = XmlDateTime::TryParse("2008-08-30T01:45:36.9999999995Z", &dt);
    EXPECT_TRUE(b);
    EXPECT_EQ(dt.fractionalNanoseconds, 999999999);
    EXPECT_EQ(dt.sec, 36) << "Truncation must not carry into seconds (project choice: clamp).";
}

TEST(MetadataReading, DateTimeToXmlStringTests)
{
    // no fractional part -> no fraction emitted
    {
        XmlDateTime dt;
        dt.Clear();
        dt.year = 2008; dt.mon = 8; dt.mday = 30;
        dt.hour = 1; dt.min = 45; dt.sec = 36;
        dt.isUTC = true;
        dt.fractionalNanoseconds = 0;
        std::string s = dt.ToXmlString();
        EXPECT_EQ(s, "2008-08-30T01:45:36Z");
    }

    // fractional seconds -> trimmed representation
    {
        XmlDateTime dt;
        dt.Clear();
        dt.year = 2008; dt.mon = 8; dt.mday = 30;
        dt.hour = 1; dt.min = 45; dt.sec = 36;
        dt.isUTC = true;
        dt.fractionalNanoseconds = 123000000; // should become ".123"
        EXPECT_EQ(dt.ToXmlString(), "2008-08-30T01:45:36.123Z");
    }

    // example matching SubBlockMetadata test: 7 digits -> ".6707018"
    {
        XmlDateTime dt;
        dt.Clear();
        dt.year = 2019; dt.mon = 11; dt.mday = 15;
        dt.hour = 8; dt.min = 0; dt.sec = 43;
        dt.isUTC = true;
        dt.fractionalNanoseconds = 670701800; // ".6707018"
        EXPECT_EQ(dt.ToXmlString(), "2019-11-15T08:00:43.6707018Z");
    }

    // fractional with single-digit -> ".1" and timezone offset emitted
    {
        XmlDateTime dt;
        dt.Clear();
        dt.year = 2008; dt.mon = 8; dt.mday = 30;
        dt.hour = 1; dt.min = 45; dt.sec = 36;
        dt.isUTC = false;
        dt.offsetHours = 5;
        dt.offsetMinutes = 30;
        dt.fractionalNanoseconds = 100000000; // ".1"
        EXPECT_EQ(dt.ToXmlString(), "2008-08-30T01:45:36.1+05:30");
    }

    // full 9-digit fractional part preserved
    {
        XmlDateTime dt;
        dt.Clear();
        dt.year = 2008; dt.mon = 8; dt.mday = 30;
        dt.hour = 1; dt.min = 45; dt.sec = 36;
        dt.isUTC = true;
        dt.fractionalNanoseconds = 999999999;
        EXPECT_EQ(dt.ToXmlString(), "2008-08-30T01:45:36.999999999Z");
    }
}

TEST(MetadataReading, DimensionInfoChannels1Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data1);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto docInfo = md->GetDocumentInfo();

    auto channels = docInfo->GetDimensionChannelsInfo();
}

TEST(MetadataReading, DimensionInfoChannels2Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data5);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto docInfo = md->GetDocumentInfo();

    auto channels = docInfo->GetDimensionChannelsInfo();

    ASSERT_EQ(channels->GetChannelCount(), 3) << "Was expecting to find 3 channels.";

    auto ch1 = channels->GetChannel(0);
    SpectrumCharacteristics characteristics;
    wstring channelName, channelId;
    ASSERT_TRUE(ch1->TryGetAttributeName(&channelName) && channelName == L"Ch1");
    ASSERT_TRUE(ch1->TryGetAttributeId(&channelId) && channelId == L"Ch1");
    bool b = ch1->TryGetIlluminationWavelength(&characteristics);
    ASSERT_TRUE(b && characteristics.type == SpectrumCharacteristics::InformationType::Ranges && characteristics.ranges.size() == 3);
    ASSERT_TRUE(characteristics.ranges[0].singleValue == false);
    EXPECT_DOUBLE_EQ(characteristics.ranges[0].startOrSingleValue, 400);
    EXPECT_DOUBLE_EQ(characteristics.ranges[0].end, 420);

    ASSERT_TRUE(characteristics.ranges[1].singleValue == false);
    EXPECT_DOUBLE_EQ(characteristics.ranges[1].startOrSingleValue, 460);
    EXPECT_DOUBLE_EQ(characteristics.ranges[1].end, 500);

    ASSERT_TRUE(characteristics.ranges[2].singleValue == true);
    EXPECT_DOUBLE_EQ(characteristics.ranges[2].startOrSingleValue, 600);

    auto ch2 = channels->GetChannel(1);
    ASSERT_TRUE(ch2->TryGetAttributeName(&channelName) && channelName == L"ch2");
    ASSERT_TRUE(ch2->TryGetAttributeId(&channelId) && channelId == L"FITC");
    b = ch2->TryGetIlluminationWavelength(&characteristics);
    EXPECT_FALSE(b);

    auto ch3 = channels->GetChannel(2);
    ASSERT_TRUE(ch3->TryGetAttributeName(&channelName) && channelName == L"ch3");
    ASSERT_TRUE(ch3->TryGetAttributeId(&channelId) && channelId == L"Rhodamin");
    b = ch3->TryGetIlluminationWavelength(&characteristics);
    EXPECT_TRUE(b);
    ASSERT_TRUE(b && characteristics.type == SpectrumCharacteristics::InformationType::Ranges && characteristics.ranges.size() == 5);
    ASSERT_TRUE(characteristics.ranges[0].singleValue == false);
    EXPECT_TRUE(characteristics.ranges[0].startOrSingleValue <= (numeric_limits<double>::min)());
    EXPECT_DOUBLE_EQ(characteristics.ranges[0].end, 100);
    ASSERT_TRUE(characteristics.ranges[1].singleValue == false);
    EXPECT_DOUBLE_EQ(characteristics.ranges[1].startOrSingleValue, 400);
    EXPECT_DOUBLE_EQ(characteristics.ranges[1].end, 480);
    ASSERT_TRUE(characteristics.ranges[2].singleValue == false);
    EXPECT_DOUBLE_EQ(characteristics.ranges[2].startOrSingleValue, 500);
    EXPECT_DOUBLE_EQ(characteristics.ranges[2].end, 520);
    ASSERT_TRUE(characteristics.ranges[3].singleValue == true);
    EXPECT_DOUBLE_EQ(characteristics.ranges[3].startOrSingleValue, 600);
    ASSERT_TRUE(characteristics.ranges[4].singleValue == false);
    EXPECT_DOUBLE_EQ(characteristics.ranges[4].startOrSingleValue, 800);
    EXPECT_TRUE(characteristics.ranges[4].end <= (numeric_limits<double>::max)());
}

TEST(MetadataReading, DimensionInfoChannels3Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data5);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());
    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";
    auto docInfo = md->GetDocumentInfo();
    auto channels = docInfo->GetDimensionChannelsInfo();
    ASSERT_EQ(channels->GetChannelCount(), 3) << "Was expecting to find 3 channels.";

    auto ch1 = channels->GetChannel(0);
    RangeOrSingleValue<std::uint64_t> exposureTime;
    bool b = ch1->TryGetExposureTime(&exposureTime);
    ASSERT_TRUE(b);
    EXPECT_FALSE(exposureTime.singleValue);
    EXPECT_EQ(exposureTime.startOrSingleValue, 100);
    EXPECT_EQ(exposureTime.end, 2993);

    auto ch2 = channels->GetChannel(1);
    b = ch2->TryGetExposureTime(&exposureTime);
    ASSERT_TRUE(b);
    EXPECT_TRUE(exposureTime.singleValue);
    EXPECT_EQ(exposureTime.startOrSingleValue, 10099);

    auto ch3 = channels->GetChannel(2);
    b = ch3->TryGetExposureTime(&exposureTime);
    ASSERT_FALSE(b);
}

TEST(MetadataReading, DimensionInfoAiryScan1Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data6);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());
    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";
    auto docInfo = md->GetDocumentInfo();
    auto channels = docInfo->GetDimensionChannelsInfo();
    ASSERT_EQ(channels->GetChannelCount(), 1) << "Was expecting to find 1 channel.";

    auto ch1 = channels->GetChannel(0);
    auto airyScan = ch1->GetAiryscanSettings();
    ASSERT_TRUE(airyScan);
    auto fastAiryScan = airyScan->GetFastAiryScanSettings();
    ASSERT_TRUE(fastAiryScan);
    vector<int> fiberMapping;
    bool b = fastAiryScan->TryGetFiberMapping(&fiberMapping);
    ASSERT_TRUE(b);
    EXPECT_TRUE(
        fiberMapping.size() == 10 && fiberMapping[0] == 1 && fiberMapping[1] == 2 && fiberMapping[2] == 3 && fiberMapping[3] == 4 &&
        fiberMapping[4] == 5 && fiberMapping[5] == 6 && fiberMapping[6] == 7 && fiberMapping[7] == 8 && fiberMapping[8] == 10 &&
        fiberMapping[9] == 22);
    IFastAiryScanSettings::Vector v;
    b = fastAiryScan->TryGetIlluminationLinePixels(&v);
    ASSERT_TRUE(b);
    EXPECT_NEAR(v.x, 0, 0.0001);
    EXPECT_NEAR(v.y, 4, 0.0001);
    b = fastAiryScan->TryGetIlluminationLine(&v);
    ASSERT_TRUE(b);
    EXPECT_NEAR(v.x, 0, 0.0001);
    EXPECT_NEAR(v.y, 3.975, 0.0001);
    double val;
    b = fastAiryScan->TryGetEffectiveNAinX(&val);
    ASSERT_TRUE(b);
    EXPECT_NEAR(val, 0.43, 0.0001);
    b = fastAiryScan->TryGetEffectiveNAinY(&val);
    ASSERT_TRUE(b);
    EXPECT_NEAR(val, 0.38, 0.0001);
}

TEST(MetadataReading, DimensionInfoAtrribute1Test)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data6);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());
    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";
    auto docInfo = md->GetDocumentInfo();
    auto channels = docInfo->GetDimensionChannelsInfo();
    ASSERT_EQ(channels->GetChannelCount(), 1) << "Was expecting to find 1 channel.";

    auto ch1 = channels->GetChannel(0);
    ASSERT_TRUE(ch1);

    wstring id;
    bool b = ch1->TryGetAttributeId(&id);
    ASSERT_TRUE(b);
    EXPECT_EQ(id.compare(L"Channel:1"), 0);
}

TEST(MetadataReading, AccessNodeWithIndexTest)
{
    auto mockMdSegment = make_shared<MockMetadataSegment>();
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[0]");
    ASSERT_TRUE(node);
    wstring id;
    wstring name;
    EXPECT_TRUE(node->TryGetAttribute(L"Id", &id));
    EXPECT_TRUE(node->TryGetAttribute(L"Name", &name));
    EXPECT_EQ(id.compare(L"Channel:1"), 0);
    EXPECT_EQ(name.compare(L"DAPI"), 0);

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[1]");
    ASSERT_TRUE(node);
    EXPECT_TRUE(node->TryGetAttribute(L"Id", &id));
    EXPECT_TRUE(node->TryGetAttribute(L"Name", &name));
    EXPECT_EQ(id.compare(L"Channel:2"), 0);
    EXPECT_EQ(name.compare(L"QD655"), 0);

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[2]");
    ASSERT_TRUE(node);
    EXPECT_TRUE(node->TryGetAttribute(L"Id", &id));
    EXPECT_TRUE(node->TryGetAttribute(L"Name", &name));
    EXPECT_EQ(id.compare(L"Channel:3"), 0);
    EXPECT_EQ(name.compare(L"QD605"), 0);

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[3]");
    ASSERT_TRUE(node);
    EXPECT_TRUE(node->TryGetAttribute(L"Id", &id));
    EXPECT_TRUE(node->TryGetAttribute(L"Name", &name));
    EXPECT_EQ(id.compare(L"Channel:4"), 0);
    EXPECT_EQ(name.compare(L"QD705"), 0);

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[4]");
    ASSERT_TRUE(node);
    EXPECT_TRUE(node->TryGetAttribute(L"Id", &id));
    EXPECT_TRUE(node->TryGetAttribute(L"Name", &name));
    EXPECT_EQ(id.compare(L"Channel:5"), 0);
    EXPECT_EQ(name.compare(L"QD565"), 0);
}

TEST(MetadataReading, AccessNodeWithInvalidIndexAndExpectExceptionTest)
{
    const auto mockMdSegment = make_shared<MockMetadataSegment>();
    const auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    // this path does not exist, but the path is syntactically correct - therefore we expect a nullptr (and not an exception)
    EXPECT_FALSE(md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[5]"));

    // those paths are syntactically incorrect - therefore we expect an exception

    // index is larger than unsigned 32-bit int
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[4958123987]"),
        libCZI::LibCZIMetadataException);

    // index is larger than unsigned 32-bit int
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[495812394234234587]"),
        libCZI::LibCZIMetadataException);

    // index is not a number
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[2 3]"),
        libCZI::LibCZIMetadataException);
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[abc]"),
        libCZI::LibCZIMetadataException);

    // index is not a number (we do not allow a sign)
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[+3]"),
        libCZI::LibCZIMetadataException);

    // index is not a valid number (we do not allow a sign)
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[-3]"),
        libCZI::LibCZIMetadataException);

    // two consecutive slashes are not allowed
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument//Metadata/DisplaySetting/Channels/Channel[1]"),
        libCZI::LibCZIMetadataException);

    // a slash at the end is not allowed
    EXPECT_THROW(
        md->GetChildNodeReadonly("ImageDocument/Metadata/DisplaySetting/Channels/Channel[1]/"),
        libCZI::LibCZIMetadataException);

    // a slash at the beginning is not allowed
    EXPECT_THROW(
        md->GetChildNodeReadonly("/ImageDocument/Metadata/DisplaySetting/Channels/Channel[1]"),
        libCZI::LibCZIMetadataException);

    // a slash at the beginning and the end is not allowed
    EXPECT_THROW(
        md->GetChildNodeReadonly("/ImageDocument/Metadata/DisplaySetting/Channels/Channel[1]/"),
        libCZI::LibCZIMetadataException);
}

TEST(MetadataReading, AccessNodeWithNonExistingPathAndExpectError)
{
    const auto mockMdSegment = make_shared<MockMetadataSegment>(MockMetadataSegment::Type::Data5);
    const auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    EXPECT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/Channels/Channel[0]");
    EXPECT_TRUE(node) << "expecting to find this node.";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/Dimensions/Channels/Channel[3]");
    EXPECT_FALSE(node) << "not expecting to find this node.";

    node = md->GetChildNodeReadonly("ImageDocument/Metadata/XYZ/abc/DEF/kij/lmn[1]");
    EXPECT_FALSE(node) << "not expecting to find this node.";
}

namespace
{
    // A minimal IMetadataSegment that serves a caller-provided XML string verbatim.
    // This lets an individual conversion be exercised with exact element text - in
    // particular, numeric values that carry trailing whitespace.
    class InlineXmlMetadataSegment : public IMetadataSegment
    {
    private:
        std::string xmlData;
    public:
        explicit InlineXmlMetadataSegment(std::string xml) : xmlData(std::move(xml)) {}

        std::shared_ptr<const void> GetRawData(MemBlkType type, size_t* ptrSize) override
        {
            (void)type;
            (void)ptrSize;
            throw std::logic_error("Function not implemented.");
        }

        void DangerousGetRawData(MemBlkType type, const void*& ptr, size_t& size) const override
        {
            switch (type)
            {
            case XmlMetadata:
                ptr = this->xmlData.c_str();
                size = this->xmlData.length();
                break;
            case Attachment:
                ptr = nullptr;
                size = 0;
                break;
            default:
                throw std::logic_error("illegal value for type");
            }
        }
    };
}

TEST(MetadataReading, NumericValueWithTrailingWhitespaceIsParsed)
{
    // A numeric element whose text carries trailing whitespace - a trailing space,
    // or a newline plus indent as produced by ordinary pretty-printed XML - must
    // still parse to its value. The whitespace after the number is insignificant.
    const char* xml =
        "<?xml version=\"1.0\"?>"
        "<ImageDocument><Metadata><Information><Image>"
        "<SizeX>42 </SizeX>"
        "<AcquisitionDuration>1234.5\n  </AcquisitionDuration>"
        "</Image></Information></Metadata></ImageDocument>";

    auto mockMdSegment = make_shared<InlineXmlMetadataSegment>(xml);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    ASSERT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    // trailing space after an integer
    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/SizeX");
    ASSERT_TRUE(!!node) << "this node should exists";

    int32_t intValue;
    bool b = node->TryGetValueAsInt32(&intValue);
    EXPECT_TRUE(b && intValue == 42) << "expected the integer to parse despite the trailing space";

    // trailing newline and indent after a floating-point value
    node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/AcquisitionDuration");
    ASSERT_TRUE(!!node) << "this node should exists";

    double doubleValue;
    b = node->TryGetValueAsDouble(&doubleValue);
    ASSERT_TRUE(b) << "expected the double to parse despite the trailing whitespace";
    EXPECT_DOUBLE_EQ(doubleValue, 1234.5) << "not the expected information";
}

TEST(MetadataReading, TrailingNonWhitespaceStillDoesNotParse)
{
    // Genuine trailing non-whitespace must still be rejected - skipping trailing
    // whitespace must not turn into accepting arbitrary trailing characters.
    const char* xml =
        "<?xml version=\"1.0\"?>"
        "<ImageDocument><Metadata><Information><Image>"
        "<SizeX>42abc</SizeX>"
        "</Image></Information></Metadata></ImageDocument>";

    auto mockMdSegment = make_shared<InlineXmlMetadataSegment>(xml);
    auto md = CreateMetaFromMetadataSegment(mockMdSegment.get());

    ASSERT_TRUE(md->IsXmlValid()) << "Expected valid XML.";

    auto node = md->GetChildNodeReadonly("ImageDocument/Metadata/Information/Image/SizeX");
    ASSERT_TRUE(!!node) << "this node should exists";

    int32_t intValue;
    bool b = node->TryGetValueAsInt32(&intValue);
    EXPECT_FALSE(b) << "trailing non-whitespace must not parse as an integer";
}

TEST(MetadataReading, NumericTrailingWhitespaceAcrossAllAccessors)
{
    for (const char* value : { "42", "42 ", "42\t", "42\r\n  ", " 42 \t", "42abc", "42 abc", "42\tabc" })
    {
        SCOPED_TRACE(value);
        const bool expectedSuccess = std::string(value).find("abc") == std::string::npos;
        auto segment = make_shared<InlineXmlMetadataSegment>(
            std::string("<ImageDocument><Value>") + value + "</Value></ImageDocument>");
        auto metadata = CreateMetaFromMetadataSegment(segment.get());
        ASSERT_TRUE(metadata->IsXmlValid());
        auto node = metadata->GetChildNodeReadonly("ImageDocument/Value");
        ASSERT_TRUE(node);

        double d = 7;
        float f = 7;
        int32_t i32 = 7;
        uint32_t u32 = 7;
        int64_t i64 = 7;
        uint64_t u64 = 7;
        EXPECT_EQ(node->TryGetValueAsDouble(&d), expectedSuccess);
        EXPECT_EQ(node->TryGetValueAsFloat(&f), expectedSuccess);
        EXPECT_EQ(node->TryGetValueAsInt32(&i32), expectedSuccess);
        EXPECT_EQ(node->TryGetValueAsUInt32(&u32), expectedSuccess);
        EXPECT_EQ(node->TryGetValueAsInt64(&i64), expectedSuccess);
        EXPECT_EQ(node->TryGetValueAsUInt64(&u64), expectedSuccess);
        const int expectedValue = expectedSuccess ? 42 : 7;
        EXPECT_DOUBLE_EQ(d, expectedValue);
        EXPECT_FLOAT_EQ(f, expectedValue);
        EXPECT_EQ(i32, expectedValue);
        EXPECT_EQ(u32, expectedValue);
        EXPECT_EQ(i64, expectedValue);
        EXPECT_EQ(u64, expectedValue);
    }
}

TEST(MetadataReading, WhitespaceOnlyFloatingPointValuesAreRejected)
{
    for (const auto& value : {
        std::make_pair(" ", "&#32;"),
        std::make_pair("\t", "&#9;"),
        std::make_pair("\r\n  ", "&#13;&#10;&#32;&#32;") })
    {
        SCOPED_TRACE(value.second);
        // Character references preserve whitespace-only PCDATA for the conversion test.
        auto segment = make_shared<InlineXmlMetadataSegment>(
            std::string("<ImageDocument><Value>") + value.second + "</Value></ImageDocument>");
        auto metadata = CreateMetaFromMetadataSegment(segment.get());
        ASSERT_TRUE(metadata->IsXmlValid());
        auto node = metadata->GetChildNodeReadonly("ImageDocument/Value");
        ASSERT_TRUE(node);

        std::wstring text;
        ASSERT_TRUE(node->TryGetValue(&text));
        ASSERT_EQ(text, std::wstring(value.first, value.first + std::strlen(value.first)));

        double double_value = 7.5;
        float float_value = 7.5f;
        EXPECT_FALSE(node->TryGetValueAsDouble(&double_value));
        EXPECT_DOUBLE_EQ(double_value, 7.5);
        EXPECT_FALSE(node->TryGetValueAsFloat(&float_value));
        EXPECT_FLOAT_EQ(float_value, 7.5f);
    }
}
