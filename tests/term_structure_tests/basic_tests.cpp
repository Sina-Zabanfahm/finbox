#include "rates/yield_term_structure.hpp"
#include "engine/curve_operation.hpp"
#include <gtest/gtest.h>

TEST(YieldTermStructureTest, StoresCurveDataOnCpu) {
    using namespace finbox;

    const time::Date reference_date{1970, 1, 1};
    const auto convention = time::DayCountConvention::Actual365Fixed;

    // Dates are day counts since the Unix epoch, not year fractions.
    rates::YieldTermStructure curve(
        reference_date, convention, {365, 730}, {0.03, 0.04}
    );

    EXPECT_EQ(curve.get_device(), memory::Device::CPU);
    EXPECT_EQ(curve.reference_date_, reference_date);
    ASSERT_EQ(curve.dates_.size(), 2u);
    ASSERT_EQ(curve.rates_.size(), 2u);
    EXPECT_EQ(curve.dates_[0], 365);
    EXPECT_EQ(curve.dates_[1], 730);
    EXPECT_FLOAT_EQ(curve.rates_[0], 0.03);
    EXPECT_FLOAT_EQ(curve.rates_[1], 0.04);
}

TEST(YieldTermStructureTest, CalculatesContinuousDiscountFactors) {
    using namespace finbox;

    const rates::YieldTermStructure curve(
        time::Date{1970, 1, 1},
        time::DayCountConvention::Actual365Fixed,
        {0, 365, 730},
        {0.05, 0.05, 0.05}
    );

    engine::DiscountFactor operation(curve, engine::DiscountType::Continuous);
    operation.execute();

    const auto& discounts = operation.result();
    ASSERT_EQ(discounts.size(), 3u);
    EXPECT_DOUBLE_EQ(discounts[0], 1.0);
    // At 5% continuously compounded: exp(-0.05) and exp(-0.10).
    EXPECT_NEAR(discounts[1], 0.951229424500714, 2e-9);
    EXPECT_NEAR(discounts[2], 0.904837418035960, 2e-9);
}

TEST(YieldTermStructureTest, SimpleDiscountsUseReferenceDateForEveryPayment) {
    using namespace finbox;
    for (auto convention : {time::DayCountConvention::Actual360,
                           time::DayCountConvention::Actual365Fixed,
                           time::DayCountConvention::ThirtyE360}) {
        // 1970-03-01 and 1970-02-01, deliberately not sorted.
        const rates::YieldTermStructure curve(
            time::Date{1970, 1, 1}, convention, {59, 31}, {0.1, 0.2});
        engine::DiscountFactor operation(curve, engine::DiscountType::Simple);
        operation.execute();
        const double basis = convention == time::DayCountConvention::Actual365Fixed ? 365.0 : 360.0;
        const double first_days = convention == time::DayCountConvention::ThirtyE360 ? 60.0 : 59.0;
        const double second_days = convention == time::DayCountConvention::ThirtyE360 ? 30.0 : 31.0;
        EXPECT_DOUBLE_EQ(operation.result()[0], 1.0 / (1.0 + double(0.1f) * first_days / basis));
        EXPECT_DOUBLE_EQ(operation.result()[1], 1.0 / (1.0 + double(0.2f) * second_days / basis));
    }
}

TEST(YieldTermStructureTest, NonEpochReferenceAndPastPayment) {
    using namespace finbox;
    const rates::YieldTermStructure curve(time::Date{1971, 1, 1},
        time::DayCountConvention::Actual365Fixed, {730}, {0.05});
    engine::DiscountFactor operation(curve);
    operation.execute();
    EXPECT_NEAR(operation.result()[0], 0.951229424500714, 2e-9);

    const rates::YieldTermStructure past(time::Date{1971, 1, 1},
        time::DayCountConvention::Actual365Fixed, {364}, {0.05});
    engine::DiscountFactor invalid(past);
    EXPECT_ANY_THROW(invalid.execute());
}

