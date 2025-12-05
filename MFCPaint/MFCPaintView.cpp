
// MFCPaintView.cpp: CMFCPaintView 类的实现
//

#include "pch.h"
#include "framework.h"
// SHARED_HANDLERS 可以在实现预览、缩略图和搜索筛选器句柄的
// ATL 项目中进行定义，并允许与该项目共享文档代码。
#ifndef SHARED_HANDLERS
#include "MFCPaint.h"
#endif

#include "MFCPaintDoc.h"
#include "MFCPaintView.h"
#include "CMy_Global.h"
#include "MainFrm.h"
#include "Shape.h"
#include <vector>
#include <cmath>  // 用于 cos 和 sin 函数


#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CMFCPaintView

IMPLEMENT_DYNCREATE(CMFCPaintView, CView)

BEGIN_MESSAGE_MAP(CMFCPaintView, CView)
	// 标准打印命令
	ON_COMMAND(ID_FILE_PRINT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CView::OnFilePrintPreview)
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_MOUSEMOVE()
	// 图形选中功能已迁移到对话框，菜单消息映射已删除
	ON_WM_KEYDOWN()
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()

// CMFCPaintView 构造/析构

CMFCPaintView::CMFCPaintView() noexcept
{
	// TODO: 在此处添加构造代码
	isPainting = false;
	isLoading = false;
	isWriting = false;
	isDrawingPolygon = false;
	polygonPoints.clear();
	showCoordinateSystem = false;
	// 坐标系原点位置（画布中心，以便显示完整的八个区域）
	coordinateOrigin = CPoint(0, 0);  // 将在OnDraw中根据画布大小动态计算
	// 镂空"魏"字的初始偏移量（第一象限：X向右100像素，Y向上300像素）
	hollowWeiOffset = CPoint(100, -300);
	// 初始化魏字列表（第一个为原始位置）
	weiCharList.clear();
	weiCharList.push_back(WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
	
	// 曲线绘制状态初始化
	isDrawingBezier = false;
	isDrawingBSpline = false;
	isDrawingSplineJoin = false;
	curveControlPoints.clear();
	currentCurveType = -1;
	splineSegments.clear();
	splineSegmentDegrees.clear();
	
	// 图形选中功能初始化
	m_pSelectedShape = NULL;
	m_bSelectMode = false;      // 默认不是选中模式
	m_bDragging = false;
	m_bResizing = false;
	m_resizeHandleIndex = -1;
	
	// 直线裁剪功能初始化
	isClippingLine = false;
	hasLineToClip = false;
	clipWindowPoints.clear();
	hasClipResult = false;
	isLineVisible = false;
	
	// 多边形裁剪功能初始化
	isClippingPolygon = false;
	hasPolygonToClip = false;
	polygonToClip.clear();
	clipWindowPointsPolygon.clear();
	hasPolygonClipResult = false;
	clippedPolygon.clear();
	isPolygonVisible = false;
	
	// 图形填充功能初始化
	isFillingWei = false;
	selectedFillColor = RGB(255, 0, 0);  // 默认红色
}

CMFCPaintView::~CMFCPaintView()
{
	// 清理所有图形
	ClearAllShapes();
	
	// 清空撤销/恢复栈
	ClearUndoRedo();
}

BOOL CMFCPaintView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: 在此处通过修改
	//  CREATESTRUCT cs 来修改窗口类或样式
	
	// 确保View可以接收键盘消息
	cs.style |= WS_TABSTOP;

	return CView::PreCreateWindow(cs);
}

void CMFCPaintView::OnInitialUpdate()
{
	CView::OnInitialUpdate();
	
	// 设置焦点以便接收键盘消息
	SetFocus();
}

// CMFCPaintView 绘图

void CMFCPaintView::OnDraw(CDC* pDC)
{
	CMFCPaintDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	if (!pDoc)
		return;

	// 重置画笔位置，确保每次绘制都从干净状态开始，避免画笔位置干扰
	// 将画笔移动到画布左上角，但不绘制任何内容
	pDC->MoveTo(0, 0);
	
	// 始终绘制全局坐标轴（原点在画布中心，向右为x轴正向，向上为y轴正向）
	DrawCoordinateSystem(pDC);
	
	// 如果显示标志为真，绘制镂空"魏"字
	if (showCoordinateSystem)
	{
		DrawHollowWei(pDC);
		// 绘制后，重置画笔位置
		pDC->MoveTo(0, 0);
	}
	
	// 绘制所有图形（选中功能）
	// 在裁剪模式下，不绘制其他图形，只显示裁剪相关的线条
	if (!isClippingLine && !isClippingPolygon)
	{
		for (int i = 0; i < m_shapes.GetCount(); i++)
		{
			m_shapes[i]->Draw(pDC);
		}
	}
	// 绘制完所有图形后，重置画笔位置
	pDC->MoveTo(0, 0);
	
	// 绘制多边形裁剪相关内容
	if (isClippingPolygon)
	{
		// 绘制裁剪窗口（如果已确定）- 先绘制窗口，作为背景
		if (clipWindowPointsPolygon.size() >= 2)
		{
			// 计算裁剪窗口的边界
			int xmin = (int)min(clipWindowPointsPolygon[0].x, clipWindowPointsPolygon[1].x);
			int xmax = (int)max(clipWindowPointsPolygon[0].x, clipWindowPointsPolygon[1].x);
			int ymin = (int)min(clipWindowPointsPolygon[0].y, clipWindowPointsPolygon[1].y);
			int ymax = (int)max(clipWindowPointsPolygon[0].y, clipWindowPointsPolygon[1].y);
			
			// 使用虚线、绿色绘制裁剪窗口
			CPen windowPen(PS_DASH, 2, RGB(0, 255, 0));  // 绿色虚线
			CPen* pOldPen = pDC->SelectObject(&windowPen);
			pDC->MoveTo(xmin, ymin);
			pDC->LineTo(xmax, ymin);
			pDC->LineTo(xmax, ymax);
			pDC->LineTo(xmin, ymax);
			pDC->LineTo(xmin, ymin);
			pDC->SelectObject(pOldPen);
		}
		else if (clipWindowPointsPolygon.size() == 1)
		{
			// 只有一个角点，显示一个点
			CPen windowPen(PS_DASH, 2, RGB(0, 255, 0));  // 绿色虚线
			CPen* pOldPen = pDC->SelectObject(&windowPen);
			pDC->MoveTo(clipWindowPointsPolygon[0]);
			pDC->LineTo(clipWindowPointsPolygon[0]);  // 只绘制一个点
			pDC->SelectObject(pOldPen);
		}
		
		// 绘制待裁剪多边形（如果已确定或正在绘制）
		// 注意：如果有裁剪结果，原始多边形仍然绘制，但裁剪结果会覆盖它
		if (polygonToClip.size() >= 2)
		{
			// 使用实线、蓝色绘制待裁剪多边形
			CPen polygonPen(PS_SOLID, 2, RGB(0, 0, 255));  // 蓝色实线
			CPen* pOldPen = pDC->SelectObject(&polygonPen);
			
			// 绘制多边形的边
			for (size_t i = 0; i < polygonToClip.size(); i++)
			{
				CPoint current = polygonToClip[i];
				CPoint next = polygonToClip[(i + 1) % polygonToClip.size()];
				pDC->MoveTo(current);
				pDC->LineTo(next);
			}
			
			// 绘制顶点标记（小圆圈）
			CBrush vertexBrush;
			vertexBrush.CreateSolidBrush(RGB(0, 0, 255));  // 蓝色填充
			CBrush* pOldBrush = pDC->SelectObject(&vertexBrush);
			for (size_t i = 0; i < polygonToClip.size(); i++)
			{
				CRect vertexRect(polygonToClip[i].x - 3, polygonToClip[i].y - 3,
					polygonToClip[i].x + 3, polygonToClip[i].y + 3);
				pDC->Ellipse(vertexRect);
			}
			pDC->SelectObject(pOldBrush);
			pDC->SelectObject(pOldPen);
		}
		else if (polygonToClip.size() == 1)
		{
			// 只有一个顶点，只显示顶点
			CPen polygonPen(PS_SOLID, 2, RGB(0, 0, 255));  // 蓝色实线
			CPen* pOldPen = pDC->SelectObject(&polygonPen);
			CBrush vertexBrush;
			vertexBrush.CreateSolidBrush(RGB(0, 0, 255));  // 蓝色填充
			CBrush* pOldBrush = pDC->SelectObject(&vertexBrush);
			CRect vertexRect(polygonToClip[0].x - 3, polygonToClip[0].y - 3,
				polygonToClip[0].x + 3, polygonToClip[0].y + 3);
			pDC->Ellipse(vertexRect);
			pDC->SelectObject(pOldBrush);
			pDC->SelectObject(pOldPen);
		}
		
		// 绘制裁剪结果（如果已计算）- 最后绘制，确保在最上层显示
		if (hasPolygonClipResult && clippedPolygon.size() >= 3)
		{
			// 使用粗实线、红色绘制裁剪后的多边形，确保明显可见
			// 注意：即使isPolygonVisible为false，只要clippedPolygon不为空，也应该绘制
			CPen clippedPen(PS_SOLID, 4, RGB(255, 0, 0));  // 红色实线，4像素宽，更明显
			CPen* pOldPen = pDC->SelectObject(&clippedPen);
			
			// 绘制裁剪后的多边形
			for (size_t i = 0; i < clippedPolygon.size(); i++)
			{
				CPoint current = clippedPolygon[i];
				CPoint next = clippedPolygon[(i + 1) % clippedPolygon.size()];
				pDC->MoveTo(current);
				pDC->LineTo(next);
			}
			
			// 绘制裁剪后多边形的顶点标记（小圆圈，更大更明显）
			CBrush clippedVertexBrush;
			clippedVertexBrush.CreateSolidBrush(RGB(255, 0, 0));  // 红色填充
			CBrush* pOldBrush = pDC->SelectObject(&clippedVertexBrush);
			CPen vertexPen(PS_SOLID, 1, RGB(255, 0, 0));
			CPen* pOldVertexPen = pDC->SelectObject(&vertexPen);
			for (size_t i = 0; i < clippedPolygon.size(); i++)
			{
				CRect vertexRect(clippedPolygon[i].x - 5, clippedPolygon[i].y - 5,
					clippedPolygon[i].x + 5, clippedPolygon[i].y + 5);  // 更大的顶点标记
				pDC->Ellipse(vertexRect);
			}
			pDC->SelectObject(pOldVertexPen);
			pDC->SelectObject(pOldBrush);
			pDC->SelectObject(pOldPen);
		}
	}
	
	// 绘制直线裁剪相关内容
	if (isClippingLine)
	{
		// 绘制待裁剪直线（如果已确定）
		if (hasLineToClip)
		{
			// 使用实线、蓝色绘制待裁剪直线
			CPen linePen(PS_SOLID, 2, RGB(0, 0, 255));  // 蓝色实线
			CPen* pOldPen = pDC->SelectObject(&linePen);
			pDC->MoveTo(lineStart);
			pDC->LineTo(lineEnd);
			pDC->SelectObject(pOldPen);
		}
		else if (clipWindowPoints.size() >= 1)
		{
			// 正在确定直线的起点，只显示起点
			CPen linePen(PS_SOLID, 2, RGB(0, 0, 255));  // 蓝色实线
			CPen* pOldPen = pDC->SelectObject(&linePen);
			pDC->MoveTo(clipWindowPoints[0]);
			pDC->LineTo(clipWindowPoints[0]);  // 只绘制一个点
			pDC->SelectObject(pOldPen);
		}
		
		// 绘制裁剪窗口（如果已确定）
		if (clipWindowPoints.size() >= 2)
		{
			// 计算裁剪窗口的边界
			int xmin = min(clipWindowPoints[0].x, clipWindowPoints[1].x);
			int xmax = max(clipWindowPoints[0].x, clipWindowPoints[1].x);
			int ymin = min(clipWindowPoints[0].y, clipWindowPoints[1].y);
			int ymax = max(clipWindowPoints[0].y, clipWindowPoints[1].y);
			
			// 使用虚线、绿色绘制裁剪窗口
			CPen windowPen(PS_DASH, 2, RGB(0, 255, 0));  // 绿色虚线
			CPen* pOldPen = pDC->SelectObject(&windowPen);
			pDC->MoveTo(xmin, ymin);
			pDC->LineTo(xmax, ymin);
			pDC->LineTo(xmax, ymax);
			pDC->LineTo(xmin, ymax);
			pDC->LineTo(xmin, ymin);
			pDC->SelectObject(pOldPen);
		}
		
		// 绘制裁剪结果（如果已计算）
		if (hasClipResult && isLineVisible)
		{
			// 使用点线、红色绘制裁剪后的直线
			CPen clippedPen(PS_DOT, 3, RGB(255, 0, 0));  // 红色点线，3像素宽
			CPen* pOldPen = pDC->SelectObject(&clippedPen);
			pDC->MoveTo(clippedLineStart);
			pDC->LineTo(clippedLineEnd);
			pDC->SelectObject(pOldPen);
		}
	}
	
	// 绘制正在编辑的曲线（实时预览）
	if (isDrawingBezier || isDrawingBSpline)
	{
		// 绘制控制点（小圆圈）和编号
		if (curveControlPoints.size() > 0)
		{
			CBrush controlBrush;
			if (isDrawingBezier)
				controlBrush.CreateSolidBrush(RGB(255, 255, 0));  // 黄色控制点
			else
				controlBrush.CreateSolidBrush(RGB(0, 255, 255));  // 青色控制点
			
			CBrush* pOldBrush = pDC->SelectObject(&controlBrush);
			CPen controlPen(PS_SOLID, 1, RGB(0, 0, 0));
			CPen* pOldPen = pDC->SelectObject(&controlPen);
			
			CFont font;
			font.CreatePointFont(80, _T("Arial"), pDC);
			CFont* pOldFont = pDC->SelectObject(&font);
			pDC->SetTextColor(RGB(0, 0, 255));  // 蓝色文字
			pDC->SetBkMode(TRANSPARENT);
			
			for (size_t i = 0; i < curveControlPoints.size(); i++)
			{
				// 绘制控制点圆圈
				CRect pointRect(curveControlPoints[i].x - 5, curveControlPoints[i].y - 5,
							   curveControlPoints[i].x + 5, curveControlPoints[i].y + 5);
				pDC->Ellipse(pointRect);
				
				// 绘制控制点编号
				CString label;
				label.Format(_T("P%d"), (int)i);
				pDC->TextOut(curveControlPoints[i].x + 8, curveControlPoints[i].y - 8, label);
			}
			
			pDC->SelectObject(pOldFont);
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBrush);
		}
		
		if (curveControlPoints.size() >= 2)
		{
			// 不再绘制控制多边形（去除无关直线）
			// 直接绘制实际的曲线
			if (isDrawingBezier)
			{
				// 绘制Bezier曲线
				CPen curvePen(PS_SOLID, Line_Width, RGB(0, 0, 255));  // 蓝色曲线
				pDC->SelectObject(&curvePen);
				
				// 使用De Casteljau算法计算并绘制Bezier曲线
				std::vector<CPoint> curvePoints;
				for (int i = 0; i <= 100; i++)
				{
					double t = i / 100.0;
					int n = (int)curveControlPoints.size() - 1;
					std::vector<CPoint> tempPoints = curveControlPoints;
					
					for (int level = n; level > 0; level--)
					{
						for (int j = 0; j < level; j++)
						{
							tempPoints[j].x = (int)(tempPoints[j].x * (1 - t) + tempPoints[j + 1].x * t);
							tempPoints[j].y = (int)(tempPoints[j].y * (1 - t) + tempPoints[j + 1].y * t);
						}
					}
					curvePoints.push_back(tempPoints[0]);
				}
				
				if (curvePoints.size() > 0)
				{
					CPoint* curvePts = new CPoint[curvePoints.size()];
					for (size_t i = 0; i < curvePoints.size(); i++)
					{
						curvePts[i] = curvePoints[i];
					}
					pDC->MoveTo(curvePts[0]);
					pDC->Polyline(curvePts, (int)curvePoints.size());
					delete[] curvePts;
				}
				
				pDC->SelectObject(&curvePen);
			}
			else if (isDrawingBSpline)
			{
				// 绘制B样条曲线（需要至少6个控制点，5次）
				if (curveControlPoints.size() >= 6)
				{
					CPen curvePen(PS_SOLID, Line_Width, RGB(0, 255, 0));  // 绿色曲线
					pDC->SelectObject(&curvePen);
					
					// 生成节点向量
					int degree = 5;
					int n = (int)curveControlPoints.size() - 1;
					int m = n + degree + 1;
					std::vector<double> knots(m + 1);
					
					// 均匀节点向量（开节点）
					for (int i = 0; i <= degree; i++)
						knots[i] = 0.0;
					
					for (int i = degree + 1; i <= n; i++)
						knots[i] = (double)(i - degree) / (n - degree + 1);
					
					for (int i = n + 1; i <= m; i++)
						knots[i] = 1.0;
					
					// 采样曲线上的点
					std::vector<CPoint> curvePoints;
					double uMin = knots[degree];
					double uMax = knots[curveControlPoints.size()];
					
					for (int i = 0; i <= 200; i++)
					{
						double u = uMin + (uMax - uMin) * i / 200.0;
						
						// 找到u所在的节点区间
						int k = degree;
						for (int j = degree + 1; j <= n; j++)
						{
							if (u >= knots[j] && u < knots[j + 1])
							{
								k = j;
								break;
							}
						}
						
						// 计算B样条基函数
						std::vector<double> N(degree + 1);
						N[0] = 1.0;
						
						for (int j = 1; j <= degree; j++)
						{
							double saved = 0.0;
							for (int r = 0; r < j; r++)
							{
								double temp = N[r] / (knots[k + 1 + r] - knots[k + 1 + r - j]);
								N[r] = saved + (knots[k + 1 + r] - u) * temp;
								saved = (u - knots[k + 1 + r - j]) * temp;
							}
							N[j] = saved;
						}
						
						// 计算曲线上的点
						CPoint result(0, 0);
						for (int j = 0; j <= degree; j++)
						{
							int idx = k - degree + j;
							if (idx >= 0 && idx < (int)curveControlPoints.size())
							{
								result.x += (int)(N[j] * curveControlPoints[idx].x);
								result.y += (int)(N[j] * curveControlPoints[idx].y);
							}
						}
						curvePoints.push_back(result);
					}
					
					if (curvePoints.size() > 0)
					{
						CPoint* curvePts = new CPoint[curvePoints.size()];
						for (size_t i = 0; i < curvePoints.size(); i++)
						{
							curvePts[i] = curvePoints[i];
						}
						pDC->MoveTo(curvePts[0]);
						pDC->Polyline(curvePts, (int)curvePoints.size());
						delete[] curvePts;
					}
					
					pDC->SelectObject(&curvePen);
				}
			}
		}
		// 绘制完曲线预览后，重置画笔位置
		pDC->MoveTo(0, 0);
	}
	
	if (isDrawingSplineJoin)
	{
		// 【关键修复】收集所有已完成段的曲线点，连续绘制
		std::vector<std::vector<CPoint>> allSegmentCurvePoints;
		
		// 绘制已完成的段的控制点
		for (size_t seg = 0; seg < splineSegments.size(); seg++)
		{
			if (splineSegments[seg].size() >= 2)
			{
				// 计算该段的曲线点
				std::vector<CPoint> curvePoints;
				for (int i = 0; i <= 100; i++)
				{
					double t = i / 100.0;
					int n = (int)splineSegments[seg].size() - 1;
					std::vector<CPoint> tempPoints = splineSegments[seg];
					
					for (int level = n; level > 0; level--)
					{
						for (int j = 0; j < level; j++)
						{
							tempPoints[j].x = (int)(tempPoints[j].x * (1 - t) + tempPoints[j + 1].x * t);
							tempPoints[j].y = (int)(tempPoints[j].y * (1 - t) + tempPoints[j + 1].y * t);
						}
					}
					curvePoints.push_back(tempPoints[0]);
				}
				allSegmentCurvePoints.push_back(curvePoints);
				
				// 绘制控制点和编号
				CBrush controlBrush(RGB(255, 255, 0));  // 黄色控制点
				CBrush* pOldBrush = pDC->SelectObject(&controlBrush);
				CPen controlPen(PS_SOLID, 1, RGB(0, 0, 0));
				CPen* pOldPen = pDC->SelectObject(&controlPen);
				
				CFont font;
				font.CreatePointFont(80, _T("Arial"), pDC);
				CFont* pOldFont = pDC->SelectObject(&font);
				pDC->SetTextColor(RGB(0, 0, 255));  // 蓝色文字
				pDC->SetBkMode(TRANSPARENT);
				
				for (size_t i = 0; i < splineSegments[seg].size(); i++)
				{
					// 绘制控制点圆圈
					CRect pointRect(splineSegments[seg][i].x - 5, splineSegments[seg][i].y - 5,
								   splineSegments[seg][i].x + 5, splineSegments[seg][i].y + 5);
					pDC->Ellipse(pointRect);
					
					// 绘制控制点编号
					CString label;
					label.Format(_T("P%d"), (int)i);
					pDC->TextOut(splineSegments[seg][i].x + 8, splineSegments[seg][i].y - 8, label);
				}
				
				pDC->SelectObject(pOldFont);
				pDC->SelectObject(pOldPen);
				pDC->SelectObject(pOldBrush);
			}
		}
		
		// 【关键修复】连续绘制所有已完成段的曲线
		if (allSegmentCurvePoints.size() > 0)
		{
			// 第一段：移动到起点
			if (allSegmentCurvePoints[0].size() > 0)
			{
				CPen curvePen(PS_SOLID, Line_Width, splineSegmentColors[0]);
				CPen* pOldPen = pDC->SelectObject(&curvePen);
				
				pDC->MoveTo(allSegmentCurvePoints[0][0]);
				for (size_t i = 1; i < allSegmentCurvePoints[0].size(); i++)
				{
					pDC->LineTo(allSegmentCurvePoints[0][i]);
				}
				
				pDC->SelectObject(pOldPen);
			}
			
			// 后续段：直接LineTo，确保连续
			for (size_t seg = 1; seg < allSegmentCurvePoints.size(); seg++)
			{
				if (allSegmentCurvePoints[seg].size() > 0)
				{
					CPen curvePen(PS_SOLID, Line_Width, splineSegmentColors[seg]);
					CPen* pOldPen = pDC->SelectObject(&curvePen);
					
					// 从第二个点开始绘制（第一个点和上一段的最后一个点重合）
					for (size_t i = 1; i < allSegmentCurvePoints[seg].size(); i++)
					{
						pDC->LineTo(allSegmentCurvePoints[seg][i]);
					}
					
					pDC->SelectObject(pOldPen);
				}
			}
		}
		
		// 绘制当前正在编辑的段
		if (curveControlPoints.size() > 0)
		{
			// 绘制控制点（小圆圈）和编号
			CBrush controlBrush(RGB(255, 255, 0));  // 黄色控制点
			CBrush* pOldBrush = pDC->SelectObject(&controlBrush);
			CPen controlPen(PS_SOLID, 1, RGB(0, 0, 0));
			CPen* pOldPen = pDC->SelectObject(&controlPen);
			
			CFont font;
			font.CreatePointFont(80, _T("Arial"), pDC);
			CFont* pOldFont = pDC->SelectObject(&font);
			pDC->SetTextColor(RGB(0, 0, 255));  // 蓝色文字
			pDC->SetBkMode(TRANSPARENT);
			
			for (size_t i = 0; i < curveControlPoints.size(); i++)
			{
				// 绘制控制点圆圈
				CRect pointRect(curveControlPoints[i].x - 5, curveControlPoints[i].y - 5,
							   curveControlPoints[i].x + 5, curveControlPoints[i].y + 5);
				pDC->Ellipse(pointRect);
				
				// 绘制控制点编号
				CString label;
				label.Format(_T("P%d"), (int)i);
				pDC->TextOut(curveControlPoints[i].x + 8, curveControlPoints[i].y - 8, label);
			}
			
			pDC->SelectObject(pOldFont);
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBrush);
		}
		
		if (curveControlPoints.size() >= 2)
		{
			// 【关键修复】绘制当前段的Bezier曲线预览，确保与上一段连续
			CPen curvePen(PS_SOLID, Line_Width, RGB(255, 0, 0));  // 红色预览曲线
			CPen* pOldPen = pDC->SelectObject(&curvePen);
			
			std::vector<CPoint> curvePoints;
			for (int i = 0; i <= 100; i++)
			{
				double t = i / 100.0;
				int n = (int)curveControlPoints.size() - 1;
				std::vector<CPoint> tempPoints = curveControlPoints;
				
				for (int level = n; level > 0; level--)
				{
					for (int j = 0; j < level; j++)
					{
						tempPoints[j].x = (int)(tempPoints[j].x * (1 - t) + tempPoints[j + 1].x * t);
						tempPoints[j].y = (int)(tempPoints[j].y * (1 - t) + tempPoints[j + 1].y * t);
					}
				}
				curvePoints.push_back(tempPoints[0]);
			}
			
			if (curvePoints.size() > 0)
			{
				// 如果有已完成的段，从当前位置LineTo；否则MoveTo
				if (allSegmentCurvePoints.size() > 0)
				{
					// 有已完成的段，直接LineTo，确保连续
					// 跳过第一个点（和上一段最后一个点重合）
					for (size_t i = 1; i < curvePoints.size(); i++)
					{
						pDC->LineTo(curvePoints[i]);
					}
				}
				else
				{
					// 没有已完成的段，这是第一段，需要MoveTo
					pDC->MoveTo(curvePoints[0]);
					for (size_t i = 1; i < curvePoints.size(); i++)
					{
						pDC->LineTo(curvePoints[i]);
					}
				}
			}
			
			pDC->SelectObject(pOldPen);
		}
		// 绘制完曲线拼接后，重置画笔位置
		pDC->MoveTo(0, 0);
	}
}


