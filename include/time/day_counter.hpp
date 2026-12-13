#pragma once

#include "time/date.hpp"

namespace finbox::time {
/*
* To add Business/252 DayCount convention (Brazil's Domestic interest-rate market is an example which uses this convention)
* Requires caching/ lazy calculation. Not very good performance wise.
*/
enum class DayCountConvention {
    Actual360,
    Actual365Fixed,
    ThirtyE360,
};

class DayCounter {
public:
    explicit DayCounter(DayCountConvention convention);

    [[nodiscard]] Days day_count(Date start, Date end) const;
    [[nodiscard]] double year_fraction(Date start, Date end) const;

private:
    using DayCountFn = Days (*)(Date, Date);
    using YearFractionFn = double (*)(Date, Date);

    DayCountFn day_count_fn_;
    YearFractionFn year_fraction_fn_;

    static void verify_date(Date date);
    static Days actual_day_count(Date start, Date end);
    static Days thirty_e_360_day_count(Date start, Date end);
    static double actual_360_year_fraction(Date start, Date end);
    static double actual_365_fixed_year_fraction(Date start, Date end);
    static double thirty_e_360_year_fraction(Date start, Date end);
};

} // namespace finbox::time
