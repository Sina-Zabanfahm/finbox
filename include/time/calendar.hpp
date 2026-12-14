#pragma once

#include <vector>
/**
This class to be implemented later.
todo: abilit to load holidays from a db, this should in fact directly interact with sql db
Date will have a Calendar as a member. is_holiday() should call is_holiday() in here.
 **/
namespace finbox::time{
    enum class CalendarName{
        Japan,
        UK,
        USA,
        CANADA
    };
    class Calendar{
        public:
            Calendar(CalendarName name):name_(name){}
            bool is_holiday(int day);
            
            void remove_holiday(int day);
            void add_holiday(int day);

        private:
            CalendarName name_;
            std::vector<int> holidays_;
    };
}