cmake_minimum_required(VERSION 3.24)

project(TreeApplication VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Widgets
    Sql
)

qt_standard_project_setup()

add_library(TreeModel STATIC
    src/model/tree_filter_proxy_model.cpp
    src/model/tree_filter_proxy_model.h
    src/model/tree_item.cpp
    src/model/tree_item.h
    src/model/tree_model.cpp
    src/model/tree_model.h
    src/serialization/tree_serializer.cpp
    src/serialization/tree_serializer.h
)

target_include_directories(TreeModel
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(TreeModel
    PUBLIC
        Qt6::Core
)

add_library(TreeDatabase STATIC
    src/database/database_manager.cpp
    src/database/database_manager.h
    src/database/tree_repository.cpp
    src/database/tree_repository.h
)

qt_add_resources(TreeDatabase "database_schemas"
    PREFIX "/database"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/database"
    FILES
        database/mysql_schema.sql
        database/postgresql_schema.sql
        database/sqlite_schema.sql
)

target_include_directories(TreeDatabase
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(TreeDatabase
    PUBLIC
        TreeModel
        Qt6::Sql
)

qt_add_executable(${PROJECT_NAME}
    WIN32
    MACOSX_BUNDLE
    src/database/database_settings_dialog.cpp
    src/database/database_settings_dialog.h
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mainwindow.ui
)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        TreeDatabase
        TreeModel
        Qt6::Widgets
        Qt6::Sql
)

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target}
            PRIVATE
                /W4
        )
    else()
        target_compile_options(${target}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()
endfunction()

enable_project_warnings(${PROJECT_NAME})
enable_project_warnings(TreeDatabase)
enable_project_warnings(TreeModel)

include(CTest)

if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()

file(GLOB_RECURSE FORMAT_SOURCES CONFIG_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.h"
)

list(FILTER FORMAT_SOURCES EXCLUDE REGEX ".*/build/.*")

find_program(CLANG_FORMAT_EXE NAMES clang-format)

if(CLANG_FORMAT_EXE)
    message(STATUS "clang-format found: ${CLANG_FORMAT_EXE}")

    add_custom_target(style
        COMMAND ${CLANG_FORMAT_EXE} -i ${FORMAT_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMAND_EXPAND_LISTS
        USES_TERMINAL
        COMMENT "Running clang-format"
    )
else()
    message(WARNING "clang-format not found; target 'style' will not be available")
endif()

find_program(CLANG_TIDY_EXE NAMES clang-tidy)

if(CLANG_TIDY_EXE)
    message(STATUS "clang-tidy found: ${CLANG_TIDY_EXE}")

    set(TIDY_SOURCES ${FORMAT_SOURCES})
    list(FILTER TIDY_SOURCES INCLUDE REGEX ".*\\.(cpp|cc|cxx)$")

    add_custom_target(tidy
        COMMAND ${CLANG_TIDY_EXE}
            -p=${CMAKE_BINARY_DIR}
            ${TIDY_SOURCES}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMAND_EXPAND_LISTS
        USES_TERMINAL
        COMMENT "Running clang-tidy"
    )
else()
    message(WARNING "clang-tidy not found; target 'tidy' will not be available")
endif()

include(GNUInstallDirs)

install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ${PROJECT_NAME}
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})
