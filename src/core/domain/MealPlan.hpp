#pragma once

#include "MealEntry.hpp"
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace planner {
    namespace domain {
        class MealPlan {
        private:
            // one entry per date and meal
            std::map<std::pair<std::string, MealType>, MealEntry> entries;

        public:
            void setEntry(MealEntry entry);
            std::optional<MealEntry> getEntry(const std::string& date, MealType meal) const;
            bool removeEntry(const std::string& date, MealType meal);
            bool usesRecipe(int recipeId) const;

            // includes both dates
            std::vector<MealEntry> getEntries(const std::string& startDate,
                                              const std::string& endDate) const;
        };
    }
}