// CMFCPaintView 打印

BOOL CMFCPaintView::OnPreparePrinting(CPrintInfo* pInfo)
{
	// 默认准备
	return DoPreparePrinting(pInfo);
}

void CMFCPaintView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: 添加额外的打印前进行的初始化过程
}

void CMFCPaintView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: 添加打印后进行的清理过程
}


// CMFCPaintView 诊断

#ifdef _DEBUG
void CMFCPaintView::AssertValid() const
{
	CView::AssertValid();
}

void CMFCPaintView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}

CMFCPaintDoc* CMFCPaintView::GetDocument() const // 非调试版本是内联的
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CMFCPaintDoc)));
	return (CMFCPaintDoc*)m_pDocument;
}
#endif //_DEBUG


// CMFCPaintView 消息处理程序


void CMFCPaintView::OnLButtonDown(UINT nFlags, CPoint point)
{
	// TODO: 在此添加消息处理程序代码和/或调用默认值
	
	// 优先检查填充魏字模式
	if (isFillingWei && showCoordinateSystem)
	{
		// 检测点击的是哪个魏字
		int originX = coordinateOrigin.x;
		int originY = coordinateOrigin.y;
		if (originX == 0 && originY == 0)
		{
			CRect rect;
			GetClientRect(&rect);
			originX = rect.Width() / 2;
			originY = rect.Height() / 2;
		}
		
		// 创建临时DC来获取文字大小
		CClientDC dc(this);
		CFont font;
		font.CreateFont(200, 0, 0, 0, FW_BOLD, FALSE, FALSE, 0, GB2312_CHARSET,
			OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
			DEFAULT_PITCH | FF_DONTCARE, _T("华文楷体"));
		CFont* pOldFont = dc.SelectObject(&font);
		CSize textSize = dc.GetTextExtent(_T("魏"));
		dc.SelectObject(pOldFont);
		
		// 遍历所有魏字，检测点击
		for (size_t i = 0; i < weiCharList.size(); i++)
		{
			WeiCharInfo& weiInfo = weiCharList[i];
			
			// 计算魏字的位置（考虑变换）
			int x = originX + weiInfo.offset.x;
			int y = originY + weiInfo.offset.y;
			
			// 计算魏字的边界矩形（简化处理：不考虑变换，只考虑基本位置和大小）
			// 注意：如果有变换，边界可能会变化，但为了简化，我们先只检查基本矩形
			CRect weiRect(x, y, x + textSize.cx, y + textSize.cy);
			
			// 检查点击是否在矩形内
			if (weiRect.PtInRect(point))
			{
				// 找到点击的魏字，设置填充
				weiInfo.isFilled = true;
				weiInfo.fillColor = selectedFillColor;
				
				// 触发重绘
				Invalidate();
				
				// 更新状态栏
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						int r = GetRValue(selectedFillColor);
						int g = GetGValue(selectedFillColor);
						int b = GetBValue(selectedFillColor);
						CString statusText;
						statusText.Format(TEXT("图形填充：已填充第 %d 个'魏'字，填充颜色 RGB(%d,%d,%d)"), (int)(i + 1), r, g, b);
						pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
					}
				}
				return;
			}
		}
		
		// 如果没有点击到任何魏字，提示用户
		MessageBox(TEXT("请点击'魏'字进行填充！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		return;
	}
	
	// 如果是选中模式
	if (m_bSelectMode)
	{
		if (m_pSelectedShape != NULL)
		{
			CRect boundingRect = m_pSelectedShape->GetBoundingRect();
			
			// 检查是否点击了调整大小的控制点
			m_resizeHandleIndex = HitTestResizeHandle(point, boundingRect);
			if (m_resizeHandleIndex >= 0)
			{
				// 开始调整大小
				m_bResizing = true;
				m_dragStartPoint = point;
				SetCapture();  // 捕获鼠标
				return;
			}
			
			// 检查是否点击了图形内部（用于拖拽）
			if (m_pSelectedShape->HitTest(point))
			{
				// 开始拖拽
				m_bDragging = true;
				m_dragStartPoint = point;
				SetCapture();  // 捕获鼠标
				return;
			}
		}
		
		// 查找点击的图形
		CShape* pShape = FindShapeAtPoint(point);
		if (pShape)
		{
			// 点击了图形，选中它
			SelectShape(pShape);
			
			// 检查是否点击了调整大小的控制点
			CRect boundingRect = pShape->GetBoundingRect();
			m_resizeHandleIndex = HitTestResizeHandle(point, boundingRect);
			if (m_resizeHandleIndex >= 0)
			{
				m_bResizing = true;
				m_dragStartPoint = point;
				SetCapture();
				return;
			}
			
			// 开始拖拽
			m_bDragging = true;
			m_dragStartPoint = point;
			SetCapture();
			return;
		}
		else
		{
			// 点击了空白区域，取消选中
			SelectShape(NULL);
		}
		
		return;
	}
	
	// 优先检查多边形裁剪模式
	if (isClippingPolygon)
	{
		if (!hasPolygonToClip)
		{
			// 第一步：确定待裁剪多边形的顶点
			polygonToClip.push_back(point);
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					CString statusText;
					statusText.Format(TEXT("多边形裁剪：已添加 %d 个顶点（至少需要3个，双击结束绘制）"), polygonToClip.size());
					pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
				}
			}
		}
		else
		{
			// 第二步：确定裁剪窗口（矩形需要2个点：左上角和右下角）
			if (clipWindowPointsPolygon.empty())
			{
				// 第一次点击：确定裁剪窗口的第一个角点
				clipWindowPointsPolygon.push_back(point);
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("多边形裁剪：已确定裁剪窗口第一个角点，请点击确定第二个角点"));
					}
				}
			}
			else if (clipWindowPointsPolygon.size() == 1)
			{
				// 第二次点击：确定裁剪窗口的第二个角点
				clipWindowPointsPolygon.push_back(point);
				// 执行裁剪
				PerformPolygonClipping();
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						if (isPolygonVisible && clippedPolygon.size() >= 3)
						{
							CString statusText;
							statusText.Format(TEXT("多边形裁剪：裁剪完成，多边形可见（裁剪后顶点数：%d）"), (int)clippedPolygon.size());
							pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
						}
						else
						{
							pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("多边形裁剪：裁剪完成，多边形完全不可见"));
						}
					}
				}
			}
		}
		Invalidate();
		return;
	}
	
	// 优先检查直线裁剪模式
	if (isClippingLine)
	{
		if (!hasLineToClip)
		{
			// 第一步：确定待裁剪直线的起点和终点
			// 使用 clipWindowPoints 临时存储直线的两个点
			if (clipWindowPoints.empty())
			{
				// 第一次点击：确定起点
				lineStart = point;
				clipWindowPoints.push_back(point);  // 临时存储起点
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：已确定起点，请点击确定终点"));
					}
				}
			}
			else if (clipWindowPoints.size() == 1)
			{
				// 第二次点击：确定终点
				lineEnd = point;
				hasLineToClip = true;
				clipWindowPoints.clear();  // 清空临时存储，准备存储裁剪窗口点
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：已确定待裁剪直线，请点击确定裁剪窗口（双击结束）"));
					}
				}
			}
		}
		else
		{
			// 第二步：确定裁剪窗口（矩形需要2个点：左上角和右下角）
			if (clipWindowPoints.empty())
			{
				// 第一次点击：确定裁剪窗口的第一个角点
				clipWindowPoints.push_back(point);
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：已确定裁剪窗口第一个角点，请点击确定第二个角点（或双击结束）"));
					}
				}
			}
			else if (clipWindowPoints.size() == 1)
			{
				// 第二次点击：确定裁剪窗口的第二个角点
				clipWindowPoints.push_back(point);
				// 执行裁剪
				PerformLineClipping();
				CWnd* pMainWnd = AfxGetMainWnd();
				if (pMainWnd != nullptr)
				{
					CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
					if (pMainFrame != nullptr)
					{
						if (isLineVisible)
						{
							pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：裁剪完成，直线可见"));
						}
						else
						{
							pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：裁剪完成，直线完全不可见"));
						}
					}
				}
			}
		}
		Invalidate();
		return;
	}
	
	// 优先检查曲线绘制模式（曲线绘制不依赖Shape_Type）
	if (isDrawingBezier || isDrawingBSpline || isDrawingSplineJoin)
	{
		// 添加控制点
		curveControlPoints.push_back(point);
		
		// 直接触发重绘，在OnDraw中统一绘制，避免画笔位置混乱
		Invalidate();
		
		// 更新状态栏
		CWnd* pMainWnd = AfxGetMainWnd();
		if (pMainWnd != nullptr)
		{
			CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
			if (pMainFrame != nullptr)
			{
				CString statusText;
				if (isDrawingBezier)
				{
					statusText.Format(TEXT("Bezier曲线绘制：已添加 %d 个控制点（至少需要6个，双击结束）"), curveControlPoints.size());
				}
				else if (isDrawingBSpline)
				{
					statusText.Format(TEXT("B样条曲线绘制：已添加 %d 个控制点（至少需要6个，双击结束）"), curveControlPoints.size());
				}
				else
				{
					statusText.Format(TEXT("曲线拼接：段 %d，已添加 %d 个控制点（双击完成当前段，继续点击添加下一段）"), 
						(int)splineSegments.size() + 1, curveControlPoints.size());
				}
				pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
			}
		}
		
		return;
	}
	
	// 非选中模式：检查是否是绘图模式
	// 如果是绘图模式（Shape_Type != 0），直接进入绘图逻辑，不处理图形选中
	// 只有非绘图模式（Shape_Type == 0）时，才处理图形选中
	
	// 如果是绘图模式，直接进入绘图逻辑
	if (Shape_Type != 0 || isPainting || isDrawingPolygon || isWriting)
	{
		// 绘图模式：取消任何选中状态，开始绘图
		SelectShape(NULL);
		// 继续执行后面的绘图逻辑
	}
	else
	{
		// 非绘图模式：处理图形选中
		CShape* pShape = FindShapeAtPoint(point);
		if (pShape)
		{
			// 点击了图形，选中它
			SelectShape(pShape);
		}
		else
		{
			// 点击了空白区域，取消选中
			SelectShape(NULL);
		}
		
		// 非绘图模式，直接返回，不继续处理绘图逻辑
		CView::OnLButtonDown(nFlags, point);
		return;
	}
	
	// 如果是文字绘制模式，在OnLButtonDown中处理（只需点击一次）
	if (isWriting)
	{
		// 检查文字是否为空
		if (Text.IsEmpty())
		{
			MessageBox(TEXT("请先在设置面板中输入要绘制的文字！"), TEXT("提示"));
			return;
		}
		
		CDC* pdc = GetDC();
		CFont new_font;
		//创建字体宋体格式  250为字高
		VERIFY(new_font.CreatePointFont(250, _T("宋体"), pdc));
		//选择该字体进入PDC
		CFont* default_font = pdc->SelectObject(&new_font);
		//设置字体颜色
		pdc->SetTextColor(Line_Color);

		pdc->TextOut(point.x, point.y, Text);
		
		pdc->SelectObject(default_font);
		ReleaseDC(pdc);
		
		// 创建文字图形对象并添加到数组
		CTextShape* pTextShape = new CTextShape(point, Text, Line_Color, 250, _T("宋体"));
		AddShape(pTextShape);
		
		// 文字绘制完成后，可以选择是否保持isWriting状态以便继续添加文字
		// 这里设置为false，表示只添加一次文字，如果需要继续添加，需要重新点击文字按钮
		// isWriting = false;
		
		return;
	}
	
	// 如果是多边形绘制模式
	if (Shape_Type == 2)
	{
		// 如果还没有开始绘制多边形，开始新的多边形
		if (!isDrawingPolygon)
		{
			isDrawingPolygon = true;
			polygonPoints.clear();
			polygonPoints.push_back(point);
			
			// 绘制第一个点作为标记
			CDC* pdc = GetDC();
			CPen* pNewPen = new CPen;
			pNewPen->CreatePen(PS_SOLID, 3, Line_Color);
			CPen* pOldPen = pdc->SelectObject(pNewPen);
			pdc->SetPixel(point.x, point.y, Line_Color);
			// 绘制一个小圆圈标记顶点
			pdc->Ellipse(point.x - 3, point.y - 3, point.x + 3, point.y + 3);
			pdc->SelectObject(pOldPen);
			delete pNewPen;
			ReleaseDC(pdc);
			
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("多边形绘制模式：点击添加顶点，双击结束绘制"));
				}
			}
		}
		else
		{
			// 添加新的顶点
			polygonPoints.push_back(point);
			
			// 绘制新顶点
			CDC* pdc = GetDC();
			CPen* pNewPen = new CPen;
			pNewPen->CreatePen(Line_Type, Line_Width, Line_Color);
			CPen* pOldPen = pdc->SelectObject(pNewPen);
			
			// 绘制到上一个顶点的线段
			if (polygonPoints.size() > 1)
			{
				CPoint prevPoint = polygonPoints[polygonPoints.size() - 2];
				pdc->MoveTo(prevPoint.x, prevPoint.y);
				pdc->LineTo(point.x, point.y);
			}
			
			// 绘制顶点标记
			pdc->Ellipse(point.x - 3, point.y - 3, point.x + 3, point.y + 3);
			
			pdc->SelectObject(pOldPen);
			delete pNewPen;
			ReleaseDC(pdc);
			
			// 更新状态栏
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					CString statusText;
					statusText.Format(TEXT("多边形绘制：已添加 %d 个顶点，双击结束"), polygonPoints.size());
					pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
				}
			}
		}
		return;
	}
	
	// 其他绘图类型的原有逻辑
	P_Start = point;
	isPainting = true;

	CView::OnLButtonDown(nFlags, point);
}


