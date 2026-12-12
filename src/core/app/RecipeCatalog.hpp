#pragma once

#include "../domain/Recipe.hpp"
#include "sorting/IRecipeSortStrategy.hpp"
#include <map>
#include <optional>
#include <string_view>
#include <vector>

namespace planner {
    namespace app {
        class RecipeCatalog {
        private:
            std::map<int, domain::Recipe> recipes;

        public:
            bool addRecipe(domain::Recipe recipe);
            bool updateRecipe(domain::Recipe recipe);
            bool removeRecipe(int id);
            bool containsRecipe(int id) const;
            std::optional<domain::Recipe> getRecipe(int id) const;

            // an empty query matches every recipe
            std::vector<domain::Recipe> findRecipes(
                std::string_view query, const sorting::IRecipeSortStrategy& strategy) const;
        };
    }
}
