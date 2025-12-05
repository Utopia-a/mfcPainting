# 参考点变换对话框控件ID检查清单

## 已使用的控件ID（从代码中提取）

### 参考点坐标输入
- `IDC_EDIT_REF_POINT_X` (1063) - 参考点X坐标编辑框
- `IDC_EDIT_REF_POINT_Y` (1064) - 参考点Y坐标编辑框
- `IDC_STATIC_REF_POINT_X` (1065) - "参考点 X："标签（代码中未直接使用，但应该在对话框中）
- `IDC_STATIC_REF_POINT_Y` (1066) - "参考点 Y："标签（代码中未直接使用，但应该在对话框中）

### 平移变换
- `IDC_CHECK_REF_TRANSLATE` (1067) - 平移变换复选框
- `IDC_STATIC_REF_TRANSLATE` (1074) - "平移参数："标签
- `IDC_STATIC_REF_TRANSLATE_X` (1075) - "Δx："标签
- `IDC_EDIT_REF_TRANSLATE_X` (1072) - Δx编辑框
- `IDC_STATIC_REF_TRANSLATE_Y` (1076) - "Δy："标签
- `IDC_EDIT_REF_TRANSLATE_Y` (1073) - Δy编辑框

### 缩放变换
- `IDC_CHECK_REF_SCALE` (1068) - 缩放变换复选框
- `IDC_STATIC_REF_SCALE` (1079) - "缩放参数："标签
- `IDC_STATIC_REF_SCALE_X` (1080) - "Sx："标签
- `IDC_EDIT_REF_SCALE_X` (1077) - Sx编辑框
- `IDC_STATIC_REF_SCALE_Y` (1081) - "Sy："标签
- `IDC_EDIT_REF_SCALE_Y` (1078) - Sy编辑框

### 错切变换
- `IDC_CHECK_REF_SHEAR` (1069) - 错切变换复选框
- `IDC_STATIC_REF_SHEAR` (1084) - "错切参数："标签
- `IDC_STATIC_REF_SHEAR_X` (1085) - "Shx："标签
- `IDC_EDIT_REF_SHEAR_X` (1082) - Shx编辑框
- `IDC_STATIC_REF_SHEAR_Y` (1086) - "Shy："标签
- `IDC_EDIT_REF_SHEAR_Y` (1083) - Shy编辑框

### 对称变换
- `IDC_CHECK_REF_REFLECT` (1070) - 对称变换复选框
- `IDC_STATIC_REF_REFLECT` (1090) - "对称参数："标签
- `IDC_STATIC_REF_REFLECT_A` (1091) - "a："标签
- `IDC_EDIT_REF_REFLECT_A` (1087) - a编辑框
- `IDC_STATIC_REF_REFLECT_B` (1092) - "b："标签
- `IDC_EDIT_REF_REFLECT_B` (1088) - b编辑框
- `IDC_STATIC_REF_REFLECT_C` (1093) - "c："标签
- `IDC_EDIT_REF_REFLECT_C` (1089) - c编辑框

### 旋转变换
- `IDC_CHECK_REF_ROTATE` (1071) - 旋转变换复选框
- `IDC_STATIC_REF_ROTATE` (1095) - "旋转参数："标签
- `IDC_STATIC_REF_ROTATE_ANGLE` (1096) - "角度（弧度）："标签
- `IDC_EDIT_REF_ROTATE_ANGLE` (1094) - 角度编辑框

### 对话框ID
- `IDD_REF_POINT_TRANSFORM_DLG` (317) - 对话框资源ID

## 所有ID都已定义 ✓

所有控件ID都已经在resource.h中正确定义。

## 可能的问题

如果点击参考点变换时出现报错，可能是以下原因：

1. **对话框资源未创建**：在.rc文件中没有创建IDD_REF_POINT_TRANSFORM_DLG对话框
2. **控件未创建**：对话框中缺少某些控件
3. **控件ID不匹配**：对话框资源中的控件ID与代码中使用的ID不一致
4. **对话框类未注册**：需要确保对话框类已正确添加到项目中

## 解决步骤

1. 打开Visual Studio
2. 打开资源视图（Resource View）
3. 展开Dialog节点
4. 检查是否存在IDD_REF_POINT_TRANSFORM_DLG
5. 如果不存在，按照"参考点变换对话框创建说明.md"创建对话框
6. 如果存在，检查所有控件是否都已创建，且ID正确匹配

