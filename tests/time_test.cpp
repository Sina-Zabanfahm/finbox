#include "time/day_counter.hpp"

#include <array>
#include <gtest/gtest.h>

using finbox::time::DayCountConvention;

namespace {
int serial_day(int y, unsigned m, unsigned d) {
    return static_cast<int>(std::chrono::sys_days{
        std::chrono::year{y} / std::chrono::month{m} / std::chrono::day{d}
    }.time_since_epoch().count());
}
}

TEST(YearFractionTensorTest, CalendarConventions) {
    const finbox::tensor::Tensor<int> dates(std::vector<int>{
        serial_day(2026, 1, 1), serial_day(2026, 3, 1)});
    for (auto convention : {DayCountConvention::Actual360,
                           DayCountConvention::Actual365Fixed,
                           DayCountConvention::ThirtyE360}) {
        auto result = finbox::time::year_fraction(dates, convention);
        ASSERT_EQ(result.size(), 2);
        EXPECT_DOUBLE_EQ(result[0], 0.0);
        const double expected = convention == DayCountConvention::Actual360 ? 59.0 / 360.0
            : convention == DayCountConvention::Actual365Fixed ? 59.0 / 365.0 : 60.0 / 360.0;
        EXPECT_DOUBLE_EQ(result[1], expected);
    }
}

TEST(YearFractionTensorTest, ThirtyE360MonthEnds) {
    const finbox::tensor::Tensor<int> dates(std::vector<int>{
        serial_day(2024, 1, 31), serial_day(2024, 2, 29), serial_day(2024, 3, 31)});
    auto result = finbox::time::year_fraction(dates, DayCountConvention::ThirtyE360);
    ASSERT_EQ(result.size(), 3);
    EXPECT_DOUBLE_EQ(result[0], 0.0);
    EXPECT_DOUBLE_EQ(result[1], 29.0 / 360.0);
    EXPECT_DOUBLE_EQ(result[2], 60.0 / 360.0);
}

TEST(YearFractionTensorTest, CpuRejectsInvalidInput) {
    const finbox::tensor::Tensor<int> empty;
    EXPECT_ANY_THROW(finbox::time::year_fraction(empty, DayCountConvention::Actual360));
}

TEST(YearFractionTensorTest, CpuConventions) {
    finbox::tensor::Tensor<int> dates(std::vector<int>{0, 30, 365});
    for (auto convention : {DayCountConvention::Actual360, DayCountConvention::Actual365Fixed}) {
        auto result = finbox::time::year_fraction(dates, convention);
        const double basis = convention == DayCountConvention::Actual360 ? 360.0 : 365.0;
        ASSERT_EQ(result.size(), 3);
        EXPECT_DOUBLE_EQ(result[0], 0.0);
        EXPECT_DOUBLE_EQ(result[1], 30.0 / basis);
        EXPECT_DOUBLE_EQ(result[2], 365.0 / basis);
    }
}

#ifdef __APPLE__
TEST(YearFractionTensorTest, MetalConventionsAndDispatch) {
    finbox::tensor::Tensor<int> dates(std::vector<int>{0, 30, 365});
    dates.to_device(finbox::memory::Device::Metal);
    for (auto convention : {DayCountConvention::Actual360, DayCountConvention::Actual365Fixed}) {
        auto result = finbox::time::year_fraction_metal_float(dates, convention);
        EXPECT_EQ(result.get_device(), finbox::memory::Device::Metal);
        result.to_host();
        const float basis = convention == DayCountConvention::Actual360 ? 360.0f : 365.0f;
        ASSERT_EQ(result.size(), 3);
        EXPECT_FLOAT_EQ(result[0], 0.0f);
        EXPECT_NEAR(result[1], 30.0f / basis, 1e-6f);
        EXPECT_NEAR(result[2], 365.0f / basis, 1e-6f);
        auto dispatched = finbox::time::year_fraction(dates, convention);
        EXPECT_EQ(dispatched.get_device(), finbox::memory::Device::CPU);
        EXPECT_DOUBLE_EQ(dispatched[0], static_cast<double>(result[0]));
        EXPECT_DOUBLE_EQ(dispatched[1], static_cast<double>(result[1]));
    }
    EXPECT_NEAR(finbox::time::year_fraction_metal_float(dates, DayCountConvention::ThirtyE360)[2], 1.0, 1e-6);
    EXPECT_THROW(finbox::time::year_fraction_metal_float(dates, DayCountConvention::Actual360, "missing-kernel.metal"), std::runtime_error);
}

TEST(YearFractionTensorTest, MetalHandlesUnsortedAndSingletonDates) {
    finbox::tensor::Tensor<int> dates(std::vector<int>{10, 0});
    EXPECT_ANY_THROW(finbox::time::year_fraction_metal_float(dates, DayCountConvention::Actual360));
    dates.to_device(finbox::memory::Device::Metal);
    EXPECT_NEAR(finbox::time::year_fraction_metal_float(dates, DayCountConvention::Actual360)[1], -10.0/360, 1e-6);
    finbox::tensor::Tensor<int> singleton(std::vector<int>{0});
    singleton.to_device(finbox::memory::Device::Metal);
    EXPECT_FLOAT_EQ(finbox::time::year_fraction_metal_float(singleton, DayCountConvention::Actual360)[0], 0.0f);
}
#endif