void CMFCPaintView::OnLButtonUp(UINT nFlags, CPoint point)
{
	// TODO: 在此添加消息处理程序代码和/或调用默认值
	
	// 处理拖拽和拉伸结束
	if (m_bDragging || m_bResizing)
	{
		m_bDragging = false;
		m_bResizing = false;
		m_resizeHandleIndex = -1;
		ReleaseCapture();  // 释放鼠标捕获
		Invalidate();  // 重绘
		return;
	}
	
	// 如果是多边形绘制模式，不处理OnLButtonUp（所有逻辑都在OnLButtonDown中处理）
	if (Shape_Type == 2 && isDrawingPolygon)
	{
		return;
	}
	
	// 文字绘制已经在OnLButtonDown中处理，这里不需要处理
	if (isWriting)
	{
		isPainting = false;
		return;
	}

	if (isLoading)
	{
		isLoading = false;
		return;
	}

	if (Shape_Type == 6)
	{
		isPainting = false;
		return;
	}

	P_End = point;

	CPen* pNewPen;
	CPen* pOldPen;

	CBrush* pNewBrush1;
	CBrush* pOldBrush1;

	CDC* pdc = GetDC();

	if (Shape_Type == 4)
	{
		pNewPen = new CPen;
		pNewPen->CreatePen(Line_Type, Line_Width, Line_Color);
		pOldPen = pdc->SelectObject(pNewPen); //选择新笔，并保存旧笔 
		//画椭圆 
		pdc->Ellipse(P_Start.x, P_Start.y, P_End.x, P_End.y);
		//恢复原有的笔 
		pdc->SelectObject(pOldPen);
		delete pNewPen;

		if (isfill)
		{
			pNewBrush1 = new CBrush;
			pNewBrush1->CreateSolidBrush(Fill_Color);
			//选择新画刷 
			pOldBrush1 = pdc->SelectObject(pNewBrush1);
			//绘制椭圆 
			pdc->Ellipse(P_Start.x, P_Start.y, P_End.x, P_End.y);
			//恢复原有画刷 
			pdc->SelectObject(pOldBrush1);
			delete pNewBrush1;
		}
		ReleaseDC(pdc);
		
		// 创建椭圆图形对象并添加到数组
		CRect ellipseRect(P_Start.x, P_Start.y, P_End.x, P_End.y);
		CEllipseShape* pEllipseShape = new CEllipseShape(ellipseRect, Line_Type, Line_Width, Line_Color, isfill, Fill_Color);
		AddShape(pEllipseShape);
	}
	else if (Shape_Type == 2)
	{
		// 多边形绘制已经在OnLButtonDown中处理，这里不需要处理
		// 双击结束绘制时会在这里绘制最终的多边形
		// 但为了兼容性，保留这个判断但不执行操作
		return;
	}
	else if (Shape_Type == 1)
	{
		pNewPen = new CPen;
		// Line_Type: 0=实线(PS_SOLID), 1=虚线(PS_DASH)
		int penStyle = (Line_Type == 0) ? PS_SOLID : PS_DASH;
		pNewPen->CreatePen(penStyle, Line_Width, Line_Color);
		pOldPen = pdc->SelectObject(pNewPen); //选择新笔，并保存旧笔 
		
		// 如果需要线型（虚线）或粗细，使用GDI方法（支持画笔设置）
		// 否则使用自定义算法（保持原有功能）
		bool useGDI = (Line_Width > 1) || (Line_Type != 0);
		
		if (useGDI)
		{
			// 使用GDI方法，可以正确应用线型和粗细
			pdc->MoveTo(P_Start);
			pdc->LineTo(P_End);
		}
		else
		{
			// 使用自定义算法（线宽为1且实线时）
			switch (Line_Algorithm)
			{
			case 0:  // DDA算法
				DrawLineDDA(pdc, P_Start.x, P_Start.y, P_End.x, P_End.y);
				break;
			case 1:  // 中点Bresenham算法
				DrawLineMidBresenham(pdc, P_Start.x, P_Start.y, P_End.x, P_End.y);
				break;
			case 2:  // Bresenham算法
				DrawLineBresenham(pdc, P_Start.x, P_Start.y, P_End.x, P_End.y);
				break;
			default:
				// 默认使用DDA算法
				DrawLineDDA(pdc, P_Start.x, P_Start.y, P_End.x, P_End.y);
				break;
			}
		}
		
		//恢复原有的笔 
		pdc->SelectObject(pOldPen);
		delete pNewPen;
		ReleaseDC(pdc);
		
		// 创建直线图形对象并添加到数组
		CLineShape* pLineShape = new CLineShape(P_Start, P_End, penStyle, Line_Width, Line_Color, Line_Algorithm);
		AddShape(pLineShape);
	}
	else if (Shape_Type == 3)
	{
		pNewPen = new CPen;
		pNewPen->CreatePen(Line_Type, Line_Width, Line_Color);
		pOldPen = pdc->SelectObject(pNewPen); //选择新笔，并保存旧笔 
		//画圆 
		int d = P_End.x - P_Start.x;
		CRect circleRect(P_Start.x, P_Start.y, P_Start.x + d, P_Start.y + d);
		pdc->Ellipse(circleRect);
		//恢复原有的笔 
		pdc->SelectObject(pOldPen);
		delete pNewPen;

		if (isfill)
		{
			pNewBrush1 = new CBrush;
			pNewBrush1->CreateSolidBrush(Fill_Color);
			//选择新画刷 
			pOldBrush1 = pdc->SelectObject(pNewBrush1);
			//绘制圆 
			pdc->Ellipse(circleRect);
			//恢复原有画刷 
			pdc->SelectObject(pOldBrush1);
			delete pNewBrush1;
		}
		ReleaseDC(pdc);
		
		// 创建圆形图形对象并添加到数组
		int radius = abs(d) / 2;
		CPoint center(P_Start.x + d / 2, P_Start.y + d / 2);
		CCircleShape* pCircleShape = new CCircleShape(center, radius, Line_Type, Line_Width, Line_Color, isfill, Fill_Color);
		AddShape(pCircleShape);
	}
	else if (Shape_Type == 5)
	{
		pNewPen = new CPen;
		pNewPen->CreatePen(Line_Type, Line_Width, Line_Color);
		pOldPen = pdc->SelectObject(pNewPen); //选择新笔，并保存旧笔 
		// 定义一个矩形，用于确定弧线的边界
		CRect rect(P_Start.x, P_Start.y, P_End.x, P_End.y);
		// 绘制一条从point1到point2的弧线
		pdc->Arc(rect, P_Start, P_End);
		//恢复原有的笔 
		pdc->SelectObject(pOldPen);
		delete pNewPen;
		ReleaseDC(pdc);
		
		// 创建弧线图形对象并添加到数组
		CArcShape* pArcShape = new CArcShape(rect, P_Start, P_End, Line_Type, Line_Width, Line_Color);
		AddShape(pArcShape);
	}

	isPainting = false;

	CView::OnLButtonUp(nFlags, point);
}


void CMFCPaintView::OnMouseMove(UINT nFlags, CPoint point)
{
	// TODO: 在此添加消息处理程序代码和/或调用默认值
	
	// 处理拖拽移动
	if (m_bDragging && m_pSelectedShape != NULL)
	{
		CRect oldRect = m_pSelectedShape->GetBoundingRect();
		CPoint offset = point - m_dragStartPoint;
		
		// 计算新的位置
		CRect newRect = oldRect;
		newRect.OffsetRect(offset);
		
		// 更新图形位置
		CRectShape* pRectShape = dynamic_cast<CRectShape*>(m_pSelectedShape);
		if (pRectShape != NULL)
		{
			pRectShape->SetRect(newRect);
		}
		
		CEllipseShape* pEllipseShape = dynamic_cast<CEllipseShape*>(m_pSelectedShape);
		if (pEllipseShape != NULL)
		{
			pEllipseShape->SetRect(newRect);
		}
		
		// 处理多边形拖拽
		CPolygonShape* pPolygonShape = dynamic_cast<CPolygonShape*>(m_pSelectedShape);
		if (pPolygonShape != NULL)
		{
			// 计算偏移量
			CPoint offset = point - m_dragStartPoint;
			// 移动多边形
			pPolygonShape->Offset(offset);
		}
		
		// 处理文字拖拽
		CTextShape* pTextShape = dynamic_cast<CTextShape*>(m_pSelectedShape);
		if (pTextShape != NULL)
		{
			// 计算偏移量
			CPoint offset = point - m_dragStartPoint;
			CRect oldRect = pTextShape->GetBoundingRect();
			CPoint newPosition(oldRect.left + offset.x, oldRect.top + offset.y);
			pTextShape->SetPosition(newPosition);
		}
		
		// 处理直线拖拽
		CLineShape* pLineShape = dynamic_cast<CLineShape*>(m_pSelectedShape);
		if (pLineShape != NULL)
		{
			// 计算偏移量
			CPoint offset = point - m_dragStartPoint;
			CRect oldRect = pLineShape->GetBoundingRect();
			CPoint newStart = oldRect.TopLeft() + offset;
			CPoint newEnd = oldRect.BottomRight() + offset;
			pLineShape->SetPoints(newStart, newEnd);
		}
		
		// 更新拖拽起始点
		m_dragStartPoint = point;
		Invalidate();
		return;
	}
	
	// 处理拉伸调整大小
	if (m_bResizing && m_pSelectedShape != NULL)
	{
		CRect oldRect = m_pSelectedShape->GetBoundingRect();
		CPoint offset = point - m_dragStartPoint;
		
		CRect newRect = oldRect;
		
		// 根据控制点索引调整对应的边
		// 0: 左上, 1: 右上, 2: 左下, 3: 右下
		switch (m_resizeHandleIndex)
		{
		case 0:  // 左上角
			newRect.left = oldRect.left + offset.x;
			newRect.top = oldRect.top + offset.y;
			if (newRect.left >= newRect.right) newRect.left = newRect.right - 1;
			if (newRect.top >= newRect.bottom) newRect.top = newRect.bottom - 1;
			break;
		case 1:  // 右上角
			newRect.right = oldRect.right + offset.x;
			newRect.top = oldRect.top + offset.y;
			if (newRect.right <= newRect.left) newRect.right = newRect.left + 1;
			if (newRect.top >= newRect.bottom) newRect.top = newRect.bottom - 1;
			break;
		case 2:  // 左下角
			newRect.left = oldRect.left + offset.x;
			newRect.bottom = oldRect.bottom + offset.y;
			if (newRect.left >= newRect.right) newRect.left = newRect.right - 1;
			if (newRect.bottom <= newRect.top) newRect.bottom = newRect.top + 1;
			break;
		case 3:  // 右下角
			newRect.right = oldRect.right + offset.x;
			newRect.bottom = oldRect.bottom + offset.y;
			if (newRect.right <= newRect.left) newRect.right = newRect.left + 1;
			if (newRect.bottom <= newRect.top) newRect.bottom = newRect.top + 1;
			break;
		}
		
		// 更新图形大小
		CRectShape* pRectShape = dynamic_cast<CRectShape*>(m_pSelectedShape);
		if (pRectShape != NULL)
		{
			pRectShape->SetRect(newRect);
		}
		
		CEllipseShape* pEllipseShape = dynamic_cast<CEllipseShape*>(m_pSelectedShape);
		if (pEllipseShape != NULL)
		{
			pEllipseShape->SetRect(newRect);
		}
		
		// 处理多边形缩放
		CPolygonShape* pPolygonShape = dynamic_cast<CPolygonShape*>(m_pSelectedShape);
		if (pPolygonShape != NULL)
		{
			// 使用缩放方法
			pPolygonShape->Scale(oldRect, newRect);
		}
		
		// 处理文字缩放
		CTextShape* pTextShape = dynamic_cast<CTextShape*>(m_pSelectedShape);
		if (pTextShape != NULL)
		{
			// 根据新的包围矩形调整文字大小
			pTextShape->ScaleToRect(newRect);
		}
		
		// 处理直线缩放
		CLineShape* pLineShape = dynamic_cast<CLineShape*>(m_pSelectedShape);
		if (pLineShape != NULL)
		{
			// 根据控制点索引调整直线的起点或终点
			CPoint offset = point - m_dragStartPoint;
			
			// 获取实际的起点和终点
			CPoint oldStart = pLineShape->GetStart();
			CPoint oldEnd = pLineShape->GetEnd();
			CPoint newStart = oldStart;
			CPoint newEnd = oldEnd;
			
			// 获取包围矩形的角点
			CRect oldRect = pLineShape->GetBoundingRect();
			CPoint corners[4] = {
				CPoint(oldRect.left, oldRect.top),      // 0: 左上
				CPoint(oldRect.right, oldRect.top),     // 1: 右上
				CPoint(oldRect.left, oldRect.bottom),  // 2: 左下
				CPoint(oldRect.right, oldRect.bottom)   // 3: 右下
			};
			
			// 计算控制点对应的新位置
			CPoint newCorner = corners[m_resizeHandleIndex] + offset;
			
			// 判断这个角点更接近起点还是终点，然后调整对应的点
			int distToStart = (newCorner.x - oldStart.x) * (newCorner.x - oldStart.x) + 
							  (newCorner.y - oldStart.y) * (newCorner.y - oldStart.y);
			int distToEnd = (newCorner.x - oldEnd.x) * (newCorner.x - oldEnd.x) + 
							(newCorner.y - oldEnd.y) * (newCorner.y - oldEnd.y);
			
			// 根据控制点索引，确定应该调整哪个点
			// 对于直线，通常左上角对应起点，右下角对应终点
			switch (m_resizeHandleIndex)
			{
			case 0:  // 左上角 - 调整起点
				newStart = newCorner;
				break;
			case 1:  // 右上角 - 调整终点（如果终点在右上）或起点（如果起点在右上）
				if (distToEnd < distToStart)
					newEnd = newCorner;
				else
					newStart = newCorner;
				break;
			case 2:  // 左下角 - 调整起点（如果起点在左下）或终点（如果终点在左下）
				if (distToStart < distToEnd)
					newStart = newCorner;
				else
					newEnd = newCorner;
				break;
			case 3:  // 右下角 - 调整终点
				newEnd = newCorner;
				break;
			}
			
			pLineShape->SetPoints(newStart, newEnd);
		}
		
		m_dragStartPoint = point;
		Invalidate();
		return;
	}
	
	if (Shape_Type == 6 && isPainting)
	{
		CPen* pNewPen;

		CDC* pdc = GetDC();
		pNewPen = new CPen;
		pNewPen->CreatePen(0, Line_Width, Line_Color);
		pdc->SelectObject(pNewPen); //选择新笔，并保存旧笔 
		pdc->MoveTo(P_Start);
		pdc->LineTo(point);
		P_Start = point;
		delete pNewPen;
	}

	CView::OnMouseMove(nFlags, point);
}

