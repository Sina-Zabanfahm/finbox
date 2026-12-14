#pragma once 

#include <chrono>


/*
* @brief represent Georgian style calendar,
* Businessdays and holidays are not added yet.
* This should gets a calendar objects.
*/
namespace finbox::time{
using Days = std::chrono::days::rep;
using ChronoDate = std::chrono::year_month_day;
class Date{
    public:
        Date(int year, int month, int days);
        Date(int days);
        Date(ChronoDate d){
            date_ = d;
        }

        [[nodiscard]] static Date end_of_month(int year, int month);

        [[nodiscard]] int year() const;
        [[nodiscard]] int month() const;
        [[nodiscard]] int day() const;
        [[nodiscard]] int day_of_year() const;
        [[nodiscard]] int day_of_week() const;


        //Settlement style conventions
        [[nodiscard]] Date following_day() const;
        [[nodiscard]] Date modified_following_day() const;
        [[nodiscard]] Date preceding_day() const;
        [[nodiscard]] Date modified_preceding_day() const;
        [[nodiscard]] Date end_of_month() const;
        [[nodiscard]] Date next_valid_date() const;
        Date add_years(int years) const;
        Date add_months(int months) const;
        Date add_days(int days) const;
        
        [[nodiscard]] bool is_holiday() const;
        [[nodiscard]] bool is_end_of_month() const;
        [[nodiscard]] bool ok() const;
        [[nodiscard]] bool operator ==(const Date& other) const = default;

    private:
        ChronoDate date_;
        
};
}
