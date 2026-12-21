# 数据录入控件与 Ant Design 6.7.4 对照

本次以 [Ant Design 6.7.4 组件源码](https://github.com/ant-design/ant-design/tree/6.7.4/components) 和本机同版本 npm 包为基线。用 Playwright 在 Chrome 挂载真实 React 组件，同时在 macOS 上通过 Qt 6.11.2 的 offscreen 平台渲染对应控件。两边均使用 920 × 490、设备像素比 1、默认主题字号和主色。输入框示例统一指定 180 px 宽，开关、评分等采用自然尺寸。样例文字、选中值、布局原点及背景一致。

19 项均检查浅色及深色的常态、禁用态。另取 7 项的悬停画面，包含 AutoComplete、Mentions、ColorPicker、Segmented、Rate、Transfer、Upload。悬停采样等候 340 ms，观察稳定状态。这里的核对范围只涵盖这些样例，未对所有展开面板、动画中间帧、国际化和系统字体做像素级验证。

## 实测记录

本地图片、浏览器计算样式、Qt 几何日志和测量数据均在 `build/recheck/inputs/` 下。常态及禁用态拼图上半为官方、下半为 Qt。悬停拼图左侧为官方、右侧为 Qt。

| 对照图 | 调整前 RGB 平均绝对差 | 调整后 RGB 平均绝对差 |
| --- | ---: | ---: |
| `compare-light-default.png` | 2.334 | 0.688 |
| `compare-light-disabled.png` | 2.198 | 0.334 |
| `compare-dark-default.png` | 2.539 | 0.787 |
| `compare-dark-disabled.png` | 2.658 | 0.388 |

原图以 `ref-`、`before-` 和 `after-` 开头，另有 `compare-light-hover.png` 和 `compare-dark-hover.png`。按相同坐标直接计算每个 RGB 通道在 0–255 范围内的绝对差并求均值，未重采样，也未剔除空白。四帧全图平均由 2.432 降到 0.549。背景面积大，均值不能代表每个控件或每个交互的还原程度。下表给出同一组常态及禁用态各区域的调整后均值，按浏览器外框向外各取 8 px，Transfer、Rate、Upload 横向包含原有较宽的渲染区。悬停图只做目视比对。

## 分项结果

依据栏中的文件均相对于 npm 包的 `antd/es/`。几何量为逻辑像素。

| 控件 | 样例与官方依据 | Qt 核对与修改 | 区域均值 |
| --- | --- | --- | ---: |
| Input | `input/style/token.js`，Apple，32 高，边框内水平 11，圆角 6 | 复核文字、轮廓、暗色禁用背景。此组未重拍密码、搜索和 OTP | 1.451 |
| AutoComplete | `auto-complete/AutoComplete.js` 复用 Select，内容距左缘 12 | 修正建议高度从 23 到 32，移除覆盖布局的手动偏移。跟随输入框主题的占位、悬停及焦点环 | 0.687 |
| Mentions | `mentions/style/index.js`，单行，编辑区内距 4、11 | 修正边框、焦点代理与禁用背景叠色。仍用单行编辑器，多行换行行为待补 | 0.673 |
| InputNumber | `input-number/style/index.js`，数值 42，输入内容高 22 | 禁用和占位颜色按所在表面叠加 25% 前景色。步进键在 Qt 测试覆盖，未拍操作过程 | 0.832 |
| Select | `select/style/token.js`，后缀槽宽为字号的 1.25 倍向上取整 | 14 号字时后缀槽从 30 缩到 18，修复窄框过早省略。另验证 Calendar 的 80 宽年份和 70 宽月份 | 0.440 |
| Cascader | `cascader/style/index.js` 及 Select，空值、下拉箭头 | 对照 32 高触发框、占位文字和禁用边框。多列面板另有键盘及悬停测试 | 0.791 |
| TreeSelect | `tree-select/style/index.js` 及 Select，空值 | 对照触发框和末端图标。搜索与恢复选项由 Qt 测试覆盖，树节点排版未在本组重拍 | 0.791 |
| DatePicker | `date-picker/style/token.js`，2026-12-21，内距 4、11 | 核对日期、日历图标和暗色禁用态。未在本组重拍双日历、范围选中 | 0.959 |
| TimePicker | `time-picker/index.js` 使用 DatePicker 样式，时分秒均两位 | 核对时间、时钟图标和禁用背景。滚轮面板未做逐帧对照 | 0.894 |
| ColorPicker | `color-picker/style/index.js`，显示十六进制文本，100.42 × 32，色块 24 | Qt 为 100 × 32。边框贴齐控件边缘，色块与文字间隔 8，内描边叠加在色块上。暗色使用浮层背景，禁用时保留原色。字形与基线仍有差异 | 3.939 |
| Segmented | `segmented/style/index.js`，等宽三项、外高 32、轨道内距 2 | 按轨道底色合成悬停、按压及禁用色。分数宽度和阴影在 Qt 有取整差异 | 2.051 |
| Rate | `rate/style/index.js`，3.5 星，20 大小、间隔 8，132 × 20.5 | Qt 从 140 × 28 改到 132 × 20，点击位置与首尾星对齐。禁用时保留星色并忽略悬停预览 | 0.888 |
| Checkbox | `checkbox/style/index.js`，选中，方框 16、圆角 4、行高 22 | 修正禁用文字和选中标记叠色。Qt 标签含尾距后宽 70，浏览器 69.31 | 1.814 |
| Radio | `radio/style/index.js`，选中，外径 16、行高 22 | 修正禁用标签、圆点及按钮文字叠色。此组只拍常规单选 | 1.236 |
| Switch | `switch/style/index.js`，开启、禁用，44 × 22，手柄 18 | 核对圆角、两侧 2 的留白和主色。小号开关和加载态未重拍 | 0.496 |
| Slider | `slider/style/index.js`，值 30，轨道宽 160、高 4，选中段 48 | 对照滑块圆心及轨道颜色。Qt 保留 180 × 30 命中区，网页为 160 × 12 外加左右边距各 10 | 0.059 |
| Transfer | `transfer/style/index.js`，左右分别 4 项和 1 项，双栏 400 × 200 | 修正总宽、40 高表头、32 高行及复选框位置。接入实际 24 × 24 按钮、空态、全选和反选下拉菜单，补行悬停。Qt 列表仍基于字符串，未覆盖重名键、搜索和分页 | 0.451 |
| Form | `form/style/index.js`，竖排 2 个字段，每项 62 高、底距 24 | 总高从 130 改为 172。竖排无冒号，标签和字段间隔 8，字段占满列宽。行内默认间隔 16，保留手动设置 | 0.605 |
| Upload | `upload/style/index.js` 的图片卡宽为大号控件高度的 2.55 倍，另配普通 Button | 图片卡从 100 调整到 102，禁用仍展示入口，按可用宽度换行。文字按钮从固定宽改为按内容计算，Qt 为 154 × 32，浏览器 152.34 × 32。缩略图和进度未逐像素对比 | 1.713 |

## 交互与公共绘制

- `TestAntDataEntryA` 新增自动完成的焦点代理、主题切换、评分边缘命中和禁用值回归。
- `TestAntDataEntryB` 新增 Transfer 通过键盘打开表头菜单、反选并用真实按钮移动条目的回归，同时检查 Form 的布局切换和 Upload 在 211、212 两种宽度下的换行边界。
- `TestAntSelect` 对比相同文本在窄框和宽框的实际渲染区域。`TestAntVisualRegression` 对 ColorPicker 的常态及焦点态分别测量四边，避免顶层窗口自动聚焦干扰常态采样。
- `AntIconSvgRenderer` 的图标绘制与像素图生成统一保留透明度。单色图标整体应用透明度，避免加号交叉处重复叠色。双色图标可为两层分别指定透明度。`TestAntIcon` 覆盖缓存复用、已有绘制透明度、双色和双倍像素密度。
