cmake_minimum_required(VERSION 3.16)
project(DogExhibition VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ==================== Dependencies ====================

include(FetchContent)
FetchContent_Declare(
        spdlog
        GIT_REPOSITORY "https://github.com/gabime/spdlog.git"
        GIT_TAG v1.14.1
)
FetchContent_MakeAvailable(spdlog)

set(CMAKE_PREFIX_PATH "C:/Qt/6.8.3/msvc2022_64")
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Sql Network PrintSupport Test)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# ==================== Source Files ====================

set(MODEL_SOURCES
        src/core/models/person.cpp
        src/core/models/owner.cpp
        src/core/models/judge.cpp
        src/core/models/award.cpp
        src/core/models/dog.cpp
)

set(MODEL_HEADERS
        src/core/models/person.h
        src/core/models/owner.h
        src/core/models/judge.h
        src/core/models/award.h
        src/core/models/dog.h
)

set(CORE_SOURCES
        src/core/database.cpp
        src/core/validation.cpp
)

set(CORE_HEADERS
        src/core/database.h
        src/core/validation.h
        src/core/exceptions.h
)

set(UTILS_SOURCES
        src/utils/logger.cpp
        src/utils/threads_manager.cpp
        src/utils/xml_manager.cpp
)

set(UTILS_HEADERS
        src/utils/logger.h
        src/utils/threads_manager.h
        src/utils/xml_manager.h
)

set(UI_SOURCES
        src/ui/mainwindow.cpp
)

set(UI_HEADERS
        src/ui/mainwindow.h
        src/ui/themes.h
)

set(APP_SOURCES
        src/main.cpp
)

# ==================== Main Application ====================

add_executable(${PROJECT_NAME}
        ${APP_SOURCES}
        ${MODEL_SOURCES}
        ${MODEL_HEADERS}
        ${CORE_SOURCES}
        ${CORE_HEADERS}
        ${UTILS_SOURCES}
        ${UTILS_HEADERS}
        ${UI_SOURCES}
        ${UI_HEADERS}
)

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        Qt6::Core
        Qt6::Widgets
        Qt6::Sql
        Qt6::Network
        Qt6::PrintSupport
        spdlog::spdlog
)

target_include_directories(${PROJECT_NAME}
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ==================== Tests ====================

add_executable(${PROJECT_NAME}_tests
        tests/all_tests.cpp
        ${MODEL_SOURCES}
        ${MODEL_HEADERS}
        ${CORE_SOURCES}
        ${CORE_HEADERS}
        ${UTILS_SOURCES}
        ${UTILS_HEADERS}
)

target_link_libraries(${PROJECT_NAME}_tests
        PRIVATE
        Qt6::Core
        Qt6::Test
        Qt6::Sql
        spdlog::spdlog
)

target_include_directories(${PROJECT_NAME}_tests
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

enable_testing()
add_test(NAME AllTests COMMAND ${PROJECT_NAME}_tests)

# ==================== Compiler Options ====================

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8)
    target_compile_options(${PROJECT_NAME}_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(${PROJECT_NAME}_tests PRIVATE -Wall -Wextra -pedantic)
endif()

# ==================== Copy Config Files ====================

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/log_config.ini
        ${CMAKE_CURRENT_BINARY_DIR}/log_config.ini COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/log_config_debug.ini
        ${CMAKE_CURRENT_BINARY_DIR}/log_config_debug.ini COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/log_config_console_only.ini
        ${CMAKE_CURRENT_BINARY_DIR}/log_config_console_only.ini COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/log_config_file_only.ini
        ${CMAKE_CURRENT_BINARY_DIR}/log_config_file_only.ini COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/log_config_warn.ini
        ${CMAKE_CURRENT_BINARY_DIR}/log_config_warn.ini COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/config/test_log_config.ini
        ${CMAKE_CURRENT_BINARY_DIR}/test_log_config.ini COPYONLY)

# ==================== Installation ====================

install(TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION bin
)

install(FILES
        config/log_config.ini
        config/log_config_debug.ini
        config/log_config_console_only.ini
        config/log_config_file_only.ini
        DESTINATION bin
)

# ==================== Documentation Info ====================

message(STATUS "")
message(STATUS "=== Dog Exhibition Management System ===")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "")
message(STATUS "Available targets:")
message(STATUS "  ${PROJECT_NAME}       - Main application")
message(STATUS "  ${PROJECT_NAME}_tests - Unit tests")
message(STATUS "")
