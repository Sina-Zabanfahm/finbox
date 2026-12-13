#pragma once 

#include <chrono>

namespace finbox::time{
using Days = std::chrono::days::rep;
using ChronoDate = std::chrono::year_month_day;
class Date{
    public:
        Date(int year, int month, int days);
        Date(int days);

        [[nodiscard]] int year() const;
        [[nodiscard]] int month() const;
        [[nodiscard]] int day() const;
        [[nodiscard]] int day_of_year() const;
        [[nodiscard]] int day_of_week() const;

        [[nodiscard]] Date end_of_month() const;
        

        [[nodiscard]] Date add_years(int years) const;
        [[nodiscard]] Date add_months(int months) const;
        [[nodiscard]] Date add_days(int days) const;

        [[nodiscard]] bool is_weekend() const;
        [[nodiscard]] bool is_end_of_month() const;
        [[nodiscard]] bool ok() const;
        [[nodiscard]] bool operator ==(const Date& other) const = default;

    private:
        ChronoDate date_;
};
}