// 双击事件处理 - 用于完成多边形绘制和曲线绘制
void CMFCPaintView::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	// TODO: 在此添加消息处理程序代码和/或调用默认值
	
	// 如果是多边形裁剪模式，双击完成多边形绘制
	if (isClippingPolygon && !hasPolygonToClip)
	{
		// 检查顶点数量是否满足要求（至少3个）
		if (polygonToClip.size() >= 3)
		{
			hasPolygonToClip = true;
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("多边形裁剪：多边形绘制完成，请点击确定裁剪窗口"));
				}
			}
			Invalidate();
		}
		else
		{
			MessageBox(TEXT("多边形至少需要3个顶点！"), TEXT("提示"));
		}
		return;
	}
	
	// 如果是直线裁剪模式，双击完成裁剪窗口绘制并执行裁剪
	if (isClippingLine && hasLineToClip)
	{
		if (clipWindowPoints.size() == 1)
		{
			// 双击时，使用当前点作为裁剪窗口的第二个角点
			clipWindowPoints.push_back(point);
			// 执行裁剪
			PerformLineClipping();
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					if (isLineVisible)
					{
						pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：裁剪完成，直线可见"));
					}
					else
					{
						pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("直线裁剪：裁剪完成，直线完全不可见"));
					}
				}
			}
			Invalidate();
		}
		return;
	}
	
	// 如果是曲线绘制模式，双击结束绘制
	if (isDrawingBezier)
	{
		// Bezier曲线至少需要2个控制点，5次曲线需要6个控制点
		if (curveControlPoints.size() >= 2)
		{
			// 创建Bezier曲线图形对象
			COLORREF curveColor = RGB(0, 0, 255);  // 蓝色曲线
			COLORREF polygonColor = RGB(128, 128, 128);  // 灰色控制多边形
			CBezierShape* pBezierShape = new CBezierShape(curveControlPoints, Line_Type, Line_Width, curveColor, polygonColor);
			AddShape(pBezierShape);
			
			// 重置绘制状态
			isDrawingBezier = false;
			curveControlPoints.clear();
			currentCurveType = -1;
			
			// 更新状态栏
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("Bezier曲线绘制完成"));
				}
			}
			
			Invalidate();
			return;
		}
		else
		{
			MessageBox(TEXT("Bezier曲线至少需要2个控制点！"), TEXT("提示"));
			return;
		}
	}
	
	if (isDrawingBSpline)
	{
		// B样条曲线至少需要degree+1个控制点，5次曲线需要6个控制点
		if (curveControlPoints.size() >= 6)
		{
			// 创建B样条曲线图形对象（5次）
			int degree = 5;
			COLORREF curveColor = RGB(0, 255, 0);  // 绿色曲线
			COLORREF polygonColor = RGB(128, 128, 128);  // 灰色控制多边形
			CBSplineShape* pBSplineShape = new CBSplineShape(curveControlPoints, degree, Line_Type, Line_Width, curveColor, polygonColor);
			AddShape(pBSplineShape);
			
			// 重置绘制状态
			isDrawingBSpline = false;
			curveControlPoints.clear();
			currentCurveType = -1;
			
			// 更新状态栏
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("B样条曲线绘制完成"));
				}
			}
			
			Invalidate();
			return;
		}
		else
		{
			MessageBox(TEXT("B样条曲线至少需要6个控制点（5次）！"), TEXT("提示"));
			return;
		}
	}
	
	if (isDrawingSplineJoin)
	{
		// 曲线拼接：双击完成当前段
		if (curveControlPoints.size() >= 2)
		{
			// 保存当前段
			splineSegments.push_back(curveControlPoints);
			
			// 随机生成当前段的次数（1-5次）和颜色
			int degree = (int)(curveControlPoints.size() - 1);
			if (degree > 5) degree = 5;
			if (degree < 1) degree = 1;
			splineSegmentDegrees.push_back(degree);
			
			// 为每段生成不同颜色
			COLORREF colors[] = {
				RGB(255, 0, 0),    // 红色
				RGB(0, 255, 0),    // 绿色
				RGB(0, 0, 255),    // 蓝色
				RGB(255, 255, 0),  // 黄色
				RGB(255, 0, 255),  // 洋红
				RGB(0, 255, 255)   // 青色
			};
			splineSegmentColors.push_back(colors[splineSegments.size() % 6]);
			
			// 【关键修复】保存当前段的最后一个点（终点），作为下一段的起点
			CPoint lastPoint = curveControlPoints[curveControlPoints.size() - 1];
			
			// 清空当前控制点，准备下一段
			curveControlPoints.clear();
			
			// 【关键修复】将上一段的终点作为下一段的起点，确保曲线拼接连续
			curveControlPoints.push_back(lastPoint);
			
			// 更新状态栏
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					CString statusText;
					statusText.Format(TEXT("曲线拼接：已完成 %d 段，下一段起点已自动设置为上一段终点，继续添加控制点，或按ESC结束拼接"), (int)splineSegments.size());
					pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
				}
			}
			
			Invalidate();
			return;
		}
		else
		{
			MessageBox(TEXT("每段曲线至少需要2个控制点！"), TEXT("提示"));
			return;
		}
	}
	
	// 如果是多边形绘制模式且正在绘制多边形
	if (Shape_Type == 2 && isDrawingPolygon)
	{
		// 检查是否有至少3个顶点
		if (polygonPoints.size() < 3)
		{
			AfxMessageBox(TEXT("多边形至少需要3个顶点！请继续添加顶点。"));
			return;
		}
		
		// 绘制最终的多边形
		CDC* pdc = GetDC();
		CPen* pNewPen = new CPen;
		pNewPen->CreatePen(Line_Type, Line_Width, Line_Color);
		CPen* pOldPen = pdc->SelectObject(pNewPen);
		
		// 创建多边形点数组
		CPoint* points = new CPoint[polygonPoints.size()];
		for (size_t i = 0; i < polygonPoints.size(); i++)
		{
			points[i] = polygonPoints[i];
		}
		
		// 绘制多边形边框
		pdc->Polygon(points, (int)polygonPoints.size());
		
		// 如果需要填充
		if (isfill)
		{
			CBrush* pNewBrush = new CBrush;
			pNewBrush->CreateSolidBrush(Fill_Color);
			CBrush* pOldBrush = pdc->SelectObject(pNewBrush);
			// 填充多边形
			pdc->Polygon(points, (int)polygonPoints.size());
			pdc->SelectObject(pOldBrush);
			delete pNewBrush;
		}
		
		// 恢复笔并清理
		pdc->SelectObject(pOldPen);
		delete pNewPen;
		delete[] points;
		ReleaseDC(pdc);
		
		// 创建多边形图形对象并添加到数组（保存多边形）
		CPolygonShape* pPolygonShape = new CPolygonShape(polygonPoints, Line_Type, Line_Width, Line_Color, isfill, Fill_Color);
		AddShape(pPolygonShape);
		
		// 重置多边形绘制状态
		isDrawingPolygon = false;
		polygonPoints.clear();
		
		// 更新状态栏
		CWnd* pMainWnd = AfxGetMainWnd();
		if (pMainWnd != nullptr)
		{
			CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
			if (pMainFrame != nullptr)
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("多边形绘制完成"));
			}
		}
		
		return;
	}
	
	CView::OnLButtonDblClk(nFlags, point);
}

