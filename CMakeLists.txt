cmake_minimum_required(VERSION 3.16)
project(LibraryCatalog)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network)

set(SOURCES
    main.cpp
    mainwindow.cpp
    databasemanager.cpp
    openlibraryclient.cpp
    statisticswidget.cpp
    bookdialog.cpp
)

set(HEADERS
    mainwindow.h
    databasemanager.h
    openlibraryclient.h
    statisticswidget.h
    bookdialog.h
    book.h
)

set(UI_FILES
    mainwindow.ui
    bookdialog.ui
)

qt_add_executable(library_catalog ${SOURCES} ${HEADERS} ${UI_FILES})

target_link_libraries(library_catalog PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
)