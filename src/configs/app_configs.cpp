#include "configs/app_config.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <fstream>
#include <filesystem>
#include <memory>
#include <string>
#include <sstream>
#include <stdexcept>

namespace app_config{
    namespace {
        std::unique_ptr<AppConfig> config;
    }
    AppConfig::AppConfig(const std::string& date_, 
                        const std::string& asset_path_,
                        const std::string& scenario_folder_)
                        : date_{date_},
                          asset_path_{asset_path_},
                          scenario_folder_{scenario_folder_}{}
                     
    void AppConfig::initialize(const std::string& json_path){
        if(config){
            throw std::logic_error("AppConfig is already initialized. Should not be initialized more than once");
        }

        std::ifstream file(json_path);

        if(!file){
            throw std::runtime_error("Cannot open Config: " + json_path);
        }

        const auto json = nlohmann::json::parse(file);
        
        config.reset( new AppConfig(
            json.at("date").get<std::string>(),
            json.at("asset_path").get<std::string>(),
            json.at("scenario_folder").get<std::string>())
        );
    }

    bool AppConfig::verify_entries() const {
        if(!config){
            throw std::logic_error("config is not initialized yet.");
        }
        
        return true;
    }

    bool AppConfig::verify_folder_exist(const std::string& folder_path) const{
        std::error_code error;
        return std::filesystem::is_directory(folder_path, error);
    }

    bool AppConfig::verify_file_exist(const std::string& file_path) const{
        std::error_code error;
        return std::filesystem:: is_regular_file(file_path, error);
    }
    bool AppConfig::verify_date(const std::string& s) const {
        if (s.size() != 10 || s[4] != '-' || s[7] != '-')
        return false;

        for (std::size_t i = 0; i < s.size(); ++i) {
            if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
                return false;
        }

        const std::chrono::year_month_day date{
                std::chrono::year{std::stoi(s.substr(0, 4))},
                std::chrono::month{static_cast<unsigned>(std::stoi(s.substr(5, 2)))},
                std::chrono::day{static_cast<unsigned>(std::stoi(s.substr(8, 2)))}
        };

        return date.ok();
    }

    const AppConfig& AppConfig::instance(){
        if(!config){
            throw std::logic_error("AppConfig is not initialized");
        }
        return *config;
    }
}
