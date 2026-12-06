#pragma once

#include<string>
namespace finbox::config{
    class AppConfig{
        public:
            static void initialize(const std::string& json_path);
            static const AppConfig& instance();
            void verify_entries() const;
            void verify_date(const std::string& date_str) const;
            void verify_folder_exist(const std::string& folder_path) const;
            void verify_file_exist(const std::string& file_path) const;
            //Variables.
            const std::string date_;
            const std::string asset_path_;
            const std::string scenario_folder_;
        
        private:
            AppConfig(const std::string& date_, const std::string& asset_path_,
                     const std::string& scenario_folder_);
            
    };
}
