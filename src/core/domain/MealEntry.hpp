#pragma once

#include <string>

namespace planner {
    namespace domain {
        enum class MealType {
            Breakfast,
            Lunch,
            Dinner
        };

        struct MealEntry {
            // date in yyyy-mm-dd format
            std::string date;
            MealType meal = MealType::Breakfast;
            int recipeId = 0;
            // planned portions for this meal
            int servings = 0;
        };
    }
}
