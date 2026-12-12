#include "Recipe.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace planner {
    namespace domain {
        Recipe::Recipe(int id, std::string name, int servings, int cookingTimeMinutes,
                       std::vector<Ingredient> ingredients, std::string instructions)
            : id(id) {
            if (id <= 0) {
                throw std::invalid_argument("Recipe ID must be positive");
            }

            setName(std::move(name));
            setServings(servings);
            setCookingTimeMinutes(cookingTimeMinutes);
            setIngredients(std::move(ingredients));
            setInstructions(std::move(instructions));
        }

        int Recipe::getId() const {
            return id;
        }

        const std::string& Recipe::getName() const {
            return name;
        }

        int Recipe::getServings() const {
            return servings;
        }

        int Recipe::getCookingTimeMinutes() const {
            return cookingTimeMinutes;
        }

        const std::vector<Ingredient>& Recipe::getIngredients() const {
            return ingredients;
        }

        const std::string& Recipe::getInstructions() const {
            return instructions;
        }

        void Recipe::setName(std::string name) {
            if (name.find_first_not_of(" \t\r\n\f\v") == std::string::npos) {
                throw std::invalid_argument("Recipe name must not be blank");
            }
            this->name = std::move(name);
        }

        void Recipe::setServings(int servings) {
            if (servings <= 0) {
                throw std::invalid_argument("Recipe servings must be positive");
            }
            this->servings = servings;
        }

        void Recipe::setCookingTimeMinutes(int cookingTimeMinutes) {
            if (cookingTimeMinutes < 0) {
                throw std::invalid_argument("Cooking time must not be negative");
            }
            this->cookingTimeMinutes = cookingTimeMinutes;
        }

        void Recipe::setIngredients(std::vector<Ingredient> ingredients) {
            // validate the whole list before replacing it
            for (const Ingredient& ingredient : ingredients) {
                if (ingredient.name.find_first_not_of(" \t\r\n\f\v") == std::string::npos) {
                    throw std::invalid_argument("Ingredient name must not be blank");
                }
                if (!std::isfinite(ingredient.amount) || ingredient.amount <= 0) {
                    throw std::invalid_argument("Ingredient amount must be finite and positive");
                }
            }
            this->ingredients = std::move(ingredients);
        }

        void Recipe::setInstructions(std::string instructions) {
            this->instructions = std::move(instructions);
        }
    }
}
