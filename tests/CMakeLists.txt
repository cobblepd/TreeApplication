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

qt_add_executable(TreeModelTests
    tree_model_tests.cpp
)

target_link_libraries(TreeModelTests
    PRIVATE
        TreeModel
        Qt6::Test
)

enable_project_warnings(TreeModelTests)

add_test(
    NAME TreeModelTests
    COMMAND TreeModelTests
)

set_tests_properties(TreeModelTests PROPERTIES
    LABELS unit
)

qt_add_executable(TreeSerializerTests
    tree_serializer_tests.cpp
)

target_link_libraries(TreeSerializerTests
    PRIVATE
        TreeModel
        Qt6::Test
)

enable_project_warnings(TreeSerializerTests)

add_test(
    NAME TreeSerializerTests
    COMMAND TreeSerializerTests
)

set_tests_properties(TreeSerializerTests PROPERTIES
    LABELS unit
)

qt_add_executable(TreeRepositoryTests
    tree_repository_tests.cpp
)

target_link_libraries(TreeRepositoryTests
    PRIVATE
        TreeDatabase
        Qt6::Test
)

enable_project_warnings(TreeRepositoryTests)

add_test(
    NAME TreeRepositoryTests
    COMMAND TreeRepositoryTests
)

set_tests_properties(TreeRepositoryTests PROPERTIES
    LABELS unit
)
