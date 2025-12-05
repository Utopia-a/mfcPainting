// Setting_Dlg.cpp: 实现文件
//

#include "pch.h"
#include "MFCPaint.h"
#include "Setting_Dlg.h"

#include "CMy_Global.h"
#include "MainFrm.h"
#include "MFCPaintView.h"

// Setting_Dlg

IMPLEMENT_DYNCREATE(Setting_Dlg, CFormView)

Setting_Dlg::Setting_Dlg()
	: CFormView(IDD_Setting_Dlg)
	, m_text(_T(""))
{

}

Setting_Dlg::~Setting_Dlg()
{
}

void Setting_Dlg::DoDataExchange(CDataExchange* pDX)
{
	CFormView::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO2, m_combo2);
	DDX_Control(pDX, IDC_COMBO3, m_combo3);
	DDX_Control(pDX, IDC_COMBO4, m_combo4);
	DDX_Control(pDX, IDC_COMBO5, m_combo5);
	//  DDX_Control(pDX, IDC_COMBO6, m_combo5);
	DDX_Text(pDX, IDC_EDIT1, m_text);
	DDX_Control(pDX, IDC_COMBO6, m_combo6);
	DDX_Control(pDX, IDC_COMBO7, m_combo7);
	DDX_Control(pDX, IDC_COMBO_CANVAS_SIZE, m_comboCanvasSize);
}

BEGIN_MESSAGE_MAP(Setting_Dlg, CFormView)
	ON_CBN_SELCHANGE(IDC_COMBO2, &Setting_Dlg::OnCbnSelchangeCombo2)
	ON_CBN_SELCHANGE(IDC_COMBO3, &Setting_Dlg::OnCbnSelchangeCombo3)
	ON_CBN_SELCHANGE(IDC_COMBO4, &Setting_Dlg::OnCbnSelchangeCombo4)
	ON_CBN_SELCHANGE(IDC_COMBO5, &Setting_Dlg::OnCbnSelchangeCombo5)
	ON_CBN_SELCHANGE(IDC_COMBO6, &Setting_Dlg::OnCbnSelchangeCombo6)
	ON_CBN_SELCHANGE(IDC_COMBO7, &Setting_Dlg::OnCbnSelchangeCombo7)
	ON_CBN_SELCHANGE(IDC_COMBO_CANVAS_SIZE, &Setting_Dlg::OnCbnSelchangeComboCanvasSize)
	ON_BN_CLICKED(IDC_BUTTON3, &Setting_Dlg::OnBnClickedButton3)
	ON_BN_CLICKED(IDC_BUTTON4, &Setting_Dlg::OnBnClickedButton4)
	ON_BN_CLICKED(IDC_BUTTON5, &Setting_Dlg::OnBnClickedButton5)
	ON_BN_CLICKED(IDC_BUTTON1, &Setting_Dlg::OnBnClickedButton1)
	ON_BN_CLICKED(IDC_BUTTON2, &Setting_Dlg::OnBnClickedButton2)
	ON_BN_CLICKED(IDC_BUTTON_UNDO, &Setting_Dlg::OnBnClickedButtonUndo)
	ON_BN_CLICKED(IDC_BUTTON_REDO, &Setting_Dlg::OnBnClickedButtonRedo)
END_MESSAGE_MAP()


// Setting_Dlg 诊断

#ifdef _DEBUG
void Setting_Dlg::AssertValid() const
{
	CFormView::AssertValid();
}

#ifndef _WIN32_WCE
void Setting_Dlg::Dump(CDumpContext& dc) const
{
	CFormView::Dump(dc);
}
#endif
#endif //_DEBUG


// Setting_Dlg 消息处理程序


