#pragma once

#include <format>
#include <source_location>
#include <stdexcept>
#include <string_view>
namespace finbox{
    inline void require_condition(
        bool condition,
        std::string_view message,
        std::source_location location = std::source_location::current())
    {
        if(!condition){
            throw std::runtime_error(std::format(
                "{}:{}: {}",
                location.file_name(),
                location.line(),
                message
            ));
        }        
    }
}
