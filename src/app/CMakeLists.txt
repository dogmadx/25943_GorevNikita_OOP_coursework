qt_add_executable(szhigay-kalorii
    main.cpp
    ui/MainWindow.cpp
    ui/RecipeEditorDialog.cpp
)
target_link_libraries(szhigay-kalorii PRIVATE mealplanner_storage Qt6::Widgets)
target_compile_definitions(szhigay-kalorii PRIVATE PLANNER_DATA_DIRECTORY="${PROJECT_SOURCE_DIR}/data")
set_target_properties(szhigay-kalorii PROPERTIES
    MACOSX_BUNDLE ON
    WIN32_EXECUTABLE ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
