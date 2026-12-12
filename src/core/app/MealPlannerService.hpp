#pragma once

#include "../domain/MealPlan.hpp"
#include "RecipeCatalog.hpp"

namespace planner {
    namespace app {
        enum class RecipeRemovalResult {
            Removed,
            NotFound,
            InUse
        };

        class MealPlannerService {
        private:
            RecipeCatalog& catalog;
            domain::MealPlan& plan;

        public:
            MealPlannerService(RecipeCatalog& catalog, domain::MealPlan& plan);

            // returns false if the recipe is missing
            bool setMeal(domain::MealEntry entry);
            RecipeRemovalResult removeRecipe(int id);
        };
    }
}
