#pragma once

#include "domain/Recipe.hpp"

#include <QDialog>

#include <optional>

class QLineEdit;
class QPlainTextEdit;
class QSpinBox;
class QTableWidget;

namespace planner {
    namespace ui {
        class RecipeEditorDialog : public QDialog {
        private:
            int recipeId;
            QLineEdit* name;
            QSpinBox* servings;
            QSpinBox* cookingTime;
            QTableWidget* ingredients;
            QPlainTextEdit* instructions;
            std::optional<domain::Recipe> recipe;

            void appendIngredient(const domain::Ingredient& ingredient);
            void saveRecipe();

        public:
            RecipeEditorDialog(int recipeId, const std::optional<domain::Recipe>& existing, QWidget* parent);
            const domain::Recipe& getRecipe() const;
        };
    }
}
