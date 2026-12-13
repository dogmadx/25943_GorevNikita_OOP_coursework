cmake_minimum_required(VERSION 3.16)
project(SzhigayKalorii LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(mealplanner_core
    src/core/domain/Date.cpp
    src/core/domain/MealPlan.cpp
    src/core/domain/Recipe.cpp
    src/core/app/MealPlannerService.cpp
    src/core/app/RecipeCatalog.cpp
    src/core/app/ShoppingListBuilder.cpp
    src/core/app/sorting/SortByCookingTime.cpp
    src/core/app/sorting/SortByName.cpp
)
target_include_directories(mealplanner_core PUBLIC src/core)

find_package(PkgConfig REQUIRED)
pkg_check_modules(JSON_C REQUIRED IMPORTED_TARGET json-c>=0.14)

add_library(mealplanner_storage src/core/storage/JsonPlannerRepository.cpp)
target_link_libraries(mealplanner_storage PUBLIC mealplanner_core PRIVATE PkgConfig::JSON_C)

option(MEALPLANNER_BUILD_UI "Build the Qt Widgets app" ON)
if(MEALPLANNER_BUILD_UI)
    find_package(Qt6 QUIET COMPONENTS Widgets)
    if(TARGET Qt6::Widgets)
        add_subdirectory(src/app)
    else()
        message(STATUS "Qt 6 Widgets was not found. Set CMAKE_PREFIX_PATH to the Qt installation to build the app.")
    endif()
endif()

option(BUILD_TESTING "Build the GoogleTest suite" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(src/tests)
endif()
