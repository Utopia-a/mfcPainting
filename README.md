# MFCPaint

基于 MFC 的交互式绘图系统，采用单文档架构（SDI）与分屏布局。支持基础图形、自由曲线、图形选中编辑，以及平移/比例/错切/对称/旋转等几何与复合变换，附带画布尺寸调节、撤销恢复与保存图片等常用功能。

- 开发环境：Windows 10/11、Visual Studio 2022、v143 工具集、C++17、MFC + Win32 GDI/GDI+。
- 第三方依赖：无（仅使用 Windows SDK 与 MFC 自带库）。

## 功能概览
- 基本绘制：直线（DDA/中点 Bresenham/标准 Bresenham）、圆/椭圆、多边形、文字。
- 自由曲线：Bezier、B 样条、曲线拼接。
- 选中与编辑：框选高亮、拖拽移动/拉伸、删除、清空、撤销/恢复。
- 几何变换：平移、比例、错切、对称、旋转（弧度制），支持任意参考点/方向。
- 复合变换：平移/缩放/旋转双次组合，矩阵顺序为 Scale → Shear → Rotate → Reflect → Translate。
- 画布与辅助：十种预设画布尺寸、坐标轴自适应、随机鲜艳配色、保存/插入图片。

## 快速开始
1) 克隆或下载本仓库到本地，例如 `E:\Code\Visual studio\MFCPaint`。  
2) 用 Visual Studio 2022 打开 `MFCPaint/MFCPaint.sln`。  
3) 选择构建配置：`x64-Debug` 或 `x64-Release`。  
4) 生成解决方案（Build）后，直接 F5 运行；可执行文件输出到 `MFCPaint/x64/<Config>/MFCPaint.exe`。  

## 使用指引（简版）
- 基本图形绘制：菜单“基本图形绘制”选择类型，按提示在画布拖拽/单击；文字需先在设置面板输入文本。  
- 自由曲线：菜单“自由曲线绘制”选择 Bezier 或 B 样条，按状态栏提示逐点添加，双击结束。  
- 选中与编辑：切到“图形选中”模式或面板按钮，单击高亮后可拖拽移动/拉伸，Delete 删除，撤销/恢复按钮回退操作。  
- 几何变换：菜单“图形变换”进入平移/比例/错切/对称/旋转对话框；角度均为弧度，可选任意参考点或方向。  
- 画布大小：面板下拉框选择预设尺寸，坐标轴与原点自动刷新。  

## 项目结构
```
MFCPaint/
├─ MFCPaint.sln
├─ MFCPaint/               # 主工程源代码
│  ├─ MFCPaintView.cpp     # 绘制与交互逻辑
│  ├─ MainFrm.cpp          # 框架与菜单响应
│  ├─ Setting_Dlg.*        # 设置面板
│  ├─ *TransformDlg.*      # 各类变换对话框
│  └─ res/                 # 资源文件与图标
└─ x64/Debug/Release       # 生成产物（构建后出现）
```

## 常见问题
- 菜单灰色：检查资源编辑器中菜单项是否使用 `ID_*` 枚举；若无，请先生成解决方案再重新打开资源。  
- 对话框断言：确认 `DoDataExchange` 是否绑定了存在的控件，可参考 `CompositeDlg` 与 `RefPointTransformDlg` 的空指针判断写法。  
- 图形偏移/丢失：旋转默认绕坐标原点；若需绕中心，请启用参考点变换并输入中心坐标，角度一律使用弧度。  
- 画布未刷新：确认 `IDC_COMBO_CANVAS_SIZE` 的 `ON_CBN_SELCHANGE` 是否触发，状态栏应提示新的尺寸。  

## 参考
- B 站视频讲解：Mouseminar - https://www.bilibili.com/video/BV1Dp4y1E7Wd/

如需补充功能说明、截图或提交问题，欢迎直接在仓库发 Issue/PR。
