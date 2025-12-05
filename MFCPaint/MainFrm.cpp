
// MainFrm.cpp: CMainFrame 类的实现
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"

#include "MainFrm.h"
#include "MFCPaintView.h"
#include "Setting_Dlg.h"
#include "CMy_Global.h"
#include "TranslateDlg.h"
#include "ScaleDlg.h"
#include "ShearDlg.h"
#include "ReflectDlg.h"
#include "RotateDlg.h"
#include "CompositeTranslateDlg.h"
#include "CompositeScaleDlg.h"
#include "CompositeRotateDlg.h"
#include "RefPointTransformDlg.h"
#include "ArbitraryDirTransformDlg.h"
#include <ctime>  // 用于time()函数生成随机种子

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CMainFrame

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
	ON_WM_CREATE()
	// 基本图形绘制菜单
	ON_COMMAND(ID_BASIC_LINE, &CMainFrame::OnBasicLine)
	ON_COMMAND(ID_BASIC_CIRCLE_ELLIPSE, &CMainFrame::OnBasicCircleEllipse)
	ON_COMMAND(ID_BASIC_POLYGON, &CMainFrame::OnBasicPolygon)
	ON_COMMAND(ID_BASIC_TEXT, &CMainFrame::OnBasicText)
	// 图形变换菜单
	ON_COMMAND(ID_TRANSFORM_BASIC_SHAPE, &CMainFrame::OnTransformBasicShape)
	ON_COMMAND(ID_TRANSFORM_TRANSLATE, &CMainFrame::OnTransformTranslate)
	ON_COMMAND(ID_TRANSFORM_SCALE, &CMainFrame::OnTransformScale)
	ON_COMMAND(ID_TRANSFORM_SHEAR, &CMainFrame::OnTransformShear)
	ON_COMMAND(ID_TRANSFORM_REFLECT, &CMainFrame::OnTransformReflect)
	ON_COMMAND(ID_TRANSFORM_ROTATE, &CMainFrame::OnTransformRotate)
	ON_COMMAND(ID_TRANSFORM_COMPOSITE_TRANSLATE, &CMainFrame::OnTransformCompositeTranslate)
	ON_COMMAND(ID_TRANSFORM_COMPOSITE_SCALE, &CMainFrame::OnTransformCompositeScale)
	ON_COMMAND(ID_TRANSFORM_COMPOSITE_ROTATE, &CMainFrame::OnTransformCompositeRotate)
	ON_COMMAND(ID_TRANSFORM_ARBITRARY_POINT, &CMainFrame::OnTransformArbitraryPoint)
	ON_COMMAND(ID_TRANSFORM_ARBITRARY_DIR, &CMainFrame::OnTransformArbitraryDir)
	// 自由曲线绘制菜单
	ON_COMMAND(ID_CURVE_BEZIER, &CMainFrame::OnCurveBezier)
	ON_COMMAND(ID_CURVE_BSPLINE, &CMainFrame::OnCurveBSpline)
	ON_COMMAND(ID_CURVE_SPLINE, &CMainFrame::OnCurveSpline)
	// 图形裁剪菜单
	ON_COMMAND(ID_CLIP_LINE, &CMainFrame::OnClipLine)
	ON_COMMAND(ID_CLIP_POLYGON, &CMainFrame::OnClipPolygon)
	// 图形填充菜单
	ON_COMMAND(ID_FILL_SHAPE, &CMainFrame::OnFillShape)
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,           // 状态行指示器
	ID_INDICATOR_CAPS,
	ID_INDICATOR_NUM,
	ID_INDICATOR_SCRL,
};

// CMainFrame 构造/析构

CMainFrame::CMainFrame() noexcept
{
	// TODO: 在此添加成员初始化代码
}

