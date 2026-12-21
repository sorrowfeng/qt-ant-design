add_executable(qt-ant-design-example
    main.cpp
    ExampleApp.h
    ExampleApp.cpp
    ExampleSmoke.h
    ExampleSmoke.cpp
    ExampleWindow.h
    ExampleWindow.cpp
    pages/Pages.h
    pages/PageCommon.h
    pages/PageCommon.cpp
    pages/PageRegistry.h
    pages/PageRegistry.cpp
    pages/ShowcasePage.cpp
    pages/GeneralPages.cpp
    pages/LayoutPages.cpp
    pages/NavigationPages.cpp
    pages/DataEntryPagesA.cpp
    pages/DataEntryPagesB.cpp
    pages/DataDisplayPagesA.cpp
    pages/DataDisplayPagesB.cpp
    pages/FeedbackPagesA.cpp
    pages/FeedbackPagesB.cpp
    pages/OtherPages.cpp
    pages/QtExtPages.cpp
    qt-ant-design-example.qrc
)

if(WIN32)
    target_sources(qt-ant-design-example
        PRIVATE
            qt-ant-design-example.rc
    )
endif()

target_link_libraries(qt-ant-design-example
    PRIVATE
        qt-ant-design
)

if(WIN32)
    set_target_properties(qt-ant-design-example PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(MSVC)
    target_link_options(qt-ant-design-example
        PRIVATE
            "/MANIFEST:NO"
    )
endif()

add_subdirectory(website)
