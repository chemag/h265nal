/*
 *  Copyright (c) Facebook, Inc. and its affiliates.
 */

#include "h265_rtp_ap_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h265_common.h"
#include "rtc_common.h"

namespace h265nal {

class H265RtpApParserTest : public ::testing::Test {
 public:
  H265RtpApParserTest() {}
  ~H265RtpApParserTest() override {}
};

TEST_F(H265RtpApParserTest, TestSampleAUD) {
  // AP (Aggregation Packet) containing VPS, PPS, SPS
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // AP header
      0x60, 0x01,
      // NALU 1 size
      0x00, 0x17,
      // NALU 1 (VPS)
      0x40, 0x01, 0x0c, 0x01, 0xff, 0xff, 0x01, 0x60, 0x00, 0x00, 0x03, 0x00,
      0xb0, 0x00, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x5d, 0xac, 0x09,
      // NALU 2 size
      0x00, 0x27,
      // NALU 2 (SPS)
      0x42, 0x01, 0x01, 0x01, 0x60, 0x00, 0x00, 0x03, 0x00, 0xb0, 0x00, 0x00,
      0x03, 0x00, 0x00, 0x03, 0x00, 0x5d, 0xa0, 0x02, 0x80, 0x80, 0x2e, 0x1f,
      0x13, 0x96, 0xbb, 0x93, 0x24, 0xba, 0x94, 0x82, 0x81, 0x01, 0x01, 0x76,
      0x85, 0x09, 0x40,
      // NALU 3 size
      0x00, 0x0a,
      // NALU 3 (PPS)
      0x44, 0x01, 0xc0, 0xe2, 0x4f, 0x09, 0x41, 0xec, 0x10, 0x80};
  // fuzzer::conv: begin
  H265BitstreamParserState bitstream_parser_state;
  auto rtp_ap = H265RtpApParser::ParseRtpAp(buffer, arraysize(buffer),
                                            &bitstream_parser_state);
  // fuzzer::conv: end

  EXPECT_TRUE(rtp_ap != nullptr);

  // check the common header
  auto& header = rtp_ap->header;
  EXPECT_EQ(0, header->forbidden_zero_bit);
  EXPECT_EQ(NalUnitType::AP, header->nal_unit_type);
  EXPECT_EQ(0, header->nuh_layer_id);
  EXPECT_EQ(1, header->nuh_temporal_id_plus1);

  // check there are 3 valid NAL units
  EXPECT_EQ(3, rtp_ap->nal_unit_sizes.size());
  EXPECT_EQ(3, rtp_ap->nal_unit_headers.size());
  EXPECT_EQ(3, rtp_ap->nal_unit_payloads.size());

  // check the types
  EXPECT_EQ(NalUnitType::VPS_NUT, rtp_ap->nal_unit_headers[0]->nal_unit_type);
  EXPECT_EQ(NalUnitType::SPS_NUT, rtp_ap->nal_unit_headers[1]->nal_unit_type);
  EXPECT_EQ(NalUnitType::PPS_NUT, rtp_ap->nal_unit_headers[2]->nal_unit_type);

  // check the parser state
}

TEST_F(H265RtpApParserTest, TestSampleApWithSlice) {
  // AP (Aggregation Packet) containing VPS, SPS, PPS, the start of an
  // IDR_W_RADL slice segment, and an AUD. The slice segment parser reads
  // the slice segment header only, and stops well before the end of the
  // NAL unit: the AUD must still be found after it.
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // AP header
      0x60, 0x01,
      // NALU 1 size
      0x00, 0x17,
      // NALU 1 (VPS)
      0x40, 0x01, 0x0c, 0x01, 0xff, 0xff, 0x01, 0x60, 0x00, 0x00, 0x03, 0x00,
      0xb0, 0x00, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x5d, 0xac, 0x09,
      // NALU 2 size
      0x00, 0x27,
      // NALU 2 (SPS)
      0x42, 0x01, 0x01, 0x01, 0x60, 0x00, 0x00, 0x03, 0x00, 0xb0, 0x00, 0x00,
      0x03, 0x00, 0x00, 0x03, 0x00, 0x5d, 0xa0, 0x02, 0x80, 0x80, 0x2e, 0x1f,
      0x13, 0x96, 0xbb, 0x93, 0x24, 0xba, 0x94, 0x82, 0x81, 0x01, 0x01, 0x76,
      0x85, 0x09, 0x40,
      // NALU 3 size
      0x00, 0x0a,
      // NALU 3 (PPS)
      0x44, 0x01, 0xc0, 0xe2, 0x4f, 0x09, 0x41, 0xec, 0x10, 0x80,
      // NALU 4 size
      0x00, 0x1b,
      // NALU 4 (IDR_W_RADL)
      0x26, 0x01, 0xaf, 0x0d, 0x70, 0xfd, 0xf4, 0x6e, 0xf0, 0x3c, 0x7e, 0x63,
      0xc8, 0x15, 0xf5, 0xf7, 0x6e, 0x52, 0x0f, 0xd3, 0xb5, 0x44, 0x61, 0x58,
      0x24, 0x68, 0xe0,
      // NALU 5 size
      0x00, 0x03,
      // NALU 5 (AUD)
      0x46, 0x01, 0x50};
  // fuzzer::conv: begin
  H265BitstreamParserState bitstream_parser_state;
  auto rtp_ap = H265RtpApParser::ParseRtpAp(buffer, arraysize(buffer),
                                            &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(rtp_ap != nullptr);

  // check there are 5 valid NAL units
  ASSERT_EQ(5, rtp_ap->nal_unit_sizes.size());
  ASSERT_EQ(5, rtp_ap->nal_unit_headers.size());
  ASSERT_EQ(5, rtp_ap->nal_unit_payloads.size());

  // check the sizes (the escaped ones, as in the packet)
  EXPECT_EQ(0x17, rtp_ap->nal_unit_sizes[0]);
  EXPECT_EQ(0x27, rtp_ap->nal_unit_sizes[1]);
  EXPECT_EQ(0x0a, rtp_ap->nal_unit_sizes[2]);
  EXPECT_EQ(0x1b, rtp_ap->nal_unit_sizes[3]);
  EXPECT_EQ(0x03, rtp_ap->nal_unit_sizes[4]);

  // check the types
  EXPECT_EQ(NalUnitType::VPS_NUT, rtp_ap->nal_unit_headers[0]->nal_unit_type);
  EXPECT_EQ(NalUnitType::SPS_NUT, rtp_ap->nal_unit_headers[1]->nal_unit_type);
  EXPECT_EQ(NalUnitType::PPS_NUT, rtp_ap->nal_unit_headers[2]->nal_unit_type);
  EXPECT_EQ(NalUnitType::IDR_W_RADL,
            rtp_ap->nal_unit_headers[3]->nal_unit_type);
  EXPECT_EQ(NalUnitType::AUD_NUT, rtp_ap->nal_unit_headers[4]->nal_unit_type);

  // check some values
  auto& slice_segment_header =
      rtp_ap->nal_unit_payloads[3]->slice_segment_layer->slice_segment_header;
  EXPECT_EQ(13, slice_segment_header->slice_qp_delta);
  EXPECT_EQ(2, rtp_ap->nal_unit_payloads[4]->aud->pic_type);
}

