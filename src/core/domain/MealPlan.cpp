#include "MealPlan.hpp"

#include <charconv>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace planner {
    namespace domain {
        namespace {
            int parseDatePart(std::string_view part) {
                int value = 0;
                const char* end = part.data() + part.size();
                const auto result = std::from_chars(part.data(), end, value);
                if (result.ec != std::errc{} || result.ptr != end) {
                    return 0;
                }
                return value;
            }

            bool isValidDate(std::string_view date) {
                if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
                    return false;
                }

                const int year = parseDatePart(date.substr(0, 4));
                const int month = parseDatePart(date.substr(5, 2));
                const int day = parseDatePart(date.substr(8, 2));
                if (year < 1 || month < 1 || month > 12 || day < 1) {
                    return false;
                }

                constexpr int daysPerMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
                const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
                if (month == 2 && leapYear) {
                    return day <= 29;
                }
                return day <= daysPerMonth[month - 1];
            }
        }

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