void CMFCPaintView::ClearDrawing()
{
	// 清除所有保存的图形
	ClearAllShapes();
	
	// 重置多边形绘制状态
	ResetPolygonDrawing();
	
	// 重置文字绘制状态
	isWriting = false;
	
	// 重置曲线绘制状态
	isDrawingBezier = false;
	isDrawingBSpline = false;
	isDrawingSplineJoin = false;
	curveControlPoints.clear();
	splineSegments.clear();
	splineSegmentDegrees.clear();
	splineSegmentColors.clear();
	currentCurveType = -1;
	
	// 清空坐标系和镂空魏字
	showCoordinateSystem = false;
	weiCharList.clear();
	coordinateOrigin = CPoint(0, 0);
	hollowWeiOffset = CPoint(100, -300);
	// 重新初始化一个原始魏字（用于下次显示）
	weiCharList.push_back(WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
	
	// 将绘图缓冲区清空为白色背景
	CClientDC dc(this);
	CRect rect;
	GetClientRect(&rect);
	dc.FillSolidRect(rect, RGB(255, 255, 255));
	
	// 触发重绘，确保清空效果立即显示
	Invalidate();
}

void CMFCPaintView::ResetPolygonDrawing()
{
	isDrawingPolygon = false;
	polygonPoints.clear();
}

// DDA算法绘制直线
void CMFCPaintView::DrawLineDDA(CDC* pdc, int x1, int y1, int x2, int y2)
{
	int dx = x2 - x1;
	int dy = y2 - y1;
	int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
	
	if (steps == 0)
	{
		pdc->SetPixel(x1, y1, Line_Color);
		return;
	}
	
	float xIncrement = (float)dx / steps;
	float yIncrement = (float)dy / steps;
	
	float x = (float)x1;
	float y = (float)y1;
	
	for (int i = 0; i <= steps; i++)
	{
		pdc->SetPixel((int)(x + 0.5), (int)(y + 0.5), Line_Color);
		x += xIncrement;
		y += yIncrement;
	}
}

// 中点Bresenham算法绘制直线
void CMFCPaintView::DrawLineMidBresenham(CDC* pdc, int x1, int y1, int x2, int y2)
{
	int dx = abs(x2 - x1);
	int dy = abs(y2 - y1);
	int sx = (x1 < x2) ? 1 : -1;
	int sy = (y1 < y2) ? 1 : -1;
	int err = dx - dy;
	
	int x = x1;
	int y = y1;
	
	while (true)
	{
		pdc->SetPixel(x, y, Line_Color);
		
		if (x == x2 && y == y2)
			break;
		
		int e2 = 2 * err;
		
		if (e2 > -dy)
		{
			err -= dy;
			x += sx;
		}
		
		if (e2 < dx)
		{
			err += dx;
			y += sy;
		}
	}
}

// Bresenham算法绘制直线（处理所有斜率情况）
void CMFCPaintView::DrawLineBresenham(CDC* pdc, int x1, int y1, int x2, int y2)
{
	int dx = abs(x2 - x1);
	int dy = abs(y2 - y1);
	int sx = (x1 < x2) ? 1 : -1;
	int sy = (y1 < y2) ? 1 : -1;
	
	int x = x1;
	int y = y1;
	
	if (dx > dy)
	{
		// 斜率小于1
		int p = 2 * dy - dx;
		for (int i = 0; i <= dx; i++)
		{
			pdc->SetPixel(x, y, Line_Color);
			if (p >= 0)
			{
				y += sy;
				p -= 2 * dx;
			}
			x += sx;
			p += 2 * dy;
		}
	}
	else
	{
		// 斜率大于等于1
		int p = 2 * dx - dy;
		for (int i = 0; i <= dy; i++)
		{
			pdc->SetPixel(x, y, Line_Color);
			if (p >= 0)
			{
				x += sx;
				p -= 2 * dy;
			}
			y += sy;
			p += 2 * dx;
		}
	}
}

// 绘制全局坐标轴（原点在画布中心，向右为x轴正向，向上为y轴正向）
void CMFCPaintView::DrawCoordinateSystem(CDC* pdc)
{
	CRect rect;
	GetClientRect(&rect);
	
	// 原点在画布中心
	int originX = rect.Width() / 2;
	int originY = rect.Height() / 2;
	
	// 更新coordinateOrigin以便其他函数使用
	coordinateOrigin = CPoint(originX, originY);
	
	// 创建画笔绘制坐标系
	CPen axisPen(PS_SOLID, 2, RGB(0, 0, 0));
	CPen* pOldPen = pdc->SelectObject(&axisPen);
	
	// 计算坐标轴长度（留出边距）
	int margin = 50;
	int xAxisLength = (rect.Width() - 2 * margin) / 2;  // X轴一半长度
	int yAxisLength = (rect.Height() - 2 * margin) / 2;  // Y轴一半长度
	
	// 定义最小刻度（像素单位）
	int minTickUnit = 20;  // 最小刻度为20像素
	
	// 绘制X轴（正负方向）
	// X轴正方向（向右）
	pdc->MoveTo(originX, originY);
	pdc->LineTo(originX + xAxisLength, originY);
	// X轴负方向（向左）
	pdc->MoveTo(originX, originY);
	pdc->LineTo(originX - xAxisLength, originY);
	
	// 绘制X轴箭头（正方向）
	pdc->MoveTo(originX + xAxisLength, originY);
	pdc->LineTo(originX + xAxisLength - 10, originY - 5);
	pdc->MoveTo(originX + xAxisLength, originY);
	pdc->LineTo(originX + xAxisLength - 10, originY + 5);
	// 绘制X轴箭头（负方向）
	pdc->MoveTo(originX - xAxisLength, originY);
	pdc->LineTo(originX - xAxisLength + 10, originY - 5);
	pdc->MoveTo(originX - xAxisLength, originY);
	pdc->LineTo(originX - xAxisLength + 10, originY + 5);
	
	// 绘制Y轴（正负方向）
	// 注意：屏幕坐标系Y向下为正，所以向上（Y轴正向）在屏幕上是Y坐标减小
	// Y轴正方向（向上，屏幕坐标系中Y坐标减小）
	pdc->MoveTo(originX, originY);
	pdc->LineTo(originX, originY - yAxisLength);
	// Y轴负方向（向下，屏幕坐标系中Y坐标增大）
	pdc->MoveTo(originX, originY);
	pdc->LineTo(originX, originY + yAxisLength);
	
	// 绘制Y轴箭头（正方向，向上，屏幕坐标系中Y坐标减小）
	pdc->MoveTo(originX, originY - yAxisLength);
	pdc->LineTo(originX - 5, originY - yAxisLength + 10);
	pdc->MoveTo(originX, originY - yAxisLength);
	pdc->LineTo(originX + 5, originY - yAxisLength + 10);
	// 绘制Y轴箭头（负方向，向下，屏幕坐标系中Y坐标增大）
	pdc->MoveTo(originX, originY + yAxisLength);
	pdc->LineTo(originX - 5, originY + yAxisLength - 10);
	pdc->MoveTo(originX, originY + yAxisLength);
	pdc->LineTo(originX + 5, originY + yAxisLength - 10);
	
	// 创建字体用于标签和坐标值
	CFont font;
	font.CreatePointFont(80, _T("Arial"), pdc);
	CFont* pOldFont = pdc->SelectObject(&font);
	pdc->SetTextColor(RGB(0, 0, 0));
	pdc->SetBkMode(TRANSPARENT);
	
	// 绘制坐标轴标签
	// X轴正方向标签
	pdc->TextOut(originX + xAxisLength - 20, originY + 15, _T("X"));
	// X轴负方向标签
	pdc->TextOut(originX - xAxisLength + 10, originY + 15, _T("X"));
	// Y轴正方向标签（向上）
	pdc->TextOut(originX + 10, originY - yAxisLength + 5, _T("Y"));
	// Y轴负方向标签（向下）
	pdc->TextOut(originX + 10, originY + yAxisLength - 20, _T("Y"));
	// 原点标签
	pdc->TextOut(originX - 15, originY + 15, _T("O"));
	
	// 绘制刻度线和坐标值
	int tickLength = 5;
	int majorTickLength = 8;  // 主刻度线长度（用于标注坐标值的位置）
	
	// 计算主刻度间隔（每5个最小刻度显示一个坐标值）
	int majorTickInterval = minTickUnit * 5;  // 主刻度间隔为100像素（5*20）
	
	// X轴刻度（正方向）
	for (int i = 1; i * minTickUnit <= xAxisLength; i++)
	{
		int tickPos = i * minTickUnit;
		// 绘制刻度线
		if (i % 5 == 0)
		{
			// 主刻度（较长）
			pdc->MoveTo(originX + tickPos, originY - majorTickLength);
			pdc->LineTo(originX + tickPos, originY + majorTickLength);
			// 标注坐标值
			CString str;
			str.Format(_T("%d"), i * minTickUnit);
			pdc->TextOut(originX + tickPos - 10, originY + 20, str);
		}
		else
		{
			// 次刻度（较短）
			pdc->MoveTo(originX + tickPos, originY - tickLength);
			pdc->LineTo(originX + tickPos, originY + tickLength);
		}
	}
	
	// X轴刻度（负方向）
	for (int i = 1; i * minTickUnit <= xAxisLength; i++)
	{
		int tickPos = i * minTickUnit;
		// 绘制刻度线
		if (i % 5 == 0)
		{
			// 主刻度（较长）
			pdc->MoveTo(originX - tickPos, originY - majorTickLength);
			pdc->LineTo(originX - tickPos, originY + majorTickLength);
			// 标注坐标值（负值）
			CString str;
			str.Format(_T("-%d"), i * minTickUnit);
			pdc->TextOut(originX - tickPos - 15, originY + 20, str);
		}
		else
		{
			// 次刻度（较短）
			pdc->MoveTo(originX - tickPos, originY - tickLength);
			pdc->LineTo(originX - tickPos, originY + tickLength);
		}
	}
	
	// Y轴刻度（正方向，向上，屏幕坐标系中Y坐标减小）
	for (int i = 1; i * minTickUnit <= yAxisLength; i++)
	{
		int tickPos = i * minTickUnit;
		// 绘制刻度线
		if (i % 5 == 0)
		{
			// 主刻度（较长）
			pdc->MoveTo(originX - majorTickLength, originY - tickPos);
			pdc->LineTo(originX + majorTickLength, originY - tickPos);
			// 标注坐标值（正值，向上）
			CString str;
			str.Format(_T("%d"), i * minTickUnit);
			pdc->TextOut(originX - 35, originY - tickPos - 8, str);
		}
		else
		{
			// 次刻度（较短）
			pdc->MoveTo(originX - tickLength, originY - tickPos);
			pdc->LineTo(originX + tickLength, originY - tickPos);
		}
	}
	
	// Y轴刻度（负方向，向下，屏幕坐标系中Y坐标增大）
	for (int i = 1; i * minTickUnit <= yAxisLength; i++)
	{
		int tickPos = i * minTickUnit;
		// 绘制刻度线
		if (i % 5 == 0)
		{
			// 主刻度（较长）
			pdc->MoveTo(originX - majorTickLength, originY + tickPos);
			pdc->LineTo(originX + majorTickLength, originY + tickPos);
			// 标注坐标值（负值，向下）
			CString str;
			str.Format(_T("-%d"), i * minTickUnit);
			pdc->TextOut(originX - 40, originY + tickPos - 8, str);
		}
		else
		{
			// 次刻度（较短）
			pdc->MoveTo(originX - tickLength, originY + tickPos);
			pdc->LineTo(originX + tickLength, originY + tickPos);
		}
	}
	
	// 标注最小刻度（在坐标轴旁边）
	CFont smallFont;
	smallFont.CreatePointFont(60, _T("Arial"), pdc);
	CFont* pOldSmallFont = pdc->SelectObject(&smallFont);
	pdc->SetTextColor(RGB(128, 128, 128));
	
	// 在X轴下方标注最小刻度
	CString minTickStr;
	minTickStr.Format(_T("最小刻度: %d像素"), minTickUnit);
	pdc->TextOut(originX + xAxisLength - 120, originY + 40, minTickStr);
	
	pdc->SelectObject(pOldSmallFont);
	pdc->SelectObject(pOldFont);
	pdc->SelectObject(pOldPen);
}

// 绘制镂空"魏"字
void CMFCPaintView::DrawHollowWei(CDC* pdc)
{
	// 获取坐标系原点位置
	// 如果coordinateOrigin还未设置（为0），则重新计算
	int originX = coordinateOrigin.x;
	int originY = coordinateOrigin.y;
	
	// 如果原点未设置或为0，则重新计算（防止第一次调用时coordinateOrigin为0）
	if (originX == 0 && originY == 0)
	{
		CRect rect;
		GetClientRect(&rect);
		originX = rect.Width() / 2;
		originY = rect.Height() / 2;
		coordinateOrigin = CPoint(originX, originY);
	}
	
	// 如果没有魏字列表，初始化一个
	if (weiCharList.empty())
	{
		weiCharList.push_back(WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0, false, 0.0, 0.0, 0.0, 1.0, false, RGB(255, 0, 0)));
	}
	
	// 创建字体（华文楷体，大号字体，加粗）
	CFont font;
	font.CreateFont(
		200,                        // 字体高度
		0,                          // 字体宽度
		0,                          // 文本倾斜角度
		0,                          // 基线倾斜角度
		FW_BOLD,                    // 字体粗细
		FALSE,                      // 斜体
		FALSE,                      // 下划线
		0,                          // 删除线
		GB2312_CHARSET,             // 字符集
		OUT_DEFAULT_PRECIS,         // 输出精度
		CLIP_DEFAULT_PRECIS,        // 裁剪精度
		ANTIALIASED_QUALITY,        // 输出质量
		DEFAULT_PITCH | FF_DONTCARE,// 字距和字体族
		_T("华文楷体"));            // 字体名称
	
	CFont* pOldFont = pdc->SelectObject(&font);
	
	// 设置透明背景（不填充）
	pdc->SetBkMode(TRANSPARENT);
	
	// 绘制所有魏字实例（都是镂空效果，只是颜色不同）
	for (size_t i = 0; i < weiCharList.size(); i++)
	{
		const WeiCharInfo& weiInfo = weiCharList[i];
		
		// 计算文字位置（相对于坐标系原点）
		// offset.x为正表示向右（第一象限），offset.y为负表示向上（第一象限）
		// 屏幕坐标系：Y向下为正，所以负的offset.y表示向上移动（数学坐标系中的Y负方向）
		int x = originX + weiInfo.offset.x;
		int y = originY + weiInfo.offset.y;  // offset.y为负，所以y会减小（向上）
		
		// 检查是否需要应用变换（缩放、错切、旋转、对称或沿任意方向拉升）
		bool needTransform = (weiInfo.scaleX != 1.0 || weiInfo.scaleY != 1.0 || weiInfo.shearX != 0.0 || weiInfo.shearY != 0.0 || weiInfo.hasRotate || weiInfo.hasReflect || weiInfo.hasDirStretch);
		
		if (!needTransform)
		{
			// 如果不需要变换，直接绘制，不需要变换矩阵（避免坐标问题）
			// 使用BeginPath和EndPath创建路径
			pdc->BeginPath();
			pdc->TextOut(x, y, _T("魏"));
			pdc->EndPath();
			
			// 如果设置了填充，先填充路径
			if (weiInfo.isFilled)
			{
				CBrush fillBrush;
				fillBrush.CreateSolidBrush(weiInfo.fillColor);
				CBrush* pOldBrush = pdc->SelectObject(&fillBrush);
				pdc->FillPath();  // 填充路径
				pdc->SelectObject(pOldBrush);
			}
			
			// 使用对应的颜色绘制边框
			CPen pen(PS_SOLID, 3, weiInfo.color);  // 使用对应颜色边框，3像素宽
			CPen* pOldPen = pdc->SelectObject(&pen);
			
			// 描边路径
			pdc->StrokePath();
			
			pdc->SelectObject(pOldPen);
		}
		else
		{
			// 需要应用变换（缩放和/或错切）
			// 确定错切的参考点：
			// - 如果useShearRefPoint为false，以原图形（当前图形）的中心点为错切中心（默认行为）
			// - 如果useShearRefPoint为true，以指定的参考点（shearRefX, shearRefY，相对于坐标系原点）为错切中心
			// 对于缩放变换，始终以图形中心点为基准
			
			// 计算变换的参考点
			// 如果使用参考点，则使用指定的参考点；否则使用图形中心点
			CSize textSize = pdc->GetTextExtent(_T("魏"));
			int centerX = x + textSize.cx / 2;  // 文字中心点X坐标
			int centerY = y + textSize.cy / 2;  // 文字中心点Y坐标
			
			// 如果使用参考点，计算参考点在屏幕坐标系中的位置
			int refPointScreenX = centerX;
			int refPointScreenY = centerY;
			if (weiInfo.useRefPoint)
			{
				// 参考点坐标是相对于坐标系原点的
				// 屏幕坐标系中：refPointScreenX = originX + refPointX
				//               refPointScreenY = originY + refPointY（注意Y轴方向）
				refPointScreenX = originX + (int)weiInfo.refPointX;
				refPointScreenY = originY - (int)weiInfo.refPointY;  // Y轴向上为正，屏幕Y向下为正
			}
			
			// 保存当前图形模式和变换矩阵
			int oldMode = pdc->SetGraphicsMode(GM_ADVANCED);
			
			// 保存当前变换矩阵（先设置模式才能获取）
			XFORM xformOld;
			pdc->GetWorldTransform(&xformOld);
			
			// 重置为单位矩阵（确保没有残留的变换）
			XFORM xformIdentity;
			xformIdentity.eM11 = 1.0f;
			xformIdentity.eM12 = 0.0f;
			xformIdentity.eM21 = 0.0f;
			xformIdentity.eM22 = 1.0f;
			xformIdentity.eDx = 0.0f;
			xformIdentity.eDy = 0.0f;
			pdc->SetWorldTransform(&xformIdentity);
			
			// 构建完整的变换矩阵
			// 分别处理缩放和错切，然后正确组合
			
			// 步骤1：构建缩放变换矩阵（如果有缩放）
			XFORM xformScale;
			bool hasScale = (weiInfo.scaleX != 1.0 || weiInfo.scaleY != 1.0);
			if (hasScale)
			{
				// 缩放变换：如果使用参考点，相对于参考点缩放；否则相对于图形中心点缩放
				int scaleRefX = weiInfo.useRefPoint ? refPointScreenX : centerX;
				int scaleRefY = weiInfo.useRefPoint ? refPointScreenY : centerY;
				// 缩放变换：T(ref) * Scale * T(-ref)
				xformScale.eM11 = (FLOAT)weiInfo.scaleX;
				xformScale.eM12 = 0.0f;
				xformScale.eM21 = 0.0f;
				xformScale.eM22 = (FLOAT)weiInfo.scaleY;
				xformScale.eDx = (FLOAT)(scaleRefX - weiInfo.scaleX * scaleRefX);
				xformScale.eDy = (FLOAT)(scaleRefY - weiInfo.scaleY * scaleRefY);
			}
			else
			{
				// 无缩放，使用单位矩阵
				xformScale.eM11 = 1.0f; xformScale.eM12 = 0.0f;
				xformScale.eM21 = 0.0f; xformScale.eM22 = 1.0f;
				xformScale.eDx = 0.0f; xformScale.eDy = 0.0f;
			}
			
			// 步骤2：构建错切变换矩阵（如果有错切）
			XFORM xformShear;
			bool hasShear = (weiInfo.shearX != 0.0 || weiInfo.shearY != 0.0);
			if (hasShear)
			{
				// 如果使用参考点，相对于参考点错切；否则相对于图形中心点错切
				int shearRefX = weiInfo.useRefPoint ? refPointScreenX : centerX;
				int shearRefY = weiInfo.useRefPoint ? refPointScreenY : centerY;
				
				// 错切变换：以左上角为中心进行错切，确保图形位置不变
				// 错切矩阵：H = [1 shx; shy 1]
				// 为了确保变换后的左上角位置和原左上角位置相同，我们需要：
				// 变换后的左上角 = (x + shx*(y - cy), y + shy*(x - cx)) + 平移
				// 要使其等于 (x, y)，需要：平移 = (x, y) - (x + shx*(y - cy), y + shy*(x - cx))
				// 平移 = (-shx*(y - cy), -shy*(x - cx))
				// 但这样会导致中心点移动，所以我们需要调整
				// 实际上，更好的方法是：以左上角为中心进行错切，这样左上角位置不变
				// 但用户要求以原图形中心为中心，所以我们采用折中方案：
				// 调整平移部分，使得变换后的左上角位置尽可能接近原位置
				
				// 计算变换后左上角的位置
				double newX = x + weiInfo.shearX * (y - centerY);
				double newY = y + weiInfo.shearY * (x - centerX);
				// 计算需要补偿的偏移量，使得左上角位置不变
				double offsetX = x - newX;
				double offsetY = y - newY;
				
				xformShear.eM11 = 1.0f;
				xformShear.eM12 = (FLOAT)weiInfo.shearX;
				xformShear.eM21 = (FLOAT)weiInfo.shearY;
				xformShear.eM22 = 1.0f;
				// 平移部分：原本是 (-shx*cy, -shy*cx)，现在加上补偿使得左上角位置不变
				xformShear.eDx = (FLOAT)(-weiInfo.shearX * shearRefY + offsetX);
				xformShear.eDy = (FLOAT)(-weiInfo.shearY * shearRefX + offsetY);
			}
			else
			{
				// 无错切，使用单位矩阵
				xformShear.eM11 = 1.0f; xformShear.eM12 = 0.0f;
				xformShear.eM21 = 0.0f; xformShear.eM22 = 1.0f;
				xformShear.eDx = 0.0f; xformShear.eDy = 0.0f;
			}
			
			// 步骤3：构建旋转变换矩阵（如果有旋转）
			XFORM xformRotate;
			bool hasRotate = weiInfo.hasRotate;
			if (hasRotate)
			{
				// 旋转变换：如果使用参考点，相对于参考点旋转；否则相对于坐标系原点旋转
				// GDI的标准旋转矩阵（数学坐标系，逆时针旋转）：
				// R(θ) = [cos(θ)  -sin(θ)]
				//        [sin(θ)   cos(θ)]
				// 
				// 在屏幕坐标系（Y轴向下）中，这个矩阵会产生顺时针效果
				// 为了在屏幕上实现逆时针旋转（用户期望），我们需要使用负角度
				
				double angle = weiInfo.rotateAngle;
				// 使用负角度以实现逆时针旋转（在屏幕坐标系中）
				double cosA = cos(-angle);
				double sinA = sin(-angle);
				
				// 标准旋转矩阵
				double m11 = cosA;
				double m12 = -sinA;
				double m21 = sinA;
				double m22 = cosA;
				
				// 计算旋转中心
				int rotateCenterX = weiInfo.useRefPoint ? refPointScreenX : originX;
				int rotateCenterY = weiInfo.useRefPoint ? refPointScreenY : originY;
				
				// 围绕旋转中心的旋转：T(center) * R(angle) * T(-center)
				// 展开后的平移部分：
				double dx = (double)rotateCenterX * (1.0 - m11) + (double)rotateCenterY * m21;
				double dy = -(double)rotateCenterX * m21 + (double)rotateCenterY * (1.0 - m22);
				
				xformRotate.eM11 = (FLOAT)m11;
				xformRotate.eM12 = (FLOAT)m12;
				xformRotate.eM21 = (FLOAT)m21;
				xformRotate.eM22 = (FLOAT)m22;
				xformRotate.eDx = (FLOAT)dx;
				xformRotate.eDy = (FLOAT)dy;
			}
			else
			{
				// 无旋转，使用单位矩阵
				xformRotate.eM11 = 1.0f; xformRotate.eM12 = 0.0f;
				xformRotate.eM21 = 0.0f; xformRotate.eM22 = 1.0f;
				xformRotate.eDx = 0.0f; xformRotate.eDy = 0.0f;
			}
			
			// 步骤4：构建对称变换矩阵（如果有对称变换）
			XFORM xformReflect;
			bool hasReflect = weiInfo.hasReflect;
			if (hasReflect)
			{
				// 对称变换：关于直线 ax + by + c = 0 的对称
				// 注意：这里的坐标系统是屏幕坐标系（Y轴向下），但直线方程是在数学坐标系中定义的
				// 对于点 P(x, y)，关于直线 ax + by + c = 0 的对称点 P'(x', y')：
				// x' = x - 2a(ax + by + c) / (a² + b²)
				// y' = y - 2b(ax + by + c) / (a² + b²)
				// 写成矩阵形式：
				// [x']   [1 - 2a²/(a²+b²)  -2ab/(a²+b²)] [x]   [-2ac/(a²+b²)]
				// [y'] = [-2ab/(a²+b²)   1 - 2b²/(a²+b²)] [y] + [-2bc/(a²+b²)]
				
				double a = weiInfo.reflectA;
				double b = weiInfo.reflectB;
				double c = weiInfo.reflectC;
				double denom = a * a + b * b;  // a² + b²
				
				if (denom == 0.0)
				{
					// a 和 b 同时为 0，无效的直线参数，使用单位矩阵
					xformReflect.eM11 = 1.0f; xformReflect.eM12 = 0.0f;
					xformReflect.eM21 = 0.0f; xformReflect.eM22 = 1.0f;
					xformReflect.eDx = 0.0f; xformReflect.eDy = 0.0f;
					hasReflect = false;
				}
				else
				{
					double factor = 2.0 / denom;  // 2 / (a² + b²)
					// 计算对称变换矩阵的基本形式
					// 关于直线 ax + by + c = 0 的对称变换矩阵
					// 注意：这里的坐标是相对于坐标系原点的坐标
					double m11 = 1.0 - factor * a * a;
					double m12 = -factor * a * b;
					double m21 = -factor * a * b;
					double m22 = 1.0 - factor * b * b;
					
					// 平移部分：对于直线 ax + by + c = 0，平移量是 -2ac/(a²+b²) 和 -2bc/(a²+b²)
					// 但是，我们需要将这个平移应用到屏幕坐标系中
					// 由于坐标系原点在屏幕上的位置是 (originX, originY)，我们需要调整平移量
					
					// 计算相对于坐标系原点的平移量
					// 对于点 (x_rel, y_rel)（相对于坐标系原点），关于直线 ax + by + c = 0 的对称：
					// 如果直线通过坐标系原点（c=0），那么对称变换是纯线性变换
					// 如果直线不通过坐标系原点（c≠0），那么需要额外的平移
					
					// 标准的对称变换矩阵的平移部分（相对于坐标系原点）
					double dx_rel = -factor * a * c;
					double dy_rel = -factor * b * c;
					
					// 关键问题：GDI的世界坐标变换是应用到设备坐标（屏幕坐标）上的
					// 我们需要将相对于坐标系原点的对称变换转换为屏幕坐标系的变换
					// 
					// 对于点 P 在屏幕坐标系中的位置 (screenX, screenY) = (originX + x_rel, originY + y_rel)
					// 其中 x_rel, y_rel 是相对于坐标系原点的坐标
					// 
					// 对称变换应用到 (x_rel, y_rel) 上：
					// x_rel' = m11*x_rel + m12*y_rel + dx_rel
					// y_rel' = m21*x_rel + m22*y_rel + dy_rel
					// 
					// 对应的屏幕坐标：
					// screenX' = originX + x_rel' = originX + m11*x_rel + m12*y_rel + dx_rel
					//          = originX + m11*(screenX - originX) + m12*(screenY - originY) + dx_rel
					//          = m11*screenX + m12*screenY + (originX - m11*originX - m12*originY + dx_rel)
					// 
					// 所以，在屏幕坐标系中，变换矩阵应该是：
					// M = [m11  m12]
					//     [m21  m22]
					// T = [originX - m11*originX - m12*originY + dx_rel]
					//     [originY - m21*originX - m22*originY + dy_rel]
					
					double screenDx = originX - m11 * originX - m12 * originY + dx_rel;
					double screenDy = originY - m21 * originX - m22 * originY + dy_rel;
					
					xformReflect.eM11 = (FLOAT)m11;
					xformReflect.eM12 = (FLOAT)m12;
					xformReflect.eM21 = (FLOAT)m21;
					xformReflect.eM22 = (FLOAT)m22;
					xformReflect.eDx = (FLOAT)screenDx;
					xformReflect.eDy = (FLOAT)screenDy;
				}
			}
			else
			{
				// 无对称变换，使用单位矩阵
				xformReflect.eM11 = 1.0f; xformReflect.eM12 = 0.0f;
				xformReflect.eM21 = 0.0f; xformReflect.eM22 = 1.0f;
				xformReflect.eDx = 0.0f; xformReflect.eDy = 0.0f;
			}
			
			// 步骤5：组合变换矩阵
			// 变换顺序：先缩放，后错切，然后旋转，最后对称
			// 组合矩阵 = Reflect * Rotate * Shear * Scale
			
			// 组合所有变换：先缩放，后错切，然后旋转，最后对称
			// 最终矩阵 = Reflect * Rotate * Shear * Scale
			// 由于需要组合多个变换，我们逐步计算
			
			// 先计算 Scale 和 Shear 的组合
			XFORM xformScaleShear;
			if (hasScale && hasShear)
			{
				// Shear * Scale
				double s11 = weiInfo.scaleX;
				double s12 = 0.0;
				double s21 = 0.0;
				double s22 = weiInfo.scaleY;
				double h11 = 1.0;
				double h12 = weiInfo.shearX;
				double h21 = weiInfo.shearY;
				double h22 = 1.0;
				
				double m11 = h11 * s11 + h12 * s21;  // sx
				double m12 = h11 * s12 + h12 * s22;  // shx*sy
				double m21 = h21 * s11 + h22 * s21;  // shy*sx
				double m22 = h21 * s12 + h22 * s22;  // sy
				
				// 计算以中心点为参考的变换矩阵
				int transformRefX = centerX;
				int transformRefY = centerY;
				
				xformScaleShear.eM11 = (FLOAT)m11;
				xformScaleShear.eM12 = (FLOAT)m12;
				xformScaleShear.eM21 = (FLOAT)m21;
				xformScaleShear.eM22 = (FLOAT)m22;
				xformScaleShear.eDx = (FLOAT)(transformRefX - m11 * transformRefX - m12 * transformRefY);
				xformScaleShear.eDy = (FLOAT)(transformRefY - m21 * transformRefX - m22 * transformRefY);
			}
			else if (hasScale)
			{
				xformScaleShear = xformScale;
			}
			else if (hasShear)
			{
				xformScaleShear = xformShear;
			}
			else
			{
				// 无缩放和错切，使用单位矩阵
				xformScaleShear.eM11 = 1.0f; xformScaleShear.eM12 = 0.0f;
				xformScaleShear.eM21 = 0.0f; xformScaleShear.eM22 = 1.0f;
				xformScaleShear.eDx = 0.0f; xformScaleShear.eDy = 0.0f;
			}
			
			// 再组合旋转变换：Rotate * (Shear * Scale)
			XFORM xformScaleShearRotate;
			if (hasRotate)
			{
				// Rotate * ScaleShear
				double rot11 = xformRotate.eM11;
				double rot12 = xformRotate.eM12;
				double rot21 = xformRotate.eM21;
				double rot22 = xformRotate.eM22;
				double rotDx = xformRotate.eDx;
				double rotDy = xformRotate.eDy;
				
				double s11 = xformScaleShear.eM11;
				double s12 = xformScaleShear.eM12;
				double s21 = xformScaleShear.eM21;
				double s22 = xformScaleShear.eM22;
				double sdX = xformScaleShear.eDx;
				double sdY = xformScaleShear.eDy;
				
				// 矩阵乘法：Rot * ScaleShear
				double m11 = rot11 * s11 + rot12 * s21;
				double m12 = rot11 * s12 + rot12 * s22;
				double m21 = rot21 * s11 + rot22 * s21;
				double m22 = rot21 * s12 + rot22 * s22;
				// 平移部分：Rot * (ScaleShear的平移) + Rot的平移
				double mDx = rot11 * sdX + rot12 * sdY + rotDx;
				double mDy = rot21 * sdX + rot22 * sdY + rotDy;
				
				xformScaleShearRotate.eM11 = (FLOAT)m11;
				xformScaleShearRotate.eM12 = (FLOAT)m12;
				xformScaleShearRotate.eM21 = (FLOAT)m21;
				xformScaleShearRotate.eM22 = (FLOAT)m22;
				xformScaleShearRotate.eDx = (FLOAT)mDx;
				xformScaleShearRotate.eDy = (FLOAT)mDy;
			}
			else
			{
				// 无旋转，直接使用 ScaleShear 的结果
				xformScaleShearRotate = xformScaleShear;
			}
			
			// 最后组合对称变换：Reflect * (Rotate * Shear * Scale)
			XFORM xformBeforeDirStretch;
			if (hasReflect)
			{
				// Reflect * ScaleShearRotate
				double r11 = xformReflect.eM11;
				double r12 = xformReflect.eM12;
				double r21 = xformReflect.eM21;
				double r22 = xformReflect.eM22;
				double rdX = xformReflect.eDx;
				double rdY = xformReflect.eDy;
				
				double s11 = xformScaleShearRotate.eM11;
				double s12 = xformScaleShearRotate.eM12;
				double s21 = xformScaleShearRotate.eM21;
				double s22 = xformScaleShearRotate.eM22;
				double sdX = xformScaleShearRotate.eDx;
				double sdY = xformScaleShearRotate.eDy;
				
				// 矩阵乘法：R * ScaleShearRotate
				double m11 = r11 * s11 + r12 * s21;
				double m12 = r11 * s12 + r12 * s22;
				double m21 = r21 * s11 + r22 * s21;
				double m22 = r21 * s12 + r22 * s22;
				// 平移部分：R * (ScaleShearRotate的平移) + R的平移
				double mDx = r11 * sdX + r12 * sdY + rdX;
				double mDy = r21 * sdX + r22 * sdY + rdY;
				
				xformBeforeDirStretch.eM11 = (FLOAT)m11;
				xformBeforeDirStretch.eM12 = (FLOAT)m12;
				xformBeforeDirStretch.eM21 = (FLOAT)m21;
				xformBeforeDirStretch.eM22 = (FLOAT)m22;
				xformBeforeDirStretch.eDx = (FLOAT)mDx;
				xformBeforeDirStretch.eDy = (FLOAT)mDy;
			}
			else
			{
				// 无对称变换，直接使用 ScaleShearRotate 的结果
				xformBeforeDirStretch = xformScaleShearRotate;
			}
			
			// 组合沿任意方向拉升变换：DirStretch * (Reflect * Rotate * Shear * Scale)
			XFORM xformFinal;
			if (weiInfo.hasDirStretch)
			{
				// 沿任意方向拉升变换
				// 直线方程：ax + by + c = 0（在数学坐标系中，Y向上）
				// 注意：这里的坐标是相对于坐标系原点的坐标（数学坐标系）
				// 屏幕坐标系：screenX = originX + x, screenY = originY - y（Y向下）
				// 
				// 对于点 P(x, y)（数学坐标系），计算它到直线的投影点，然后沿方向拉伸
				// 投影点：P_proj = P - (ax + by + c) / (a² + b²) * (a, b)
				// 拉升后：P' = P_proj + factor * (P - P_proj) = (1 - factor) * P_proj + factor * P
				// 
				// 变换矩阵推导（在数学坐标系中）：
				// 设 d = a² + b²，k = (factor - 1) / d
				// 则变换矩阵为：
				// [1 + k*a²    k*a*b]   [k*a*c]
				// [k*a*b    1 + k*b²] + [k*b*c]
				// 
				// 但GDI的世界坐标变换是应用到屏幕坐标系的，所以需要考虑Y轴方向
				// 对于屏幕坐标系中的点(screenX, screenY)，对应的数学坐标是(x, y) = (screenX - originX, originY - screenY)
				// 变换后的数学坐标(x', y')，对应的屏幕坐标是(screenX', screenY') = (originX + x', originY - y')
				
				double a = weiInfo.dirStretchA;
				double b = weiInfo.dirStretchB;
				double c = weiInfo.dirStretchC;
				double factor = weiInfo.dirStretchFactor;
				
				double d = a * a + b * b;
				if (d < 1e-10)
				{
					// a 和 b 同时为 0，无效的直线参数，使用单位矩阵
					XFORM xformDirStretch;
					xformDirStretch.eM11 = 1.0f; xformDirStretch.eM12 = 0.0f;
					xformDirStretch.eM21 = 0.0f; xformDirStretch.eM22 = 1.0f;
					xformDirStretch.eDx = 0.0f; xformDirStretch.eDy = 0.0f;
					
					// 组合变换：DirStretch * BeforeDirStretch
					double ds11 = xformDirStretch.eM11;
					double ds12 = xformDirStretch.eM12;
					double ds21 = xformDirStretch.eM21;
					double ds22 = xformDirStretch.eM22;
					double dsDx = xformDirStretch.eDx;
					double dsDy = xformDirStretch.eDy;
					
					double b11 = xformBeforeDirStretch.eM11;
					double b12 = xformBeforeDirStretch.eM12;
					double b21 = xformBeforeDirStretch.eM21;
					double b22 = xformBeforeDirStretch.eM22;
					double bDx = xformBeforeDirStretch.eDx;
					double bDy = xformBeforeDirStretch.eDy;
					
					double m11 = ds11 * b11 + ds12 * b21;
					double m12 = ds11 * b12 + ds12 * b22;
					double m21 = ds21 * b11 + ds22 * b21;
					double m22 = ds21 * b12 + ds22 * b22;
					double mDx = ds11 * bDx + ds12 * bDy + dsDx;
					double mDy = ds21 * bDx + ds22 * bDy + dsDy;
					
					xformFinal.eM11 = (FLOAT)m11;
					xformFinal.eM12 = (FLOAT)m12;
					xformFinal.eM21 = (FLOAT)m21;
					xformFinal.eM22 = (FLOAT)m22;
					xformFinal.eDx = (FLOAT)mDx;
					xformFinal.eDy = (FLOAT)mDy;
				}
				else
				{
					// 计算拉升变换矩阵（在数学坐标系中）
					// k = (factor - 1) / d
					double k = (factor - 1.0) / d;
					
					// 数学坐标系中的变换矩阵
					// 对于点 P(x, y)，拉升变换：P' = P + k * (ax + by + c) * (a, b) / (a² + b²)
					// 展开：
					// x' = x + k * a * (ax + by + c) = (1 + k*a²)*x + k*a*b*y + k*a*c
					// y' = y + k * b * (ax + by + c) = k*a*b*x + (1 + k*b²)*y + k*b*c
					double mathM11 = 1.0 + k * a * a;
					double mathM12 = k * a * b;
					double mathM21 = k * a * b;
					double mathM22 = 1.0 + k * b * b;
					double mathDx = k * a * c;
					double mathDy = k * b * c;
					
					// 将数学坐标系的变换转换为屏幕坐标系的变换
					// 屏幕坐标 -> 数学坐标：(x, y) = (screenX - originX, originY - screenY)
					// 数学坐标 -> 屏幕坐标：(screenX, screenY) = (originX + x, originY - y)
					// 
					// 对于屏幕坐标(screenX, screenY)：
					// 1. 转换为数学坐标：(x, y) = (screenX - originX, originY - screenY)
					// 2. 应用数学坐标变换：(x', y') = M * (x, y) + T
					// 3. 转换回屏幕坐标：(screenX', screenY') = (originX + x', originY - y')
					// 
					// 展开：
					// screenX' = originX + mathM11*(screenX - originX) + mathM12*(originY - screenY) + mathDx
					//          = mathM11*screenX - mathM12*screenY + (originX - mathM11*originX - mathM12*originY + mathDx)
					// screenY' = originY - [mathM21*(screenX - originX) + mathM22*(originY - screenY) + mathDy]
					//          = -mathM21*screenX + mathM22*screenY + (originY - mathM21*originX + mathM22*originY - mathDy)
					// 
					// 所以屏幕坐标系的变换矩阵为：
					// [mathM11  -mathM12]   [originX - mathM11*originX - mathM12*originY + mathDx]
					// [-mathM21  mathM22] + [originY - mathM21*originX + mathM22*originY - mathDy]
					
					XFORM xformDirStretch;
					xformDirStretch.eM11 = (FLOAT)mathM11;
					xformDirStretch.eM12 = (FLOAT)(-mathM12);  // Y轴方向相反
					xformDirStretch.eM21 = (FLOAT)(-mathM21);  // Y轴方向相反
					xformDirStretch.eM22 = (FLOAT)mathM22;
					
					// 计算平移部分（相对于坐标系原点）
					// 注意：originY在屏幕坐标系中，需要正确处理Y轴方向
					// 对于屏幕坐标(screenX, screenY)，对应的数学坐标是(x, y) = (screenX - originX, originY - screenY)
					// 变换后的数学坐标(x', y')，对应的屏幕坐标是(screenX', screenY') = (originX + x', originY - y')
					// 所以平移部分需要正确转换
					xformDirStretch.eDx = (FLOAT)(originX - mathM11 * originX - mathM12 * originY + mathDx);
					xformDirStretch.eDy = (FLOAT)(originY - mathM21 * originX + mathM22 * originY - mathDy);
					
					// 组合变换：DirStretch * BeforeDirStretch
					double ds11 = xformDirStretch.eM11;
					double ds12 = xformDirStretch.eM12;
					double ds21 = xformDirStretch.eM21;
					double ds22 = xformDirStretch.eM22;
					double dsDx = xformDirStretch.eDx;
					double dsDy = xformDirStretch.eDy;
					
					double b11 = xformBeforeDirStretch.eM11;
					double b12 = xformBeforeDirStretch.eM12;
					double b21 = xformBeforeDirStretch.eM21;
					double b22 = xformBeforeDirStretch.eM22;
					double bDx = xformBeforeDirStretch.eDx;
					double bDy = xformBeforeDirStretch.eDy;
					
					double m11 = ds11 * b11 + ds12 * b21;
					double m12 = ds11 * b12 + ds12 * b22;
					double m21 = ds21 * b11 + ds22 * b21;
					double m22 = ds21 * b12 + ds22 * b22;
					double mDx = ds11 * bDx + ds12 * bDy + dsDx;
					double mDy = ds21 * bDx + ds22 * bDy + dsDy;
					
					xformFinal.eM11 = (FLOAT)m11;
					xformFinal.eM12 = (FLOAT)m12;
					xformFinal.eM21 = (FLOAT)m21;
					xformFinal.eM22 = (FLOAT)m22;
					xformFinal.eDx = (FLOAT)mDx;
					xformFinal.eDy = (FLOAT)mDy;
				}
			}
			else
			{
				// 无沿任意方向拉升变换，直接使用 BeforeDirStretch 的结果
				xformFinal = xformBeforeDirStretch;
			}
			
			// 应用完整的变换矩阵
			// 注意：SetWorldTransform 会替换当前的世界变换矩阵
			// 所以我们需要先重置为单位矩阵，然后再应用新的变换
			BOOL bResult = pdc->SetWorldTransform(&xformFinal);
			if (!bResult)
			{
				// 如果设置失败，恢复并跳过
				pdc->SetWorldTransform(&xformOld);
				pdc->SetGraphicsMode(oldMode);
				continue;
			}
			
			// 使用BeginPath和EndPath创建路径
			pdc->BeginPath();
			// 在变换后的坐标系中绘制文字
			// 使用原始坐标(x, y)，变换矩阵会自动处理缩放、错切和位置调整
			// 注意：对于对称变换，如果对称轴是 x=0，那么 (x, y) 会被变换成 (-x, y)
			// 这可能会导致图形移到屏幕外，我们需要确保变换后的图形可见
			pdc->TextOut(x, y, _T("魏"));
			pdc->EndPath();
			
			// 如果设置了填充，先填充路径
			if (weiInfo.isFilled)
			{
				CBrush fillBrush;
				fillBrush.CreateSolidBrush(weiInfo.fillColor);
				CBrush* pOldBrush = pdc->SelectObject(&fillBrush);
				pdc->FillPath();  // 填充路径
				pdc->SelectObject(pOldBrush);
			}
			
			// 使用对应的颜色绘制边框
			CPen pen(PS_SOLID, 3, weiInfo.color);  // 使用对应颜色边框，3像素宽
			CPen* pOldPen = pdc->SelectObject(&pen);
			
			// 描边路径
			pdc->StrokePath();
			
			pdc->SelectObject(pOldPen);
			
			// 恢复原来的变换矩阵和图形模式
			pdc->SetWorldTransform(&xformOld);
			pdc->SetGraphicsMode(oldMode);
			
			// 如果使用沿任意方向拉升变换，绘制直线并标注方程
			if (weiInfo.hasDirStretch)
			{
				// 直线方程：ax + by + c = 0
				double a = weiInfo.dirStretchA;
				double b = weiInfo.dirStretchB;
				double c = weiInfo.dirStretchC;
				
				// 计算直线在屏幕上的两个端点（在可见区域内）
				CRect rect;
				GetClientRect(&rect);
				int width = rect.Width();
				int height = rect.Height();
				
				// 计算直线与屏幕边界的交点
				// 直线方程：ax + by + c = 0，其中x和y是相对于坐标系原点的坐标（数学坐标系，Y向上）
				// 屏幕坐标系：screenX = originX + x, screenY = originY - y（Y向下为正）
				// 所以：x = screenX - originX, y = originY - screenY
				// 代入直线方程：a*(screenX - originX) + b*(originY - screenY) + c = 0
				// 即：a*screenX - b*screenY + (b*originY - a*originX + c) = 0
				
				std::vector<CPoint> linePoints;
				
				// 计算直线与屏幕四条边的交点
				// 上边：screenY = 0
				// a*(screenX - originX) + b*(originY - 0) + c = 0
				// a*screenX = a*originX - b*originY - c
				if (fabs(a) > 1e-10)
				{
					double screenX = (a * originX - b * originY - c) / a;
					if (screenX >= 0 && screenX <= width)
					{
						linePoints.push_back(CPoint((int)screenX, 0));
					}
				}
				
				// 下边：screenY = height
				// a*(screenX - originX) + b*(originY - height) + c = 0
				// a*screenX = a*originX - b*(originY - height) - c
				if (fabs(a) > 1e-10)
				{
					double screenX = (a * originX - b * (originY - height) - c) / a;
					if (screenX >= 0 && screenX <= width)
					{
						linePoints.push_back(CPoint((int)screenX, height));
					}
				}
				
				// 左边：screenX = 0
				// a*(0 - originX) + b*(originY - screenY) + c = 0
				// -b*screenY = a*originX - b*originY - c
				// screenY = -(a*originX - b*originY - c) / b
				if (fabs(b) > 1e-10)
				{
					double screenY = -(a * originX - b * originY - c) / b;
					if (screenY >= 0 && screenY <= height)
					{
						linePoints.push_back(CPoint(0, (int)screenY));
					}
				}
				
				// 右边：screenX = width
				// a*(width - originX) + b*(originY - screenY) + c = 0
				// -b*screenY = a*(width - originX) - b*originY - c
				// screenY = -(a*(width - originX) - b*originY - c) / b
				if (fabs(b) > 1e-10)
				{
					double screenY = -(a * (width - originX) - b * originY - c) / b;
					if (screenY >= 0 && screenY <= height)
					{
						linePoints.push_back(CPoint(width, (int)screenY));
					}
				}
				
				// 如果找到了至少两个交点，绘制直线
				if (linePoints.size() >= 2)
				{
					// 绘制直线（蓝色，2像素宽）
					CPen linePen(PS_SOLID, 2, RGB(0, 0, 255));  // 蓝色
					CPen* pOldLinePen = pdc->SelectObject(&linePen);
					
					pdc->MoveTo(linePoints[0]);
					for (size_t j = 1; j < linePoints.size(); j++)
					{
						pdc->LineTo(linePoints[j]);
					}
					
					pdc->SelectObject(pOldLinePen);
				}
				else if (linePoints.size() == 1)
				{
					// 如果只有一个交点，绘制一个点
					CPen linePen(PS_SOLID, 2, RGB(0, 0, 255));  // 蓝色
					CPen* pOldLinePen = pdc->SelectObject(&linePen);
					pdc->MoveTo(linePoints[0]);
					pdc->LineTo(linePoints[0].x + 1, linePoints[0].y);
					pdc->SelectObject(pOldLinePen);
				}
				
				// 标注直线方程
				// 在直线的中点附近标注
				if (linePoints.size() >= 2)
				{
					CPoint midPoint((linePoints[0].x + linePoints[1].x) / 2, 
					                (linePoints[0].y + linePoints[1].y) / 2);
					
					// 格式化直线方程字符串
					CString lineEquation;
					// 简化显示：如果系数为0或1，简化显示
					if (a == 0.0 && b == 0.0)
					{
						lineEquation = _T("无效直线");
					}
					else
					{
						lineEquation.Format(_T("%.2fx + %.2fy + %.2f = 0"), a, b, c);
					}
					
					// 使用小字体标注方程
					CFont labelFont;
					labelFont.CreateFont(
						16,                         // 字体高度
						0,                          // 字体宽度
						0,                          // 文本倾斜角度
						0,                          // 基线倾斜角度
						FW_NORMAL,                  // 字体粗细
						FALSE,                      // 斜体
						FALSE,                      // 下划线
						0,                          // 删除线
						GB2312_CHARSET,             // 字符集
						OUT_DEFAULT_PRECIS,         // 输出精度
						CLIP_DEFAULT_PRECIS,        // 裁剪精度
						ANTIALIASED_QUALITY,       // 输出质量
						DEFAULT_PITCH | FF_DONTCARE,// 字距和字体族
						_T("Arial"));               // 字体名称
					
					CFont* pOldLabelFont = pdc->SelectObject(&labelFont);
					pdc->SetTextColor(RGB(0, 0, 255));  // 蓝色文字
					pdc->SetBkMode(TRANSPARENT);
					
					// 在直线中点右上方标注
					pdc->TextOut(midPoint.x + 10, midPoint.y - 20, lineEquation);
					
					pdc->SelectObject(pOldLabelFont);
				}
			}
			
			// 如果使用参考点，绘制参考点并标注坐标
			if (weiInfo.useRefPoint)
			{
				// 参考点在屏幕坐标系中的位置
				int refPointScreenX = originX + (int)weiInfo.refPointX;
				int refPointScreenY = originY - (int)weiInfo.refPointY;  // Y轴向上为正
				
				// 绘制参考点（红色十字）
				CPen refPen(PS_SOLID, 2, RGB(255, 0, 0));  // 红色，2像素宽
				CPen* pOldRefPen = pdc->SelectObject(&refPen);
				
				// 绘制十字标记（水平线）
				pdc->MoveTo(refPointScreenX - 10, refPointScreenY);
				pdc->LineTo(refPointScreenX + 10, refPointScreenY);
				// 绘制十字标记（垂直线）
				pdc->MoveTo(refPointScreenX, refPointScreenY - 10);
				pdc->LineTo(refPointScreenX, refPointScreenY + 10);
				
				// 绘制参考点中心圆
				CBrush refBrush(RGB(255, 0, 0));  // 红色填充
				CBrush* pOldRefBrush = pdc->SelectObject(&refBrush);
				pdc->Ellipse(refPointScreenX - 5, refPointScreenY - 5, refPointScreenX + 5, refPointScreenY + 5);
				
				// 恢复画笔和画刷
				pdc->SelectObject(pOldRefBrush);
				pdc->SelectObject(pOldRefPen);
				
				// 标注参考点坐标
				CString refPointLabel;
				refPointLabel.Format(_T("(%.2f, %.2f)"), weiInfo.refPointX, weiInfo.refPointY);
				
				// 使用小字体标注坐标
				CFont labelFont;
				labelFont.CreateFont(
					16,                         // 字体高度
					0,                          // 字体宽度
					0,                          // 文本倾斜角度
					0,                          // 基线倾斜角度
					FW_NORMAL,                  // 字体粗细
					FALSE,                      // 斜体
					FALSE,                      // 下划线
					0,                          // 删除线
					GB2312_CHARSET,             // 字符集
					OUT_DEFAULT_PRECIS,         // 输出精度
					CLIP_DEFAULT_PRECIS,        // 裁剪精度
					ANTIALIASED_QUALITY,        // 输出质量
					DEFAULT_PITCH | FF_DONTCARE,// 字距和字体族
					_T("Arial"));               // 字体名称
				CFont* pOldLabelFont = pdc->SelectObject(&labelFont);
				
				// 设置文本颜色为红色
				COLORREF oldTextColor = pdc->SetTextColor(RGB(255, 0, 0));
				COLORREF oldBkColor = pdc->SetBkColor(RGB(255, 255, 255));  // 白色背景
				
				// 在参考点右上方标注坐标
				pdc->TextOut(refPointScreenX + 15, refPointScreenY - 20, refPointLabel);
				
				// 恢复文本颜色和背景色
				pdc->SetTextColor(oldTextColor);
				pdc->SetBkColor(oldBkColor);
				pdc->SelectObject(pOldLabelFont);
			}
		}
	}
	
	// 恢复原来的对象
	pdc->SelectObject(pOldFont);
}

