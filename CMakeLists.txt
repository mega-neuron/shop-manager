cmake_minimum_required(VERSION 3.16)
project(ShopManager VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# COMPAT: prefer Qt5 for widest Windows compatibility (Win7+).
# Qt6 requires Windows 10 build 1809+ and calls GetPackageFullName
# which is missing on LTSC/stripped installs.
option(FORCE_QT6 "Force Qt6 even on low-spec Windows targets" OFF)

if(FORCE_QT6)
    find_package(Qt6 REQUIRED COMPONENTS Core Widgets Sql Charts)
    set(QT Qt6)
    message(STATUS "Using Qt6 (forced)")
else()
    find_package(Qt5 5.8 QUIET COMPONENTS Core Widgets Sql Charts)
    if(Qt5_FOUND)
        set(QT Qt5)
        message(STATUS "Using Qt5 (broad Windows compatibility)")
    else()
        find_package(Qt6 REQUIRED COMPONENTS Core Widgets Sql Charts)
        set(QT Qt6)
        message(STATUS "Using Qt6 (Qt5 not found)")
    endif()
endif()

# Optional: enable Excel (.xlsx) import
# To enable: cmake -DUSE_QXLSX=ON ..
# Requires QXlsx source in third_party/QXlsx/
option(USE_QXLSX "Enable Excel .xlsx import (requires QXlsx in third_party/QXlsx/)" OFF)
if(USE_QXLSX)
    add_subdirectory(third_party/QXlsx/QXlsx)
    add_compile_definitions(USE_QXLSX)
    message(STATUS "QXlsx enabled")
endif()

set(SOURCES
    main.cpp
    mainwindow.cpp
    database/databasemanager.cpp
    auth/authmanager.cpp
    tabs/dashboardtab.cpp
    tabs/productstab.cpp
    tabs/transactionstab.cpp
    tabs/inventorytab.cpp
    tabs/reportstab.cpp
    tabs/userstab.cpp
    dialogs/addproductdialog.cpp
    dialogs/addtransactiondialog.cpp
    dialogs/logindialog.cpp
    dialogs/firstrundialog.cpp
    excel/excelimporter.cpp
)

set(HEADERS
    mainwindow.h
    database/databasemanager.h
    auth/authmanager.h
    models/product.h
    models/transaction.h
    utils/format.h
    utils/cleanspinbox.h
    tabs/dashboardtab.h
    tabs/productstab.h
    tabs/transactionstab.h
    tabs/inventorytab.h
    tabs/reportstab.h
    tabs/userstab.h
    dialogs/addproductdialog.h
    dialogs/addtransactiondialog.h
    dialogs/logindialog.h
    dialogs/firstrundialog.h
    excel/excelimporter.h
)

# ── Real Qt application ─────────────────────────────────────────────────────
# Built as ShopManager-app.exe and placed in dll/. The launcher (below) is
# what the user actually double-clicks; this exe is hidden in dll/ along with
# all the Qt DLLs.
add_executable(ShopManagerApp
    ${SOURCES} ${HEADERS}
    resources/app.qrc
    $<$<BOOL:${WIN32}>:resources/app.rc>
)

set_target_properties(ShopManagerApp PROPERTIES
    OUTPUT_NAME              "ShopManager-app"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dll"
)

target_link_libraries(ShopManagerApp PRIVATE
    ${QT}::Core
    ${QT}::Widgets
    ${QT}::Sql
    ${QT}::Charts
)
if(USE_QXLSX)
    target_link_libraries(ShopManagerApp PRIVATE QXlsx::QXlsx)
endif()

target_include_directories(ShopManagerApp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# ── Tiny launcher ───────────────────────────────────────────────────────────
# Pure Win32 C, no Qt, no C++ runtime. Spawns dll/ShopManager-app.exe.
# This is the "ShopManager.exe" the user sees at the top level.
add_executable(ShopManager
    launcher.c
    $<$<BOOL:${WIN32}>:resources/app.rc>
)
set_target_properties(ShopManager PROPERTIES OUTPUT_NAME "ShopManager")
target_link_libraries(ShopManager PRIVATE user32)
add_dependencies(ShopManager ShopManagerApp)

if(WIN32)
    set_target_properties(ShopManagerApp PROPERTIES WIN32_EXECUTABLE TRUE)
    set_target_properties(ShopManager    PROPERTIES WIN32_EXECUTABLE TRUE)

    # Statically link the launcher's MinGW runtime so it has zero DLL deps.
    if(MINGW)
        target_link_options(ShopManager PRIVATE -static -static-libgcc)
    endif()

    # Target Windows version macros for the Qt app
    if(QT STREQUAL "Qt6")
        target_compile_definitions(ShopManagerApp PRIVATE WINVER=0x0A00 _WIN32_WINNT=0x0A00)
    else()
        target_compile_definitions(ShopManagerApp PRIVATE WINVER=0x0601 _WIN32_WINNT=0x0601)
    endif()

    # Deploy helper: run windeployqt on the inner app, populating dll/
    # with all required Qt DLLs and plugins.
    # Usage: cmake --build . --target deploy
    find_program(WINDEPLOYQT windeployqt HINTS
        "$ENV{QTDIR}/bin"
        "C:/Qt/5.15.2/msvc2019_64/bin"
        "C:/Qt/6.*/msvc2019_64/bin"
        "C:/Qt/6.*/mingw_64/bin"
    )
    if(WINDEPLOYQT)
        add_custom_target(deploy
            COMMAND ${WINDEPLOYQT}
                --release
                --no-translations
                $<TARGET_FILE:ShopManagerApp>
            DEPENDS ShopManagerApp ShopManager
            COMMENT "Deploying Qt dependencies into dll/..."
        )
    endif()
endif()
