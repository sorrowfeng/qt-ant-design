if(NOT DEFINED ANT_SOURCE_DIR)
    message(FATAL_ERROR "ANT_SOURCE_DIR is required")
endif()

set(workflow_path "${ANT_SOURCE_DIR}/.github/workflows/ci.yml")
set(dependabot_path "${ANT_SOURCE_DIR}/.github/dependabot.yml")
if(NOT EXISTS "${workflow_path}" OR NOT EXISTS "${dependabot_path}")
    message(FATAL_ERROR "CI workflow and Dependabot configuration are required")
endif()

file(READ "${workflow_path}" workflow)
file(READ "${dependabot_path}" dependabot)
file(STRINGS "${workflow_path}" action_lines REGEX "^[ \\t-]*uses:")
if(NOT action_lines)
    message(FATAL_ERROR "CI workflow does not use any actions")
endif()
foreach(action_line IN LISTS action_lines)
    string(REGEX REPLACE ".*uses:[ \\t]*[^@]+@([^ #]+).*" "\\1" action_ref "${action_line}")
    string(LENGTH "${action_ref}" action_ref_length)
    if(NOT action_ref MATCHES "^[0-9a-f]+$" OR NOT action_ref_length EQUAL 40)
        message(FATAL_ERROR "GitHub Action is not pinned to a full commit SHA: ${action_line}")
    endif()
endforeach()

if(NOT workflow MATCHES "if:[ \t]+matrix\\.qt\\.asan == 'OFF' && matrix\\.qt\\.ubsan == 'OFF'")
    message(FATAL_ERROR "Sanitizer-only static builds must not be installed as consumer packages")
endif()

if(NOT workflow MATCHES "-E [^\n]*TestAntInstallConsumer")
    message(FATAL_ERROR "Windows targeted test pass must not rerun the installed-consumer test")
endif()

if(workflow MATCHES "modules:[ \t]+qtsvg"
        OR workflow MATCHES "modules:[ \t]+\"qtsvg\""
        OR workflow MATCHES "modules:[ \t]+'qtsvg'")
    message(FATAL_ERROR
        "Qt Svg is included in the selected desktop archives and must not be requested as an add-on module"
    )
endif()

if(NOT workflow MATCHES "shared:[ \t]+\"ON\"[\r\n]+[ \t]+unit_tests:[ \t]+\"OFF\"")
    message(FATAL_ERROR "Windows shared builds must declare that unit-test executables are not part of the build")
endif()
if(NOT workflow MATCHES "--target qt-ant-design qt-ant-design-example")
    message(FATAL_ERROR "Windows shared builds must limit the build to the DLL and installed example")
endif()
if(NOT workflow MATCHES "if:[ \t]+matrix\\.qt\\.unit_tests == 'OFF'")
    message(FATAL_ERROR "Windows shared-only build steps must be gated away from static configurations")
endif()
if(NOT workflow MATCHES "if:[ \t]+matrix\\.qt\\.unit_tests == 'ON'")
    message(FATAL_ERROR "Windows unit-test execution must be gated to static test configurations")
endif()

string(FIND "${workflow}" "TestAnt(DataEntryB|DataDisplayB|QtExtensions)" windows_exclusions)
if(windows_exclusions EQUAL -1)
    message(FATAL_ERROR "Expected Windows GUI exclusions to be routed to Linux")
endif()

# Inspect only the Linux job. A name in a Windows exclusion or comment must
# not satisfy the requirement to execute a suite under the Linux sanitizers.
string(FIND "${workflow}" "  linux:" linux_start)
string(FIND "${workflow}" "  macos:" linux_end)
if(linux_start EQUAL -1 OR linux_end LESS_EQUAL linux_start)
    message(FATAL_ERROR "Cannot locate the Linux sanitizer job")
endif()
math(EXPR linux_length "${linux_end} - ${linux_start}")
string(SUBSTRING "${workflow}" ${linux_start} ${linux_length} linux_job)
string(REGEX REPLACE "\n[ \t]*#[^\n]*" "" linux_job "${linux_job}")
string(REGEX MATCH "-R '\\^TestAnt[(]([A-Za-z0-9|]+)[)][$]'" linux_test_filter "${linux_job}")
string(REPLACE "|" ";" linux_tests "${CMAKE_MATCH_1}")
foreach(suite IN ITEMS StressLifecycle DataEntryA DataEntryB DataDisplayA DataDisplayB
        DisplayExtras Accessibility Feedback Navigation QRGenerator DockPerspectiveLimits
        Typography Interactions)
    list(FIND linux_tests "${suite}" suite_index)
    if(suite_index EQUAL -1)
        message(FATAL_ERROR "Linux sanitizer coverage is missing TestAnt${suite}")
    endif()
endforeach()

foreach(required_route IN ITEMS
        "QT_QPA_PLATFORM: offscreen"
        "ctest --test-dir build --no-tests=error --verbose -R '^TestAntQtExtensions$'"
        "QT_ENABLE_HIGHDPI_SCALING=1 QT_SCALE_FACTOR=2"
        "./build/tests/TestAntQtExtensions windowThemeTransitionOverlayKeepsOldFrameScale"
        "grep -E '^PASS +: TestAntQtExtensions::windowThemeTransitionOverlayKeepsOldFrameScale")
    string(FIND "${linux_job}" "${required_route}" route_index)
    if(route_index EQUAL -1)
        message(FATAL_ERROR "Missing Linux headless QtExtensions coverage: ${required_route}")
    endif()
endforeach()

foreach(required_pattern IN ITEMS
        "permissions:"
        "contents:[ \\t]+read"
        "persist-credentials:[ \\t]+false"
        "QT_ANT_DESIGN_BUILD_TESTS=ON"
        "QT_ANT_DESIGN_ENABLE_ADDRESS_SANITIZER"
        "QT_ANT_DESIGN_ENABLE_UNDEFINED_SANITIZER"
        "TestAntInstallConsumer"
        "Run installed example smoke"
        "runs-on: ubuntu-22.04"
        "runs-on: macos-15"
        "BUILD_SHARED_LIBS")
    if(NOT workflow MATCHES "${required_pattern}")
        message(FATAL_ERROR "CI workflow is missing required policy: ${required_pattern}")
    endif()
endforeach()

if(NOT dependabot MATCHES "package-ecosystem:[ \\t]+github-actions")
    message(FATAL_ERROR "Dependabot must manage pinned GitHub Actions")
endif()
