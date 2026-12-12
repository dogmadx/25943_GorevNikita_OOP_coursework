#include "MealPlannerService.hpp"

#include <utility>

namespace planner {
    namespace app {
        MealPlannerService::MealPlannerService(RecipeCatalog& catalog, domain::MealPlan& plan)
            : catalog(catalog), plan(plan) {
        }

        bool MealPlannerService::setMeal(domain::MealEntry entry) {
            if (!catalog.containsRecipe(entry.recipeId)) {
                return false;
            }

            plan.setEntry(std::move(entry));
            return true;
        }

        RecipeRemovalResult MealPlannerService::removeRecipe(int id) {
            if (!catalog.containsRecipe(id)) {
                return RecipeRemovalResult::NotFound;
            }

            // check all dates in the plan
            if (plan.usesRecipe(id)) {
                return RecipeRemovalResult::InUse;
            }

            catalog.removeRecipe(id);
            return RecipeRemovalResult::Removed;
        }
    }
}
