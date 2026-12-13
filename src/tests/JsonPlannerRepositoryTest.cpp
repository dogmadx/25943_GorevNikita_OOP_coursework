#include "storage/JsonPlannerRepository.hpp"

#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>

namespace planner {
    namespace storage {
        namespace {
            namespace fs = std::filesystem;
            using domain::MealPlan;
            using domain::MealType;
            using domain::Measure;

            fs::path createTestDirectory() {
                std::random_device random;
                const auto parent = fs::temp_directory_path();
                while (true) {
                    const auto path = parent / ("mealplanner-" + std::to_string(random()) +
                                                "-" + std::to_string(random()));
                    if (fs::create_directory(path)) {
                        return path;
                    }
                }
            }

            class JsonPlannerRepositoryTest : public testing::Test {
            protected:
                const fs::path directory = createTestDirectory();
                const JsonPlannerRepository repository{directory};

                void TearDown() override {
                    std::error_code error;
                    fs::remove_all(directory, error);
                    EXPECT_FALSE(error) << error.message();
                }
            };

            TEST_F(JsonPlannerRepositoryTest, LoadsSavedRecipeAndMeal) {
                repository.saveRecipe({1, "Каша", 2, 15, {{"Молоко", 125.5, Measure::Milliliters}},
                                       "Подогреть молоко.\nДобавить крупу."});
                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Breakfast, 1, 3});
                repository.saveWeek(plan, "2026-12-14");

                const auto data = JsonPlannerRepository{directory}.load();
                const auto recipe = data.catalog.getRecipe(1);
                ASSERT_TRUE(recipe.has_value());
                EXPECT_EQ(recipe->getName(), "Каша");
                EXPECT_EQ(recipe->getServings(), 2);
                EXPECT_EQ(recipe->getCookingTimeMinutes(), 15);
                EXPECT_EQ(recipe->getInstructions(), "Подогреть молоко.\nДобавить крупу.");
                ASSERT_EQ(recipe->getIngredients().size(), 1u);
                const auto& ingredient = recipe->getIngredients().front();
                EXPECT_EQ(ingredient.name, "Молоко");
                EXPECT_DOUBLE_EQ(ingredient.amount, 125.5);
                EXPECT_EQ(ingredient.measure, Measure::Milliliters);

                const auto meal = data.plan.getEntry("2026-12-14", MealType::Breakfast);
                ASSERT_TRUE(meal.has_value());
                EXPECT_EQ(meal->recipeId, 1);
                EXPECT_EQ(meal->servings, 3);
            }

            TEST_F(JsonPlannerRepositoryTest, ReplacesRecipeAndKeepsMealReference) {
                repository.saveRecipe({1, "Суп", 4, 40});
                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Lunch, 1, 2});
                repository.saveWeek(plan, "2026-12-14");

                repository.saveRecipe({1, "Овощной суп", 2, 30});

                const auto data = repository.load();
                const auto meal = data.plan.getEntry("2026-12-14", MealType::Lunch);
                ASSERT_TRUE(meal.has_value());
                const auto recipe = data.catalog.getRecipe(meal->recipeId);
                ASSERT_TRUE(recipe.has_value());
                EXPECT_EQ(recipe->getName(), "Овощной суп");
                EXPECT_EQ(recipe->getCookingTimeMinutes(), 30);
            }

            TEST_F(JsonPlannerRepositoryTest, DeletingMealFromOneWeekKeepsTheOtherWeek) {
                repository.saveRecipe({1, "Суп", 4, 40});
                MealPlan plan;
                plan.setEntry({"2026-12-20", MealType::Lunch, 1, 2});
                plan.setEntry({"2026-12-21", MealType::Dinner, 1, 1});
                repository.saveWeek(plan, "2026-12-14");
                repository.saveWeek(plan, "2026-12-21");

                ASSERT_TRUE(plan.removeEntry("2026-12-20", MealType::Lunch));
                repository.saveWeek(plan, "2026-12-14");

                const auto data = repository.load();
                EXPECT_FALSE(data.plan.getEntry("2026-12-20", MealType::Lunch).has_value());
                EXPECT_TRUE(data.plan.getEntry("2026-12-21", MealType::Dinner).has_value());
                EXPECT_THROW(repository.removeRecipe(1), std::logic_error);
                EXPECT_TRUE(repository.load().catalog.containsRecipe(1));

                ASSERT_TRUE(plan.removeEntry("2026-12-21", MealType::Dinner));
                repository.saveWeek(plan, "2026-12-21");
                EXPECT_TRUE(repository.removeRecipe(1));
                EXPECT_FALSE(repository.load().catalog.containsRecipe(1));
            }

            TEST_F(JsonPlannerRepositoryTest, FailedSaveLeavesPreviouslySavedWeekIntact) {
                repository.saveRecipe({1, "Суп", 4, 40});
                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Lunch, 1, 2});
                repository.saveWeek(plan, "2026-12-14");

                plan.setEntry({"2026-12-14", MealType::Lunch, 99, 1});
                EXPECT_THROW(repository.saveWeek(plan, "2026-12-14"), std::logic_error);

                const auto meal = repository.load().plan.getEntry("2026-12-14", MealType::Lunch);
                ASSERT_TRUE(meal.has_value());
                EXPECT_EQ(meal->recipeId, 1);
                EXPECT_EQ(meal->servings, 2);
            }

            TEST_F(JsonPlannerRepositoryTest, RejectsMalformedRecipeFile) {
                fs::create_directory(directory / "recipes");
                std::ofstream file(directory / "recipes" / "recipe-001.json");
                file << R"({"id":1,)";
                file.close();
                ASSERT_TRUE(file);

                EXPECT_THROW(repository.load(), std::runtime_error);
            }

            TEST_F(JsonPlannerRepositoryTest, RejectsSavedWeekWithMissingRecipe) {
                fs::create_directory(directory / "plans");
                std::ofstream file(directory / "plans" / "2026-12-14.json");
                file << R"({"weekStart":"2026-12-14","entries":[)"
                     << R"({"date":"2026-12-14","meal":"lunch","recipeId":99,"servings":2}]})";
                file.close();
                ASSERT_TRUE(file);

                EXPECT_THROW(repository.load(), std::runtime_error);
            }
        }
    }
}
