# 通用、布局与基础设施逐项复核

以 [Ant Design 6.7.4 组件源码](https://github.com/ant-design/ant-design/tree/6.7.4/components) 和同版 npm 包作参考。本地 `build/recheck/general/` 的 `ref.cjs` 在 Chrome 渲染 React 组件，`probe.cpp` 使用 Qt 6.11.2 和 Qt 5.15.2 的离屏平台。双方画布 704 × 538，比例 1×，使用相同文案、容器和主题。动态内容保留各自采样时的相位。默认整图包含空白区域，RGB 通道平均绝对差仅用于定位变化，无法据此判断全部交互。

| 默认整图，范围 0–255 | 本轮前 Qt 6 | 本轮后 Qt 6 | 本轮后 Qt 5 |
| --- | ---: | ---: | ---: |
| 浅色 | 3.938 | 0.408 | 0.466 |
| 深色 | 38.692 | 0.440 | 0.483 |

深色的主要差距来自原先 Listy 的白色视口。脚本、截图和下文所述的对照工具放在构建目录中，清理构建目录会删除它们。

## 分割线

对照 [Splitter](https://ant.design/components/splitter/)、[官方基本示例](https://github.com/ant-design/ant-design/blob/6.7.4/components/splitter/demo/size.tsx) 和 [样式](https://github.com/ant-design/ant-design/blob/6.7.4/components/splitter/style/index.ts)。原来 4px 实色手柄占用布局宽度。现在通过 `QStyle::CE_Splitter` 绘制，默认 `handleWidth()` 为 0，左右两栏各覆盖至分界处。透明命中区为 6px，实线 2px，中央握柄长 20px。显式设置的 Qt 占位宽度仍有效。可通过 Splitter 组件 token `splitBarSize`、`splitTriggerSize` 和 `splitBarDraggableSize` 调整。

| 取样位置 | 浅色 | 深色 |
| --- | --- | --- |
| 默认线条及禁用线条 | `#f5f5f5` | `#262626` |
| 中央握柄 | `#d0d0d0` | `#4d4d4d` |
| 悬停线条 | `#e6f4ff` | `#15325b` |
| 按下线条 | `#bae0ff` | `#15417e` |

颜色在白色与 `#141414` 容器上采样。禁用时不显示握柄。左右分栏和上下分栏各 320 × 128。对整条画布区域 `[0,704) × [390,518)` 比较默认、禁用、横向悬停、横向按下、纵向悬停和纵向按下六帧，浅深两色各一组。两版 Qt 的这些帧与浏览器最大 RGB 通道差均为 0。启用折叠后的箭头另行比较，边缘有抗锯齿差别，未计入上述结果。未比较动画中间帧。

- 示例使用 First 和 Second。初始首栏 40%，约束 20% 至 70%。846px 宽的实例首栏实测 338px，拖到两端为 169px 和 592px。示例外层沿用项目的 AntCard，官方演示的外围 box-shadow 没有加在控件默认样式上。
- `setChildrenCollapsible(true)` 打开两侧折叠按钮，`setCollapsible(index, true)` 可单独开一侧。支持鼠标、Enter 和空格，折叠时将焦点转交给恢复按钮。恢复时按原比例和面板约束重新分配宽度。建议通过 AntSplitter 类型调用，Qt 基类的同名非虚 setter 不能即时通知派生类更新按钮。
- `TestAntQtExtensions::splitter` 与 `splitterCollapse` 覆盖像素取样、命中边缘、拖移量、暗色切换、禁用、方向、主题尺寸、单侧折叠、焦点、RTL 及内容边距。Qt 5 和 6 均在 macOS Cocoa 下执行，并以 offscreen 在 100%、125%、150%、175%、200% 下重复行为测试。不同缩放下没有逐像素与浏览器对比。

## 对照清单

| 组件 | 复核场景和处理 | 仍有差异或未经核验的范围 |
| --- | --- | --- |
| Splitter | 详见上文及 `build/recheck/splitter.png` | 自定义图标、懒加载拖动预览、触摸与折叠动效 |
| Button | Save 主按钮的默认、悬停、按下、禁用，Cancel 普通按钮默认和禁用。图标渲染共用 SVG 透明度修正 | Qt 6 的按钮文本宽度取整比参考多约 1px，组合后第二个按钮的位置也有偏差。没有遍历全部变体 |
| FloatButton | 40px 圆形，默认文件图标、悬停描边和图标颜色。阴影沿用弹层三层参数，按圆形计算，避免污染下方背景 | 高斯边缘与浏览器仍有差异，分组展开未逐帧复核 |
| Typography | 正文、禁用文字和 Splitter 的二级色 H5。核对行高和基线 | 浏览器字形边缘有差异，省略和可编辑状态未完整复核 |
| Icon | 20px Search。修正小写及连字符名称解析，带透明度的 SVG 以实际前景色绘制，补二色、缓存和高倍率回归 | 未对全部内置图标逐像素核对 |
| Flex | 三个 48px 色块，默认 gap 0，换行与伸缩项在切换布局后保持顺序 | 嵌套及非常窄的容器仍需更多样例 |
| Space | 横排两按钮，默认间隔 8px。补横向换行、恰好放下两个项目时的边界、隐藏子项与 RTL | 纵向换行和全部紧凑组合未逐项复核 |
| Grid | 320px 容器、三列各 8 格、水平 gutter 16px。修正行间距和 offset 越界 | 未逐档核对响应断点 |
| Divider | 标题水平分隔线整体高 57px，上下各 16px，细线对齐像素边界 | 标题字重及垂直、虚线变体 |
| Layout | Header 高 64px，Content 跟随布局背景，Footer 上下留白 24px | 折叠侧栏和多层嵌套 |
| Masonry | 六块三列，默认间距 0，按累计边界取整，320px 宽的最后一列止于 319。删除和移走子项会重新排列 | 动态瀑布流动画 |
| BorderBeam | 6 秒周期、100px 渐变、1px 边框，按圆角路径移动裁切。内容边距仅预留线宽 | 浏览器偏移路径与 Qt 的曲线采样仍有差异，未锁定两侧动画时钟 |
| Listy | Alpha、Beta、Gamma 三行，47px 行高，16px 侧边距，明暗主题和悬停。修正深色白底、整行分隔线和分组吸顶区域 | 拖放与超大分组数据未比对动效 |
| Affix | 静态 Affix 按钮与 `TestAntLayout::affix` 的滚动、偏移和目标切换 | 浏览器与 Qt 滚动惯性未逐帧比较 |
| App | 参考页面外层 App 容器。Qt 的 `TestAntQtExtensions::app` 验证消息、通知和模态框的实际宿主及失败路径 | 属于上下文入口，无独立对照图 |
| ConfigProvider | 官方明暗算法与 Qt 切换主题，`TestAntQtExtensions::configProvider` 验证颜色、字号、圆角与批量应用 | 属于配置入口，未逐项对比嵌套上下文及所有 token 组合 |
