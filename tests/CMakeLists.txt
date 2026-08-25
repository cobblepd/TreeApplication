qt_add_executable(TreeItemTests
    tree_item_tests.cpp
)

target_link_libraries(TreeItemTests
    PRIVATE
        TreeModel
        Qt6::Test
)

enable_project_warnings(TreeItemTests)

add_test(
    NAME TreeItemTests
    COMMAND TreeItemTests
)

set_tests_properties(TreeItemTests PROPERTIES
    LABELS unit
)
