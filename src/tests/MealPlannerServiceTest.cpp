#include "app/MealPlannerService.hpp"
#include "app/ShoppingListBuilder.hpp"

#include <gtest/gtest.h>

namespace planner {
    namespace app {
        namespace {
            using domain::MealPlan;
            using domain::MealType;
            using domain::Measure;

            TEST(MealPlannerServiceTest, MissingRecipeCannotReplaceAnExistingMeal) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Омлет", 2, 15}));
                MealPlan plan;
                MealPlannerService service{catalog, plan};

                ASSERT_TRUE(service.setMeal({"2026-12-14", MealType::Breakfast, 1, 2}));
                EXPECT_FALSE(service.setMeal({"2026-12-14", MealType::Breakfast, 99, 3}));

                const auto entry = plan.getEntry("2026-12-14", MealType::Breakfast);
                ASSERT_TRUE(entry.has_value());
                EXPECT_EQ(entry->recipeId, 1);
                EXPECT_EQ(entry->servings, 2);
            }

            TEST(MealPlannerServiceTest, BlocksDeletionUntilRecipeIsGoneFromEveryWeek) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Суп", 4, 40}));
                MealPlan plan;
                MealPlannerService service{catalog, plan};
                ASSERT_TRUE(service.setMeal({"2026-12-14", MealType::Lunch, 1, 2}));
                ASSERT_TRUE(service.setMeal({"2026-12-21", MealType::Dinner, 1, 1}));

                EXPECT_EQ(service.removeRecipe(1), RecipeRemovalResult::InUse);
                ASSERT_TRUE(plan.removeEntry("2026-12-14", MealType::Lunch));
                EXPECT_EQ(service.removeRecipe(1), RecipeRemovalResult::InUse);
                EXPECT_TRUE(catalog.containsRecipe(1));

                ASSERT_TRUE(plan.removeEntry("2026-12-21", MealType::Dinner));
                EXPECT_EQ(service.removeRecipe(1), RecipeRemovalResult::Removed);
                EXPECT_FALSE(catalog.containsRecipe(1));
                EXPECT_EQ(service.removeRecipe(1), RecipeRemovalResult::NotFound);
            }

            TEST(MealPlannerServiceTest, ShoppingListReflectsMealReplacementAndRecipeEdit) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Омлет", 2, 15, {{"Яйца", 4, Measure::Pieces}}}));
                ASSERT_TRUE(catalog.addRecipe({2, "Гарнир", 2, 20, {{"Рис", 200, Measure::Grams}}}));
                MealPlan plan;
                MealPlannerService service{catalog, plan};

                ASSERT_TRUE(service.setMeal({"2026-12-14", MealType::Dinner, 1, 3}));
                const ShoppingListBuilder builder;
                const auto original = builder.build(plan, catalog, "2026-12-14", "2026-12-20");
                ASSERT_EQ(original.size(), 1u);
                EXPECT_EQ(original.front().name, "Яйца");
                EXPECT_DOUBLE_EQ(original.front().amount, 6.0);

                ASSERT_TRUE(service.setMeal({"2026-12-14", MealType::Dinner, 2, 3}));
                ASSERT_TRUE(catalog.updateRecipe({2, "Гарнир", 2, 20, {{"Рис", 180, Measure::Grams}}}));

                const auto updated = builder.build(plan, catalog, "2026-12-14", "2026-12-20");
                ASSERT_EQ(updated.size(), 1u);
                EXPECT_EQ(updated.front().name, "Рис");
                EXPECT_DOUBLE_EQ(updated.front().amount, 270.0);
            }
        }
    }
}
