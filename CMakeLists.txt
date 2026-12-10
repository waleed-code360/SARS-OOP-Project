cmake_minimum_required(VERSION 3.20)
project(SARS_OOP_Project LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(CROW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CROW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CROW_INSTALL OFF CACHE BOOL "" FORCE)
set(CROW_ENABLE_SSL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG 12e0ce9e0500bf0f247dbd1ae894272656456079
)
FetchContent_MakeAvailable(asio)
set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include" CACHE PATH
    "Standalone Asio include directory" FORCE)

FetchContent_Declare(
    crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG 575146274a8f1d8b7a455b71566325d5b15699ad
)
FetchContent_MakeAvailable(crow)

add_library(sars_backend
    backend/src/BookingManager.cpp
    backend/src/AuthManager.cpp
    backend/src/FileManager.cpp
    backend/src/Lecture.cpp
    backend/src/ScheduleAdvisor.cpp
    backend/src/Room.cpp
    backend/src/Section.cpp
    backend/src/Teacher.cpp
)
target_include_directories(sars_backend PUBLIC backend/include)

add_executable(sars_room_demo backend/src/main.cpp)
target_link_libraries(sars_room_demo PRIVATE sars_backend)

add_executable(sars_server backend/src/server.cpp)
target_link_libraries(sars_server PRIVATE Crow::Crow sars_backend)
target_compile_definitions(
    sars_server
    PRIVATE "SARS_FRONTEND_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/frontend\""
)

add_executable(booking_manager_tests backend/tests/BookingManagerTest.cpp)
target_link_libraries(booking_manager_tests PRIVATE sars_backend)

add_executable(file_manager_tests backend/tests/FileManagerTest.cpp)
target_link_libraries(file_manager_tests PRIVATE sars_backend)

enable_testing()
add_test(NAME booking_manager_tests COMMAND booking_manager_tests)
add_test(NAME file_manager_tests COMMAND file_manager_tests)

add_executable(advanced_features_tests backend/tests/AdvancedFeaturesTest.cpp)
target_link_libraries(advanced_features_tests PRIVATE sars_backend)
add_test(NAME advanced_features_tests COMMAND advanced_features_tests)

add_executable(auth_manager_tests backend/tests/AuthManagerTest.cpp)
target_link_libraries(auth_manager_tests PRIVATE sars_backend)
add_test(NAME auth_manager_tests COMMAND auth_manager_tests)
