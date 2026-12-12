#include "RecipeCatalog.hpp"

#include <algorithm>
#include <utility>

namespace planner {
    namespace app {
        bool RecipeCatalog::addRecipe(domain::Recipe recipe) {
            const int id = recipe.getId();
            return recipes.try_emplace(id, std::move(recipe)).second;
        }

        bool RecipeCatalog::updateRecipe(domain::Recipe recipe) {
            const auto existing = recipes.find(recipe.getId());
            if (existing == recipes.end()) {
                return false;
            }

            existing->second = std::move(recipe);
            return true;
        }

        bool RecipeCatalog::removeRecipe(int id) {
            return recipes.erase(id) != 0;
        }

        bool RecipeCatalog::containsRecipe(int id) const {
            return recipes.find(id) != recipes.end();
        }

        std::optional<domain::Recipe> RecipeCatalog::getRecipe(int id) const {
            const auto recipe = recipes.find(id);
            if (recipe == recipes.end()) {
                return std::nullopt;
            }
            return recipe->second;
        }

        std::vector<domain::Recipe> RecipeCatalog::findRecipes(
            std::string_view query, const sorting::IRecipeSortStrategy& strategy) const {
            std::vector<domain::Recipe> matches;
            for (const auto& [id, recipe] : recipes) {
                if (recipe.getName().find(query) != std::string::npos) {
                    matches.push_back(recipe);
                }
            }

            // sort the results using the selected strategy
            std::stable_sort(matches.begin(), matches.end(),
                [&strategy](const domain::Recipe& first, const domain::Recipe& second) {
                    return strategy.comesBefore(first, second);
                });
            return matches;
        }
    }
}
