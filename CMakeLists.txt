cmake_minimum_required(VERSION 3.19)
project(untitled LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(untitled
    WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mainwindow.ui
)

target_link_libraries(untitled
    PRIVATE
        Qt::Core
        Qt::Widgets
)

include(GNUInstallDirs)

install(TARGETS untitled
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET untitled
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

#cmake_minimum_required(VERSION 3.24)

#project(TreeApplication LANGUAGES CXX)

#set(CMAKE_CXX_STANDARD 20)
#set(CMAKE_CXX_STANDARD_REQUIRED ON)
#set(CMAKE_CXX_EXTENSIONS OFF)

#set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#file(GLOB_RECURSE PROJECT_SOURCES CONFIG_DEPENDS
#    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
#    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
#)

#list(FILTER PROJECT_SOURCES EXCLUDE REGEX ".*/build/.*")

#add_executable(${PROJECT_NAME}
#    ${PROJECT_SOURCES}
#)

#target_include_directories(${PROJECT_NAME}
#    PRIVATE
#        "${CMAKE_CURRENT_SOURCE_DIR}/src"
#)

#find_program(CLANG_FORMAT_EXE NAMES clang-format)

#if(CLANG_FORMAT_EXE)
#    message(STATUS "clang-format found: ${CLANG_FORMAT_EXE}")

#    add_custom_target(style
#        COMMAND ${CLANG_FORMAT_EXE} -i ${PROJECT_SOURCES}
#        COMMAND_EXPAND_LISTS
#        COMMENT "Running clang-format"
#    )
#else()
#    message(WARNING "clang-format not found")
#endif()

#find_program(CLANG_TIDY_EXE NAMES clang-tidy)

#if(CLANG_TIDY_EXE)
#    message(STATUS "clang-tidy found: ${CLANG_TIDY_EXE}")

#    set(TIDY_SOURCES ${PROJECT_SOURCES})
#    list(FILTER TIDY_SOURCES INCLUDE REGEX ".*\\.(cpp|cc|cxx)$")

#    add_custom_target(tidy
#        COMMAND ${CLANG_TIDY_EXE}
#            -p=${CMAKE_BINARY_DIR}
#            --header-filter=${CMAKE_CURRENT_SOURCE_DIR}/src/.*
#            ${TIDY_SOURCES}
#        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
#        COMMAND_EXPAND_LISTS
#        COMMENT "Running clang-tidy"
#    )
#else()
#    message(WARNING "clang-tidy not found")
#endif()