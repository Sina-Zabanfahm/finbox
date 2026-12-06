#include "time/day_counter.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <stdexcept>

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
            throw std::invalid_argument("Unsupported day-count convention");
    }
}

void DayCounter::verify_date(Date date) {
    if (!date.ok()) {
        throw std::invalid_argument(std::format(
            "Invalid date '{}-{:02}-{:02}'",
            static_cast<int>(date.year()),
            static_cast<unsigned>(date.month()),
            static_cast<unsigned>(date.day())
        ));
    }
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
    return (
        std::chrono::sys_days{end} - std::chrono::sys_days{start}
    ).count();
}

Days DayCounter::thirty_e_360_day_count(Date start, Date end) {
    const int start_day = std::min(
        static_cast<unsigned>(start.day()), 30u);
    const int end_day = std::min(
        static_cast<unsigned>(end.day()), 30u);

    const int start_month = static_cast<unsigned>(start.month());
    const int end_month = static_cast<unsigned>(end.month());

    const int start_year = static_cast<int>(start.year());
    const int end_year = static_cast<int>(end.year());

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

} 