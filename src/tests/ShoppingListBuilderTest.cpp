#include "app/ShoppingListBuilder.hpp"

#include <gtest/gtest.h>
#include <map>

namespace planner {
    namespace app {
        namespace {
            using domain::MealPlan;
            using domain::MealType;
            using domain::Measure;

            TEST(ShoppingListBuilderTest, ScalesAndCombinesIngredientsForSelectedWeek) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Гарнир", 2, 20, {{"Рис", 200, Measure::Grams}}}));
                ASSERT_TRUE(catalog.addRecipe({2, "Суп", 4, 40, {{"Рис", 80, Measure::Grams}}}));

                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Dinner, 1, 3});
                plan.setEntry({"2026-12-16", MealType::Lunch, 2, 2});
                plan.setEntry({"2026-12-20", MealType::Dinner, 1, 1});
                plan.setEntry({"2026-12-21", MealType::Dinner, 1, 2});

                const auto list = ShoppingListBuilder{}.build(plan, catalog, "2026-12-14", "2026-12-20");

                ASSERT_EQ(list.size(), 1u);
                EXPECT_EQ(list.front().name, "Рис");
                EXPECT_EQ(list.front().measure, Measure::Grams);
                EXPECT_DOUBLE_EQ(list.front().amount, 440.0);
            }

            TEST(ShoppingListBuilderTest, KeepsDifferentUnitsSeparate) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Овощное рагу", 2, 30, {{"Помидоры", 200, Measure::Grams}}}));
                ASSERT_TRUE(catalog.addRecipe({2, "Салат", 2, 10, {{"Помидоры", 2, Measure::Pieces}}}));

                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Lunch, 1, 2});
                plan.setEntry({"2026-12-14", MealType::Dinner, 2, 2});

                const auto list = ShoppingListBuilder{}.build(plan, catalog, "2026-12-14", "2026-12-20");

                ASSERT_EQ(list.size(), 2u);
                std::map<Measure, double> amounts;
                for (const auto& item : list) {
                    amounts.emplace(item.measure, item.amount);
                }
                const std::map<Measure, double> expected{{Measure::Grams, 200}, {Measure::Pieces, 2}};
                EXPECT_EQ(amounts, expected);
            }
        }
    }
}