CMainFrame::~CMainFrame()
{
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC) ||
		!m_wndToolBar.LoadToolBar(IDR_MAINFRAME))
	{
		TRACE0("未能创建工具栏\n");
		return -1;      // 未能创建
	}

	if (!m_wndStatusBar.Create(this))
	{
		TRACE0("未能创建状态栏\n");
		return -1;      // 未能创建
	}
	m_wndStatusBar.SetIndicators(indicators, sizeof(indicators)/sizeof(UINT));

	// TODO: 如果不需要可停靠工具栏，则删除这三行
	m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
	EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndToolBar);


	return 0;
}

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext)
{
	CRect rc;
	GetClientRect(&rc);
	try {
		m_wndSplitter.CreateStatic(this, 2, 1);    // 创建静态分割窗口
		m_wndSplitter.CreateView(0, 0, RUNTIME_CLASS(Setting_Dlg), CSize(rc.Width(), rc.Height() / 6), pContext);
		m_wndSplitter.CreateView(1, 0, RUNTIME_CLASS(CMFCPaintView), CSize(rc.Width() , rc.Height() * 5 / 6), pContext);
	}
	catch (...) {
		AfxMessageBox(_T("静态分割窗口出现错误!程序退出..."), MB_OK | MB_ICONSTOP);
		return FALSE;
	}
	return TRUE;
}

CView* CMainFrame::GetUpPane()
{
	CWnd* pWnd = m_wndSplitter.GetPane(1, 0);
	if (pWnd != nullptr)
	{
		return static_cast<CMFCPaintView*>(pWnd);
	}
	return nullptr;
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if( !CFrameWnd::PreCreateWindow(cs) )
		return FALSE;
	// TODO: 在此处通过修改
	//  CREATESTRUCT cs 来修改窗口类或样式

	return TRUE;
}

// CMainFrame 诊断

#ifdef _DEBUG
void CMainFrame::AssertValid() const
{
	CFrameWnd::AssertValid();
}

void CMainFrame::Dump(CDumpContext& dc) const
{
	CFrameWnd::Dump(dc);
}
#endif //_DEBUG


// CMainFrame 消息处理程序

// 基本图形绘制菜单处理函数
void CMainFrame::OnBasicLine()
{
	// 设置绘图类型为直线（Shape_Type = 1）
	Shape_Type = 1;
	
	// 清除所有其他绘制状态，确保画笔互不干扰
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		pView->isPainting = false;
		pView->isWriting = false;
		pView->ResetPolygonDrawing();
		pView->isDrawingBezier = false;
		pView->isDrawingBSpline = false;
		pView->isDrawingSplineJoin = false;
		pView->curveControlPoints.clear();
		pView->m_bSelectMode = false;
		pView->Invalidate();
	}
	
	m_wndStatusBar.SetPaneText(0, TEXT("直线绘制模式"));
}

void CMainFrame::OnBasicCircleEllipse()
{
	// 设置绘图类型为椭圆（Shape_Type = 4）
	// 注意：Shape_Type = 3 是正圆，Shape_Type = 4 是椭圆
	Shape_Type = 4;
	
	// 清除所有其他绘制状态，确保画笔互不干扰
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		pView->isPainting = false;
		pView->isWriting = false;
		pView->ResetPolygonDrawing();
		pView->isDrawingBezier = false;
		pView->isDrawingBSpline = false;
		pView->isDrawingSplineJoin = false;
		pView->curveControlPoints.clear();
		pView->m_bSelectMode = false;
		pView->Invalidate();
	}
	
	m_wndStatusBar.SetPaneText(0, TEXT("圆和椭圆绘制模式"));
}

void CMainFrame::OnBasicPolygon()
{
	// 设置绘图类型为多边形
	Shape_Type = 2;
	
	// 清除所有其他绘制状态，确保画笔互不干扰
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		pView->ResetPolygonDrawing();
		pView->isWriting = false;
		pView->isPainting = false;
		pView->isDrawingBezier = false;
		pView->isDrawingBSpline = false;
		pView->isDrawingSplineJoin = false;
		pView->curveControlPoints.clear();
		pView->m_bSelectMode = false;
		pView->Invalidate();
	}
	
	m_wndStatusBar.SetPaneText(0, TEXT("多边形绘制模式：点击添加顶点，双击结束绘制"));
}

