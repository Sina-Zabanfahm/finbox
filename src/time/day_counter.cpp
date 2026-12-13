#include "time/day_counter.hpp"
#include "time/date.hpp"
#include "errors/errors.hpp"

#include <algorithm>
#include <format>

namespace finbox::time {

DayCounter::DayCounter(DayCountConvention convention) {
    switch (convention) {
        case DayCountConvention::Actual360:
            day_count_fn_ = &DayCounter::actual_day_count;
            year_fraction_fn_ = &DayCounter::actual_360_year_fraction;
            break;

        case DayCountConvention::Actual365Fixed:
            day_count_fn_ = &DayCounter::actual_day_count;
            year_fraction_fn_ = &DayCounter::actual_365_fixed_year_fraction;
            break;

        case DayCountConvention::ThirtyE360:
            day_count_fn_ = &DayCounter::thirty_e_360_day_count;
            year_fraction_fn_ = &DayCounter::thirty_e_360_year_fraction;
            break;

        default:
            require_condition(false, "Unsupported day-count convention");
    }
}

void DayCounter::verify_date(Date date) {
    require_condition(date.ok(), std::format(
            "Invalid date '{}-{:02}-{:02}'",
            date.year(),
            date.month(),
            date.day()
        ));
}

Days DayCounter::day_count(Date start, Date end) const {
    verify_date(start);
    verify_date(end);

    return day_count_fn_(start, end);
}

double DayCounter::year_fraction(Date start, Date end) const {
    verify_date(start);
    verify_date(end);

    return year_fraction_fn_(start, end);
}

Days DayCounter::actual_day_count(Date start, Date end) {
    const auto to_sys_days = [](Date date) {
        return std::chrono::sys_days{
            std::chrono::year{date.year()}
            / std::chrono::month{static_cast<unsigned>(date.month())}
            / std::chrono::day{static_cast<unsigned>(date.day())}
        };
    };

    return (to_sys_days(end) - to_sys_days(start)).count();
}

Days DayCounter::thirty_e_360_day_count(Date start, Date end) {
    const int start_day = std::min(start.day(), 30);
    const int end_day = std::min(end.day(), 30);

    const int start_month = start.month();
    const int end_month = end.month();

    const int start_year = start.year();
    const int end_year = end.year();

    return Days{360} * (end_year - start_year)
         + Days{30} * (end_month - start_month)
         + (end_day - start_day);
}

double DayCounter::actual_360_year_fraction(Date start, Date end) {
    return static_cast<double>(actual_day_count(start, end)) / 360.0;
}

double DayCounter::actual_365_fixed_year_fraction(Date start, Date end) {
    return static_cast<double>(actual_day_count(start, end)) / 365.0;
}

double DayCounter::thirty_e_360_year_fraction(Date start, Date end) {
    return static_cast<double>(thirty_e_360_day_count(start, end)) / 360.0;
}

} // namespace finbox::time
