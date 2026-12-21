# Qt 组件对照评审与验证结果

2026-12-18 · [qt-ant-design v0.2.0](https://github.com/sorrowfeng/qt-ant-design/releases/tag/v0.2.0) · 对比 v0.1.3

本轮对照 [Ant Design 6.7.4 发布版](https://github.com/ant-design/ant-design/releases/tag/6.7.4)、[组件总览](https://ant.design/components/overview/) 与 [组件导出清单](https://github.com/ant-design/ant-design/blob/6.7.4/components/index.ts)。核对了全部公开组件的名称映射，对数据录入、数据展示、导航、反馈和主题进行了专项检查。原有的 [6.6.2 评审](antd6-gap-review.md) 保留作历史记录。

## 组件数量如何计算

比对 npm 包中 `es/index.js` 的 76 个具名默认导出与 [Qt 公开组件清单](reliability-coverage.md)，忽略大小写和 `Ant` 前缀，可直接对应 71 项。其余 5 项中，`Row`、`Col` 由 `AntGrid.h` 提供，`BackTop` 由 `AntFloatButton::setBackTop` 提供，`theme`、`version` 是基础设施。Qt 另计 `AntIcon` 和 19 个桌面扩展，总数为 91。目录覆盖只说明有对应入口，无法证明每个属性、交互、无障碍和视觉状态都与官方一致。

## 界面和交互对照

[视觉审查记录](visual-audit.md#ant-design-674-checks-on-2026-12-18) 包含基础控件、数据录入、展示及反馈组件的明暗主题对照。Input 与 Select 各有四种外观和十种状态。160 组实测的高度、焦点状态和三个位置的 RGB 值与 Chrome 一致。字形、圆角边缘、阴影和动画过程需另行检查。示例程序的 Select 页新增了可交互的四种外观对照。

布局升级时，请检查给 AntButton、AntToolButton 手动预留的空间。默认密度下，三档按钮高度现在是 24、32、40 个逻辑像素，外侧焦点环不再计入布局。多选标签会随可用宽度换行，调用方设置了固定高度时应确认第二行有足够空间。

## 已完成与适用边界

| 官方参照 | Qt 侧变化 | 如何验证 |
| --- | --- | --- |
| [Select](https://ant.design/components/select/) | Multiple / Tags 支持 `maxCount`。0 表示不限，调低上限保留先选的项，达到上限仍可取消选择。可编辑模式在触发框内输入，按键只在匹配项间移动。弹层按屏幕空间限制行数并复用行控件。 | `TestAntSelect` 用一万项、三行窗口滚动至中间并选择。只创建三行。筛选仍需扫描选项文本。 |
| [Table](https://ant.design/components/table/) | `setRowKey("id")` 配合 `setSelectedRowKeys`，支持按独立字段跨本地分页选中。未指定时兼容首列。单选表头不再全选。分页最多绘制七个按钮，省略号可跳页。表体按可视行绘制，触控板支持像素滚动。 | 在 Table 页选中后排序、清空。分页示例有 100 条数据。调用方需提供唯一键，未加载的键会被忽略。 |
| [Tree](https://ant.design/components/tree/) | 批量勾选与点击采用相同父子联动规则。禁用或不可勾选节点阻断传递。新增 `setCheckStrictly` 和 `halfCheckedKeys`。按节点键集合一次遍历展开树，首次绘制复用扁平缓存。 | Tree 页切换独立勾选。测试覆盖父项、半选、禁用子树，以及调用方保留的数据副本。 |
| [Listy](https://ant.design/components/listy/) | 分组时按数据项索引定位，避免把分组标题算作数据。追加和加载状态改用增量模型通知。追加有效数据后可以再次触底加载。 | `TestAntDataDisplayB` 验证连续两页加载、分组定位与选中项保持。 |
| [Form.List](https://ant.design/components/form/) | 修复上下限冲突引起的死循环。新设置的值服从已生效的另一端限制，最大值 0 表示不限。工厂返回 `AntForm` 或命名的 `AntFormItem` 时，行值及编辑通知包含实际数据。普通 QWidget 保留空映射。 | Form 页动态联系人可增删、编辑。提交示例只提示成功，不回显密码。 |
| [Progress](https://ant.design/components/progress/) | Dashboard 支持 `gapDegree` 和 `gapPlacement`，默认缺口从 90° 调整为 75°，范围 0–295°。如需保留旧外观可显式设置 90°。 | `TestAntFeedback` 检查缺口像素位置、边界、RTL 和配置对 Circle 的隔离。 |
| [Carousel](https://ant.design/components/carousel/) | `dotPlacement` 与仪表盘共用 `Ant::EdgePlacement`。Start / End 随布局方向切换并启用纵向滑动。绘制和点击共用坐标。 | Carousel 页可切换四个方向，回归测试覆盖动画期间移除、销毁和重新托管页面。 |

### 其他修复

- 菜单方向键移动高亮，Enter 确认操作。标签页删除时清除过期的关闭按钮索引，活动项清空时通知调用者。
- 列表释放右键菜单、边框光束内容先销毁、反馈浮层更换锚点时不再使用过期对象。通知在悬停期间切换暂停选项时立即响应。
- 明暗主题切换保留 Compact 密度。中英文切换更新 Select 搜索和空态、Table 空态和分页摘要、Pagination 页大小和跳转文案。
- Linux sanitizer 任务运行完整的 `TestAntQtExtensions`，另以 2× 验证主题过渡截图，检查用例确实通过且未跳过。远端执行结果需以实际 CI 为准。

## 交互验收

### 输入与选择

- [TreeSelect](https://ant.design/components/tree-select/) 在触发框内搜索，保留匹配节点及其祖先。试着搜索叶节点，再输入无匹配的词，清空后检查展开和选择恢复。空态跟随语言设置。
- Select 支持输入法预编辑。用含“海口”和“上海”的数据输入“海”，默认定位到前缀匹配的“海口”，按 ↓ 到“上海”，Enter 确认，Esc 取消。多选时可从键盘移除标签。
- `setPopupMatchSelectWidth(false)` 按内容测宽，至少与触发框等宽。`setPopupWidth()` 可指定逻辑宽度。`setPopupFooterWidget()` 接管页脚控件的所有权，替换时延迟删除旧控件。保留选项视口和键盘导航，定制范围仅为页脚。
- Tab 进入 InputNumber 选中文本，鼠标移入时显示步进按钮。TimePicker 点击时间列先预览，确认后才提交并发出值变化信号，Esc 放弃。DatePicker、TimePicker 和 Cascader 根据屏幕剩余空间调整弹层位置。Slider 的键盘步进、焦点、轨道和拖动提示均纳入回归。

### 表格、树和导航

- Table 中 `setColumnFilter(key, values)` 按列的 `filters` 过滤，同一列取并集，不同列取交集。`clearFilters()` 全部清除。排序预先提取键，数值按大小稳定排序，空值置后。可在表头打开筛选，即使结果为空也能用 Alt+↓ 修改条件。
- `rowCount()`、`rowAt()`、`rows()` 和 `setData()` 使用筛选、排序后的视图顺序，`sourceRowCount()` 返回源数据量。筛选隐藏的已选行保留其键。建议在示例中先选行，再排序、翻页、筛选并清空，检查选择是否保持。
- `fixed = true` 将列固定在左侧，空间不足时允许随表格横滚。支持横向滚动条和 Shift + 滚轮。非空 `AntTableRow::expandedText` 可通过 `setRowExpanded()` 展示单行详情，过长省略。中尺寸行高为 47 个逻辑像素。
- Table 和 Tree 支持键盘定位、展开及选择。Tree 的 `setBlockNode()` 控制整行高亮，动态增删节点后更新半选。通过 `currentNodeKey()` 跟踪当前节点。`TestAntAccessibility` 覆盖表格单元格、树节点、角色、焦点、动作、重排与删除。
- Tabs 溢出时可滚动，方向键移动焦点，Space 或 Enter 激活。Card 的 extra 区域可点击。Anchor、Breadcrumb、Menu、Dropdown、Steps 支持 `setItems()` 批量替换，原有逐项添加接口保留。

### 动效和展示

- Typography、Icon、Tag、Badge、CheckBox、Radio 调整了字号、间距、图标与交互状态。键盘焦点环在边界外绘制，Wave 使用贝塞尔缓动并跟随宿主尺寸和生命周期。
- Modal 和 Drawer 对 Qt 可绘制的背景做高斯模糊，标准差为 4 个逻辑像素。50 ms 内合并刷新，后台最多两个工作线程，隐藏后取消任务。原生子窗口和独立 GPU 表面可能无法被 QWidget 捕获。Message、Notification 与 ToolTip 同步调整间距、阴影、悬停和进出场表现。
- [Statistic.Timer](https://ant.design/components/statistic/) 对应 `setTimer(TimerType::Countup, timestampMs)` 或 `setTimer(TimerType::Countdown, timestampMs)`，时间戳单位为毫秒，旧倒计时接口仍使用秒。Carousel 使用 `setFade(true)` 切换淡入淡出。Listy 的 `scrollToGroup(group, align, offset)` 可按组定位、对齐并设置偏移。这三项由 `TestAntDisplayExtras` 覆盖。
- 复核了 Upload 的拖放和数量限制、Typography 复制与省略、Steps 类型、Form 校验。公开结构及控件布局有变化，升级时请一并重新构建使用该库的程序。

## 万条数据基准

macOS arm64、Apple M5、Qt 6.11.2 Debug、offscreen 1×。每个组件在独立进程中测 9 次，共 36 次，取各列中位数。装载只计批量 setter，输入数据提前构造且保留副本。首绘和定位用时截止到接收首次绘制事件的事件循环批次结束，不含屏幕合成和完整动画。RSS 增量受 Qt 共享数据影响。

| 组件 | 装载 ms | 首绘 ms | 定位末项含绘制 ms | 装载 RSS 增量 MiB |
| --- | ---: | ---: | ---: | ---: |
| Listy | 4.689 | 4.588 | 0.325 | 1.219 |
| Table | 0.673 | 5.050 | 0.444 | 0.109 |
| Tree | 0.440 | 3.001 | 0.597 | 0.312 |
| Select | 1.866 | 1.243 | 2.169 | 1.672 |

前三项为 640×400。Listy 有 100 组，Tree 有 100 个展开根节点且每个含 99 个叶节点。Table 三列同页展示 1 万行，按 ID 降序含绘制从 63.463 ms 降至 4.996 ms，按组筛至 1000 行从 11.528 ms 降至 2.848 ms。Select 首绘指 320×32 的触发框，弹层首次绘制 9.315 ms，复用 8 个选项行，筛至 1000 项含绘制 2.759 ms。本地样本、环境和运行方法存放在未纳入版本控制的 `build/bench/`。

## 验证范围

| 在 macOS 上执行的检查 | 结果 |
| --- | --- |
| Qt 6.11.2 arm64 Debug（2026-12-21 复跑） | CTest 163/163，含 107 项逐控件烟测、示例明暗遍历及安装消费者 |
| Qt 5.15.2 x86_64 Debug，经 Rosetta 运行（2026-12-21 复跑） | 深度与系统测试 56/56，未启用逐控件烟测 |
| 物理分辨率导出修正后复测 | 两个版本各 13/13，5 档缩放 × 28 个场景 × 2 个主题共 280 组通过各场景阈值 |
| Qt 6 库启用 ASan 和 UBSan | 19/19（2026-12-21 定向复跑），关闭了泄漏检测 |
| Cocoa 原生窗口 | 定向验证表格、树、选择弹层、时间预览和无障碍接口，另测 2× 主题过渡截图 |

[视觉实测记录](visual-audit.md#ant-design-674-checks-on-2026-12-18) 区分浏览器对照和 Qt 版本间回归。本地交互报告为 `build/parity/report.html`。测试日志在 `build/phase2/`。本轮未运行 Windows、Linux 或远端 CI，Windows 专用用例按平台跳过。输入法只验证了模拟预编辑与提交事件。未人工操作系统候选窗，也未使用 VoiceOver 或 NVDA 实际朗读。仍需在目标系统复核字体、边缘、阴影和动画中间帧。