void CMainFrame::OnBasicText()
{
	// 设置文字绘制模式
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		// 清除所有其他绘制状态，确保画笔互不干扰
		pView->ResetPolygonDrawing();
		pView->isPainting = false;
		pView->isDrawingBezier = false;
		pView->isDrawingBSpline = false;
		pView->isDrawingSplineJoin = false;
		pView->curveControlPoints.clear();
		pView->m_bSelectMode = false;
		
		// 设置文字绘制模式
		pView->isWriting = true;
		// 可以弹出对话框让用户输入文字
		AfxMessageBox(TEXT("请在下拉框或设置面板中输入要绘制的文字，然后在画布上点击放置文字"));
		pView->Invalidate();
	}
	m_wndStatusBar.SetPaneText(0, TEXT("文字绘制模式"));
}

// 图形变换菜单处理函数
void CMainFrame::OnTransformBasicShape()
{
	// 显示镂空"魏"字
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		pView->showCoordinateSystem = true;
		// 重置"魏"字列表到初始状态（只保留原始位置，缩放因子为1.0，错切系数为0.0）
		pView->weiCharList.clear();
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		pView->hollowWeiOffset = CPoint(100, -300);  // 保持兼容性
		pView->Invalidate();  // 触发重绘
	}
	m_wndStatusBar.SetPaneText(0, TEXT("基本图形绘制：已显示坐标系和镂空'魏'字（第一象限）"));
}

