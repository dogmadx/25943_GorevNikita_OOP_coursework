#include "domain/Date.hpp"
#include "domain/MealPlan.hpp"

#include <gtest/gtest.h>
#include <stdexcept>

namespace planner {
    namespace domain {
        namespace {
            TEST(MealPlanTest, ReplacesOnlyTheSelectedMeal) {
                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Lunch, 1, 2});
                plan.setEntry({"2026-12-14", MealType::Dinner, 2, 3});
                plan.setEntry({"2026-12-14", MealType::Lunch, 3, 4});

                const auto lunch = plan.getEntry("2026-12-14", MealType::Lunch);
                ASSERT_TRUE(lunch.has_value());
                EXPECT_EQ(lunch->recipeId, 3);
                EXPECT_EQ(lunch->servings, 4);

                const auto dinner = plan.getEntry("2026-12-14", MealType::Dinner);
                ASSERT_TRUE(dinner.has_value());
                EXPECT_EQ(dinner->recipeId, 2);
                EXPECT_EQ(plan.getEntries("2026-12-14", "2026-12-14").size(), 2u);
            }

            TEST(MealPlanTest, ReturnsEntriesInDateOrderIncludingBothEndpoints) {
                MealPlan plan;
                plan.setEntry({"2026-12-20", MealType::Dinner, 3, 1});
                plan.setEntry({"2026-12-21", MealType::Lunch, 4, 1});
                plan.setEntry({"2026-12-14", MealType::Lunch, 2, 1});
                plan.setEntry({"2026-12-13", MealType::Dinner, 1, 1});

                const auto entries = plan.getEntries("2026-12-14", "2026-12-20");

                ASSERT_EQ(entries.size(), 2u);
                EXPECT_EQ(entries[0].date, "2026-12-14");
                EXPECT_EQ(entries[1].date, "2026-12-20");
            }

            TEST(MealPlanTest, RejectsInvalidEntriesAndDateRanges) {
                MealPlan plan;
                EXPECT_THROW(plan.setEntry({"2026-02-29", MealType::Lunch, 1, 1}), std::invalid_argument);
                EXPECT_THROW(plan.setEntry({"2026-12-14", MealType::Lunch, 0, 1}), std::invalid_argument);
                EXPECT_THROW(plan.setEntry({"2026-12-14", MealType::Lunch, 1, 0}), std::invalid_argument);
                EXPECT_THROW(plan.getEntries("2026-12-20", "2026-12-14"), std::invalid_argument);

                EXPECT_TRUE(plan.getEntries("2026-12-14", "2026-12-20").empty());
            }

            TEST(MealPlanTest, RemovesOnlyTheSpecifiedEntry) {
                MealPlan plan;
                plan.setEntry({"2026-12-14", MealType::Lunch, 1, 2});
                plan.setEntry({"2026-12-14", MealType::Dinner, 1, 3});

                EXPECT_TRUE(plan.removeEntry("2026-12-14", MealType::Lunch));
                EXPECT_FALSE(plan.removeEntry("2026-12-14", MealType::Lunch));
                EXPECT_FALSE(plan.getEntry("2026-12-14", MealType::Lunch).has_value());
                EXPECT_TRUE(plan.usesRecipe(1));
            }

            TEST(DateTest, FindsWeekEndAcrossYearAndLeapDay) {
                EXPECT_EQ(getWeekEnd("2026-12-28"), "2027-01-03");
                EXPECT_EQ(getWeekEnd("2028-02-28"), "2028-03-05");
                EXPECT_THROW(getWeekEnd("2026-12-15"), std::invalid_argument);
            }
        }
    }
}
