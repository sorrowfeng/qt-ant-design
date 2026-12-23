# qt-ant-design

<p align="center">
  <img src="assets/qt-ant-design-icon.png" alt="qt-ant-design logo" width="160">
</p>

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Qt](https://img.shields.io/badge/Qt-6%20%7C%205-green.svg)](https://www.qt.io)
[![CMake](https://img.shields.io/badge/CMake-3.16+-blue.svg)](https://cmake.org)
[![C++](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.cppreference.com)
[![Release](https://img.shields.io/github/v/release/sorrowfeng/qt-ant-design)](https://github.com/sorrowfeng/qt-ant-design/releases)
[![GitHub Stars](https://img.shields.io/github/stars/sorrowfeng/qt-ant-design?style=social)](https://github.com/sorrowfeng/qt-ant-design/stargazers)
[![Last Commit](https://img.shields.io/github/last-commit/sorrowfeng/qt-ant-design)](https://github.com/sorrowfeng/qt-ant-design/commits/main)
[![Ask DeepWiki](assets/deepwiki-badge.svg)](https://deepwiki.com/sorrowfeng/qt-ant-design)

English | [简体中文](README.zh-CN.md)

<p align="center">
  <img src="assets/qt-ant-design-poster.png" alt="qt-ant-design poster" width="880">
</p>

`qt-ant-design` is a C++ component library built on Qt Widgets that auto-detects Qt 6 or Qt 5 at configure time and ports the Ant Design system to native desktop widgets.

Online documentation: [www.sorrowfeng.top/qt-ant-design](http://www.sorrowfeng.top/qt-ant-design/)

The project focuses on:

- Dynamic light / dark theme switching
- Faithful reproduction of Ant Design's interactions and state styles
- A maintainable desktop rendering stack built on `QPainter` / `QProxyStyle`

> Current implementation and visual-audit status are tracked in [docs/project-status.md](docs/project-status.md) and [docs/visual-audit.md](docs/visual-audit.md).

> [v0.3.0](https://github.com/sorrowfeng/qt-ant-design/releases/tag/v0.3.0) is the current release. Rebuild your application with the new headers and library. See the [upgrade notes](CHANGELOG.md#030---2026-12-21) and [versioning guide](docs/versioning.md).

> Issues and PRs are welcome: visual mismatches, missing interactions, Qt integration problems, documentation gaps, component fixes, tests, examples, and docs improvements are all appreciated.

## Showcase

| Light | Dark |
| --- | --- |
| ![Qt showcase light](resources/images/showcase-light.png) | ![Qt showcase dark](resources/images/showcase-dark.png) |

### Interactive homepage previews

[qt-ant-design-website](examples/website) recreates the [Ant Design homepage](https://ant.design/) Components and Dashboard previews using Qt Widgets. The Input example also demonstrates `AntInputOTP`.

| Components · light | Components · dark |
| --- | --- |
| ![qt-ant-design-website Components, light](resources/images/website/components-light.png) | ![qt-ant-design-website Components, dark](resources/images/website/components-dark.png) |

| Dashboard · light | Dashboard · dark |
| --- | --- |
| ![qt-ant-design-website Dashboard, light](resources/images/website/dashboard-light.png) | ![qt-ant-design-website Dashboard, dark](resources/images/website/dashboard-dark.png) |

```sh
cmake -S . -B build -DQT_ANT_DESIGN_BUILD_EXAMPLES=ON
cmake --build build --target qt-ant-design-website
./build/examples/website/qt-ant-design-website --page dashboard
```

Omit `--page dashboard` for Components. Use the top switcher or Ctrl+1 / Ctrl+2 (Command on macOS) and the theme button. Add `--dark` for dark mode or `--capture page.png` for a reference-size PNG. With a multi-config generator, add `--config Debug` and look in the Debug subdirectory.

The example runs offline. Account actions simulate sign-in, employee edits last for the current session and Download saves filtered, sorted rows to a CSV file. See the [visual comparison](docs/visual-audit.md#homepage-previews).

## Features

- Built on Qt Widgets — lightweight, easy to embed, and consumable as either a static or shared library in existing projects
- Built-in Design Token system with real-time light / dark theme switching
- `91` public components, including `BorderBeam`, `Listy` and `19` Qt / desktop extensions. See the [Ant Design 6.7.4 review](docs/antd-6.7-review.md) for supported behavior and remaining gaps.
- `69` style-driven components are rendered through a `QProxyStyle` architecture
- The example app currently demos `91 / 91` public components, plus a standalone Ant Design homepage-style `Showcase`
- `AntIcon` bundles `848` official SVG resources from `@ant-design/icons-svg@4.5.0`
- Comparable standard components are tracked as visual-audit `Pass`; Qt-only desktop extensions are tracked as `Local Pass`
- Clean code structure — `core / styles / widgets / examples` layering keeps the project easy to extend

## Current Status

- Status snapshot: [docs/project-status.md](docs/project-status.md)
- Per-component reliability coverage: [docs/reliability-coverage.md](docs/reliability-coverage.md)
- Code-audit remediation checklist: [docs/code-audit-optimization.md](docs/code-audit-optimization.md)
- Historical performance optimization pass record: [docs/archive/performance-optimization-2026-05.md](docs/archive/performance-optimization-2026-05.md)
- Visual audit matrix: [docs/visual-audit.md](docs/visual-audit.md)
- Online component/API reference: [www.sorrowfeng.top/qt-ant-design/components](http://www.sorrowfeng.top/qt-ant-design/components/)
- Local Chinese component/API reference: run `python tools/generate_component_api_overview.py`, then open `build/docs/component-api-overview-cn.html`
- Official icon inventory: [docs/ant-design-icons.md](docs/ant-design-icons.md)
- A top-level Windows configuration registers 57 system tests and 107 optional widget smoke tests (164 total); other platforms register 56 system tests and total 163 with smoke tests enabled. On 2026-12-21 macOS Qt 6.11.2 Debug passed 163/163 (including 107 widget smoke entries) and Qt 5.15.2 Debug passed 56/56 without smoke entries; 19 targeted Qt 6 suites passed with library ASan and UBSan instrumentation. See the [visual checks](docs/visual-audit.md#component-review-on-2026-12-21) for the latest coverage and [the 2026-12-18 checks](docs/visual-audit.md#ant-design-674-checks-on-2026-12-18) for cross-version history.
- CI defines Windows Qt 5.15.2 and 6.7.3 Debug static, Windows Qt 6.7.3 Release shared, Linux Qt 5.15.2 Debug static with ASan and UBSan, Linux Qt 5.15.2 Release shared and macOS Qt 6.7.3 Release shared builds. Non-sanitizer builds install their output. Windows hosted runners exclude three GUI suites that terminate in non-interactive sessions. Linux sanitizer runs DataEntryB, DataDisplayB and QtExtensions, plus a 2× transition check. The Windows job runs Navigation and Website on Qt's offscreen platform so paint/hover delivery is deterministic and the 1370×847 website previews are not clamped to the hosted 1024×768 desktop. Remote results depend on the actual workflow runs.

## Recent Code-Audit Remediation

The `2026-07-16` P0-P2 pass completed all 18 tracked remediation items and converted the audit findings into explicit runtime contracts and regression coverage:

- Borrowed external `QObject` / `QWidget` references use destruction-aware tracking, and watcher event filters are detached before owner teardown.
- `AntApp` creates real Message, Modal, and Notification instances through `showMessage()`, `showModal()`, and `showNotification()`. `lastMessage()`, `lastModal()`, and `lastNotification()` expose the active object; `*Shown` and `feedbackFailed` signals make success and failure observable. Hidden or zero-size hosts fail explicitly.
- `AntConfigProvider::apply()` atomically publishes theme mode, primary color, base font size, and base border radius. Generic `themeAboutToChange` / `themeChanged` signals cover token-only updates as well as mode changes.
- `AntFormItem` binds named field values, `AntForm` exposes `fieldChanged`, `values()`, and `finished`, and `AntFormProvider` forwards named form changes and completion snapshots while safely removing destroyed forms.
- The embedded QR generator has an explicit UTF-8 byte-mode V1-V10 contract, exact per-version/error-level capacity checks, and observable encoding failure. `TestAntQRGenerator` independently decodes generated matrices and round-trips every maximum-capacity V1-V10 / L-M-Q-H case plus UTF-8 content.
- Current-format Dock perspectives enforce state-size, nesting-depth, node, identifier, dock-ID, floating-snapshot, and structural invariants before insertion or restore. Invalid replacements are rejected atomically. Legacy-signature snapshots may be imported and stored for identification or migration, but this release does not restore them: `restorePerspective()` returns `false`, emits `perspectiveRestoreFailed(..., "unsupported-legacy-format")`, and leaves the runtime layout unchanged.
- P1/P2 remediation adds overflow-safe Slider/Progress/Pagination arithmetic, immutable bounded image snapshots and an Upload LRU, project-scoped CMake integration and minimum Qt enforcement, System32-only DLL loading and a host-configurable URL policy, pinned/read-only CI, sanitizer and fixed-seed property coverage, an explicit source inventory, a private Dock restorer, and a bounded cross-thread AntLog command queue.

## Recent Ant Design Parity Updates

The 2026-04-30 interaction and motion pass tightened several user-visible details:

- Popup feedback: `AntPopover`, `AntMessage`, and `AntNotification` now have more stable hover/close behavior, stronger elevation, and placement-aware enter/exit motion. `AntMessage` and `AntNotification` also scope their placement to the supplied anchor window: hidden anchors suppress premature popups, visible `AntWindow` anchors are tracked across move / resize / show / hide / state changes, and multiple windows keep their feedback stacks isolated. Passive overlays avoid stealing covered-control clicks: Message forwards its click, while Tooltip, Slider value bubbles, and Watermark are mouse-transparent.
- Popup shells: shared popup elevation now uses a softer multi-layer feather outside the panel body, so `AntDropdown`, `AntMenu`, selector popups, `AntColorPicker`, `AntDatePicker`, `AntTimePicker`, and `AntModal` keep AntD-like shadows in light and dark themes.
- Motion: `AntCarousel`, `AntTabs`, `AntSkeleton`, `AntSpin`, `AntInputNumber`, `AntSwitch`, and loading buttons now better match Ant Design timing, direction, and state feedback.
- Data interaction: `AntTransfer` now supports scrolling and header select-all correctly, while `AntTable` sorter clicks reorder rows instead of only changing the icon state.
- Input feedback: `AntPlainTextEdit` supports TextArea-style bottom-right resizing, and `AntSlider` shows a value bubble while dragging.

## Recent Desktop Window Updates

The 2026-05-07 `AntWindow` pass improved native desktop behavior and title-bar polish:

- Windows 11 Snap support for frameless windows: resize edges/corners, draggable title bar, maximize-button Snap Layout hover, edge snapping, and drag-to-restore.
- DWM-backed rounded corners, border/shadow integration, and a `cornerRadius` API for Windows builds while keeping platform-specific code behind Qt/Win32 guards.
- Windows 10 uses the legacy opaque, square-corner, no-caption frame path plus a transparent software shadow host. It deliberately avoids translucent rounded corners and rounded masks, preventing native title buttons from reappearing after maximize/restore and avoiding the composition failures seen with the older rounded path. Windows 11 keeps the rounded DWM/Snap path.
- Topmost toggles on visible Windows windows now use native `SetWindowPos` in place, avoiding the hide/show cycle that caused a visible flash.
- Title-bar pin and light/dark theme buttons use bundled official Ant Design icons, and every title-bar button can be shown or hidden through public APIs.
- The built-in theme button uses a captured-frame crossfade overlay so full-window light/dark switching feels continuous.

## Recent Qt API Compatibility Updates

The 2026-05-07 API pass improves use with Qt object trees and familiar Qt widget conventions:

- `AntInput`, `AntInputNumber`, `AntCheckBox`, `AntRadio`, `AntSlider`, `AntProgress`, and `AntStatusBar` expose more common Qt-style methods and signals; `AntInputNumber` defaults to integer display and enables QDoubleSpinBox-style decimal value/range/step behavior through `setDecimals()` or `setPrecision()`.
- `AntSelect` supports QComboBox-style item management, default first-item selection when an empty select receives data, plus option-style helpers such as `setOptionText`, `removeOption`, `optionData`, `findData`, `currentData`, `activated`, and highlighted signals.
- Qt layout behavior now follows native widget baselines: line-edit-like controls expand horizontally, combo-like selectors stay `Preferred/Fixed`, spin/date/time editors stay `Minimum/Fixed`, view widgets expand in both directions, and `AntTypography` mirrors `QLabel` height-for-width word wrapping.
- `AntTabs` clears default root layout margins on added content pages so tab panes do not double up with `AntCard` / `AntWidget` padding, while preserving explicitly customized margins; `AntTabs::useTabContentLayout()` can force zero margins when needed.
- `AntDatePicker` / `AntTimePicker` expose QDateEdit / QTimeEdit-style `date` / `time` aliases plus minimum / maximum range APIs.
- `AntList` / `AntListWidget` now cover common QListWidget-style flows: string item add/insert/find/sort, item text/icon/data/check state/flags, current row/item, selection mode, selected items, internal scrolling, `scrollToItem`, and item/current/selection signals. `AntTable` exposes `rows()`, `selectRow()`, `currentRowIndex()`, and row tooltips; `AntTree` exposes matching tree helper APIs.
- `AntMenu` now mirrors QWidget `QAction` additions, changes, removals, and trigger flow; `AntToolButton` / `AntToolBar` keep their inherited QAction behavior covered by tests.
- `AntTypography` defaults to vertical center alignment and exposes alignment, word-wrap, clear, and `setPixelSize()` controls; `setEnabled()` and `setDisabled()` stay synchronized with its disabled visual and interaction state.
- `AntDesign::configureHighDpi()` plus `AntDesign::initialize(&app)` provide the recommended startup path: Qt5 enables logical High DPI scaling and High DPI pixmaps before `QApplication`, then the library registers resources, bundled fonts, and the theme singleton after the app exists. `initialize()` also calls `configureHighDpi()` automatically when it is invoked before `QApplication`, but it still needs to be called again with the created app for fonts and theme setup.
- `AntRibbon` adds a lightweight Ribbon surface with pages, groups, balanced large/small actions, embedded Ant/Qt widgets, animated tab/collapse transitions, collapsed popup mode, and `AntWindow::setRibbon()` integration.

## Installation & Integration

### Requirements

- Qt `6.5+` or Qt `5.15.2`
- CMake `3.16+`
- C++17

Source configuration and the installed CMake package both enforce the Qt minimum for the detected major version. Manual `cmake -S/-B` workflows support CMake 3.16+, while the checked-in `CMakePresets.json` uses preset schema v3 and requires CMake 3.21+.

### Option 1: Add as a CMake subdirectory

```bash
git submodule add https://github.com/sorrowfeng/qt-ant-design.git third_party/qt-ant-design
git submodule update --init --recursive
```

```cmake
cmake_minimum_required(VERSION 3.16)
project(my-qt-app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets)

add_subdirectory(third_party/qt-ant-design)

add_executable(my-qt-app main.cpp)
target_link_libraries(my-qt-app PRIVATE Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Widgets qt-ant-design)
```

When added as a subproject, the library is the only target enabled by default. Opt in with the project-scoped options `QT_ANT_DESIGN_BUILD_EXAMPLES`, `QT_ANT_DESIGN_BUILD_TESTS`, and `QT_ANT_DESIGN_BUILD_WIDGET_SMOKE_TESTS`; these options avoid changing a parent project's generic build settings. If the host enables child tests and expects them to appear in `ctest` from the host build root, the host must call `enable_testing()` before `add_subdirectory()`; otherwise test targets can still build, but top-level CTest discovery is not guaranteed. `BUILD_SHARED_LIBS` remains the standard switch for static versus shared libraries.

### Option 2: Install and use the CMake package

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/path/to/install
cmake --build build --config Release
cmake --install build --config Release
```

Then point your consumer project at the install prefix:

```cmake
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Svg)
find_package(qt-ant-design CONFIG REQUIRED)

add_executable(my-qt-app main.cpp)
target_link_libraries(my-qt-app PRIVATE
    qt-ant-design::qt-ant-design
)
```

Configure the consumer with `-DCMAKE_PREFIX_PATH=/path/to/install` if the prefix is not already on CMake's package search path.

On Windows you can also run the example app from the install directory directly:

```powershell
.\install\bin\qt-ant-design-example.exe
```

## Quick Start

```bash
git clone https://github.com/sorrowfeng/qt-ant-design.git
cd qt-ant-design
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt
cmake --build .
```

Use `-DBUILD_SHARED_LIBS=ON` to build `qt-ant-design` as a shared library; omit it or set it to `OFF` for the default static build.

On Windows / multi-config generators, the recommended workflow is:

```powershell
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=D:/Project/GitProject/qt-ant-design/install
cmake --build build --config Debug
cmake --install build --config Debug
.\install\bin\qt-ant-design-example.exe
```

### Your first `AntButton`

Call `AntDesign::configureHighDpi()` before creating `QApplication`, then call `AntDesign::initialize(&app)` once before creating Ant widgets. This keeps Qt5 and Qt6 layouts in Qt logical pixels on Windows at 100%, 125%, 150%, and other scale factors. If `initialize()` is called before `QApplication`, it will configure High DPI automatically and return; call it again after app creation to finish resource, font, and theme initialization.

```cpp
#include <QApplication>
#include <QVBoxLayout>
#include <QWidget>

#include "core/AntDesign.h"
#include "widgets/AntButton.h"

int main(int argc, char* argv[])
{
    AntDesign::configureHighDpi();

    QApplication app(argc, argv);
    AntDesign::initialize(&app);

    QWidget window;
    auto* layout = new QVBoxLayout(&window);

    auto* button = new AntButton("Primary");
    button->setButtonType(Ant::ButtonType::Primary);
    layout->addWidget(button);

    window.resize(360, 200);
    window.show();

    return app.exec();
}
```

## Ported Components

Total public components implemented: `91`

The 114 `Ant*.h` files in `src/widgets` include 91 public component headers, 19 Qt-style aliases, the installed `AntWindowFrame` helper and three private headers (`AntSelectPopup.h`, `AntFeedbackOverlay_p.h` and `AntFeedbackBackdrop_p.h`).

Ant Design standard components are counted by the top-level directories under [`ant-design/ant-design`](https://github.com/ant-design/ant-design)'s `components/` directory, with `row / col` rolled into `grid`, `back-top` rolled into `float-button`, and `qrcode` treated as a compatibility alias for `qr-code` — yielding a baseline of `70` standard components.

### Qt-Style Aliases

Several components can also be included with Qt-style names when the Ant Design name is not a natural match: `AntLabel` → `AntTypography`, `AntLineEdit` → `AntInput`, `AntComboBox` → `AntSelect`, `AntSpinBox` / `AntDoubleSpinBox` → `AntInputNumber`, `AntPushButton` → `AntButton`, `AntProgressBar` → `AntProgress`, `AntCalendarWidget` → `AntCalendar`, `AntTabWidget` → `AntTabs`, `AntMainWindow` → `AntWindow`, plus list/table/tree view-style aliases.

For names that only differ by casing from Qt, the Qt casing is canonical: use `AntCheckBox` and `AntToolTip`.

| Category | Components | Rendering |
| --- | --- | --- |
| General | `AntButton` `AntFloatButton` `AntIcon` `AntTypography` | `QProxyStyle` |
| Navigation | `AntAnchor` `AntBreadcrumb` `AntDropdown` `AntMenu` `AntPagination` `AntSteps` `AntTabs` | Mixed (`QProxyStyle` / custom paint) |
| Data Entry | `AntAutoComplete` `AntCascader` `AntCheckBox` `AntColorPicker` `AntDatePicker` `AntDescriptions` `AntForm` `AntInput` `AntInputNumber` `AntMentions` `AntRadio` `AntRate` `AntSegmented` `AntSelect` `AntSlider` `AntSwitch` `AntTimePicker` `AntTransfer` `AntTreeSelect` `AntUpload` | Mixed (`QProxyStyle` / custom paint) |
| Feedback | `AntAlert` `AntDrawer` `AntMessage` `AntModal` `AntNotification` `AntPopconfirm` `AntPopover` `AntProgress` `AntResult` `AntSkeleton` `AntSpin` `AntToolTip` `AntTour` `AntWatermark` | Mixed (`QProxyStyle` / custom paint) |
| Data Display | `AntAvatar` `AntBadge` `AntCalendar` `AntCard` `AntCarousel` `AntCollapse` `AntEmpty` `AntImage` `AntList` `AntListy` `AntQRCode` `AntStatistic` `AntTable` `AntTag` `AntTimeline` `AntTree` | Mixed (`QProxyStyle` / custom paint) |
| Layout & Misc | `AntAffix` `AntApp` `AntBorderBeam` `AntConfigProvider` `AntDivider` `AntFlex` `AntGrid` `AntLayout` `AntMasonry` `AntSpace` `AntSplitter` `AntWidget` `AntWindow` | Mixed (`QProxyStyle` / custom paint / QObject helper) |
| Qt / Desktop Extensions | `AntDialog` `AntInputDialog` `AntDockManager` `AntDockWidget` `AntFileDialog` `AntLog` `AntMenuBar` `AntNav` `AntNavItem` `AntPlainTextEdit` `AntRibbon` `AntScrollArea` `AntScrollBar` `AntStackedWidget` `AntStatusBar` `AntToolBar` `AntToolButton` | Mixed (`QProxyStyle` / custom paint) |

### Component Screenshots

Light and dark thumbnails are generated from the example pages; interactive controls capture a representative open/active state where useful.

| Category | Component | Light | Dark |
| --- | --- | --- | --- |
| General | `AntButton` | <img src="resources/images/components/ant-button-light.png" width="360"> | <img src="resources/images/components/ant-button-dark.png" width="360"> |
| General | `AntIcon` | <img src="resources/images/components/ant-icon-light.png" width="360"> | <img src="resources/images/components/ant-icon-dark.png" width="360"> |
| General | `AntTypography` | <img src="resources/images/components/ant-typography-light.png" width="360"> | <img src="resources/images/components/ant-typography-dark.png" width="360"> |
| Layout | `AntDivider` | <img src="resources/images/components/ant-divider-light.png" width="360"> | <img src="resources/images/components/ant-divider-dark.png" width="360"> |
| Layout | `AntFlex` | <img src="resources/images/components/ant-flex-light.png" width="360"> | <img src="resources/images/components/ant-flex-dark.png" width="360"> |
| Layout | `AntGrid` | <img src="resources/images/components/ant-grid-light.png" width="360"> | <img src="resources/images/components/ant-grid-dark.png" width="360"> |
| Layout | `AntLayout` | <img src="resources/images/components/ant-layout-light.png" width="360"> | <img src="resources/images/components/ant-layout-dark.png" width="360"> |
| Layout | `AntSpace` | <img src="resources/images/components/ant-space-light.png" width="360"> | <img src="resources/images/components/ant-space-dark.png" width="360"> |
| Layout | `AntSplitter` | <img src="resources/images/components/ant-splitter-light.png" width="360"> | <img src="resources/images/components/ant-splitter-dark.png" width="360"> |
| Navigation | `AntAffix` | <img src="resources/images/components/ant-affix-light.png" width="360"> | <img src="resources/images/components/ant-affix-dark.png" width="360"> |
| Navigation | `AntAnchor` | <img src="resources/images/components/ant-anchor-light.png" width="360"> | <img src="resources/images/components/ant-anchor-dark.png" width="360"> |
| Navigation | `AntBreadcrumb` | <img src="resources/images/components/ant-breadcrumb-light.png" width="360"> | <img src="resources/images/components/ant-breadcrumb-dark.png" width="360"> |
| Navigation | `AntDropdown` | <img src="resources/images/components/ant-dropdown-light.png" width="360"> | <img src="resources/images/components/ant-dropdown-dark.png" width="360"> |
| Navigation | `AntMenu` | <img src="resources/images/components/ant-menu-light.png" width="360"> | <img src="resources/images/components/ant-menu-dark.png" width="360"> |
| Navigation | `AntPagination` | <img src="resources/images/components/ant-pagination-light.png" width="360"> | <img src="resources/images/components/ant-pagination-dark.png" width="360"> |
| Navigation | `AntSteps` | <img src="resources/images/components/ant-steps-light.png" width="360"> | <img src="resources/images/components/ant-steps-dark.png" width="360"> |
| Data Entry | `AntAutoComplete` | <img src="resources/images/components/ant-auto-complete-light.png" width="360"> | <img src="resources/images/components/ant-auto-complete-dark.png" width="360"> |
| Data Entry | `AntCascader` | <img src="resources/images/components/ant-cascader-light.png" width="360"> | <img src="resources/images/components/ant-cascader-dark.png" width="360"> |
| Data Entry | `AntCheckBox` | <img src="resources/images/components/ant-checkbox-light.png" width="360"> | <img src="resources/images/components/ant-checkbox-dark.png" width="360"> |
| Data Entry | `AntColorPicker` | <img src="resources/images/components/ant-color-picker-light.png" width="360"> | <img src="resources/images/components/ant-color-picker-dark.png" width="360"> |
| Data Entry | `AntDatePicker` | <img src="resources/images/components/ant-date-picker-light.png" width="360"> | <img src="resources/images/components/ant-date-picker-dark.png" width="360"> |
| Data Entry | `AntForm` | <img src="resources/images/components/ant-form-light.png" width="360"> | <img src="resources/images/components/ant-form-dark.png" width="360"> |
| Data Entry | `AntInput` | <img src="resources/images/components/ant-input-light.png" width="360"> | <img src="resources/images/components/ant-input-dark.png" width="360"> |
| Data Entry | `AntInputNumber` | <img src="resources/images/components/ant-input-number-light.png" width="360"> | <img src="resources/images/components/ant-input-number-dark.png" width="360"> |
| Data Entry | `AntMentions` | <img src="resources/images/components/ant-mentions-light.png" width="360"> | <img src="resources/images/components/ant-mentions-dark.png" width="360"> |
| Data Entry | `AntRadio` | <img src="resources/images/components/ant-radio-light.png" width="360"> | <img src="resources/images/components/ant-radio-dark.png" width="360"> |
| Data Entry | `AntRate` | <img src="resources/images/components/ant-rate-light.png" width="360"> | <img src="resources/images/components/ant-rate-dark.png" width="360"> |
| Data Entry | `AntSelect` | <img src="resources/images/components/ant-select-light.png" width="360"> | <img src="resources/images/components/ant-select-dark.png" width="360"> |
| Data Entry | `AntSlider` | <img src="resources/images/components/ant-slider-light.png" width="360"> | <img src="resources/images/components/ant-slider-dark.png" width="360"> |
| Data Entry | `AntSwitch` | <img src="resources/images/components/ant-switch-light.png" width="360"> | <img src="resources/images/components/ant-switch-dark.png" width="360"> |
| Data Entry | `AntTimePicker` | <img src="resources/images/components/ant-time-picker-light.png" width="360"> | <img src="resources/images/components/ant-time-picker-dark.png" width="360"> |
| Data Entry | `AntTransfer` | <img src="resources/images/components/ant-transfer-light.png" width="360"> | <img src="resources/images/components/ant-transfer-dark.png" width="360"> |
| Data Entry | `AntTreeSelect` | <img src="resources/images/components/ant-tree-select-light.png" width="360"> | <img src="resources/images/components/ant-tree-select-dark.png" width="360"> |
| Data Entry | `AntUpload` | <img src="resources/images/components/ant-upload-light.png" width="360"> | <img src="resources/images/components/ant-upload-dark.png" width="360"> |
| Data Display | `AntAvatar` | <img src="resources/images/components/ant-avatar-light.png" width="360"> | <img src="resources/images/components/ant-avatar-dark.png" width="360"> |
| Data Display | `AntBadge` | <img src="resources/images/components/ant-badge-light.png" width="360"> | <img src="resources/images/components/ant-badge-dark.png" width="360"> |
| Data Display | `AntCalendar` | <img src="resources/images/components/ant-calendar-light.png" width="360"> | <img src="resources/images/components/ant-calendar-dark.png" width="360"> |
| Data Display | `AntCard` | <img src="resources/images/components/ant-card-light.png" width="360"> | <img src="resources/images/components/ant-card-dark.png" width="360"> |
| Data Display | `AntCarousel` | <img src="resources/images/components/ant-carousel-light.png" width="360"> | <img src="resources/images/components/ant-carousel-dark.png" width="360"> |
| Data Display | `AntCollapse` | <img src="resources/images/components/ant-collapse-light.png" width="360"> | <img src="resources/images/components/ant-collapse-dark.png" width="360"> |
| Data Display | `AntDescriptions` | <img src="resources/images/components/ant-descriptions-light.png" width="360"> | <img src="resources/images/components/ant-descriptions-dark.png" width="360"> |
| Data Display | `AntEmpty` | <img src="resources/images/components/ant-empty-light.png" width="360"> | <img src="resources/images/components/ant-empty-dark.png" width="360"> |
| Data Display | `AntImage` | <img src="resources/images/components/ant-image-light.png" width="360"> | <img src="resources/images/components/ant-image-dark.png" width="360"> |
| Data Display | `AntList` | <img src="resources/images/components/ant-list-light.png" width="360"> | <img src="resources/images/components/ant-list-dark.png" width="360"> |
| Data Display | `AntListy` | <img src="resources/images/components/ant-listy-light.png" width="360"> | <img src="resources/images/components/ant-listy-dark.png" width="360"> |
| Data Display | `AntPopover` | <img src="resources/images/components/ant-popover-light.png" width="360"> | <img src="resources/images/components/ant-popover-dark.png" width="360"> |
| Data Display | `AntQRCode` | <img src="resources/images/components/ant-qr-code-light.png" width="360"> | <img src="resources/images/components/ant-qr-code-dark.png" width="360"> |
| Data Display | `AntSegmented` | <img src="resources/images/components/ant-segmented-light.png" width="360"> | <img src="resources/images/components/ant-segmented-dark.png" width="360"> |
| Data Display | `AntStatistic` | <img src="resources/images/components/ant-statistic-light.png" width="360"> | <img src="resources/images/components/ant-statistic-dark.png" width="360"> |
| Data Display | `AntTable` | <img src="resources/images/components/ant-table-light.png" width="360"> | <img src="resources/images/components/ant-table-dark.png" width="360"> |
| Data Display | `AntTabs` | <img src="resources/images/components/ant-tabs-light.png" width="360"> | <img src="resources/images/components/ant-tabs-dark.png" width="360"> |
| Data Display | `AntTag` | <img src="resources/images/components/ant-tag-light.png" width="360"> | <img src="resources/images/components/ant-tag-dark.png" width="360"> |
| Data Display | `AntTimeline` | <img src="resources/images/components/ant-timeline-light.png" width="360"> | <img src="resources/images/components/ant-timeline-dark.png" width="360"> |
| Data Display | `AntToolTip` | <img src="resources/images/components/ant-tooltip-light.png" width="360"> | <img src="resources/images/components/ant-tooltip-dark.png" width="360"> |
| Data Display | `AntTree` | <img src="resources/images/components/ant-tree-light.png" width="360"> | <img src="resources/images/components/ant-tree-dark.png" width="360"> |
| Feedback | `AntAlert` | <img src="resources/images/components/ant-alert-light.png" width="360"> | <img src="resources/images/components/ant-alert-dark.png" width="360"> |
| Feedback | `AntDrawer` | <img src="resources/images/components/ant-drawer-light.png" width="360"> | <img src="resources/images/components/ant-drawer-dark.png" width="360"> |
| Feedback | `AntMessage` | <img src="resources/images/components/ant-message-light.png" width="360"> | <img src="resources/images/components/ant-message-dark.png" width="360"> |
| Feedback | `AntModal` | <img src="resources/images/components/ant-modal-light.png" width="360"> | <img src="resources/images/components/ant-modal-dark.png" width="360"> |
| Feedback | `AntNotification` | <img src="resources/images/components/ant-notification-light.png" width="360"> | <img src="resources/images/components/ant-notification-dark.png" width="360"> |
| Feedback | `AntPopconfirm` | <img src="resources/images/components/ant-popconfirm-light.png" width="360"> | <img src="resources/images/components/ant-popconfirm-dark.png" width="360"> |
| Feedback | `AntProgress` | <img src="resources/images/components/ant-progress-light.png" width="360"> | <img src="resources/images/components/ant-progress-dark.png" width="360"> |
| Feedback | `AntResult` | <img src="resources/images/components/ant-result-light.png" width="360"> | <img src="resources/images/components/ant-result-dark.png" width="360"> |
| Feedback | `AntSkeleton` | <img src="resources/images/components/ant-skeleton-light.png" width="360"> | <img src="resources/images/components/ant-skeleton-dark.png" width="360"> |
| Feedback | `AntSpin` | <img src="resources/images/components/ant-spin-light.png" width="360"> | <img src="resources/images/components/ant-spin-dark.png" width="360"> |
| Feedback | `AntTour` | <img src="resources/images/components/ant-tour-light.png" width="360"> | <img src="resources/images/components/ant-tour-dark.png" width="360"> |
| Feedback | `AntWatermark` | <img src="resources/images/components/ant-watermark-light.png" width="360"> | <img src="resources/images/components/ant-watermark-dark.png" width="360"> |
| Other | `AntApp` | <img src="resources/images/components/ant-app-light.png" width="360"> | <img src="resources/images/components/ant-app-dark.png" width="360"> |
| Other | `AntConfigProvider` | <img src="resources/images/components/ant-config-provider-light.png" width="360"> | <img src="resources/images/components/ant-config-provider-dark.png" width="360"> |
| Other | `AntFloatButton` | <img src="resources/images/components/ant-float-button-light.png" width="360"> | <img src="resources/images/components/ant-float-button-dark.png" width="360"> |
| Qt Extensions | `AntDialog` | <img src="resources/images/components/ant-dialog-light.png" width="360"> | <img src="resources/images/components/ant-dialog-dark.png" width="360"> |
| Qt Extensions | `AntInputDialog` | <img src="resources/images/components/ant-input-dialog-light.png" width="360"> | <img src="resources/images/components/ant-input-dialog-dark.png" width="360"> |
| Qt Extensions | `AntWindow` | <img src="resources/images/components/ant-window-light.png" width="360"> | <img src="resources/images/components/ant-window-dark.png" width="360"> |
| Qt Extensions | `AntWidget` | <img src="resources/images/components/ant-widget-light.png" width="360"> | <img src="resources/images/components/ant-widget-dark.png" width="360"> |
| Qt Extensions | `AntScrollArea` | <img src="resources/images/components/ant-scroll-area-light.png" width="360"> | <img src="resources/images/components/ant-scroll-area-dark.png" width="360"> |
| Qt Extensions | `AntScrollBar` | <img src="resources/images/components/ant-scroll-bar-light.png" width="360"> | <img src="resources/images/components/ant-scroll-bar-dark.png" width="360"> |
| Qt Extensions | `AntStackedWidget` | <img src="resources/images/components/ant-stacked-widget-light.png" width="360"> | <img src="resources/images/components/ant-stacked-widget-dark.png" width="360"> |
| Qt Extensions | `AntStatusBar` | <img src="resources/images/components/ant-status-bar-light.png" width="360"> | <img src="resources/images/components/ant-status-bar-dark.png" width="360"> |
| Qt Extensions | `AntRibbon` | <img src="resources/images/components/ant-ribbon-light.png" width="360"> | <img src="resources/images/components/ant-ribbon-dark.png" width="360"> |
| Qt Extensions | `AntMenuBar` | <img src="resources/images/components/ant-menu-bar-light.png" width="360"> | <img src="resources/images/components/ant-menu-bar-dark.png" width="360"> |
| Qt Extensions | `AntToolBar` | <img src="resources/images/components/ant-tool-bar-light.png" width="360"> | <img src="resources/images/components/ant-tool-bar-dark.png" width="360"> |
| Qt Extensions | `AntToolButton` | <img src="resources/images/components/ant-tool-button-light.png" width="360"> | <img src="resources/images/components/ant-tool-button-dark.png" width="360"> |
| Qt Extensions | `AntDockWidget` | <img src="resources/images/components/ant-dock-widget-light.png" width="360"> | <img src="resources/images/components/ant-dock-widget-dark.png" width="360"> |
| Qt Extensions | `AntFileDialog` | <img src="resources/images/components/ant-file-dialog-light.png" width="360"> | <img src="resources/images/components/ant-file-dialog-dark.png" width="360"> |
| Qt Extensions | `AntPlainTextEdit` | <img src="resources/images/components/ant-plain-text-edit-light.png" width="360"> | <img src="resources/images/components/ant-plain-text-edit-dark.png" width="360"> |
| Qt Extensions | `AntLog` | <img src="resources/images/components/ant-log-light.png" width="360"> | <img src="resources/images/components/ant-log-dark.png" width="360"> |
| Qt Extensions | `AntNav` | <img src="resources/images/components/ant-nav-light.png" width="360"> | <img src="resources/images/components/ant-nav-dark.png" width="360"> |
| Qt Extensions | `AntNavItem` | <img src="resources/images/components/ant-nav-item-light.png" width="360"> | <img src="resources/images/components/ant-nav-item-dark.png" width="360"> |
| Layout & Misc | `AntBorderBeam` | <img src="resources/images/components/ant-border-beam-light.png" width="360"> | <img src="resources/images/components/ant-border-beam-dark.png" width="360"> |
| Qt Extensions | `AntMasonry` | <img src="resources/images/components/ant-masonry-light.png" width="360"> | <img src="resources/images/components/ant-masonry-dark.png" width="360"> |

### Component Highlights

- `AntButton`: five types, three sizes, three shapes, `loading / danger / ghost / block`
- `AntIcon`: `848` official SVG icons, string-name API, `Outlined / Filled / TwoTone`, rotation, spin, custom paths
- `AntInput`: sizes, states, `addonBefore / addonAfter / allowClear / password`
- `AntInputNumber`: sizes, states, variants, prefix/suffix, QDoubleSpinBox-style decimals/precision, fine-grained step, optional control buttons
- `AntDescriptions`: title, extra, columns, bordered, vertical, custom value widgets
- `AntForm`: `AntForm / AntFormItem`, horizontal / vertical / inline layouts, label alignment, required marker, help and validation hints, named field binding, value snapshots, completion, and `AntFormProvider` change/completion forwarding
- `AntEmpty`: default illustration, `simple` mode, description text, custom illustration size and extra action
- `AntDropdown`: `hover / click / contextMenu` triggers, placement, arrow, auto flip
- `AntSteps`: horizontal / vertical layout, current step, error state, click to switch, title / description / subtitle
- `AntSelect`: sizes, states, variants, `allowClear / loading / popup`, option text/data management
- `AntAlert`: `success / info / warning / error`, icon, description, closable, banner, custom action
- `AntModal`: mask, title, body, custom content, custom footer, confirm / cancel, centered or top-offset layout, and a soft outer shadow that fades before the dialog edge
- `AntResult`: status icons (success / error / warning / info), transparent icon background in dark mode, title, description, custom extra actions area
- `AntListy`: high-performance list ported from Ant Design 6.6 (Qt Model/View virtualization, group headers with sticky chip, drag sorting, infinite loading, `scrollToKey` / `scrollToRow`)
- `AntBorderBeam`: animated border-beam decoration from Ant Design 6.4 (multi-beam, custom color/length/width/radius, hover-to-run), wrapping any content widget
- `AntList`: `header / footer / bordered / split / size`; `AntListItem` supports `Meta` (avatar, title, description), `AntIcon` / image media, action areas, internal scrolling, and QListWidget-style text/data/selection helpers through the `AntListWidget` alias
- `AntStatistic`: numeric display, thousands separators, prefix / suffix, precision control
- `AntPopover`: title, body, action, click / hover triggers, placement, arrow
- `AntPopconfirm`: confirm title, description, confirm / cancel buttons, disabled state, placement, and a one-piece popup arrow surface
- `AntSkeleton`: moving `active` shimmer, avatar placeholder, title / paragraph configuration, rounded style, and `loading` toggle to swap in real content
- `AntToolTip`: common `placement`, arrow, color, delayed display, auto flip, and mouse-transparent passive display
- `AntSlider`: horizontal / vertical, `reverse / dots / included`, range, marks, drag value bubble above the active handle with a one-piece arrow surface that does not block pointer input
- `AntRibbon`: pages and groups for large/small actions, embedded Ant/Qt widgets, animated tab/collapse transitions, collapsed popup mode, and `AntWindow` top-area integration
- `AntSwitch`: `checked / loading / small / text`, click wave feedback
- `AntSpin`: `small / middle / large / percent / delay`, smoother high-frequency animation
- `AntDatePicker` / `AntTimePicker`: hand-painted popup pickers
- `AntMessage` / `AntNotification`: global feedback components with elevated surfaces, enter / exit motion, anchor-scoped `AntWindow` following, multi-window stack isolation, Message click-through to covered controls, and Notification progress bars for both auto-close countdowns and manually controlled download/task progress
- `AntCard` / `AntTag` / `AntBadge` / `AntAvatar`: common display components
- `AntMenu` / `AntTabs` / `AntBreadcrumb` / `AntPagination`: navigation components; `AntPagination` includes editable quick-jumper paging, and `AntTabs` includes tab-pane layout margin normalization helpers
- `AntTable`: data table with column sorting, row selection (checkbox / radio), programmatic row selection, row tooltips, pagination, loading state
- `AntTree`: tree control with expand / collapse, node selection, checkboxes, connector lines
- `AntUpload`: file upload supporting text list, picture list, and picture card modes; thumbnails use bounded metadata checks and a byte-budgeted LRU, local preview requests are emitted to the host, and external previews follow `AntUrlPolicy`
- `AntCascader`: cascading selector with multi-column popup, click / hover expansion
- `AntTreeSelect`: tree selector that renders a tree inside a dropdown
- `AntRate`: rating component with `count / value / allowHalf / allowClear / disabled / size`, hover scaling, selected-star scale pulse, left / right keyboard control
- `AntWidget`: base QWidget subclass that handles theme switching automatically
- `AntTypography`: theme-aware text component, Title (H1-H5) / Text / Paragraph, with type / decoration / copy / ellipsis / alignment / pixel-size support; external links default to `http`/`https`, with an application-configurable scheme allowlist or approval callback through `AntUrlPolicy`
- `AntWindow`: frameless window with custom title bar, pin / theme / minimize / maximize / close buttons, Windows 11 Snap support, an opaque square-corner Windows 10 legacy frame with a software shadow host, Windows DWM integration, and a smooth theme transition overlay
- `AntDrawer`: sliding panel with Left / Right / Top / Bottom placement, animation, and mask
- `AntStatusBar`: status bar with left / right items, separators, message area, size grip, and theme-aware semantic emphasis for the bar, individual items, or messages
- `AntScrollBar`: custom 8 px slim scrollbar with auto-hide and no arrow buttons
- `AntSegmented`: segmented control with value and index selection APIs, evenly distributed options, animated indicator, icon / disabled / tooltip support, and reliable full-track click hit testing
- `AntFloatButton`: floating action button — circle / square, Primary / Default, expandable Group, BackTop, Badge, click feedback, and unclipped elevation shadow
- `AntWatermark`: mouse-transparent watermark overlay with rotated tiled text, multi-line content, and customizable font / color / spacing / offset / angle
- `AntQRCode`: QR code display with an embedded UTF-8 byte-mode V1-V10 + Reed-Solomon generator (no external dependency), exact capacity validation, `encodingValid` / `encodingError` / `encodingFailed` failure reporting, default repository URL payload, editable regenerate example, status overlays (expired / loading / scanned), icon, and no-border mode
- `AntAffix`: pin helper — a QObject utility that watches the scroll container and auto-pins / un-pins while preserving layout
- `AntAutoComplete`: autocomplete input with popup suggestions and keyboard navigation
- `AntCalendar`: calendar panel with Day / Month / Year mode switching and date selection
- `AntCarousel`: carousel with autoplay, dot indicators, arrow buttons, previous / next slots, slide-click signals, animated slide transitions, and click-to-page
- `AntCollapse`: collapse panel / accordion with InOutCubic expand animation and accordion exclusivity
- `AntColorPicker`: inline color trigger with optional text, plus popup HS field + value slider + RGB / HSV inputs, preset and custom colors
- `AntImage`: image display with placeholder fallback, bounded `QImageReader` metadata/decode checks, explicit load state/errors, and a separate preview window with zoom, pan, rotation and image navigation
- `AntTransfer`: transfer component with two scrollable lists, header select-all, and batch movement
- `AntTour`: masked step-by-step guide with target highlighting, direct step launch, and Prev / Next / Finish
- `AntMentions`: `@` mentions input that pops suggestions on `@`
- `AntGrid` (Row/Col): 24-column grid with span / offset / gutter
- `AntFlex`: flex layout container with gap / wrap / vertical
- `AntMasonry`: masonry layout (shortest-column-first)
- `AntSplitter`: draggable 2px divider with a 6px hit area and optional keyboard-accessible collapse controls
- `AntAnchor`: scroll anchor navigation with active link highlighting
- `AntApp`: application feedback context with real `showMessage` / `showModal` / `showNotification` entry points, `last*` handles, shown signals, and explicit failure for an unavailable host
- `AntConfigProvider`: stages theme mode / primary color / font size / border radius and publishes the four token families atomically through `apply()`
- `AntToolButton`: QToolButton + QProxyStyle with dropdown arrow animation
- `AntMenuBar`: themed QMenuBar
- `AntToolBar`: themed QToolBar with floating shadow
- `AntDockWidget` / `AntDockManager`: themed dock panels with custom title bars, a custom splitter/tab dock tree, center tab placement, serialized splitter/tab/floating layout perspectives, current-format parser budgets and atomic rejection of invalid replacement snapshots, draggable tab reordering, tab/title context menus, programmatic floating and dock feature APIs, toggleable center / edge drop guide squares (`setDropGuideEnabled()`), deterministic guided drop placement that does not rely on Qt's native dock layout, threshold-activated translucent drag previews, manager-owned floating dock windows with AntWindow-style Windows native frame / DWM rounded corners and shadow handling, double-click maximize / restore, and drag-back-to-layout support. Legacy-signature snapshots can be imported and stored for identification or migration, but restoring them explicitly fails without changing the current layout.
- `AntDialog`: frameless QDialog replacement with an Ant token title bar, theme-aware child palettes, Ant scroll bars, close-button hover state, and a `contentWidget()` host for reusable dialog bodies
- `AntInputDialog`: QInputDialog replacement built on `AntDialog`, covering text, integer, double, and item selection modes with Ant inputs, configurable buttons/options, and changed/selected signals
- `AntScrollArea`: QScrollArea + AntScrollBar + touch gesture scrolling + optional mouse-drag scrolling that does not steal scrollbar drags
- `AntStackedWidget`: QStackedWidget-compatible page stack with Ant token background, border painting, and Outlined / Filled / Borderless variants
- `AntFileDialog`: fully custom Ant Design file dialog built on `AntDialog`, common places, a collapsed directory tree, file-list `QFileSystemModel` / `QTreeView` surfaces, Ant inputs/select/buttons, token-painted panels, and a scoped `QProxyStyle` for file views
- `AntPlainTextEdit`: multi-line text editor with 3 variants, TextArea-style resize grip, and a context menu
- `AntLog`: 5-level colored log output (Debug / Info / Success / Warning / Error) with timestamps

## Usage Examples

### AntButton

```cpp
#include "widgets/AntButton.h"

auto* primary = new AntButton("Save");
primary->setButtonType(Ant::ButtonType::Primary);
primary->setButtonSize(Ant::ButtonSize::Middle);

auto* danger = new AntButton("Delete");
danger->setDanger(true);
```

### AntInput

```cpp
#include "widgets/AntInput.h"

auto* input = new AntInput();
input->setPlaceholderText("Please enter a name");
input->setAllowClear(true);
input->setInputSize(Ant::InputSize::Large);
```

### AntCard

```cpp
#include "widgets/AntCard.h"
#include "widgets/AntTypography.h"

auto* card = new AntCard("User Profile");
card->setExtra("More");
card->setHoverable(true);
card->bodyLayout()->addWidget(new AntTypography("Card content"));
```

### Theme switching

```cpp
#include "core/AntTheme.h"

AntTheme::instance()->setThemeMode(Ant::ThemeMode::Dark);
```

For `QProxyStyle`-based components, `AntStyleBase::connectThemeUpdate<T>()` now refreshes only widgets owned by the style instance or its local parent subtree, falling back to a global widget scan only when no local target can be resolved. The style path listens to generic `themeAboutToChange` / `themeChanged` signals, so both mode changes and token-only `AntConfigProvider::apply()` calls cache old size hints and then run `polish / onThemeUpdate / update`; `updateGeometry()` is issued only when themed metrics actually changed. `AntWindow`'s built-in theme button wraps the repaint in a captured-frame crossfade overlay so full-window light/dark switches stay visually continuous.

## Development Guide & Contributing

The project uses `AGENTS.md` as the AI collaboration spec and project sync document, tracking:

- Ported component list
- Visual audit checklist
- Current architectural conventions
- Example coverage
- Build and install instructions

The per-component visual audit tracker lives in `docs/visual-audit.md`.

When adding a new component, the recommended flow is:

1. Read the API and styles in [`ant-design/ant-design`](https://github.com/ant-design/ant-design) under `components/<component>/`
2. Add `src/widgets/Ant<Name>.h/.cpp`
3. If style decoupling is needed, add `src/styles/Ant<Name>Style.h/.cpp`
4. Add a demo page in `examples/ExampleWindow.cpp`
5. Update `AGENTS.md` and `README.md`

Issues and PRs are welcome.

## Star History

<a href="https://www.star-history.com/?repos=sorrowfeng%2Fqt-ant-design&type=date&legend=top-left">
 <picture>
   <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/chart?repos=sorrowfeng/qt-ant-design&type=date&theme=dark&legend=top-left" />
   <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/chart?repos=sorrowfeng/qt-ant-design&type=date&legend=top-left" />
   <img alt="Star History Chart" src="https://api.star-history.com/chart?repos=sorrowfeng/qt-ant-design&type=date&legend=top-left" />
 </picture>
</a>

## Acknowledgements

- Thanks to Ant Design for the design system, component specs, and token foundation: [ant-design/ant-design](https://github.com/ant-design/ant-design)
- Thanks to ElaWidgetTools for Qt widget references: [Liniyous/ElaWidgetTools](https://github.com/Liniyous/ElaWidgetTools)
- Development note: 90%+ of this project was developed with Codex GPT-5.5; the rest was completed with Claude Code and Mimo v2.5 Pro.

## License

MIT License