void CMainFrame::OnTransformTranslate()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("平移变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出平移变换对话框
	TranslateDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}
		
		// 获取最后一个魏字的位置（用于计算新位置）
		CPoint lastOffset = pView->weiCharList.back().offset;
		
		// 计算新位置的偏移量
		CPoint newOffset;
		newOffset.x = lastOffset.x + (int)dlg.m_deltaX;
		newOffset.y = lastOffset.y + (int)dlg.m_deltaY;
		
		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 添加新的镂空魏字（新位置，使用随机颜色，镂空效果，保持缩放和错切系数为默认值）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(newOffset, randomColor, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		
		// 更新hollowWeiOffset以保持兼容性（指向最后一个位置）
		pView->hollowWeiOffset = newOffset;
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("平移变换完成：Δx=%.2f, Δy=%.2f，已添加新位置镂空魏字（颜色：RGB(%d,%d,%d)）"), 
			dlg.m_deltaX, dlg.m_deltaY, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

void CMainFrame::OnTransformScale()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("比例变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出比例变换对话框
	ScaleDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}
		
		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;
		
		// 新位置保持在原始位置（缩放变换不改变位置，只改变大小）
		CPoint newOffset = originalOffset;
		
		// 应用新的缩放因子（相对于原始大小）
		double newScaleX = dlg.m_sx;
		double newScaleY = dlg.m_sy;
		
		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 添加新的缩放魏字（新位置，使用随机颜色，应用缩放，错切系数为0）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(newOffset, randomColor, false, newScaleX, newScaleY, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("比例变换完成：sx=%.2f, sy=%.2f，已添加缩放魏字（颜色：RGB(%d,%d,%d)）"), 
			dlg.m_sx, dlg.m_sy, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

void CMainFrame::OnTransformShear()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("错切变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出错切变换对话框
	ShearDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}
		
		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;
		
		// 新位置保持在原始位置（错切变换不改变位置，只改变形状）
		CPoint newOffset = originalOffset;
		
		// 应用新的错切系数
		double newShearX = dlg.m_shx;
		double newShearY = dlg.m_shy;
		
		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 添加新的错切魏字（新位置，使用随机颜色，应用错切，缩放因子为1.0，始终以原图形中心为错切中心）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(newOffset, randomColor, false, 1.0, 1.0, newShearX, newShearY, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("错切变换完成：shx=%.2f, shy=%.2f（以原图形中心为中心），已添加错切魏字（颜色：RGB(%d,%d,%d)）"), 
			dlg.m_shx, dlg.m_shy, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

void CMainFrame::OnTransformReflect()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("对称变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出对称变换对话框
	ReflectDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}
		
		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;
		
		// 应用对称变换参数
		double reflectA = dlg.m_a;
		double reflectB = dlg.m_b;
		double reflectC = dlg.m_c;
		
		// 计算对称变换后的offset
		// 对于点 (x, y)，关于直线 ax + by + c = 0 的对称点：
		// x' = x - 2a(ax + by + c) / (a² + b²)
		// y' = y - 2b(ax + by + c) / (a² + b²)
		double denom = reflectA * reflectA + reflectB * reflectB;
		if (denom != 0.0)
		{
			double factor = 2.0 / denom;
			double x = originalOffset.x;
			double y = originalOffset.y;
			double newX = x - factor * reflectA * (reflectA * x + reflectB * y + reflectC);
			double newY = y - factor * reflectB * (reflectA * x + reflectB * y + reflectC);
			// 新的offset保持原始位置，但应用对称变换（通过变换矩阵实现）
			// 注意：我们仍然使用原始的offset，因为对称变换是通过世界坐标变换矩阵实现的
		}
		
		// 新位置保持在原始位置（对称变换通过世界坐标变换矩阵实现，不改变offset）
		CPoint newOffset = originalOffset;
		
		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 添加新的对称变换魏字（新位置，使用随机颜色，应用对称变换）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(newOffset, randomColor, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, reflectA, reflectB, reflectC, true, 0.0, false, false, 0.0, 0.0));
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("对称变换完成：直线方程 %.2fx + %.2fy + %.2f = 0，已添加对称魏字（颜色：RGB(%d,%d,%d)）"), 
			dlg.m_a, dlg.m_b, dlg.m_c, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

void CMainFrame::OnTransformRotate()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("旋转变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出旋转变换对话框
	RotateDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}
		
		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;
		
		// 新位置保持在原始位置（旋转变换通过世界坐标变换矩阵实现，不改变offset）
		CPoint newOffset = originalOffset;
		
		// 应用旋转角度（已经是弧度）
		double rotateAngle = dlg.m_angle;
		
		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 添加新的旋转变换魏字（新位置，使用随机颜色，应用旋转变换）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(newOffset, randomColor, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, rotateAngle, true, false, 0.0, 0.0));
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("旋转变换完成：角度=%.2f度，已添加旋转魏字（颜色：RGB(%d,%d,%d)）"),
			dlg.m_angleDegrees, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

// 复合平移变换：第一次基于原图，第二次基于第一次变换后的图形
void CMainFrame::OnTransformCompositeTranslate()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;

	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("复合平移变换：请先显示坐标系和镂空'魏'字"));
		return;
	}

	// 弹出复合平移变换对话框
	CompositeTranslateDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}

		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;

		// 第一次平移：基于原图
		CPoint firstOffset;
		firstOffset.x = originalOffset.x + (int)dlg.m_deltaX1;
		firstOffset.y = originalOffset.y + (int)dlg.m_deltaY1;

		// 第二次平移：基于第一次变换后的图形
		CPoint secondOffset;
		secondOffset.x = firstOffset.x + (int)dlg.m_deltaX2;
		secondOffset.y = firstOffset.y + (int)dlg.m_deltaY2;

		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());

		// 第一次变换的随机颜色
		int r1 = rand() % 256;
		int g1 = rand() % 256;
		int b1 = rand() % 256;
		if (r1 < 128 && g1 < 128 && b1 < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r1 = 128 + rand() % 128;
			else if (idx == 1) g1 = 128 + rand() % 128;
			else b1 = 128 + rand() % 128;
		}
		COLORREF randomColor1 = RGB(r1, g1, b1);

		// 第二次变换的随机颜色
		int r2 = rand() % 256;
		int g2 = rand() % 256;
		int b2 = rand() % 256;
		if (r2 < 128 && g2 < 128 && b2 < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r2 = 128 + rand() % 128;
			else if (idx == 1) g2 = 128 + rand() % 128;
			else b2 = 128 + rand() % 128;
		}
		COLORREF randomColor2 = RGB(r2, g2, b2);

		// 添加第一次变换的魏字（基于原图）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			firstOffset, randomColor1, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));

		// 添加第二次变换的魏字（基于第一次变换后的图形）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			secondOffset, randomColor2, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));

		// 触发重绘
		pView->Invalidate();

		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("复合平移变换完成：第一次(Δx=%.2f, Δy=%.2f, RGB(%d,%d,%d))，第二次(Δx=%.2f, Δy=%.2f, RGB(%d,%d,%d))"),
			dlg.m_deltaX1, dlg.m_deltaY1, r1, g1, b1,
			dlg.m_deltaX2, dlg.m_deltaY2, r2, g2, b2);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

