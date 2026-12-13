find_package(GTest CONFIG QUIET)
if(NOT TARGET GTest::gtest_main)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.16.0
        URL_HASH SHA256=78c676fc63881529bf97bf9d45948d905a66833fbfa5318ea2cd7478cb98f399
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(mealplanner_tests
    JsonPlannerRepositoryTest.cpp
    MealPlanTest.cpp
    MealPlannerServiceTest.cpp
    RecipeCatalogTest.cpp
    ShoppingListBuilderTest.cpp
)
target_link_libraries(mealplanner_tests PRIVATE mealplanner_storage GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(mealplanner_tests)
