# 数据展示控件逐项复核

参考 [Ant Design 6.7.4 组件源码](https://github.com/ant-design/ant-design/tree/6.7.4/components) 和同版本 npm 包的 `es/<组件名>/style`、组件实现及 DOM 实测结果。下表按 npm 目录列出 18 项。Popover 和 Tooltip 在本表记录，Popconfirm 的按钮与确认行为归入反馈组件。

## 对照方法

在 macOS 上用 Chrome 加载本地 `antd@6.7.4`，分别使用默认算法和暗色算法。Qt 侧以 Qt 6.11.2 的 offscreen 平台绘制同样的英文内容和组件宽度，两侧画布均为 1000 × 1020，设备像素比为 1。比较默认状态、下表指定的变体、DOM 矩形与 Qt 逻辑尺寸。浮层单独渲染后按同一触发点合成，弹出定位和鼠标事件另外验证。

临时产物位于本机 `build/recheck/display/`，随构建目录清理。两张双栏图为 `light-comparison.png`、`dark-comparison.png`，左侧为浏览器，右侧为 Qt。对应原图是 `light-web.png`、`dark-web.png`、`after-light.png`、`after-dark.png`。目录中还保留了 DOM 测量数据、探针和按控件区域计算的像素差。像素均差受背景占比、字形渲染和文本定位影响，不作为一致性判定阈值。

## 核对结果

尺寸单位均为逻辑像素，表中数值仅对应默认主题参数和所列样本。

| 控件和参考目录 | 已实测及本轮处理 | 未覆盖或仍有差异 |
| --- | --- | --- |
| Avatar · `avatar` | 圆形 U 和方形 Ant 均为 32 × 32。修正默认背景透明度，深色底随容器混色。小尺寸文字采用正文默认字号。 | 未逐一比对头像组溢出、极长文字的缩放。 |
| Badge · `badge` | 数字 42 为 31 × 20，官方宽 30.98。核对 Success 状态点和文字，Qt 文字区取整后约宽 1。 | 未逐帧比对数字滚动、processing 动效及 Ribbon。 |
| Calendar · `calendar` | 对照 `fullscreen={false}` 的月视图，320 × 321。改用宽 80 和 70 的小号年份、月份选择框，保留月/年切换。修正星期行、双位日期、相邻月文字、24 × 24 选中项和今日描边。验证闰日及日期上下限。 | Qt 的 12 年视图属扩展。全屏内容日历、所有地区的首日与窄屏折行未逐项对图。 |
| Card · `card` | 标题 Overview、可点击 More 和单行内容，实测高 127，表头 56，正文与表头重叠 1。 | 封面、操作栏、加载、所有网格组合未本轮逐图核对。 |
| Carousel · `carousel` | 默认关闭自动轮播和箭头。显式打开箭头的样本高 115，箭头为 16 × 16、内收 8、默认透明度 0.4。修正箭头与圆点悬停反馈，保留默认建议高度 160。 | 未逐帧比对拖拽、淡入淡出及触摸惯性。 |
| Collapse · `collapse` | 三项展开第一项，实测高 197。修正单像素分隔、圆角裁切、标题与箭头间距，增补 Enter、空格切换与手风琴测试。 | 动画曲线和无边框变体未逐帧对照。 |
| Descriptions · `descriptions` | 两行单列，普通带标题高 106，带边框无标题高 111。修正普通模式键值间距、冒号、标题间距和颜色。网格使用共用的单像素分隔线。 | 默认列宽分配仍由 Qt 布局计算，示例中带框竖分隔线约偏 5。未遍历所有跨列、垂直与富内容组合。 |
| Empty · `empty` | 普通插图 121 × 100，含说明高 130。简洁插图 64 × 40，含说明和上下外边距高 134。改用主题填充色绘制普通插图，消除深色模式下的浅色蒙层。 | 未遍历所有自定义图片和按钮组合。 |
| Image · `image` | 同一项目图标从 1024 缩至 100 × 100。大倍率缩小时采用平滑缩放并缓存，减轻斜边锯齿。 | 桌面预览窗保留原有的 Qt 窗口与工具栏，未与 Web 遮罩逐图对照。 |
| List · `list` | 带框三条纯文本，高 142。核对每行高度 47、47、46 和共享分隔线。 | 未逐项对图核对多行媒体、行操作与多选。 |
| Popover · `popover` | 带标题和单行内容，面板 201 × 76。修正无标题与 Popconfirm 的最小宽限制、触发侧留白 4、含箭头间距 12、左右边界对齐和 100 ms 悬停延迟。 | 阴影按项目要求沿用 DatePicker 的统一绘制。未覆盖多屏边缘的所有翻转组合。 |
| QRCode · `qr-code` | 同一 `https://ant.design/` 输入，外框 160 × 160，内容 134 × 134。取消描边重复内缩，默认透明背景，自定义底色按圆角绘制。 | 修正同版本纠错等级提升和掩码评分，详见下文。仍保留 UTF-8 byte mode 与 V1–V10 限制。 |
| Statistic · `statistic` | Revenue 和带单位的 52,640.32，标题 22，间隔 4，内容 38，Qt 总高 64，浏览器 63.7。统一布局与绘制指标、标题和单位色。 | 字体基线、金额字宽仍有少量偏差。计时器各时刻未逐帧截图。 |
| Table · `table` | 默认无外框、Large，表头与普通行各 55，单元格左右内边距 16。两列三行无分页为 300 × 220。官网 Dashboard 示例显式保留 Middle。 | 未逐图覆盖所有排序、固定列、展开、滚动与分页组合。 |
| Tag · `tag` | Default、Blue、Success 均高 22。成功、警告、错误的语义边框改用共享主题色。 | 英文样本单个宽约多 1–2，连续排列会积累偏差。未穷尽自定义颜色和图标组合。 |
| Timeline · `timeline` | 三条仅带正文的纵向时间轴高 144，圆点直径 10，间距 48。修正空标题占位、交替模式轴线、换行高度及逆序和横向点击定位。 | 横向多行、loading 及超长标题没有逐项对图。 |
| Tooltip · `tooltip` | 底部 Details 单行提示，Qt 面板 61 × 34，官方宽 60.27、高 34。检查箭头、文字、背景与触发点间距。 | 阴影沿用 DatePicker 样式，文字取整和箭头尖端有偏差。未逐一对图检查所有 placement 和长文本折行。 |
| Tree · `tree` | 在两张对照图的右上方、Table 下方，单侧画布 x=680、y=268，展示 Projects 展开、Beta 选中和 Gamma 禁用。默认关闭复选框及图标。修正未勾选模式下开关与文本容器的 4 像素间隔，节点高 24，行距 28，子级缩进 24。 | 未逐图覆盖拖动、任意层级的连接线、所有复选联动组合。 |

## QRCode 码图复核

官方 `antd@6.7.4` 使用 [@rc-component/qrcode 2.0.0](https://www.npmjs.com/package/@rc-component/qrcode/v/2.0.0)。对于 19 个 UTF-8 字节的 `https://ant.design/`，默认请求 M，最小版本为 V2。该版本可容纳 20 字节的 Q 级负载，官方默认将纠错等级提升到 Q，并选择掩码 7。`AntQRCode` 现在也默认开启 `boostLevel`。调用 `setBoostLevel(false)` 可强制 M，样本将使用掩码 3。`errorLevel()` 仍返回请求值，直接使用 `AntQRGenerator` 时继续严格按指定纠错等级编码。

掩码评分补入码图边界外的白色静区和不同比例的 1∶1∶3∶1∶1 特征。复测明暗两组截图，25 × 25 个模块中心原有 198 处明暗差异，调整后均为 0。模块边缘仍有画布缩放和抗锯齿差异。Qt 的 byte mode 未加入纯数字或字母数字专用编码模式，因此这些输入与上游自动分段的结果仍可能不同。

另外使用同一组最大容量输入，分别调用上游 `QrSegment.makeBytes` 及 Qt 生成器，固定版本 V1–V10 和 L/M/Q/H 等级，关闭自动提升。40 个完整矩阵共 66,120 个模块逐位比较均一致。临时逐行输出为 `qr-capacity-reference.txt` 和 `qr-capacity-qt.txt`。测试保留独立解码、超限拒绝及八种掩码的独立评分，并固化 40 个官方掩码和 URL 样本的完整矩阵。

## 验证与迁移

独立 Qt 6 构建的定向测试为 11/11，通过的目标包括 `TestAntDataDisplayA`、`TestAntDataDisplayB`、`TestAntAccessibility`、`TestAntVisualRegression`、`TestAntAdvancedInteractions`、`TestAntTag`、`TestAntBadge`、`TestAntDisplayExtras`、`TestAntFeedback`、`TestAntMetaProperties` 和 `TestAntQRGenerator`。新增断言覆盖日历选择器、默认属性、字号与间距、折叠键盘操作、时间轴命中、二维码透明边缘及气泡的触发侧阴影。此结果未覆盖所有字体、操作系统、缩放比例及动画帧。

依赖原有默认值的调用方可显式指定 `AntTable::setSize(Ant::Size::Middle)` 和 `setBordered(true)`、`AntTree::setCheckable(true)` 和 `setShowIcon(true)`、`AntCarousel::setAutoPlay(true)` 和 `setShowArrows(true)`。示例中需要这些行为的位置已显式配置。文件对话框的文件视图使用 Qt 的 `QTreeView`，不受 `AntTable` 默认值变更影响。