// 复合比例变换：第一次基于原图，第二次基于第一次变换后的图形
void CMainFrame::OnTransformCompositeScale()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;

	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("复合比例变换：请先显示坐标系和镂空'魏'字"));
		return;
	}

	// 弹出复合比例变换对话框
	CompositeScaleDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}

		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;

		// 第一次比例变换：基于原图（位置不变，只改变大小）
		CPoint firstOffset = originalOffset;

		// 第二次比例变换：基于第一次变换后的图形（位置不变，只改变大小）
		CPoint secondOffset = originalOffset;

		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());

		// 第一次变换的随机颜色
		int r1 = rand() % 256;
		int g1 = rand() % 256;
		int b1 = rand() % 256;
		if (r1 < 128 && g1 < 128 && b1 < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r1 = 128 + rand() % 128;
			else if (idx == 1) g1 = 128 + rand() % 128;
			else b1 = 128 + rand() % 128;
		}
		COLORREF randomColor1 = RGB(r1, g1, b1);

		// 第二次变换的随机颜色
		int r2 = rand() % 256;
		int g2 = rand() % 256;
		int b2 = rand() % 256;
		if (r2 < 128 && g2 < 128 && b2 < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r2 = 128 + rand() % 128;
			else if (idx == 1) g2 = 128 + rand() % 128;
			else b2 = 128 + rand() % 128;
		}
		COLORREF randomColor2 = RGB(r2, g2, b2);

		// 计算复合缩放因子（第二次基于第一次变换后的图形）
		// 如果第一次缩放为S1，第二次缩放为S2，则复合缩放为S1*S2
		double compositeScaleX = dlg.m_scaleX1 * dlg.m_scaleX2;
		double compositeScaleY = dlg.m_scaleY1 * dlg.m_scaleY2;

		// 添加第一次变换的魏字（基于原图）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			firstOffset, randomColor1, false, dlg.m_scaleX1, dlg.m_scaleY1, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));

		// 添加第二次变换的魏字（基于第一次变换后的图形，使用复合缩放因子）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			secondOffset, randomColor2, false, compositeScaleX, compositeScaleY, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));

		// 触发重绘
		pView->Invalidate();

		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("复合比例变换完成：第一次(Sx=%.2f, Sy=%.2f, RGB(%d,%d,%d))，第二次(Sx=%.2f, Sy=%.2f, RGB(%d,%d,%d))"),
			dlg.m_scaleX1, dlg.m_scaleY1, r1, g1, b1,
			compositeScaleX, compositeScaleY, r2, g2, b2);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

