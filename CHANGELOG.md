# Changelog

All notable changes to `qt-ant-design` are documented here.

The project follows [Semantic Versioning](https://semver.org/): `MAJOR.MINOR.PATCH`.

## Unreleased

## [0.3.0] - 2026-12-21

This release completes the Ant Design 6.7.4 grouped visual review across 72 items and adds an interactive homepage preview and a searchable icon gallery to the website. Component defaults, layout metrics and popup rendering were aligned more closely with the reference implementation.

### Upgrading from 0.2.0

- **Rebuild applications against the updated headers and library.** `AntThemeTokens` gained semantic border and background colors, `AntAvatar` now stores a background brush, and several widget layouts and size hints changed. The shared library is not binary-compatible with 0.2.0.
- `AntTable` now defaults to Large without an outer border. Use `setSize(Ant::Size::Middle)` and `setBordered(true)` to restore the previous appearance.
- Several optional visuals are now off by default: Tree checkboxes and icons (`setCheckable(true)`, `setShowIcon(true)`), Carousel autoplay and arrows (`setAutoPlay(true)`, `setShowArrows(true)`), and Skeleton shimmer (`setActive(true)`).
- `AntForm` uses a 24 px item margin in horizontal and vertical layouts and 16 px inline; Flex and Masonry have no default gap; Splitter's 2 px handle overlays the seam instead of consuming layout width. Progress circle and dashboard stroke widths now follow the diameter unless set explicitly.
- `AntQRCode` raises the error-correction level within the same version by default and uses improved mask scoring. Call `setBoostLevel(false)` to keep the requested level; encoded matrices can change even for unchanged input.
- `AntCalendar` uses compact year/month selects in its header and centers selected dates inside their cells. `AntSplitter` renders through `QProxyStyle` and defaults to a 2 px line with a 6 px hit target.

### Added

- `qt-ant-design-website`, a standalone Qt Widgets recreation of the Ant Design Components and Dashboard homepage previews, with offline demo data, theme switching, CSV download and `TestAntWebsite` coverage.
- `AntInputOTP`, a segmented one-time-password input in `AntInput.h` with paste, replacement, navigation and theming support.
- `AntSplitter` optional single- or double-sided collapse buttons with mouse and keyboard interaction; split line, trigger and grip sizes follow component tokens.
- `AntTable` visible-cell widget factories (`cellWidgetFactory`, `cellWidget`), explicit row height, vertical scrollbar policy and stretch columns.
- New APIs across components: named SVG button icons and Space.Compact seams (`AntButton`), avatar gradient brushes and text colors (`AntAvatar`), elevated cards and body padding (`AntCard`), strong segmented controls, select prefix icons and responsive tag counts, spin indicator icon names, breadcrumb icons and menus, embedded Popconfirm, QRCode `boostLevel`, Statistic custom formatters, and wrapped or compact `AntSpace` rows.
- Four grouped visual-review documents with light/dark comparison evidence for 72 reviewed items.

### Changed and fixed

- Rebuilt popup rendering around a shared shadow surface with clipped-edge fading so dropdowns, pickers, popovers, feedback panels and embedded dialogs keep consistent shadows and remain clickable through their transparent gutters.
- Aligned layout metrics and default sizes: Button layout matches its painted bounds on macOS; Calendar header/cells, Timeline heights, Form spacing, Table rows, Upload picture cards, Transfer header actions, Result/Skeleton/Spin geometry and many themed colors were corrected against Ant Design 6.7.4.
- Improved interaction behavior for AutoComplete focus, Select overflow fitting, Dropdown keyboard navigation, Calendar date and range selection, Collapse keyboard toggling, Pagination breakpoints, Tour positioning and following, Breadcrumb keyboard menus and Transfer keyboard selection.
- Reworked QR mask evaluation to include the quiet zone and finder-like ratio matching; the generator and widget now agree with the reference matrices for the tested capacity cases.
- Reworked theme tokens for dark semantic borders and backgrounds, primary hover backgrounds and popup shadow opacity; fixed icon alpha handling for monochrome and two-tone SVG rendering and SVG cache reuse.
- Updated README, AGENTS, project status and audit documents. Local verification: Qt 6.11.2 Debug 163/163 (including 107 widget smoke entries), Qt 5.15.2 Debug 56/56, Qt 6 ASan+UBSan targeted 19/19, and `TestAntWebsite` passed under Cocoa and 1.25x/2x offscreen on both Qt versions.

## [0.2.0] - 2026-12-18

This release brings Ant Design 6.7.4 interaction and visual updates to Qt Widgets. It adds two components, expands keyboard navigation and improves large tables, searchable selectors and feedback overlays.

### Upgrading from 0.1.3

- **Reconfigure CMake and rebuild your application with the new headers and library.** The layouts of `AntThemeTokens`, `AntTableRow` and several widgets changed. The shared library is not binary-compatible with 0.1.3.
- `AntTheme::applyConfiguration()` now takes a fifth, defaulted density parameter. Update any stored function pointers. For `AntRibbonGroup::addAction()`, use `QIcon{}` instead of `{}` to disambiguate the new icon-name overload.
- Button and ToolButton heights are now 24, 32 and 40 logical pixels at default density. Remove any allowance for the previous 8 px of internal focus padding. Use `setAutoInsertSpace(false)` to disable automatic spacing in two-character Chinese button labels.
- TimePicker previews changes until confirmation. Escape discards the preview. Select tags wrap, so fixed-height layouts may need more room.
- Table row indexes follow the filtered and sorted view. Use `sourceRowCount()` for the unfiltered count and `setRowKey()` for stable cross-page selection.
- Dashboard progress now defaults to a 75° gap. Use `setGapDegree(90)` to restore the previous appearance.
- Cascader now allows clearing by default. ToolTip opens and closes after 100 ms by default. Use `setAllowClear(false)` and `setOpenDelay(120)` to restore the previous clearing and opening behavior.

### Added

- `AntBorderBeam` draws animated borders. `AntListy` provides virtual scrolling, sticky group headers, drag sorting, incremental loading and group positioning.
- Theme configuration supports compact density, component token overrides and right-to-left layout. Built-in labels can switch between English and Simplified Chinese.
- The icon library now includes 848 SVGs, with 17 new filled icons from `@ant-design/icons-svg@4.5.0`. Typography supports inline editing. Steps adds dot and navigation styles.
- Table supports column filters, fixed left columns, horizontal scrolling and single-line detail rows. Table and Tree expose keyboard navigation and accessible cells or nodes. Tree also supports independent checking and half-checked keys.
- Editable Select and TreeSelect support inline search and input method composition. Select adds selection limits, popup width controls and a custom footer.
- Form adds validation rules and bound values for dynamic rows. Navigation widgets accept `setItems()`. Tabs support overflow scrolling and keyboard activation. Card extras can be clickable.
- Statistic supports count-up and countdown timers with millisecond timestamps. Carousel supports fading, vertical sliding and configurable indicator positions. Dashboard progress supports configurable gap placement.

### Changed and fixed

- Refined typography, icons, labels, form controls, pickers and sliders. Matched dark primary backgrounds and neutral fills to the reference theme and adopted the system font on macOS.
- Updated keyboard focus outlines, pressed states, wave motion and feedback transitions. Modal and Drawer support blurred Qt-rendered backgrounds.
- Image previews open in a separate window with zoom, pan, edge resistance, rotation and navigation. Ribbon actions can use built-in themed icons.
- Improved table sorting, visible-row painting, tree caching and Select row reuse. Fixed compact density loss on theme changes, stale popup references, conflicting form row limits and menu navigation triggering actions.
- Expanded physical-pixel visual checks across five scale factors and excluded internal popup headers from installed packages.

## [0.1.3] - 2026-08-29

### Added

- Deep behavioral test coverage for all public widgets: the historically smoke-level widgets (`AntToolBar`, `AntFileDialog`, `AntAutoComplete`, `AntBreadcrumb`, `AntMenuBar`, `AntMentions`, `AntConfigProvider`, `AntRibbon`) now assert signals, properties, and interaction flows in `TestAntDeepCoverage`, and all 104 widget smoke tests are guarded by a 30-second timeout.
- Qt meta-object value-type registration for public option structs, enabling `QVariant` / `QMetaType` interoperability.
- Status bar item update APIs with richer status bar states.
- Linux sanitizer CI matrix coverage with QTest diagnostics embedded in CTest logs.

### Changed

- Centralized dark-mode detection in `AntTheme::isDarkMode()` as the single entry point, replacing 38 inline `themeMode()` checks.
- Migrated 57 per-widget style event filters into the shared `AntStyleBase` paint-filter pattern, hoisting button-family shadow/focus helpers, input-family focus glow, and empty-illustration drawing into the shared base.
- Unified placement enums into the `Ant::Placement` superset and prefixed size setters into the canonical `setSize(Ant::Size)`.
- Converged CheckBox-family state-change signals, selection value API naming, and font setup into `AntStyleBase::withPixelSize`.
- `AntResult` now exposes its own `ResultStatus` enum instead of an ad-hoc status type.
- Style colors, radii, and spinner rendering are now derived from theme tokens; spinner timer and drawing are unified in `AntSpinner`.
- `AntInput::setError` is deprecated in favor of the registered variant property API.

### Fixed

- Corrected `Q_PROPERTY` NOTIFY bindings in Slider, Progress, and Typography.
- Synchronized the disabled state with `QWidget::setEnabled` in four widgets.
- Fixed the legacy window frame and enhanced status bar states.
- Stabilized the cascader geometry cache assertion and Qt5 destruction tracking under hosted CI, and improved GCC/Linux test build portability.

### Performance

- Cached official SVG icon rendering through `QPixmapCache` and stopped the `AntIcon` spin timer while the icon is hidden.

### Docs

- Archived stale project documentation, added porting guidelines and API gap audit references, and refreshed README project banners.

## [0.1.2] - 2026-06-03

### Fixed

- Fixed Windows example builds with Qt6 / Visual Studio / newer Windows SDKs by removing the manual `/MANIFESTINPUT` linker manifest merge path that could trigger `mt.exe : general error`.
- Embedded the example Windows compatibility and PerMonitorV2 DPI manifest as an `.rc` `RT_MANIFEST` resource instead, while disabling MSVC auto manifest generation for the example target.
- Added a build-system guard to prevent `/MANIFESTINPUT` from being reintroduced for the example application.

## [0.1.1] - 2026-06-02

### Added

- Added manually controlled `AntNotification` progress support for download/task scenarios through `ProgressMode::Manual`, `progress`, `setProgress()`, and `progress()` APIs.
- Added a `Download Progress` notification example that demonstrates updating progress and switching to a success notification when complete.
- Added project logo resources to the example application sidebar, runtime window icon, and Windows `.exe` icon.

### Changed

- `AntDesign::initialize()` now performs early High DPI pre-configuration when called before `QApplication`, simplifying Qt5 startup setup for consumers.
- Updated feedback and project-status documentation for Notification countdown/manual progress behavior.

### Fixed

- Fixed Qt5 input-number frame rendering in `AntInputNumber` / `AntInputDialog` integer and double modes.
- Fixed Showcase modal preview button clipping by sizing the footer from the actual `AntButton` height.

## [0.1.0] - 2026-06-02

### Added

- First public release of the Qt Widgets Ant Design component library.
- Qt 5.15.2 and Qt 6 build support through CMake auto-detection.
- 89 public Ant-style widgets, 19 Qt-style alias headers, and full example coverage.
- 831 bundled official Ant Design SVG icons with `AntIcon` string-name APIs.
- Installable CMake package config, exported targets, headers, examples, and Windows deployment support.
- Local and GitHub Pages component/API documentation.
- Version management through the root `VERSION` file, CMake `PROJECT_VERSION`, generated `QtAntDesignVersion.h`, git tags, and this changelog.

### Fixed

- Qt5 numeric editor frame rendering in `AntInputNumber`, including `AntInputDialog` integer and double input modes.