void Setting_Dlg::OnInitialUpdate()
{
	CFormView::OnInitialUpdate();

	// TODO: 在此添加专用代码和/或调用基类

	m_combo2.AddString(TEXT("有填充"));
	m_combo2.AddString(TEXT("无填充"));
	m_combo2.SetCurSel(0);

	m_combo3.AddString(TEXT("实线"));
	m_combo3.AddString(TEXT("虚线"));
	m_combo3.SetCurSel(0);

	m_combo4.AddString(TEXT("1"));
	m_combo4.AddString(TEXT("2"));
	m_combo4.AddString(TEXT("3"));
	m_combo4.AddString(TEXT("4"));
	m_combo4.AddString(TEXT("5"));
	m_combo4.AddString(TEXT("6"));
	m_combo4.SetCurSel(0);

	m_combo5.AddString(TEXT("红色"));
	m_combo5.AddString(TEXT("橙色"));
	m_combo5.AddString(TEXT("黄色"));
	m_combo5.AddString(TEXT("绿色"));
	m_combo5.AddString(TEXT("青色"));
	m_combo5.AddString(TEXT("蓝色"));
	m_combo5.AddString(TEXT("紫色"));
	m_combo5.AddString(TEXT("黑色"));
	m_combo5.SetCurSel(0);

	m_combo6.AddString(TEXT("红色"));
	m_combo6.AddString(TEXT("橙色"));
	m_combo6.AddString(TEXT("黄色"));
	m_combo6.AddString(TEXT("绿色"));
	m_combo6.AddString(TEXT("青色"));
	m_combo6.AddString(TEXT("蓝色"));
	m_combo6.AddString(TEXT("紫色"));
	m_combo6.AddString(TEXT("黑色"));
	m_combo6.SetCurSel(0);

	
	 m_combo7.AddString(TEXT("DDA算法"));
	 m_combo7.AddString(TEXT("中点Bresenham算法"));
	 m_combo7.AddString(TEXT("Bresenham算法"));
	 m_combo7.SetCurSel(0);
	 
	 // 初始化画布大小 ComboBox
	 m_comboCanvasSize.AddString(TEXT("800 x 600 (SVGA)"));
	 m_comboCanvasSize.AddString(TEXT("1024 x 768 (XGA)"));
	 m_comboCanvasSize.AddString(TEXT("1280 x 720 (HD)"));
	 m_comboCanvasSize.AddString(TEXT("1280 x 1024 (SXGA)"));
	 m_comboCanvasSize.AddString(TEXT("1366 x 768 (WXGA)"));
	 m_comboCanvasSize.AddString(TEXT("1440 x 900 (WXGA+)"));
	 m_comboCanvasSize.AddString(TEXT("1600 x 900 (HD+)"));
	 m_comboCanvasSize.AddString(TEXT("1920 x 1080 (Full HD)"));
	 m_comboCanvasSize.AddString(TEXT("1920 x 1200 (WUXGA)"));
	 m_comboCanvasSize.AddString(TEXT("2560 x 1440 (QHD)"));
	 
	 // 尝试找到与当前窗口大小匹配的预设尺寸
	 CWnd* pMainWnd = AfxGetMainWnd();
	 if (pMainWnd != nullptr)
	 {
		 CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		 if (pMainFrame != nullptr)
		 {
			 CRect clientRect;
			 pMainFrame->GetClientRect(&clientRect);
			 int currentWidth = clientRect.Width();
			 int currentHeight = clientRect.Height();
			 
			 // 预设尺寸数组
			 struct PresetSize
			 {
				 int width;
				 int height;
			 };
			 
			 PresetSize presets[] = {
				 { 800, 600 },
				 { 1024, 768 },
				 { 1280, 720 },
				 { 1280, 1024 },
				 { 1366, 768 },
				 { 1440, 900 },
				 { 1600, 900 },
				 { 1920, 1080 },
				 { 1920, 1200 },
				 { 2560, 1440 }
			 };
			 
			 int selectedIndex = 1;  // 默认选择 1024x768
			 for (int i = 0; i < 10; i++)
			 {
				 if (presets[i].width == currentWidth && presets[i].height == currentHeight)
				 {
					 selectedIndex = i;
					 break;
				 }
			 }
			 
			 m_comboCanvasSize.SetCurSel(selectedIndex);
		 }
	 }
	 else
	 {
		 m_comboCanvasSize.SetCurSel(1);  // 默认选择 1024x768
	 }
}


void Setting_Dlg::OnCbnSelchangeCombo2()
{
	// TODO: 在此添加控件通知处理程序代码
	int index = m_combo2.GetCurSel();

	if (index == 0) isfill = true;
	else isfill = false;

	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("切换填充类型！"));//修改原有的状态栏上就绪一栏的信息 
		}
	}
}