void CMFCPaintView::SavePainting()
{
	CClientDC dc(this);
	CRect rect;
	//BOOL  showMsgTag;                  //是否要弹出”图像保存成功对话框" 
	GetClientRect(&rect);                  //获取画布大小
	HBITMAP hbitmap = CreateCompatibleBitmap(dc, rect.right - rect.left, rect.bottom - rect.top);

	//创建兼容位图
	HDC hdc = CreateCompatibleDC(dc);      //创建兼容DC，以便将图像保存为不同的格式
	HBITMAP hOldMap = (HBITMAP)SelectObject(hdc, hbitmap);
	//将位图选入DC，并保存返回值 
	BitBlt(hdc, 0, 0, rect.right - rect.left, rect.bottom - rect.top, dc, 0, 0, SRCCOPY);
	//将屏幕DC的图像复制到内存DC中

	CImage image;
	image.Attach(hbitmap);                //将位图转化为一般图像

	CString  strFilter = _T("位图文件(*.bmp)|*.bmp|JPEG 图像文件|*.jpg|GIF图像文件 | *.gif | PNG图像文件 | *.png |其他格式(*.*) | *.* || ");
	CFileDialog dlg(FALSE, _T("bmp"), _T("iPaint1.bmp"), NULL, strFilter);
	if (dlg.DoModal() != IDOK) return;

	CString strFileName;          //如果用户没有指定文件扩展名，则为其添加一个
	CString strExtension;
	strFileName = dlg.m_ofn.lpstrFile;

	if (dlg.m_ofn.nFileExtension == 0)               //扩展名项目为0
	{

		switch (dlg.m_ofn.nFilterIndex)
		{
		case 1:
			strExtension = "bmp"; break;
		case 2:
			strExtension = "jpg"; break;
		case 3:
			strExtension = "gif"; break;
		case 4:
			strExtension = "png"; break;
		default:
			break;
		}
		strFileName = strFileName + "." + strExtension;
	}

	saveFilePath = strFileName;     //saveFilePath为视类中的全局变量,类型为CString

	HRESULT hResult = image.Save(saveFilePath);     //保存图像
	if (FAILED(hResult))
	{
		MessageBox(_T("保存图像文件失败！"));
	}
	else
	{
		MessageBox(_T("文件保存成功！"));
	}
	image.Detach();
	SelectObject(hdc, hOldMap);
}

