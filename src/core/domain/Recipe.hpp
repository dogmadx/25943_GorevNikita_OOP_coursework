#pragma once

#include "Ingredient.hpp"
#include <string>
#include <vector>

namespace planner {
    namespace domain {
        class Recipe {
        private:
            // meal plans reference this id
            int id;
            std::string name;
            // ingredient amounts are for these servings
            int servings = 0;
            int cookingTimeMinutes = 0;
            std::vector<Ingredient> ingredients;
            std::string instructions;

        public:
            Recipe(int id, std::string name, int servings, int cookingTimeMinutes,
                   std::vector<Ingredient> ingredients = {}, std::string instructions = {});

            int getId() const;
            const std::string& getName() const;
            int getServings() const;
            int getCookingTimeMinutes() const;
            const std::vector<Ingredient>& getIngredients() const;
            const std::string& getInstructions() const;

            void setName(std::string name);
            void setServings(int servings);
            void setCookingTimeMinutes(int cookingTimeMinutes);
            void setIngredients(std::vector<Ingredient> ingredients);
            void setInstructions(std::string instructions);
        };
    }
}
