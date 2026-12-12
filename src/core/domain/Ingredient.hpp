#pragma once

#include <string>

namespace planner {
    namespace domain {
        enum class Measure {
            Grams,
            Milliliters,
            Pieces
        };

        struct Ingredient {
            std::string name;
            double amount;
            Measure measure;
        };
    };
}
