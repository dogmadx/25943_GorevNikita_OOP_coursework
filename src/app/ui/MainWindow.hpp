#pragma once

#include "storage/IPlannerRepository.hpp"

#include <QDate>
#include <QMainWindow>

#include <optional>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

namespace planner {
    namespace ui {
        class MainWindow : public QMainWindow {
        private:
            const storage::IPlannerRepository& repository;
            storage::PlannerData data;
            QDate weekStart;
            QLineEdit* search = nullptr;
            QComboBox* sorting = nullptr;
            QTableWidget* recipes = nullptr;
            QPushButton* editRecipeButton = nullptr;
            QPushButton* removeRecipeButton = nullptr;
            QLabel* planWeek = nullptr;
            QTableWidget* meals = nullptr;
            QPushButton* clearMealButton = nullptr;
            QLabel* shoppingWeek = nullptr;
            QLabel* shoppingEmpty = nullptr;
            QTableWidget* shopping = nullptr;

            QWidget* makeRecipePage();
            QWidget* makePlanPage();
            QWidget* makeShoppingPage();

            void refreshRecipes();
            void refreshPlan();
            void refreshShopping();
            void setWeek(QDate date);
            std::optional<int> selectedRecipeId() const;
            void editRecipe(std::optional<int> id);
            void removeRecipe();
            void editMeal(int row, int column);
            void clearMeal();
            void savePlan(domain::MealPlan plan);

        public:
            explicit MainWindow(const storage::IPlannerRepository& repository);
        };
    }
}