void Setting_Dlg::OnCbnSelchangeCombo3()
{
	// TODO: 在此添加控件通知处理程序代码
	int index = m_combo3.GetCurSel();

	if (index == 0) Line_Type = 0;
	else Line_Type = 1;

	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("切换线型！"));//修改原有的状态栏上就绪一栏的信息 
		}
	}
}


void Setting_Dlg::OnCbnSelchangeCombo4()
{
	// TODO: 在此添加控件通知处理程序代码
	Line_Width = m_combo4.GetCurSel() + 1;

	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("切换线宽！"));//修改原有的状态栏上就绪一栏的信息 
		}
	}
}


void Setting_Dlg::OnCbnSelchangeCombo5()
{
	// TODO: 在此添加控件通知处理程序代码
	int index = m_combo5.GetCurSel();
	if (index == 0) Line_Color = RGB(255, 0, 0);
	else if (index == 1) Line_Color = RGB(255, 165, 0);
	else if (index == 2) Line_Color = RGB(255, 255, 0);
	else if (index == 3) Line_Color = RGB(0, 255, 0);
	else if (index == 4) Line_Color = RGB(0, 255, 255);
	else if (index == 5) Line_Color = RGB(0, 0, 255);
	else if (index == 6)  Line_Color = RGB(128, 0, 128);
	else Line_Color = RGB(0, 0, 0);

	//CString str;
	//str.Format(TEXT("%d"), index);
	//MessageBox(str);
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("切换线条颜色！"));//修改原有的状态栏上就绪一栏的信息 
		}
	}
}


void Setting_Dlg::OnCbnSelchangeCombo6()
{
	// TODO: 在此添加控件通知处理程序代码
	int index = m_combo6.GetCurSel();
	if (index == 0) Fill_Color = RGB(255, 0, 0);
	else if (index == 1) Fill_Color = RGB(255, 165, 0);
	else if (index == 2) Fill_Color = RGB(255, 255, 0);
	else if (index == 3) Fill_Color = RGB(0, 255, 0);
	else if (index == 4) Fill_Color = RGB(0, 255, 255);
	else if (index == 5) Fill_Color = RGB(0, 0, 255);
	else if (index == 6) Fill_Color = RGB(128, 0, 128);
	else Fill_Color = RGB(0, 0, 0);

	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("切换填充颜色！"));//修改原有的状态栏上就绪一栏的信息 
		}
	}
}


void Setting_Dlg::OnCbnSelchangeCombo7()
{
	
	Line_Algorithm = m_combo7.GetCurSel();

	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CString algorithmName;
			switch (Line_Algorithm)
			{
			case 0:
				algorithmName = TEXT("DDA算法");
				break;
			case 1:
				algorithmName = TEXT("中点Bresenham算法");
				break;
			case 2:
				algorithmName = TEXT("Bresenham算法");
				break;
			default:
				algorithmName = TEXT("DDA算法");
				break;
			}
			CString statusText;
			statusText.Format(TEXT("切换直线算法：%s"), algorithmName);
			pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
		}
	}
	
}


void Setting_Dlg::OnBnClickedButton3()
{
	// TODO: 在此添加控件通知处理程序代码
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CMFCPaintView* pView = static_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
			if (pView != nullptr)
			{
				pView->ClearDrawing();
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("清空绘画区！"));//修改原有的状态栏上就绪一栏的信息 
			}
		}
	}
}

void Setting_Dlg::OnBnClickedButton4()
{
	// TODO: 在此添加控件通知处理程序代码
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CMFCPaintView* pView = static_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
			if (pView != nullptr)
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("保存"));//修改原有的状态栏上就绪一栏的信息 
				pView->SavePainting();
			}
		}
	}
}


void Setting_Dlg::OnBnClickedButton5()
{
	// TODO: 在此添加控件通知处理程序代码
	exit(0);
}


void Setting_Dlg::OnBnClickedButton1()
{
	// TODO: 在此添加控件通知处理程序代码
	UpdateData(TRUE);
	if (m_text == TEXT(""))
	{
		MessageBox(TEXT("文字不能为空！"), TEXT("提示"));
		return;
	}
	Text = m_text;

	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CMFCPaintView* pView = static_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
			if (pView != nullptr)
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("添加文字！"));//修改原有的状态栏上就绪一栏的信息 
				pView->isWriting = true;
				MessageBox(TEXT("单击绘图区域即可添加文字"), TEXT("提示"));
			}
		}
	}
}