TEST_F(H265RtpApParserTest, TestSampleApZeroBytesBeforeSize) {
  // AP (Aggregation Packet) containing VPS, SPS, PPS, the start of an
  // IDR_W_RADL slice segment that ends with 2 zero bytes, and an AUD. The
  // 2 zero bytes and the AUD size ("00 03") that follows them look like
  // an emulation prevention sequence ("00 00 03") across the boundary
  // between the 2 aggregation units. It is not one: the NALU sizes are
  // not part of any NAL unit, and only the bytes of each NAL unit are
  // unescaped.
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // AP header
      0x60, 0x01,
      // NALU 1 size
      0x00, 0x17,
      // NALU 1 (VPS)
      0x40, 0x01, 0x0c, 0x01, 0xff, 0xff, 0x01, 0x60, 0x00, 0x00, 0x03, 0x00,
      0xb0, 0x00, 0x00, 0x03, 0x00, 0x00, 0x03, 0x00, 0x5d, 0xac, 0x09,
      // NALU 2 size
      0x00, 0x27,
      // NALU 2 (SPS)
      0x42, 0x01, 0x01, 0x01, 0x60, 0x00, 0x00, 0x03, 0x00, 0xb0, 0x00, 0x00,
      0x03, 0x00, 0x00, 0x03, 0x00, 0x5d, 0xa0, 0x02, 0x80, 0x80, 0x2e, 0x1f,
      0x13, 0x96, 0xbb, 0x93, 0x24, 0xba, 0x94, 0x82, 0x81, 0x01, 0x01, 0x76,
      0x85, 0x09, 0x40,
      // NALU 3 size
      0x00, 0x0a,
      // NALU 3 (PPS)
      0x44, 0x01, 0xc0, 0xe2, 0x4f, 0x09, 0x41, 0xec, 0x10, 0x80,
      // NALU 4 size
      0x00, 0x1d,
      // NALU 4 (IDR_W_RADL, ending with 2 zero bytes)
      0x26, 0x01, 0xaf, 0x0d, 0x70, 0xfd, 0xf4, 0x6e, 0xf0, 0x3c, 0x7e, 0x63,
      0xc8, 0x15, 0xf5, 0xf7, 0x6e, 0x52, 0x0f, 0xd3, 0xb5, 0x44, 0x61, 0x58,
      0x24, 0x68, 0xe0, 0x00, 0x00,
      // NALU 5 size
      0x00, 0x03,
      // NALU 5 (AUD)
      0x46, 0x01, 0x50};
  // fuzzer::conv: begin
  H265BitstreamParserState bitstream_parser_state;
  auto rtp_ap = H265RtpApParser::ParseRtpAp(buffer, arraysize(buffer),
                                            &bitstream_parser_state);
  // fuzzer::conv: end

  ASSERT_TRUE(rtp_ap != nullptr);

  // check there are 5 valid NAL units
  ASSERT_EQ(5, rtp_ap->nal_unit_sizes.size());
  ASSERT_EQ(5, rtp_ap->nal_unit_headers.size());
  ASSERT_EQ(5, rtp_ap->nal_unit_payloads.size());

  // check the sizes of the last 2 NAL units
  EXPECT_EQ(0x1d, rtp_ap->nal_unit_sizes[3]);
  EXPECT_EQ(0x03, rtp_ap->nal_unit_sizes[4]);

  // check the types of the last 2 NAL units
  EXPECT_EQ(NalUnitType::IDR_W_RADL,
            rtp_ap->nal_unit_headers[3]->nal_unit_type);
  EXPECT_EQ(NalUnitType::AUD_NUT, rtp_ap->nal_unit_headers[4]->nal_unit_type);
  EXPECT_EQ(2, rtp_ap->nal_unit_payloads[4]->aud->pic_type);
}

}  // namespace h265nal
