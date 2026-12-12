#pragma once

#include "../domain/Ingredient.hpp"
#include "../domain/MealPlan.hpp"
#include "RecipeCatalog.hpp"
#include <string>
#include <vector>

namespace planner {
    namespace app {
        class ShoppingListBuilder {
        public:
            std::vector<domain::Ingredient> build(const domain::MealPlan& plan,
                                                  const RecipeCatalog& catalog,
                                                  const std::string& startDate,
                                                  const std::string& endDate) const;
        };
    }
}
