#include "configs/app_config.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <format>
#include <fstream>
#include <filesystem>
#include <memory>
#include <string>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace finbox::config{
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
        
        auto candidate = std::unique_ptr<AppConfig>(new AppConfig(
            json.at("date").get<std::string>(),
            json.at("asset_path").get<std::string>(),
            json.at("scenario_folder").get<std::string>())
        );
        candidate->verify_entries();
        config = std::move(candidate);
        
    }

    void AppConfig::verify_entries() const {
        verify_folder_exist(scenario_folder_);
        verify_file_exist(asset_path_);
        verify_date(date_);
    }

    void AppConfig::verify_folder_exist(const std::string& folder_path) const{
        std::error_code error;
        const bool valid = std::filesystem::is_directory(folder_path, error);
        if(error || !valid){
            throw std::runtime_error(
                std::format("Invalid folder '{}': {}", folder_path,
                            error ? error.message() : "Not a directory")
            );
        }
    }

    void AppConfig::verify_file_exist(const std::string& file_path) const{
        std::error_code error;
        const bool valid = std::filesystem::is_regular_file(file_path, error);
        if(error || !valid){
            throw std::runtime_error(std::format(
                "Invalid file '{}': {}", file_path,
                error ? error.message() : "Not a regular file"));
        }
    }
    void AppConfig::verify_date(const std::string& s) const {
        const auto invalid = [&]() {
            throw std::runtime_error(std::format(
                "Invalid date '{}': expected a valid YYYY-MM-DD date", s));
        };

        if (s.size() != 10 || s[4] != '-' || s[7] != '-')
            invalid();

        for (std::size_t i = 0; i < s.size(); ++i) {
            if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9'))
                invalid();
        }

        const std::chrono::year_month_day date{
                std::chrono::year{std::stoi(s.substr(0, 4))},
                std::chrono::month{static_cast<unsigned>(std::stoi(s.substr(5, 2)))},
                std::chrono::day{static_cast<unsigned>(std::stoi(s.substr(8, 2)))}
        };

        if (!date.ok())
            invalid();
    }

    const AppConfig& AppConfig::instance(){
        if(!config){
            throw std::logic_error("AppConfig is not initialized");
        }
        return *config;
    }
}
