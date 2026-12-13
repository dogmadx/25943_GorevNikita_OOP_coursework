#pragma once

#include "IPlannerRepository.hpp"
#include <filesystem>

namespace planner {
    namespace storage {
        class JsonPlannerRepository : public IPlannerRepository {
        private:
            std::filesystem::path dataDirectory;

        public:
            explicit JsonPlannerRepository(std::filesystem::path dataDirectory = "data");

            PlannerData load() const override;
            void saveRecipe(const domain::Recipe& recipe) const override;
            bool removeRecipe(int id) const override;
            void saveWeek(const domain::MealPlan& plan, const std::string& weekStart) const override;
        };
    }
}
