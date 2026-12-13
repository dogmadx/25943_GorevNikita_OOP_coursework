#pragma once

#include <string>
#include <string_view>

namespace planner {
    namespace domain {
        bool isValidDate(std::string_view date);
        std::string getWeekEnd(std::string_view weekStart);
    }
}
