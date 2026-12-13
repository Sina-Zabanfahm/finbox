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

    int Date::day_of_year() const {
        const auto first_day = std::chrono::sys_days(date_.year() / std::chrono::January / 1);
        const auto current_day = std::chrono::sys_days{date_};
        return static_cast<int> ((current_day - first_day).count()) + 1;
    }

    int Date::day_of_week() const{
        const std::chrono::weekday week_day{
            std::chrono::sys_days(date_)
        };

        return static_cast<int> (week_day.iso_encoding());
    }

    bool Date::is_holiday() const{
        return this->day_of_week() % 7 == 6 || this->day_of_week() % 7 == 0;
    }

    Date Date::following_day() const{
        auto curr_date = *this;

        do{
            curr_date = curr_date.add_days(1);
        }while(curr_date.is_holiday());

        return curr_date;
    }

    Date Date::modified_following_day() const {
        Date following = this->following_day();
        if(following.month()== month()){
            return following;
        }

        else{
            return (this->add_days(+1).preceding_day());
        }
    }

    Date Date::modified_preceding_day() const { 
        Date preceding = this->preceding_day();
        if(preceding.month() == month()){
            return preceding;
        }
        else{
            return (this->add_days(-1).following_day());  
        }
    }

    Date Date::preceding_day() const{
        auto curr_date = * this;

        do{
            curr_date = curr_date.add_days(-1);
        }while(curr_date.is_holiday());
        
        return curr_date;
    }

    Date Date::end_of_month() const{
        return Date::end_of_month(year(), month());
    }
    
    bool Date::is_end_of_month() const{
        return day() == end_of_month().day();
    }

    Date Date::next_valid_date() const{
        auto curr_date = *this;
        do{
            curr_date = curr_date.add_days(1);
        }while(!curr_date.ok());

        return curr_date;
    }

    Date Date::add_days(int days) const{
        const auto shifted = std::chrono::sys_days{date_} + std::chrono::days{days};
        const ChronoDate result{shifted};
        return Date(result);
    }

    Date Date::add_months(int months) const{
        const auto result = date_ + std::chrono::months(months);
        if(result.ok()){
            return Date(result);
        }
        else{
            return Date::end_of_month(
                static_cast<int>(result.year()),
                static_cast<unsigned>(result.month())
            );
        }
    }

    Date Date::add_years(int years) const{
        const auto result = date_ + std::chrono::years(years);

        if(result.ok()){
            return Date(result);
        }
        else{
            return Date::end_of_month(
                static_cast<int>(result.year()),
                static_cast<unsigned>(result.month())
            );
        }
    }
    Date Date::end_of_month(int year, int month){
        const auto last =
        std::chrono::year{year} /
        std::chrono::month{static_cast<unsigned>(month)} /
        std::chrono::last;

        return Date(ChronoDate{last});
    }
}