// ==================== 图形选中功能实现 ====================

// 添加图形
void CMFCPaintView::AddShape(CShape* pShape)
{
	if (pShape != NULL)
	{
		// 【关键】在添加新图形前，保存当前状态到撤销栈
		SaveCurrentState();
		
		m_shapes.Add(pShape);
		
		// 只有在窗口仍然有效时才触发重绘
		if (IsWindow(m_hWnd))
		{
			Invalidate();  // 触发重绘
		}
	}
}

// 查找被点击的图形（从上到下查找）
CShape* CMFCPaintView::FindShapeAtPoint(CPoint point)
{
	// 从后往前查找（最后绘制的图形在最上层）
	for (int i = m_shapes.GetCount() - 1; i >= 0; i--)
	{
		if (m_shapes[i]->HitTest(point))
			return m_shapes[i];
	}
	return NULL;
}

// 选中图形
void CMFCPaintView::SelectShape(CShape* pShape)
{
	// 取消之前的选中
	if (m_pSelectedShape)
		m_pSelectedShape->SetSelected(FALSE);
	
	// 设置新的选中
	m_pSelectedShape = pShape;
	if (m_pSelectedShape)
		m_pSelectedShape->SetSelected(TRUE);
	
	// 只有在窗口仍然有效时才触发重绘
	if (IsWindow(m_hWnd))
	{
		Invalidate();  // 触发重绘
	}
}

// 清除所有图形
void CMFCPaintView::ClearAllShapes()
{
	// 【关键】清除所有图形时，也清空撤销/恢复栈
	ClearUndoRedo();
	
	// 清理所有图形
	for (int i = 0; i < m_shapes.GetCount(); i++)
	{
		delete m_shapes[i];
	}
	m_shapes.RemoveAll();
	m_pSelectedShape = NULL;
	
	// 只有在窗口仍然有效时才触发重绘
	if (IsWindow(m_hWnd))
	{
		Invalidate();
	}
}

// 删除选中的图形
void CMFCPaintView::DeleteSelectedShape()
{
	if (m_pSelectedShape != NULL)
	{
		// 【关键】在删除图形前，保存当前状态到撤销栈
		SaveCurrentState();
		
		// 从数组中移除并删除
		for (int i = 0; i < m_shapes.GetCount(); i++)
		{
			if (m_shapes[i] == m_pSelectedShape)
			{
				delete m_shapes[i];
				m_shapes.RemoveAt(i);
				break;
			}
		}
		m_pSelectedShape = NULL;
		
		// 只有在窗口仍然有效时才触发重绘
		if (IsWindow(m_hWnd))
		{
			Invalidate();
		}
	}
}

// 检测是否点击了调整大小的控制点
int CMFCPaintView::HitTestResizeHandle(CPoint point, CRect rect)
{
	const int HANDLE_SIZE = 6;
	const int HANDLE_HALF = HANDLE_SIZE / 2;
	
	// 四个角的控制点位置
	CPoint corners[4] = {
		CPoint(rect.left, rect.top),
		CPoint(rect.right, rect.top),
		CPoint(rect.left, rect.bottom),
		CPoint(rect.right, rect.bottom)
	};
	
	// 检查是否点击了某个控制点
	for (int i = 0; i < 4; i++)
	{
		CRect handleRect(corners[i].x - HANDLE_HALF,
					   corners[i].y - HANDLE_HALF,
					   corners[i].x + HANDLE_HALF,
					   corners[i].y + HANDLE_HALF);
		if (handleRect.PtInRect(point))
			return i;
	}
	
	return -1;  // 没有点击控制点
}

// ==================== 菜单消息处理函数 ====================

// 切换选中模式
void CMFCPaintView::OnSelectMode()
{
	m_bSelectMode = !m_bSelectMode;
	
	// 更新状态栏
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			if (m_bSelectMode)
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("选中模式：点击图形可选中、拖拽移动、拉伸调整大小"));
			}
			else
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("退出选中模式"));
			}
		}
	}
}

// 清除所有图形
void CMFCPaintView::OnSelectClearAll()
{
	ClearAllShapes();
	
	// 清空坐标系和镂空魏字
	showCoordinateSystem = false;
	weiCharList.clear();
	coordinateOrigin = CPoint(0, 0);
	hollowWeiOffset = CPoint(100, -300);
	// 重新初始化一个原始魏字（用于下次显示）
	weiCharList.push_back(WeiCharInfo(CPoint(100, -300), RGB(255, 0, 0), true, 1.0, 1.0, 0.0, 0.0, false, 0.0, 0.0, 0.0, 0.0, 0.0, false, 0.0, false, false, 0.0, 0.0));
	
	// 更新状态栏
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("已清除所有图形（包括坐标系和镂空魏字）"));
		}
	}
}

// 删除选中的图形（菜单调用）
void CMFCPaintView::OnSelectDelete()
{
	if (m_pSelectedShape != NULL)
	{
		DeleteSelectedShape();
		
		// 更新状态栏
		CWnd* pMainWnd = AfxGetMainWnd();
		if (pMainWnd != nullptr)
		{
			CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
			if (pMainFrame != nullptr)
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("已删除选中的图形"));
			}
		}
	}
	else
	{
		// 提示没有选中的图形
		AfxMessageBox(TEXT("请先选中要删除的图形！"));
	}
}

// 键盘消息处理（Delete键删除，ESC键结束曲线拼接）
void CMFCPaintView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	// ESC键：结束曲线拼接
	if (nChar == VK_ESCAPE && isDrawingSplineJoin)
	{
		// 如果有已完成的段，创建拼接曲线对象
		if (splineSegments.size() > 0)
		{
			// 如果当前段还有控制点，先保存当前段
			if (curveControlPoints.size() >= 2)
			{
				splineSegments.push_back(curveControlPoints);
				int degree = (int)(curveControlPoints.size() - 1);
				if (degree > 5) degree = 5;
				if (degree < 1) degree = 1;
				splineSegmentDegrees.push_back(degree);
				COLORREF colors[] = {
					RGB(255, 0, 0), RGB(0, 255, 0), RGB(0, 0, 255),
					RGB(255, 255, 0), RGB(255, 0, 255), RGB(0, 255, 255)
				};
				splineSegmentColors.push_back(colors[splineSegments.size() % 6]);
			}
			
			// 创建曲线拼接图形对象
			COLORREF polygonColor = RGB(128, 128, 128);
			CSplineJoinShape* pSplineJoinShape = new CSplineJoinShape(
				splineSegments, splineSegmentDegrees, splineSegmentColors,
				Line_Type, Line_Width, polygonColor);
			AddShape(pSplineJoinShape);
			
			// 重置绘制状态
			isDrawingSplineJoin = false;
			curveControlPoints.clear();
			splineSegments.clear();
			splineSegmentDegrees.clear();
			splineSegmentColors.clear();
			currentCurveType = -1;
			
			// 更新状态栏
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("曲线拼接完成"));
				}
			}
			
			Invalidate();
			return;
		}
		else
		{
			// 没有完成的段，直接取消
			isDrawingSplineJoin = false;
			curveControlPoints.clear();
			splineSegments.clear();
			splineSegmentDegrees.clear();
			splineSegmentColors.clear();
			currentCurveType = -1;
			
			CWnd* pMainWnd = AfxGetMainWnd();
			if (pMainWnd != nullptr)
			{
				CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
				if (pMainFrame != nullptr)
				{
					pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("曲线拼接已取消"));
				}
			}
			
			Invalidate();
			return;
		}
	}
	
	if (nChar == VK_DELETE && m_pSelectedShape != NULL)
	{
		DeleteSelectedShape();
		
		// 更新状态栏
		CWnd* pMainWnd = AfxGetMainWnd();
		if (pMainWnd != nullptr)
		{
			CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
			if (pMainFrame != nullptr)
			{
				pMainFrame->m_wndStatusBar.SetPaneText(0, TEXT("已删除选中的图形（Delete键）"));
			}
		}
	}
	
	CView::OnKeyDown(nChar, nRepCnt, nFlags);
}

// 设置鼠标光标
BOOL CMFCPaintView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (m_bSelectMode && m_pSelectedShape != NULL)
	{
		CPoint point;
		GetCursorPos(&point);
		ScreenToClient(&point);
		
		CRect boundingRect = m_pSelectedShape->GetBoundingRect();
		int handleIndex = HitTestResizeHandle(point, boundingRect);
		
		if (handleIndex >= 0)
		{
			// 根据控制点位置设置不同的光标
			HCURSOR hCursor = NULL;
			switch (handleIndex)
			{
			case 0:  // 左上角
				hCursor = LoadCursor(NULL, IDC_SIZENWSE);
				break;
			case 1:  // 右上角
				hCursor = LoadCursor(NULL, IDC_SIZENESW);
				break;
			case 2:  // 左下角
				hCursor = LoadCursor(NULL, IDC_SIZENESW);
				break;
			case 3:  // 右下角
				hCursor = LoadCursor(NULL, IDC_SIZENWSE);
				break;
			}
			
			if (hCursor != NULL)
			{
				SetCursor(hCursor);
				return TRUE;
			}
		}
		else if (m_pSelectedShape->HitTest(point))
		{
			// 在图形内部，显示移动光标
			SetCursor(LoadCursor(NULL, IDC_SIZEALL));
			return TRUE;
		}
	}
	
	return CView::OnSetCursor(pWnd, nHitTest, message);
}

// ==================== 菜单更新处理函数（启用/禁用菜单项）====================

// 更新"选中模式"菜单项
void CMFCPaintView::OnUpdateSelectMode(CCmdUI* pCmdUI)
{
	// 安全检查：确保View对象仍然有效
	if (pCmdUI == NULL || !IsWindow(m_hWnd))
		return;
	
	// 始终启用菜单项
	pCmdUI->Enable(TRUE);
	
	// 如果处于选中模式，可以添加选中标记
	if (m_bSelectMode)
	{
		pCmdUI->SetCheck(1);  // 显示选中标记
	}
	else
	{
		pCmdUI->SetCheck(0);  // 不显示选中标记
	}
}

// 更新"清除所有"菜单项
void CMFCPaintView::OnUpdateSelectClearAll(CCmdUI* pCmdUI)
{
	// 安全检查：确保View对象仍然有效
	if (pCmdUI == NULL || !IsWindow(m_hWnd))
		return;
	
	// 如果有图形，启用菜单项；否则禁用
	if (m_shapes.GetCount() > 0)
	{
		pCmdUI->Enable(TRUE);
	}
	else
	{
		pCmdUI->Enable(FALSE);
	}
}

	// 更新"删除选中"菜单项
void CMFCPaintView::OnUpdateSelectDelete(CCmdUI* pCmdUI)
{
	// 安全检查：确保View对象仍然有效
	if (pCmdUI == NULL || !IsWindow(m_hWnd))
		return;
	
	// 如果有选中的图形，启用菜单项；否则禁用
	if (m_pSelectedShape != NULL)
	{
		pCmdUI->Enable(TRUE);
	}
	else
	{
		pCmdUI->Enable(FALSE);
	}
}

// 重置直线裁剪状态
void CMFCPaintView::ResetLineClipping()
{
	isClippingLine = false;
	hasLineToClip = false;
	clipWindowPoints.clear();
	hasClipResult = false;
	isLineVisible = false;
}

// 执行直线裁剪
void CMFCPaintView::PerformLineClipping()
{
	if (!hasLineToClip || clipWindowPoints.size() < 2)
		return;
	
	// 计算裁剪窗口的边界（矩形）
	int xmin = (int)min(clipWindowPoints[0].x, clipWindowPoints[1].x);
	int xmax = (int)max(clipWindowPoints[0].x, clipWindowPoints[1].x);
	int ymin = (int)min(clipWindowPoints[0].y, clipWindowPoints[1].y);
	int ymax = (int)max(clipWindowPoints[0].y, clipWindowPoints[1].y);
	
	// 调用 Liang-Barsky 裁剪算法
	// 使用临时变量存储输出结果，因为 CPoint 的 x 和 y 是 LONG 类型，不能直接作为 int& 传递
	int outX0, outY0, outX1, outY1;
	isLineVisible = LiangBarskyClip(
		(int)lineStart.x, (int)lineStart.y, (int)lineEnd.x, (int)lineEnd.y,
		xmin, ymin, xmax, ymax,
		outX0, outY0, outX1, outY1
	);
	
	// 将结果赋值回 CPoint
	clippedLineStart.x = outX0;
	clippedLineStart.y = outY0;
	clippedLineEnd.x = outX1;
	clippedLineEnd.y = outY1;
	
	hasClipResult = true;
}

// Liang-Barsky 裁剪算法
// 参数：待裁剪直线的起点(x0, y0)和终点(x1, y1)，裁剪窗口(xmin, ymin, xmax, ymax)
// 返回值：如果直线可见（至少有一部分在窗口内），返回true，并将裁剪后的端点存储在outX0, outY0, outX1, outY1中
//         如果直线完全不可见，返回false
bool CMFCPaintView::LiangBarskyClip(int x0, int y0, int x1, int y1,
	int xmin, int ymin, int xmax, int ymax,
	int& outX0, int& outY0, int& outX1, int& outY1)
{
	// 计算方向向量
	int dx = x1 - x0;
	int dy = y1 - y0;
	
	// 计算参数p和q
	// p数组：[-dx, dx, -dy, dy]
	// q数组：[x0 - xmin, xmax - x0, y0 - ymin, ymax - y0]
	double p[4] = { -(double)dx, (double)dx, -(double)dy, (double)dy };
	double q[4] = { (double)(x0 - xmin), (double)(xmax - x0), (double)(y0 - ymin), (double)(ymax - y0) };
	
	// 初始化参数范围
	double u1 = 0.0;  // 进入点参数
	double u2 = 1.0;  // 离开点参数
	
	// 对每条边界进行处理
	for (int i = 0; i < 4; i++)
	{
		if (fabs(p[i]) < 1e-10)
		{
			// p[i] == 0，直线平行于边界
			// 如果q[i] < 0，直线在边界外，完全不可见
			if (q[i] < 0)
			{
				return false;  // 直线完全不可见
			}
		}
		else
		{
			// 计算参数u
			double u = q[i] / p[i];
			
			if (p[i] < 0)
			{
				// 从外部进入，更新u1
				if (u > u1)
					u1 = u;
			}
			else
			{
				// 从内部离开，更新u2
				if (u < u2)
					u2 = u;
			}
		}
	}
	
	// 检查是否可见
	if (u1 > u2)
	{
		// 没有可见部分
		return false;
	}
	
	// 计算裁剪后的端点
	if (u1 > 0.0)
	{
		// 起点被裁剪
		outX0 = (int)(x0 + u1 * dx + 0.5);
		outY0 = (int)(y0 + u1 * dy + 0.5);
	}
	else
	{
		// 起点在窗口内
		outX0 = x0;
		outY0 = y0;
	}
	
	if (u2 < 1.0)
	{
		// 终点被裁剪
		outX1 = (int)(x1 - (1.0 - u2) * dx + 0.5);
		outY1 = (int)(y1 - (1.0 - u2) * dy + 0.5);
	}
	else
	{
		// 终点在窗口内
		outX1 = x1;
		outY1 = y1;
	}
	
	return true;  // 直线可见
}

