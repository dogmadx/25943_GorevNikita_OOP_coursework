#include "app/RecipeCatalog.hpp"
#include "app/sorting/SortByCookingTime.hpp"
#include "app/sorting/SortByName.hpp"

#include <gtest/gtest.h>
#include <stdexcept>

namespace planner {
    namespace app {
        namespace {
            TEST(RecipeTest, RejectsInvalidRecipeFields) {
                using domain::Recipe;
                EXPECT_THROW((Recipe{0, "Омлет", 2, 15}), std::invalid_argument);
                EXPECT_THROW((Recipe{1, " ", 2, 15}), std::invalid_argument);
                EXPECT_THROW((Recipe{1, "Омлет", 0, 15}), std::invalid_argument);
                EXPECT_THROW((Recipe{1, "Омлет", 2, -1}), std::invalid_argument);
            }

            TEST(RecipeTest, KeepsPreviousIngredientsWhenAnEditIsInvalid) {
                using domain::Measure;
                domain::Recipe recipe{1, "Омлет", 2, 15, {{"Яйца", 4, Measure::Pieces}}};

                EXPECT_THROW(recipe.setIngredients({{"Молоко", 100, Measure::Milliliters},
                                                    {"Яйца", -1, Measure::Pieces}}),
                             std::invalid_argument);

                ASSERT_EQ(recipe.getIngredients().size(), 1u);
                EXPECT_EQ(recipe.getIngredients().front().name, "Яйца");
                EXPECT_DOUBLE_EQ(recipe.getIngredients().front().amount, 4.0);
            }

            TEST(RecipeCatalogTest, RejectsDuplicateIdAndKeepsOriginalRecipe) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Омлет", 2, 15}));
                EXPECT_FALSE(catalog.addRecipe({1, "Каша", 4, 25}));

                const auto recipe = catalog.getRecipe(1);
                ASSERT_TRUE(recipe.has_value());
                EXPECT_EQ(recipe->getName(), "Омлет");
                EXPECT_EQ(recipe->getServings(), 2);
            }

            TEST(RecipeCatalogTest, UpdatesAndRemovesRecipesById) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Суп", 4, 40}));
                EXPECT_FALSE(catalog.updateRecipe({2, "Суп", 2, 35}));
                ASSERT_TRUE(catalog.updateRecipe({1, "Овощной суп", 2, 35}));

                const auto recipe = catalog.getRecipe(1);
                ASSERT_TRUE(recipe.has_value());
                EXPECT_EQ(recipe->getName(), "Овощной суп");
                EXPECT_EQ(recipe->getCookingTimeMinutes(), 35);

                EXPECT_TRUE(catalog.removeRecipe(1));
                EXPECT_FALSE(catalog.removeRecipe(1));
                EXPECT_FALSE(catalog.getRecipe(1).has_value());
            }

            TEST(RecipeCatalogTest, SearchesByNameAndAppliesSelectedSortStrategy) {
                RecipeCatalog catalog;
                ASSERT_TRUE(catalog.addRecipe({1, "Суп овощной", 4, 45}));
                ASSERT_TRUE(catalog.addRecipe({2, "Суп грибной", 4, 60}));
                ASSERT_TRUE(catalog.addRecipe({3, "Омлет", 2, 15}));

                const sorting::SortByName byName;
                const sorting::SortByCookingTime byTime;
                const auto alphabetical = catalog.findRecipes("Суп", byName);
                const auto quickestFirst = catalog.findRecipes("Суп", byTime);

                ASSERT_EQ(alphabetical.size(), 2u);
                EXPECT_EQ(alphabetical[0].getId(), 2);
                EXPECT_EQ(alphabetical[1].getId(), 1);
                ASSERT_EQ(quickestFirst.size(), 2u);
                EXPECT_EQ(quickestFirst[0].getId(), 1);
                EXPECT_EQ(quickestFirst[1].getId(), 2);
                EXPECT_EQ(catalog.findRecipes("", byName).size(), 3u);
                EXPECT_TRUE(catalog.findRecipes("Паста", byName).empty());
            }
        }
    }
}