void Setting_Dlg::OnBnClickedButton2()
{
	// TODO: 在此添加控件通知处理程序代码 - 选中模式按钮
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CMFCPaintView* pView = static_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
			if (pView != nullptr)
			{
				// 切换选中模式
				pView->m_bSelectMode = !pView->m_bSelectMode;
				
				// 如果切换到选中模式，清除所有其他绘图状态，确保画笔互不干扰
				if (pView->m_bSelectMode)
				{
					// 清除所有绘图模式
					Shape_Type = 0;
					pView->isWriting = false;
					pView->ResetPolygonDrawing();
					pView->isPainting = false;
					pView->isDrawingBezier = false;
					pView->isDrawingBSpline = false;
					pView->isDrawingSplineJoin = false;
					pView->curveControlPoints.clear();
					
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("选中模式：点击图形可选中、拖拽移动、拉伸调整大小"));
				}
				else
				{
					// 退出选中模式，取消选中状态
					pView->SelectShape(NULL);
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("退出选中模式"));
				}
				
				// 触发重绘以更新选中状态
				pView->Invalidate();
			}
		}
	}
}

// 画布大小改变处理
void Setting_Dlg::OnCbnSelchangeComboCanvasSize()
{
	int selectedIndex = m_comboCanvasSize.GetCurSel();
	if (selectedIndex < 0 || selectedIndex >= 10)
		return;
	
	// 预设尺寸数组
	struct PresetSize
	{
		int width;
		int height;
	};
	
	PresetSize presets[] = {
		{ 800, 600 },
		{ 1024, 768 },
		{ 1280, 720 },
		{ 1280, 1024 },
		{ 1366, 768 },
		{ 1440, 900 },
		{ 1600, 900 },
		{ 1920, 1080 },
		{ 1920, 1200 },
		{ 2560, 1440 }
	};
	
	int newWidth = presets[selectedIndex].width;
	int newHeight = presets[selectedIndex].height;
	
	// 获取主窗口
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd == nullptr)
		return;
	
	CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
	if (pMainFrame == nullptr)
		return;
	
	// 获取当前窗口大小
	CRect rect;
	pMainFrame->GetWindowRect(&rect);
	int currentWidth = rect.Width();
	int currentHeight = rect.Height();
	
	// 获取客户区大小（不包括标题栏、菜单栏等）
	CRect clientRect;
	pMainFrame->GetClientRect(&clientRect);
	int currentClientWidth = clientRect.Width();
	int currentClientHeight = clientRect.Height();
	
	// 计算窗口边框和标题栏的大小
	int borderWidth = currentWidth - currentClientWidth;
	int borderHeight = currentHeight - currentClientHeight;
	
	// 计算新的窗口大小（包括边框）
	int newWindowWidth = newWidth + borderWidth;
	int newWindowHeight = newHeight + borderHeight;
	
	// 限制最小和最大尺寸
	if (newWindowWidth < 400) newWindowWidth = 400;
	if (newWindowWidth > 5000) newWindowWidth = 5000;
	if (newWindowHeight < 300) newWindowHeight = 300;
	if (newWindowHeight > 5000) newWindowHeight = 5000;
	
	// 调整窗口大小
	pMainFrame->SetWindowPos(NULL, 0, 0, newWindowWidth, newWindowHeight, 
		SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	
	// 强制重绘，使坐标系适应新的窗口大小
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
	if (pView != nullptr)
	{
		pView->Invalidate();
	}
	
	// 更新状态栏
	CString statusText;
	statusText.Format(TEXT("画布大小已设置为：%d x %d"), newWidth, newHeight);
	pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
}

// 撤销按钮处理
void Setting_Dlg::OnBnClickedButtonUndo()
{
	// 获取主窗口
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd == nullptr)
		return;
	
	CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
	if (pMainFrame == nullptr)
		return;
	
	// 获取视图
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
	if (pView == nullptr)
		return;
	
	// 调用撤销
	pView->Undo();
}

// 恢复按钮处理
void Setting_Dlg::OnBnClickedButtonRedo()
{
	// 获取主窗口
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd == nullptr)
		return;
	
	CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
	if (pMainFrame == nullptr)
		return;
	
	// 获取视图
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(pMainFrame->GetUpPane());
	if (pView == nullptr)
		return;
	
	// 调用恢复
	pView->Redo();
}
