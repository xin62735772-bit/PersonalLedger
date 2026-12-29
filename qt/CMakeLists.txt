cmake_minimum_required(VERSION 3.16)
project(Ledger LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 同时兼容 Qt6 与 Qt5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(Ledger
    src/main.cpp
    src/database.cpp
    src/models.cpp
    src/widgets.cpp
    src/pages.cpp
    src/mainwindow.cpp
    src/extras.h
    resources/resources.qrc
)

target_link_libraries(Ledger PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)

if(WIN32)
    set_target_properties(Ledger PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
