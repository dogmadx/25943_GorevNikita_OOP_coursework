#pragma once

#include "../app/RecipeCatalog.hpp"
#include "../domain/MealPlan.hpp"
#include <string>

namespace planner {
    namespace storage {
        struct PlannerData {
            app::RecipeCatalog catalog;
            domain::MealPlan plan;
        };

        class IPlannerRepository {
        public:
            virtual ~IPlannerRepository() = default;

            virtual PlannerData load() const = 0;
            virtual void saveRecipe(const domain::Recipe& recipe) const = 0;
            virtual bool removeRecipe(int id) const = 0;
            virtual void saveWeek(const domain::MealPlan& plan, const std::string& weekStart) const = 0;
        };
    }
}