// 复合旋转变换：第一次基于原图，第二次基于第一次变换后的图形
void CMainFrame::OnTransformCompositeRotate()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;

	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("复合旋转变换：请先显示坐标系和镂空'魏'字"));
		return;
	}

	// 弹出复合旋转变换对话框
	CompositeRotateDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}

		// 获取原始魏字的位置（第一个，原始位置）
		CPoint originalOffset = pView->weiCharList[0].offset;

		// 第一次旋转变换：基于原图（位置不变，只旋转）
		CPoint firstOffset = originalOffset;

		// 第二次旋转变换：基于第一次变换后的图形（位置不变，只旋转）
		CPoint secondOffset = originalOffset;

		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());

		// 第一次变换的随机颜色
		int r1 = rand() % 256;
		int g1 = rand() % 256;
		int b1 = rand() % 256;
		if (r1 < 128 && g1 < 128 && b1 < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r1 = 128 + rand() % 128;
			else if (idx == 1) g1 = 128 + rand() % 128;
			else b1 = 128 + rand() % 128;
		}
		COLORREF randomColor1 = RGB(r1, g1, b1);

		// 第二次变换的随机颜色
		int r2 = rand() % 256;
		int g2 = rand() % 256;
		int b2 = rand() % 256;
		if (r2 < 128 && g2 < 128 && b2 < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r2 = 128 + rand() % 128;
			else if (idx == 1) g2 = 128 + rand() % 128;
			else b2 = 128 + rand() % 128;
		}
		COLORREF randomColor2 = RGB(r2, g2, b2);

		// 计算复合旋转角度（第二次基于第一次变换后的图形）
		// 如果第一次旋转为θ1，第二次旋转为θ2，则复合旋转为θ1+θ2
		double compositeAngle = dlg.m_angle1 + dlg.m_angle2;

		// 添加第一次变换的魏字（基于原图）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			firstOffset, randomColor1, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, dlg.m_angle1, true, false, 0.0, 0.0));

		// 添加第二次变换的魏字（基于第一次变换后的图形，使用复合旋转角度）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			secondOffset, randomColor2, false, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, compositeAngle, true, false, 0.0, 0.0));

		// 触发重绘
		pView->Invalidate();

		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("复合旋转变换完成：第一次(%.2f度, RGB(%d,%d,%d))，第二次(%.2f度, RGB(%d,%d,%d))"),
			dlg.m_angleDegrees1, r1, g1, b1,
			dlg.m_angleDegrees1 + dlg.m_angleDegrees2, r2, g2, b2);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

void CMainFrame::OnTransformArbitraryPoint()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("相对参考点旋转变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出参考点旋转变换对话框
	RefPointTransformDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
		}
		
		// 获取最后一个魏字的位置（保持位置不变，只应用旋转）
		CPoint newOffset = pView->weiCharList.back().offset;
		
		// 生成随机颜色（确保颜色足够鲜艳）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 获取旋转参数和参考点坐标
		double rotateAngle = dlg.m_rotateAngle;
		double refPointX = dlg.m_refPointX;
		double refPointY = dlg.m_refPointY;
		
		// 添加新的参考点旋转变换魏字（只应用旋转，其他变换参数使用默认值）
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			newOffset, randomColor, false, 
			1.0, 1.0,  // 缩放：1.0, 1.0（不变）
			0.0, 0.0, false, 0.0, 0.0,  // 错切：不使用
			0.0, 0.0, 0.0, false,  // 对称：不使用
			rotateAngle, true,  // 旋转：使用输入的角度
			true, refPointX, refPointY  // 使用参考点
		));
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("相对参考点旋转变换完成：参考点(%.2f, %.2f)，旋转角度=%.2f度，已添加变换魏字（颜色：RGB(%d,%d,%d)）"), 
			refPointX, refPointY, dlg.m_rotateAngleDegrees, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

