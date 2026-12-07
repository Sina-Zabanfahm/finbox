#include "time/day_counter.hpp"

#include <array>
#include <gtest/gtest.h>
#include <chrono>
#include <stdexcept>

using namespace std::chrono;
using finbox::time::DayCounter;
using finbox::time::DayCountConvention;

constexpr std::array day_count_conventions{
        DayCountConvention::Actual360,
        DayCountConvention::Actual365Fixed,
        DayCountConvention::ThirtyE360,
    };
const auto start = year{2026} / January / 1;
const auto end = year{2026}/ March / 1;

TEST(DayCounterTest, Constructor){
    
    for(const auto conv: day_count_conventions)
        ASSERT_NO_THROW(
            DayCounter counter(conv);
        );
}

TEST(DayCounterTest, Functions){
    for(const auto conv: day_count_conventions){
        DayCounter counter{conv};
        ASSERT_NO_THROW({
            auto days = counter.day_count(start, end);
            auto year_fraction = counter.year_fraction(start, end);
        });
    }
}

TEST(DayCounterTest, Actual360){
    DayCounter counter{DayCountConvention::Actual360};
    auto days = counter.day_count(start, end);
    auto years = counter.year_fraction(start, end);
    
    EXPECT_EQ(days, 59);
    EXPECT_EQ(years, (59.0/360.0));
}

TEST(DayCounterTest, Actual365Fixed){
    DayCounter counter{DayCountConvention::Actual365Fixed};
    auto days = counter.day_count(start, end);
    auto years = counter.year_fraction(start, end);
   
    EXPECT_EQ(days, 59);
    EXPECT_EQ(years, 59/365.0);
}


TEST(DayCounterTest, ThirtyE360){
    DayCounter counter{DayCountConvention::ThirtyE360};
    auto days = counter.day_count(start, end);
    auto years = counter.year_fraction(start, end);

        EXPECT_EQ(days, 60);
        EXPECT_EQ(years, 60.0/360);     
}





