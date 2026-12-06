
#include "configs/app_config.hpp"
#include <gtest/gtest.h>

TEST(AppConfigTest, LoadConfig){
    ASSERT_NO_THROW(
        app_config::AppConfig::initialize("configs/config.json")
    );
}