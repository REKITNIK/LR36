# CMakeLists.txt - УПРОЩЕННЫЙ ВАРИАНТ
cmake_minimum_required(VERSION 3.10)
project(CarsDatabase)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем библиотеки вручную
find_library(PQ_LIBRARY NAMES pq)
find_library(PQXX_LIBRARY NAMES pqxx)

if(NOT PQ_LIBRARY)
    message(FATAL_ERROR "PostgreSQL libpq library not found")
endif()

if(NOT PQXX_LIBRARY)
    message(FATAL_ERROR "libpqxx library not found")
endif()

message(STATUS "Found PostgreSQL library: ${PQ_LIBRARY}")
message(STATUS "Found libpqxx library: ${PQXX_LIBRARY}")

# Создаем исполняемый файл
add_executable(cars_database
    src/main.cpp
    src/CarsDatabase.cpp
)

# Связываем с библиотеками
target_link_libraries(cars_database
    PRIVATE
        ${PQXX_LIBRARY}
        ${PQ_LIBRARY}
)

# Включаем системные заголовки
target_include_directories(cars_database PRIVATE ${CMAKE_SOURCE_DIR}/include)