void CMainFrame::OnTransformArbitraryDir()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("相对任意方向拉升变换：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出任意方向拉升变换对话框
	ArbitraryDirTransformDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		// 确保魏字列表不为空
		if (pView->weiCharList.empty())
		{
			pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0, false, 0.0, 0.0, 0.0, 1.0));
		}
		
		// 获取最后一个魏字的位置
		// 注意：拉升变换会改变图形形状，但为了与原图形区分，我们保持相同的位置
		// 拉升变换通过变换矩阵实现，不需要改变offset
		CPoint newOffset = pView->weiCharList.back().offset;
		
		// 生成随机颜色（确保颜色足够鲜艳，与原图形区分）
		srand((unsigned int)time(NULL) + (unsigned int)pView->weiCharList.size());
		int r = rand() % 256;
		int g = rand() % 256;
		int b = rand() % 256;
		// 确保颜色不会太暗（至少有一个分量大于128）
		if (r < 128 && g < 128 && b < 128)
		{
			int idx = rand() % 3;
			if (idx == 0) r = 128 + rand() % 128;
			else if (idx == 1) g = 128 + rand() % 128;
			else b = 128 + rand() % 128;
		}
		COLORREF randomColor = RGB(r, g, b);
		
		// 获取拉升参数
		double dirStretchA = dlg.m_a;
		double dirStretchB = dlg.m_b;
		double dirStretchC = dlg.m_c;
		double dirStretchFactor = dlg.m_stretchFactor;
		
		// 添加新的任意方向拉升变换魏字
		pView->weiCharList.push_back(CMFCPaintView::WeiCharInfo(
			newOffset, randomColor, false, 
			1.0, 1.0,  // 缩放：1.0, 1.0（不变）
			0.0, 0.0, false, 0.0, 0.0,  // 错切：不使用
			0.0, 0.0, 0.0, false,  // 对称：不使用
			0.0, false,  // 旋转：不使用
			false, 0.0, 0.0,  // 参考点：不使用
			true, dirStretchA, dirStretchB, dirStretchC, dirStretchFactor  // 沿任意方向拉升
		));
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		CString statusText;
		statusText.Format(TEXT("相对任意方向拉升变换完成：直线方程 %.2fx + %.2fy + %.2f = 0，拉升系数=%.2f，已添加变换魏字（颜色：RGB(%d,%d,%d)）"), 
			dirStretchA, dirStretchB, dirStretchC, dirStretchFactor, r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
}

// 自由曲线绘制菜单处理函数（暂时为空实现）
void CMainFrame::OnCurveBezier()
{
	// 重置Shape_Type，确保曲线绘制模式不被其他绘图模式干扰
	Shape_Type = 0;
	
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		// 清除其他绘制状态
		pView->isPainting = false;
		pView->isWriting = false;
		pView->ResetPolygonDrawing();
		pView->isDrawingBSpline = false;
		pView->isDrawingSplineJoin = false;
		pView->m_bSelectMode = false;
		
		// 设置Bezier曲线绘制模式
		pView->isDrawingBezier = true;
		pView->curveControlPoints.clear();
		pView->currentCurveType = 0;
		
		pView->Invalidate();
	}
	m_wndStatusBar.SetPaneText(0, TEXT("Bezier曲线绘制模式：点击添加控制点，双击结束绘制（至少需要6个控制点）"));
}

void CMainFrame::OnCurveBSpline()
{
	// 重置Shape_Type，确保曲线绘制模式不被其他绘图模式干扰
	Shape_Type = 0;
	
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		// 清除其他绘制状态
		pView->isPainting = false;
		pView->isWriting = false;
		pView->ResetPolygonDrawing();
		pView->isDrawingBezier = false;
		pView->isDrawingSplineJoin = false;
		pView->m_bSelectMode = false;
		
		// 设置B样条曲线绘制模式
		pView->isDrawingBSpline = true;
		pView->curveControlPoints.clear();
		pView->currentCurveType = 1;
		
		pView->Invalidate();
	}
	m_wndStatusBar.SetPaneText(0, TEXT("B样条曲线绘制模式：点击添加控制点，双击结束绘制（至少需要6个控制点，5次）"));
}

void CMainFrame::OnCurveSpline()
{
	// 重置Shape_Type，确保曲线绘制模式不被其他绘图模式干扰
	Shape_Type = 0;
	
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView != nullptr)
	{
		// 清除其他绘制状态
		pView->isPainting = false;
		pView->isWriting = false;
		pView->ResetPolygonDrawing();
		pView->isDrawingBezier = false;
		pView->isDrawingBSpline = false;
		pView->m_bSelectMode = false;
		
		// 设置曲线拼接模式
		pView->isDrawingSplineJoin = true;
		pView->curveControlPoints.clear();
		pView->splineSegments.clear();
		pView->splineSegmentDegrees.clear();
		pView->splineSegmentColors.clear();
		pView->currentCurveType = 2;
		
		pView->Invalidate();
	}
	m_wndStatusBar.SetPaneText(0, TEXT("曲线拼接模式：点击添加控制点，双击完成当前段，继续添加下一段，按ESC结束拼接"));
}

