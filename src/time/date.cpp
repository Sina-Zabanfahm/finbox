#include "time/date.hpp"
#include "errors/errors.hpp"

#include <format>


namespace finbox::time{
    Date::Date(int year, int month, int day){
        require_condition(
        year >= static_cast<int>(std::chrono::year::min())
            && year <= static_cast<int>(std::chrono::year::max())
            && month >= 1 && month <= 12
            && day >= 1 && day <= 31,
        "Date components out of range"
        );
        date_ = ChronoDate(std::chrono::year{year}, std::chrono::month{static_cast<unsigned>(month)}, 
                                  std::chrono::day{static_cast<unsigned>(day)});

        require_condition(ok(), std::format("Invalid Date '{}-{:02}-{:02}'", year, month, day));
    }
    
    Date::Date(int days){
        const auto value = std::chrono::sys_days{std::chrono::days{days}};

        const auto minimum = std::chrono::sys_days{
            std::chrono::year::min() / std::chrono::January / 1
        };
        const auto maximum = std::chrono::sys_days{
            std::chrono::year::max() / std::chrono::December / 31
        };

        require_condition(
            value >= minimum && value <= maximum,
            "Date out of supported range"
        );

        date_ = ChronoDate{value};
    }
    int Date::year() const {
        return static_cast<int>(date_.year());
    }
    
    int Date::month() const {
        return static_cast<unsigned>(date_.month());
    }

    int Date::day() const {
        return static_cast<unsigned>(date_.day());
    }

    bool Date::ok() const {
        return date_.ok();
    }

    Date Date::end_of_month() const{
        const auto last = std::chrono::year_month_day_last(
            date_.year(),
            std::chrono::month_day_last{date_.month()}
        );

        return Date(year(), month(), static_cast<int>(static_cast<unsigned>(last.day())));
    }

    bool Date::is_end_of_month() const{
        return day() == end_of_month().day();
    }

    
}
