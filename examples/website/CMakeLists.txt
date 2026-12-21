add_library(qt-ant-design-website-pages STATIC
    Website.h
    Website.cpp
    AccountPanels.cpp
    ControlsPanel.cpp
    Dashboard.cpp
    DashboardNavigation.cpp
    EmployeePanel.cpp
    EmployeeTable.cpp
)
target_link_libraries(qt-ant-design-website-pages PUBLIC qt-ant-design)
target_include_directories(qt-ant-design-website-pages PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(qt-ant-design-website WIN32 main.cpp website.qrc)
target_link_libraries(qt-ant-design-website PRIVATE qt-ant-design-website-pages)