TEST(DiscountFactorTest, CompoundingAndValidation) {
    using namespace finbox;
    rates::YieldTermStructure curve(time::Date{1970,1,1}, time::DayCountConvention::Actual365Fixed,
        {0,365,730}, {0.05,0.05,0.05});
    engine::DiscountFactor op(curve, engine::DiscountType::Compounding, 2);
    EXPECT_ANY_THROW(op.result());
    op.execute();
    EXPECT_DOUBLE_EQ(op.result()[0], 1.0);
    EXPECT_NEAR(op.result()[1], 1.0/(1.025*1.025), 2e-9);
    EXPECT_ANY_THROW(engine::DiscountFactor(curve, engine::DiscountType::Compounding));
    EXPECT_ANY_THROW(engine::DiscountFactor(curve, engine::DiscountType::Compounding, 0));
    EXPECT_ANY_THROW(engine::DiscountFactor(curve, static_cast<engine::DiscountType>(999)));
}

#ifdef __APPLE__
TEST(DiscountFactorTest, MetalDiscountsFromReferenceDate) {
    using namespace finbox;
    // Unix day 365 is 1971-01-01. Actual/360 gives times 0, 0.5 and 1.5.
    const rates::YieldTermStructure curve(
        time::Date{1971, 1, 1}, time::DayCountConvention::Actual360,
        {365, 545, 905}, {0.05f, 0.04f, 0.06f}, memory::Device::Metal);

    const auto check = [&](engine::DiscountFactor& operation, double half_year, double year_and_half) {
        operation.execute();
        const auto& factors = operation.result();
        ASSERT_EQ(factors.size(), 3u);
        EXPECT_DOUBLE_EQ(factors[0], 1.0);
        EXPECT_NEAR(factors[1], half_year, 2e-6);
        EXPECT_NEAR(factors[2], year_and_half, 2e-6);
    };

    engine::DiscountFactor continuous(curve, engine::DiscountType::Continuous);
    check(continuous, 0.9801986733067553, 0.9139311852712282); // exp(-0.02), exp(-0.09)

    engine::DiscountFactor simple(curve, engine::DiscountType::Simple);
    check(simple, 1.0 / 1.02, 1.0 / 1.09);

    engine::DiscountFactor semiannual(curve, engine::DiscountType::Compounding, 2);
    check(semiannual, 1.0 / 1.02, 1.0 / (1.03 * 1.03 * 1.03));
}

TEST(DiscountFactorTest, MetalMatchesCpuForAllConventions) {
    using namespace finbox;
    for (auto convention : {time::DayCountConvention::Actual360, time::DayCountConvention::Actual365Fixed,
                            time::DayCountConvention::ThirtyE360}) {
        rates::YieldTermStructure cpu(time::Date{1971,1,1}, convention,
            {365,730,396}, {0.05,-0.01,0.07});
        rates::YieldTermStructure gpu(time::Date{1971,1,1}, convention,
            {365,730,396}, {0.05,-0.01,0.07}, memory::Device::Metal);
        for (auto type : {engine::DiscountType::Continuous, engine::DiscountType::Simple,
                          engine::DiscountType::Compounding}) {
            engine::DiscountFactor expected(cpu,type,2), actual(gpu,type,2);
            expected.execute(); actual.execute();
            ASSERT_EQ(actual.result().size(),3);
            EXPECT_EQ(actual.result().get_device(),memory::Device::CPU);
            for (int i=0;i<3;++i) EXPECT_NEAR(actual.result()[i],expected.result()[i],2e-6);
            actual.execute();
            EXPECT_NEAR(actual.result()[1],expected.result()[1],2e-6);
        }
    }
}
TEST(DiscountFactorTest, MetalEmptyAndFailedExecution) {
    using namespace finbox;
    rates::YieldTermStructure empty(time::Date{1970,1,1},time::DayCountConvention::Actual360,
        {},{},memory::Device::Metal);
    engine::DiscountFactor empty_op(empty); empty_op.execute();
    EXPECT_TRUE(empty_op.result().empty());
    rates::YieldTermStructure curve(time::Date{1970,1,1},time::DayCountConvention::Actual365Fixed,
        {365},{0.05},memory::Device::Metal);
    engine::DiscountFactor op(curve,engine::DiscountType::Compounding,2); op.execute();
    EXPECT_NEAR(op.result()[0], 1.0/(1.025*1.025), 2e-6);
    curve.rates_=tensor::Tensor<float>(std::vector<float>{-3});
    curve.rates_.to_device(memory::Device::Metal);
    EXPECT_ANY_THROW(op.execute());
    EXPECT_ANY_THROW(op.result());
    curve.rates_=tensor::Tensor<float>(std::vector<float>{0.05});
    EXPECT_ANY_THROW(op.execute());
}
#endif