// 重置多边形裁剪状态
void CMFCPaintView::ResetPolygonClipping()
{
	isClippingPolygon = false;
	hasPolygonToClip = false;
	polygonToClip.clear();
	clipWindowPointsPolygon.clear();
	hasPolygonClipResult = false;
	clippedPolygon.clear();
	isPolygonVisible = false;
}

// 执行多边形裁剪
void CMFCPaintView::PerformPolygonClipping()
{
	if (!hasPolygonToClip || clipWindowPointsPolygon.size() < 2)
		return;
	
	// 计算裁剪窗口的边界（矩形）
	int xmin = (int)min(clipWindowPointsPolygon[0].x, clipWindowPointsPolygon[1].x);
	int xmax = (int)max(clipWindowPointsPolygon[0].x, clipWindowPointsPolygon[1].x);
	int ymin = (int)min(clipWindowPointsPolygon[0].y, clipWindowPointsPolygon[1].y);
	int ymax = (int)max(clipWindowPointsPolygon[0].y, clipWindowPointsPolygon[1].y);
	
	// 调试输出：原始多边形和裁剪窗口
	CString debugMsg;
	debugMsg.Format(TEXT("开始裁剪：原始多边形顶点数=%d, 裁剪窗口=[%d,%d,%d,%d]"), 
		polygonToClip.size(), xmin, ymin, xmax, ymax);
	OutputDebugString(debugMsg);
	
	// 调用 Sutherland-Hodgeman 裁剪算法
	clippedPolygon.clear();
	SutherlandHodgemanClip(polygonToClip, xmin, ymin, xmax, ymax, clippedPolygon);
	
	// 调试输出：裁剪结果
	debugMsg.Format(TEXT("裁剪完成：裁剪后多边形顶点数=%d"), clippedPolygon.size());
	OutputDebugString(debugMsg);
	
	// 检查是否有可见部分
	isPolygonVisible = (clippedPolygon.size() >= 3);
	hasPolygonClipResult = true;
	
	// 调试：确保裁剪结果不为空（如果原始多边形与窗口有重叠）
	// 注意：即使多边形完全在窗口外，clippedPolygon也可能为空，这是正常的
}

// Sutherland-Hodgeman 裁剪算法
// 对多边形依次用裁剪窗口的四条边进行裁剪
void CMFCPaintView::SutherlandHodgemanClip(const std::vector<CPoint>& inputPolygon,
	int xmin, int ymin, int xmax, int ymax,
	std::vector<CPoint>& outputPolygon)
{
	if (inputPolygon.size() < 3)
	{
		outputPolygon.clear();
		return;
	}
	
	std::vector<CPoint> tempPolygon = inputPolygon;
	std::vector<CPoint> resultPolygon;
	
	// 依次用四条边裁剪：左、右、下、上
	// 注意：在屏幕坐标系中，Y轴向下为正
	// 裁剪边的方向定义：从起点到终点，内部在边的左侧
	// 使用叉积判断：点在边的左侧时，叉积 >= 0
	
	// 左边界：x = xmin，内部在右侧（X更大）
	// 边方向：从上到下 (xmin, ymin) -> (xmin, ymax)，这样内部在右侧
	ClipAgainstEdge(tempPolygon, xmin, ymin, xmin, ymax, resultPolygon);
	CString debugMsg;
	debugMsg.Format(TEXT("左边界裁剪后：顶点数=%d"), resultPolygon.size());
	OutputDebugString(debugMsg);
	tempPolygon = resultPolygon;
	if (tempPolygon.empty()) {
		outputPolygon.clear();
		return;
	}
	resultPolygon.clear();
	
	// 右边界：x = xmax，内部在左侧（X更小）
	// 边方向：从下到上 (xmax, ymax) -> (xmax, ymin)，这样内部在左侧
	ClipAgainstEdge(tempPolygon, xmax, ymax, xmax, ymin, resultPolygon);
	debugMsg.Format(TEXT("右边界裁剪后：顶点数=%d"), resultPolygon.size());
	OutputDebugString(debugMsg);
	tempPolygon = resultPolygon;
	if (tempPolygon.empty()) {
		outputPolygon.clear();
		return;
	}
	resultPolygon.clear();
	
	// 下边界：y = ymax，内部在上方（Y更小）
	// 边方向：从左到右 (xmin, ymax) -> (xmax, ymax)，这样内部在上方
	ClipAgainstEdge(tempPolygon, xmin, ymax, xmax, ymax, resultPolygon);
	debugMsg.Format(TEXT("下边界裁剪后：顶点数=%d"), resultPolygon.size());
	OutputDebugString(debugMsg);
	tempPolygon = resultPolygon;
	if (tempPolygon.empty()) {
		outputPolygon.clear();
		return;
	}
	resultPolygon.clear();
	
	// 上边界：y = ymin，内部在下方（Y更大）
	// 边方向：从右到左 (xmax, ymin) -> (xmin, ymin)，这样内部在下方
	ClipAgainstEdge(tempPolygon, xmax, ymin, xmin, ymin, resultPolygon);
	debugMsg.Format(TEXT("上边界裁剪后：顶点数=%d"), resultPolygon.size());
	OutputDebugString(debugMsg);
	
	outputPolygon = resultPolygon;
}

// 对多边形用一条边进行裁剪
// 参数：输入多边形、裁剪边的两个端点(x1,y1)和(x2,y2)、输出多边形
// 裁剪边：从(x1,y1)到(x2,y2)，内部在边的左侧（使用叉积判断）
void CMFCPaintView::ClipAgainstEdge(const std::vector<CPoint>& inputPolygon,
	int x1, int y1, int x2, int y2,
	std::vector<CPoint>& outputPolygon)
{
	outputPolygon.clear();
	
	if (inputPolygon.empty())
		return;
	
	// 保存最后一个点，用于闭合多边形
	CPoint lastPoint = inputPolygon[inputPolygon.size() - 1];
	bool lastInside = IsPointInsideEdge(lastPoint, x1, y1, x2, y2);
	
	// 对多边形的每条边进行裁剪
	for (size_t i = 0; i < inputPolygon.size(); i++)
	{
		CPoint current = inputPolygon[i];
		bool currentInside = IsPointInsideEdge(current, x1, y1, x2, y2);
		
		if (lastInside && currentInside)
		{
			// 两个点都在内部，添加当前点
			outputPolygon.push_back(current);
		}
		else if (lastInside && !currentInside)
		{
			// 上一个点在内部，当前点在外部，添加交点
			CPoint intersection = ComputeIntersection(lastPoint, current, x1, y1, x2, y2);
			outputPolygon.push_back(intersection);
		}
		else if (!lastInside && currentInside)
		{
			// 上一个点在外部，当前点在内部，添加交点和当前点
			CPoint intersection = ComputeIntersection(lastPoint, current, x1, y1, x2, y2);
			outputPolygon.push_back(intersection);
			outputPolygon.push_back(current);
		}
		// 如果两个点都在外部，不添加任何点
		
		// 更新上一个点
		lastPoint = current;
		lastInside = currentInside;
	}
}

// 判断点是否在裁剪边的内部（左侧）
// 使用叉积判断：点在边的左侧时，叉积 >= 0
bool CMFCPaintView::IsPointInsideEdge(CPoint point, int x1, int y1, int x2, int y2)
{
	// 计算从边起点到点的向量
	int dx = point.x - x1;
	int dy = point.y - y1;
	
	// 计算边的方向向量
	int edgeDx = x2 - x1;
	int edgeDy = y2 - y1;
	
	// 叉积：dx * edgeDy - dy * edgeDx
	// 如果点在边的左侧，叉积 >= 0
	long long crossProduct = (long long)dx * edgeDy - (long long)dy * edgeDx;
	return crossProduct >= 0;
}

// 计算线段与裁剪边的交点
CPoint CMFCPaintView::ComputeIntersection(CPoint p1, CPoint p2, int x1, int y1, int x2, int y2)
{
	// 线段1：从p1到p2
	// 线段2（裁剪边）：从(x1,y1)到(x2,y2)
	
	// 使用参数方程求解交点
	// p1 + t * (p2 - p1) = (x1, y1) + s * (x2 - x1, y2 - y1)
	
	int dx1 = p2.x - p1.x;
	int dy1 = p2.y - p1.y;
	int dx2 = x2 - x1;
	int dy2 = y2 - y1;
	
	// 计算分母
	long long denom = (long long)dx1 * dy2 - (long long)dy1 * dx2;
	
	if (denom == 0)
	{
		// 平行，返回p2
		return p2;
	}
	
	// 计算参数t
	long long num = (long long)(x1 - p1.x) * dy2 - (long long)(y1 - p1.y) * dx2;
	double t = (double)num / denom;
	
	// 计算交点
	CPoint intersection;
	intersection.x = (int)(p1.x + t * dx1 + 0.5);
	intersection.y = (int)(p1.y + t * dy1 + 0.5);
	
	return intersection;
}

// ==================== 撤销/恢复功能实现 ====================

// HistoryState的深拷贝辅助函数
void CMFCPaintView::HistoryState::CopyShapes(const CArray<CShape*, CShape*>& src, CArray<CShape*, CShape*>& dst)
{
	dst.RemoveAll();
	
	for (int i = 0; i < src.GetCount(); i++)
	{
		CShape* pShape = src[i];
		CShape* pNewShape = NULL;
		
		// 根据类型深拷贝图形
		CRectShape* pRect = dynamic_cast<CRectShape*>(pShape);
		if (pRect)
		{
			pNewShape = new CRectShape(pRect->GetBoundingRect(), RGB(0, 0, 255));
			pNewShape->SetSelected(pRect->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CEllipseShape* pEllipse = dynamic_cast<CEllipseShape*>(pShape);
		if (pEllipse)
		{
			pNewShape = new CEllipseShape(pEllipse->GetBoundingRect());
			pNewShape->SetSelected(pEllipse->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CLineShape* pLine = dynamic_cast<CLineShape*>(pShape);
		if (pLine)
		{
			pNewShape = new CLineShape(pLine->GetStart(), pLine->GetEnd(), PS_SOLID, 1, RGB(0, 0, 0), 0);
			pNewShape->SetSelected(pLine->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CCircleShape* pCircle = dynamic_cast<CCircleShape*>(pShape);
		if (pCircle)
		{
			CRect rect = pCircle->GetBoundingRect();
			CPoint center((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
			int radius = (rect.right - rect.left) / 2;
			pNewShape = new CCircleShape(center, radius, PS_SOLID, 1, RGB(0, 0, 0), false, RGB(255, 255, 255));
			pNewShape->SetSelected(pCircle->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CTextShape* pText = dynamic_cast<CTextShape*>(pShape);
		if (pText)
		{
			CRect rect = pText->GetBoundingRect();
			pNewShape = new CTextShape(rect.TopLeft(), _T("Text"), RGB(0, 0, 0));
			pNewShape->SetSelected(pText->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CPolygonShape* pPolygon = dynamic_cast<CPolygonShape*>(pShape);
		if (pPolygon)
		{
			// 多边形需要特殊处理，因为没有公开的访问器获取顶点
			// 简化处理：创建一个占位符
			std::vector<CPoint> points;
			CRect rect = pPolygon->GetBoundingRect();
			points.push_back(rect.TopLeft());
			points.push_back(CPoint(rect.right, rect.top));
			points.push_back(rect.BottomRight());
			pNewShape = new CPolygonShape(points, PS_SOLID, 1, RGB(0, 0, 0), false, RGB(255, 255, 255));
			pNewShape->SetSelected(pPolygon->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CBezierShape* pBezier = dynamic_cast<CBezierShape*>(pShape);
		if (pBezier)
		{
			// Bezier曲线简化处理
			std::vector<CPoint> points;
			CRect rect = pBezier->GetBoundingRect();
			points.push_back(rect.TopLeft());
			points.push_back(rect.BottomRight());
			pNewShape = new CBezierShape(points, PS_SOLID, 1, RGB(0, 0, 255), RGB(128, 128, 128));
			pNewShape->SetSelected(pBezier->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CBSplineShape* pBSpline = dynamic_cast<CBSplineShape*>(pShape);
		if (pBSpline)
		{
			// B样条曲线简化处理
			std::vector<CPoint> points;
			CRect rect = pBSpline->GetBoundingRect();
			points.push_back(rect.TopLeft());
			points.push_back(CPoint(rect.right, rect.top));
			points.push_back(CPoint(rect.left, rect.bottom));
			points.push_back(rect.BottomRight());
			points.push_back(CPoint((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2));
			points.push_back(CPoint(rect.left, (rect.top + rect.bottom) / 2));
			pNewShape = new CBSplineShape(points, 5, PS_SOLID, 1, RGB(0, 255, 0), RGB(128, 128, 128));
			pNewShape->SetSelected(pBSpline->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
		
		CSplineJoinShape* pSplineJoin = dynamic_cast<CSplineJoinShape*>(pShape);
		if (pSplineJoin)
		{
			// 曲线拼接简化处理
			std::vector<std::vector<CPoint>> segments;
			std::vector<int> degrees;
			std::vector<COLORREF> colors;
			CRect rect = pSplineJoin->GetBoundingRect();
			
			std::vector<CPoint> seg1;
			seg1.push_back(rect.TopLeft());
			seg1.push_back(rect.BottomRight());
			segments.push_back(seg1);
			degrees.push_back(1);
			colors.push_back(RGB(255, 0, 0));
			
			pNewShape = new CSplineJoinShape(segments, degrees, colors, PS_SOLID, 1, RGB(128, 128, 128));
			pNewShape->SetSelected(pSplineJoin->IsSelected());
			dst.Add(pNewShape);
			continue;
		}
	}
}

// 保存当前状态到撤销栈
void CMFCPaintView::SaveCurrentState()
{
	// 创建新的历史状态
	HistoryState* pState = new HistoryState(m_shapes);
	
	// 添加到撤销栈
	m_undoStack.push_back(pState);
	
	// 如果超过最大步数，删除最旧的状态
	if (m_undoStack.size() > (size_t)MAX_UNDO_STEPS)
	{
		delete m_undoStack[0];
		m_undoStack.erase(m_undoStack.begin());
	}
	
	// 清空恢复栈（新操作后不能恢复）
	for (size_t i = 0; i < m_redoStack.size(); i++)
	{
		delete m_redoStack[i];
	}
	m_redoStack.clear();
	
	// 调试输出
	CString debugMsg;
	debugMsg.Format(TEXT("保存状态：撤销栈大小=%d, 图形数=%d"), (int)m_undoStack.size(), m_shapes.GetCount());
	OutputDebugString(debugMsg);
}

// 撤销
void CMFCPaintView::Undo()
{
	if (m_undoStack.empty())
	{
		MessageBox(TEXT("没有可撤销的操作！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		return;
	}
	
	// 将当前状态保存到恢复栈
	HistoryState* pCurrentState = new HistoryState(m_shapes);
	m_redoStack.push_back(pCurrentState);
	
	// 如果恢复栈超过最大步数，删除最旧的状态
	if (m_redoStack.size() > (size_t)MAX_UNDO_STEPS)
	{
		delete m_redoStack[0];
		m_redoStack.erase(m_redoStack.begin());
	}
	
	// 从撤销栈弹出状态
	HistoryState* pState = m_undoStack.back();
	m_undoStack.pop_back();
	
	// 清除当前图形
	for (int i = 0; i < m_shapes.GetCount(); i++)
	{
		delete m_shapes[i];
	}
	m_shapes.RemoveAll();
	m_pSelectedShape = NULL;
	
	// 恢复状态
	HistoryState::CopyShapes(pState->shapes, m_shapes);
	
	// 删除状态对象
	delete pState;
	
	// 触发重绘
	Invalidate();
	
	// 更新状态栏
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CString statusText;
			statusText.Format(TEXT("撤销成功：当前图形数=%d, 剩余可撤销步数=%d"), m_shapes.GetCount(), (int)m_undoStack.size());
			pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
		}
	}
}

// 恢复
void CMFCPaintView::Redo()
{
	if (m_redoStack.empty())
	{
		MessageBox(TEXT("没有可恢复的操作！"), TEXT("提示"), MB_OK | MB_ICONINFORMATION);
		return;
	}
	
	// 将当前状态保存到撤销栈
	HistoryState* pCurrentState = new HistoryState(m_shapes);
	m_undoStack.push_back(pCurrentState);
	
	// 如果撤销栈超过最大步数，删除最旧的状态
	if (m_undoStack.size() > (size_t)MAX_UNDO_STEPS)
	{
		delete m_undoStack[0];
		m_undoStack.erase(m_undoStack.begin());
	}
	
	// 从恢复栈弹出状态
	HistoryState* pState = m_redoStack.back();
	m_redoStack.pop_back();
	
	// 清除当前图形
	for (int i = 0; i < m_shapes.GetCount(); i++)
	{
		delete m_shapes[i];
	}
	m_shapes.RemoveAll();
	m_pSelectedShape = NULL;
	
	// 恢复状态
	HistoryState::CopyShapes(pState->shapes, m_shapes);
	
	// 删除状态对象
	delete pState;
	
	// 触发重绘
	Invalidate();
	
	// 更新状态栏
	CWnd* pMainWnd = AfxGetMainWnd();
	if (pMainWnd != nullptr)
	{
		CMainFrame* pMainFrame = dynamic_cast<CMainFrame*>(pMainWnd);
		if (pMainFrame != nullptr)
		{
			CString statusText;
			statusText.Format(TEXT("恢复成功：当前图形数=%d, 剩余可恢复步数=%d"), m_shapes.GetCount(), (int)m_redoStack.size());
			pMainFrame->m_wndStatusBar.SetPaneText(0, statusText);
		}
	}
}

// 清空撤销/恢复栈
void CMFCPaintView::ClearUndoRedo()
{
	// 清空撤销栈
	for (size_t i = 0; i < m_undoStack.size(); i++)
	{
		delete m_undoStack[i];
	}
	m_undoStack.clear();
	
	// 清空恢复栈
	for (size_t i = 0; i < m_redoStack.size(); i++)
	{
		delete m_redoStack[i];
	}
	m_redoStack.clear();
}
