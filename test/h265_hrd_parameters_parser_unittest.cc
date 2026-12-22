/*
 *  Copyright (c) Facebook, Inc. and its affiliates.
 */

#include "h265_hrd_parameters_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "h265_common.h"
#include "rtc_common.h"

namespace h265nal {

class H265HrdParametersParserTest : public ::testing::Test {
 public:
  H265HrdParametersParserTest() {}
  ~H265HrdParametersParserTest() override {}
};

TEST_F(H265HrdParametersParserTest, TestSampleHrdParameters) {
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      0x80, 0x17, 0x79, 0x44, 0x00, 0x05, 0xb8, 0xd8,
      0x00, 0x07, 0xa1, 0x20, 0x40, 0x00
  };
  // fuzzer::conv: begin
  uint32_t commonInfPresentFlag = 1;
  uint32_t maxNumSubLayersMinus1 = 0;
  auto hrd_parameters = H265HrdParametersParser::ParseHrdParameters(
      buffer, arraysize(buffer), commonInfPresentFlag, maxNumSubLayersMinus1);
  // fuzzer::conv: end

  EXPECT_TRUE(hrd_parameters != nullptr);

  EXPECT_EQ(1, hrd_parameters->nal_hrd_parameters_present_flag);
  EXPECT_EQ(0, hrd_parameters->vcl_hrd_parameters_present_flag);
  EXPECT_EQ(0, hrd_parameters->sub_pic_hrd_params_present_flag);
  EXPECT_EQ(0, hrd_parameters->tick_divisor_minus2);
  EXPECT_EQ(0, hrd_parameters->du_cpb_removal_delay_increment_length_minus1);
  EXPECT_EQ(0, hrd_parameters->sub_pic_cpb_params_in_pic_timing_sei_flag);
  EXPECT_EQ(0, hrd_parameters->dpb_output_delay_du_length_minus1);
  EXPECT_EQ(0, hrd_parameters->bit_rate_scale);
  EXPECT_EQ(0, hrd_parameters->cpb_size_scale);
  EXPECT_EQ(0, hrd_parameters->cpb_size_du_scale);
  EXPECT_EQ(23, hrd_parameters->initial_cpb_removal_delay_length_minus1);
  EXPECT_EQ(15, hrd_parameters->au_cpb_removal_delay_length_minus1);
  EXPECT_EQ(5, hrd_parameters->dpb_output_delay_length_minus1);
  EXPECT_THAT(hrd_parameters->fixed_pic_rate_general_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(hrd_parameters->fixed_pic_rate_within_cvs_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(hrd_parameters->elemental_duration_in_tc_minus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(hrd_parameters->low_delay_hrd_flag,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(hrd_parameters->cpb_cnt_minus1, ::testing::ElementsAreArray({0}));

  auto& sub_layer_hrd_parameters_vector =
      hrd_parameters->sub_layer_hrd_parameters_vector;
  EXPECT_EQ(1, sub_layer_hrd_parameters_vector.size());
  auto& sub_layer_hrd_parameters =
      hrd_parameters->sub_layer_hrd_parameters_vector[0];
  EXPECT_TRUE(sub_layer_hrd_parameters != nullptr);
  EXPECT_THAT(sub_layer_hrd_parameters->bit_rate_value_minus1,
              ::testing::ElementsAreArray({46874}));
  EXPECT_THAT(sub_layer_hrd_parameters->cpb_size_value_minus1,
              ::testing::ElementsAreArray({124999}));
  EXPECT_THAT(sub_layer_hrd_parameters->cpb_size_du_value_minus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sub_layer_hrd_parameters->bit_rate_du_value_minus1,
              ::testing::ElementsAreArray({0}));
  EXPECT_THAT(sub_layer_hrd_parameters->cbr_flag,
              ::testing::ElementsAreArray({0}));
}

TEST_F(H265HrdParametersParserTest, TestFixedPicRateGeneralInfersWithinCvs) {
  // NAL HRD only. After the common fields, the sublayer bits are
  // 1 | 010 | 1 | 011 | 00100 | 1: general flag, duration minus 1 (1),
  // CPB count minus 1 (0), bitrate minus 1 (2), CPB size minus 1 (3), CBR flag.
  const uint8_t buffer[] = {0x80, 0x17, 0xbd, 0xea, 0xc9};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto hrd_parameters = H265HrdParametersParser::ParseHrdParameters(
      &bit_buffer, /*commonInfPresentFlag=*/1, /*maxNumSubLayersMinus1=*/0);
  ASSERT_NE(nullptr, hrd_parameters);

  EXPECT_THAT(hrd_parameters->fixed_pic_rate_general_flag,
              ::testing::ElementsAre(1u));
  EXPECT_THAT(hrd_parameters->fixed_pic_rate_within_cvs_flag,
              ::testing::ElementsAre(1u));
  EXPECT_THAT(hrd_parameters->elemental_duration_in_tc_minus1,
              ::testing::ElementsAre(1u));
  EXPECT_THAT(hrd_parameters->low_delay_hrd_flag, ::testing::ElementsAre(0u));
  EXPECT_THAT(hrd_parameters->cpb_cnt_minus1, ::testing::ElementsAre(0u));

  const auto& sub_layers = hrd_parameters->sub_layer_hrd_parameters_vector;
  ASSERT_EQ(1u, sub_layers.size());
  ASSERT_NE(nullptr, sub_layers[0]);
  EXPECT_THAT(sub_layers[0]->bit_rate_value_minus1, ::testing::ElementsAre(2u));
  EXPECT_THAT(sub_layers[0]->cpb_size_value_minus1, ::testing::ElementsAre(3u));
  EXPECT_THAT(sub_layers[0]->cbr_flag, ::testing::ElementsAre(1u));
  EXPECT_EQ(0u, bit_buffer.RemainingBitCount());
}

TEST_F(H265HrdParametersParserTest, TestCommonInfoAbsent) {
  // No common fields: all three rate/delay flags are zero, followed by
  // cpb_cnt_minus1 = ue(2). The last two bits are byte padding.
  const uint8_t buffer[] = {0x0c};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto hrd = H265HrdParametersParser::ParseHrdParameters(
      &bit_buffer, /*commonInfPresentFlag=*/0, /*maxNumSubLayersMinus1=*/0);
  ASSERT_NE(nullptr, hrd);

  EXPECT_EQ(0u, hrd->nal_hrd_parameters_present_flag);
  EXPECT_EQ(0u, hrd->vcl_hrd_parameters_present_flag);
  EXPECT_THAT(hrd->fixed_pic_rate_general_flag, ::testing::ElementsAre(0u));
  EXPECT_THAT(hrd->fixed_pic_rate_within_cvs_flag, ::testing::ElementsAre(0u));
  EXPECT_THAT(hrd->low_delay_hrd_flag, ::testing::ElementsAre(0u));
  EXPECT_THAT(hrd->cpb_cnt_minus1, ::testing::ElementsAre(2u));
  EXPECT_TRUE(hrd->sub_layer_hrd_parameters_vector.empty());
  EXPECT_EQ(2u, bit_buffer.RemainingBitCount());
}

TEST_F(H265HrdParametersParserTest, TestTwoSubLayersWithDifferentRateModes) {
  // Layer 0: 01 | 00101 | 011 (explicit within-CVS, duration 4, CPB count 2,
  // both minus 1). Layer 1: 001 (low delay; no duration or CPB count in input).
  const uint8_t buffer[] = {0x4a, 0xc8};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto hrd = H265HrdParametersParser::ParseHrdParameters(
      &bit_buffer, /*commonInfPresentFlag=*/0, /*maxNumSubLayersMinus1=*/1);
  ASSERT_NE(nullptr, hrd);

  EXPECT_THAT(hrd->fixed_pic_rate_general_flag, ::testing::ElementsAre(0u, 0u));
  EXPECT_THAT(hrd->fixed_pic_rate_within_cvs_flag,
              ::testing::ElementsAre(1u, 0u));
  EXPECT_THAT(hrd->elemental_duration_in_tc_minus1,
              ::testing::ElementsAre(4u, 0u));
  EXPECT_THAT(hrd->low_delay_hrd_flag, ::testing::ElementsAre(0u, 1u));
  EXPECT_THAT(hrd->cpb_cnt_minus1, ::testing::ElementsAre(2u, 0u));
  EXPECT_TRUE(hrd->sub_layer_hrd_parameters_vector.empty());
  EXPECT_EQ(3u, bit_buffer.RemainingBitCount());
}

TEST_F(H265HrdParametersParserTest, TestNalAndVclSubPictureHrd) {
  // Both NAL and VCL HRD are present, each with a single CPB entry and
  // distinct ordinary and decoding-unit values.
  const uint8_t buffer[] = {0xe1, 0xa6, 0x20, 0x4d, 0xa7, 0x1a,
                            0x8b, 0x31, 0xd4, 0xa4, 0x98};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto hrd = H265HrdParametersParser::ParseHrdParameters(
      &bit_buffer, /*commonInfPresentFlag=*/1, /*maxNumSubLayersMinus1=*/0);
  ASSERT_NE(nullptr, hrd);

  EXPECT_EQ(1u, hrd->nal_hrd_parameters_present_flag);
  EXPECT_EQ(1u, hrd->vcl_hrd_parameters_present_flag);
  EXPECT_EQ(1u, hrd->sub_pic_hrd_params_present_flag);
  EXPECT_EQ(13u, hrd->tick_divisor_minus2);
  EXPECT_EQ(6u, hrd->du_cpb_removal_delay_increment_length_minus1);
  EXPECT_EQ(0u, hrd->sub_pic_cpb_params_in_pic_timing_sei_flag);
  EXPECT_EQ(8u, hrd->dpb_output_delay_du_length_minus1);
  EXPECT_EQ(1u, hrd->bit_rate_scale);
  EXPECT_EQ(3u, hrd->cpb_size_scale);
  EXPECT_EQ(6u, hrd->cpb_size_du_scale);
  EXPECT_EQ(19u, hrd->initial_cpb_removal_delay_length_minus1);
  EXPECT_EQ(17u, hrd->au_cpb_removal_delay_length_minus1);
  EXPECT_EQ(21u, hrd->dpb_output_delay_length_minus1);
  EXPECT_THAT(hrd->cpb_cnt_minus1, ::testing::ElementsAre(0u));

  const auto& entries = hrd->sub_layer_hrd_parameters_vector;
  ASSERT_EQ(2u, entries.size());
  const auto& nal = entries[0];
  const auto& vcl = entries[1];
  ASSERT_NE(nullptr, nal);
  ASSERT_NE(nullptr, vcl);
  EXPECT_THAT(nal->bit_rate_value_minus1, ::testing::ElementsAre(2u));
  EXPECT_THAT(nal->cpb_size_value_minus1, ::testing::ElementsAre(5u));
  EXPECT_THAT(nal->cpb_size_du_value_minus1, ::testing::ElementsAre(6u));
  EXPECT_THAT(nal->bit_rate_du_value_minus1, ::testing::ElementsAre(1u));
  EXPECT_THAT(nal->cbr_flag, ::testing::ElementsAre(1u));
  EXPECT_THAT(vcl->bit_rate_value_minus1, ::testing::ElementsAre(4u));
  EXPECT_THAT(vcl->cpb_size_value_minus1, ::testing::ElementsAre(3u));
  EXPECT_THAT(vcl->cpb_size_du_value_minus1, ::testing::ElementsAre(0u));
  EXPECT_THAT(vcl->bit_rate_du_value_minus1, ::testing::ElementsAre(5u));
  EXPECT_THAT(vcl->cbr_flag, ::testing::ElementsAre(0u));
  EXPECT_EQ(1u, bit_buffer.RemainingBitCount());
}

TEST_F(H265HrdParametersParserTest, TestVclOnlyLowDelayHrd) {
  // VCL-only HRD without sub-picture timing. Low delay implies one CPB entry.
  const uint8_t buffer[] = {0x44, 0x93, 0xa5, 0x49, 0xcb};
  BitBuffer bit_buffer(buffer, arraysize(buffer));
  auto hrd = H265HrdParametersParser::ParseHrdParameters(
      &bit_buffer, /*commonInfPresentFlag=*/1, /*maxNumSubLayersMinus1=*/0);
  ASSERT_NE(nullptr, hrd);

  EXPECT_EQ(0u, hrd->nal_hrd_parameters_present_flag);
  EXPECT_EQ(1u, hrd->vcl_hrd_parameters_present_flag);
  EXPECT_EQ(0u, hrd->sub_pic_hrd_params_present_flag);
  EXPECT_THAT(hrd->low_delay_hrd_flag, ::testing::ElementsAre(1u));
  EXPECT_THAT(hrd->cpb_cnt_minus1, ::testing::ElementsAre(0u));
  const auto& entries = hrd->sub_layer_hrd_parameters_vector;
  ASSERT_EQ(1u, entries.size());
  ASSERT_NE(nullptr, entries[0]);
  EXPECT_THAT(entries[0]->bit_rate_value_minus1, ::testing::ElementsAre(6u));
  EXPECT_THAT(entries[0]->cpb_size_value_minus1, ::testing::ElementsAre(4u));
  EXPECT_THAT(entries[0]->cbr_flag, ::testing::ElementsAre(1u));
  EXPECT_EQ(0u, bit_buffer.RemainingBitCount());
}

}  // namespace h265nal