// 图形裁剪菜单处理函数
void CMainFrame::OnClipLine()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 重置裁剪状态，开始新的裁剪流程
	pView->ResetLineClipping();
	pView->isClippingLine = true;
	pView->hasLineToClip = false;
	pView->hasClipResult = false;
	
	// 清除其他绘制状态
	pView->isPainting = false;
	pView->isWriting = false;
	pView->ResetPolygonDrawing();
	pView->isDrawingBezier = false;
	pView->isDrawingBSpline = false;
	pView->isDrawingSplineJoin = false;
	pView->curveControlPoints.clear();
	pView->m_bSelectMode = false;
	
	// 触发重绘
	pView->Invalidate();
	
	// 更新状态栏
	m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪模式：首先点击确定待裁剪直线的起点和终点，然后点击确定裁剪窗口（双击结束）"));
}

void CMainFrame::OnClipPolygon()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 重置裁剪状态，开始新的裁剪流程
	pView->ResetPolygonClipping();
	pView->isClippingPolygon = true;
	pView->hasPolygonToClip = false;
	pView->hasPolygonClipResult = false;
	
	// 清除其他绘制状态
	pView->isPainting = false;
	pView->isWriting = false;
	pView->ResetPolygonDrawing();
	pView->isDrawingBezier = false;
	pView->isDrawingBSpline = false;
	pView->isDrawingSplineJoin = false;
	pView->curveControlPoints.clear();
	pView->m_bSelectMode = false;
	pView->isClippingLine = false;  // 确保直线裁剪模式关闭
	
	// 触发重绘
	pView->Invalidate();
	
	// 更新状态栏
	m_wndStatusBar.SetPaneText(0, TEXT("多边形裁剪模式：首先点击确定多边形顶点（至少3个），双击结束绘制多边形，然后点击确定裁剪窗口"));
}

// 图形填充菜单处理函数
void CMainFrame::OnFillShape()
{
	CMFCPaintView* pView = dynamic_cast<CMFCPaintView*>(GetUpPane());
	if (pView == nullptr)
		return;
	
	// 检查是否已显示坐标系和镂空"魏"字
	if (!pView->showCoordinateSystem)
	{
		MessageBox(TEXT("请先点击\"图形变换\"→\"基本图形绘制\"显示坐标系和镂空'魏'字！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		m_wndStatusBar.SetPaneText(0, TEXT("图形填充：请先显示坐标系和镂空'魏'字"));
		return;
	}
	
	// 弹出颜色选择对话框
	CColorDialog colorDlg(pView->selectedFillColor, CC_FULLOPEN | CC_RGBINIT, this);
	if (colorDlg.DoModal() == IDOK)
	{
		// 获取选择的颜色
		pView->selectedFillColor = colorDlg.GetColor();
		pView->isFillingWei = true;
		
		// 清除其他绘制状态
		pView->isPainting = false;
		pView->isWriting = false;
		pView->ResetPolygonDrawing();
		pView->isDrawingBezier = false;
		pView->isDrawingBSpline = false;
		pView->isDrawingSplineJoin = false;
		pView->curveControlPoints.clear();
		pView->m_bSelectMode = false;
		pView->isClippingLine = false;
		pView->isClippingPolygon = false;
		
		// 触发重绘
		pView->Invalidate();
		
		// 更新状态栏
		int r = GetRValue(pView->selectedFillColor);
		int g = GetGValue(pView->selectedFillColor);
		int b = GetBValue(pView->selectedFillColor);
		CString statusText;
		statusText.Format(TEXT("图形填充模式：已选择填充颜色 RGB(%d,%d,%d)，请在画布上点击要填充的'魏'字"), r, g, b);
		m_wndStatusBar.SetPaneText(0, statusText);
	}
	else
	{
		// 用户取消了颜色选择，不启用填充模式
		pView->isFillingWei = false;
		m_wndStatusBar.SetPaneText(0, TEXT("图形填充：已取消"));
	}
}

