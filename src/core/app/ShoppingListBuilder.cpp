#include "ShoppingListBuilder.hpp"

#include <cmath>
#include <map>
#include <stdexcept>
#include <utility>

namespace planner {
    namespace app {
        std::vector<domain::Ingredient> ShoppingListBuilder::build(
            const domain::MealPlan& plan, const RecipeCatalog& catalog,
            const std::string& startDate, const std::string& endDate) const {
            std::map<std::pair<std::string, domain::Measure>, double> totals;

            for (const auto& entry : plan.getEntries(startDate, endDate)) {
                const auto recipe = catalog.getRecipe(entry.recipeId);
                if (!recipe) {
                    throw std::logic_error("Missing recipe in meal plan: " + std::to_string(entry.recipeId));
                }

                // scale from recipe servings to planned servings
                const double factor = static_cast<double>(entry.servings) / recipe->getServings();
                for (const auto& ingredient : recipe->getIngredients()) {
                    const double amount = ingredient.amount * factor;
                    if (amount == 0) {
                        throw std::underflow_error("Scaled ingredient amount is too small");
                    }

                    // group by exact name and unit
                    double& total = totals[{ingredient.name, ingredient.measure}];
                    total += amount;
                    if (!std::isfinite(total)) {
                        throw std::overflow_error("Shopping list amount is too large");
                    }
                }
            }

            std::vector<domain::Ingredient> shoppingList;
            shoppingList.reserve(totals.size());
            for (const auto& [key, amount] : totals) {
                const auto& [name, measure] = key;
                shoppingList.push_back({name, amount, measure});
            }
            return shoppingList;
        }
    }
}
