#include "rates/yield_term_structure.hpp"
#include "engine/curve_operation.hpp"
#include <gtest/gtest.h>

TEST(YieldTermStructureTest, StoresCurveDataOnCpu) {
    using namespace finbox;

    const time::Date reference_date{1970, 1, 1};
    const time::DayCounter day_counter{time::DayCountConvention::Actual365Fixed};

    // Dates are day counts since the Unix epoch, not year fractions.
    rates::YieldTermStructure curve(
        reference_date, day_counter, {365, 730}, {0.03, 0.04}
    );

    EXPECT_EQ(curve.get_device(), memory::Device::CPU);
    EXPECT_EQ(curve.reference_date_, reference_date);
    ASSERT_EQ(curve.dates_.size(), 2u);
    ASSERT_EQ(curve.rates_.size(), 2u);
    EXPECT_EQ(curve.dates_[0], 365);
    EXPECT_EQ(curve.dates_[1], 730);
    EXPECT_DOUBLE_EQ(curve.rates_[0], 0.03);
    EXPECT_DOUBLE_EQ(curve.rates_[1], 0.04);
}

TEST(YieldTermStructureTest, CalculatesContinuousDiscountFactors) {
    using namespace finbox;

    const rates::YieldTermStructure curve(
        time::Date{1970, 1, 1},
        time::DayCounter{time::DayCountConvention::Actual365Fixed},
        {0, 365, 730},
        {0.05, 0.05, 0.05}
    );

    engine::DiscountFactor operation(curve, engine::DiscountType::Continuous);
    operation.execute();

    const auto& discounts = operation.result();
    ASSERT_EQ(discounts.size(), 3u);
    EXPECT_DOUBLE_EQ(discounts[0], 1.0);
    // At 5% continuously compounded: exp(-0.05) and exp(-0.10).
    EXPECT_NEAR(discounts[1], 0.951229424500714, 1e-12);
    EXPECT_NEAR(discounts[2], 0.904837418035960, 1e-12);
}
