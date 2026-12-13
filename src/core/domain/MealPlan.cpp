#include "MealPlan.hpp"
#include "Date.hpp"

#include <stdexcept>

namespace planner {
    namespace domain {
        void MealPlan::setEntry(MealEntry entry) {
            if (!isValidDate(entry.date)) {
                throw std::invalid_argument("Meal date must be a valid yyyy-mm-dd date");
            }
            if (entry.meal < MealType::Breakfast || entry.meal > MealType::Dinner) {
                throw std::invalid_argument("Invalid meal type");
            }
            if (entry.recipeId <= 0 || entry.servings <= 0) {
                throw std::invalid_argument("Recipe ID and planned servings must be positive");
            }

            entries.insert_or_assign({entry.date, entry.meal}, std::move(entry));
        }

        std::optional<MealEntry> MealPlan::getEntry(const std::string& date, MealType meal) const {
            const auto entry = entries.find({date, meal});
            if (entry == entries.end()) {
                return std::nullopt;
            }
            return entry->second;
        }

        bool MealPlan::removeEntry(const std::string& date, MealType meal) {
            return entries.erase({date, meal}) != 0;
        }

        bool MealPlan::usesRecipe(int recipeId) const {
            for (const auto& [slot, entry] : entries) {
                if (entry.recipeId == recipeId) {
                    return true;
                }
            }
            return false;
        }

        std::vector<MealEntry> MealPlan::getEntries(const std::string& startDate,
                                                   const std::string& endDate) const {
            if (!isValidDate(startDate) || !isValidDate(endDate) || startDate > endDate) {
                throw std::invalid_argument("Invalid meal plan date range");
            }

            std::vector<MealEntry> result;
            auto entry = entries.lower_bound({startDate, MealType::Breakfast});
            for (; entry != entries.end() && entry->second.date <= endDate; ++entry) {
                result.push_back(entry->second);
            }
            return result;
        }
    }
}
