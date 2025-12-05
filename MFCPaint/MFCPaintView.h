
// MFCPaintView.h: CMFCPaintView 类的接口
//

#pragma once

#include "MFCPaintDoc.h"
#include "Shape.h"
#include <vector>
#include <afxtempl.h>

class CMFCPaintView : public CView
{
protected: // 仅从序列化创建
	CMFCPaintView() noexcept;
	DECLARE_DYNCREATE(CMFCPaintView)

// 特性
public:
	CMFCPaintDoc* GetDocument() const;

// 操作
public:

// 重写
public:
	virtual void OnDraw(CDC* pDC);  // 重写以绘制该视图
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual void OnInitialUpdate();  // 初始化时设置焦点
protected:
	virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);
	virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo);
	virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo);

// 实现
public:
	virtual ~CMFCPaintView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:

// 生成的消息映射函数
protected:
	DECLARE_MESSAGE_MAP()
public:
	CPoint P_Start, P_End;
	bool isPainting;
	bool isLoading;
	bool isWriting;
	bool isDrawingPolygon;  // 是否正在绘制多边形
	std::vector<CPoint> polygonPoints;  // 多边形顶点列表
	bool showCoordinateSystem;  // 是否显示坐标系
	CPoint coordinateOrigin;  // 坐标系原点位置
	CPoint hollowWeiOffset;  // 镂空"魏"字相对于坐标系原点的偏移量（保留用于兼容）
	// 魏字变换信息结构
	struct WeiCharInfo
	{
		CPoint offset;      // 相对于坐标系原点的偏移量
		COLORREF color;     // 颜色（原位置使用默认红色，新位置使用随机颜色）
		bool isOriginal;    // 是否为原始位置（原位置正常绘制，新位置镂空）
		double scaleX;      // X方向比例因子
		double scaleY;      // Y方向比例因子
		double shearX;      // X方向错切系数（y坐标影响x，公式：x'=x + shx·y，y'=y）
		double shearY;      // Y方向错切系数（x坐标影响y，公式：y'=y + shy·x，x'=x）
		bool useShearRefPoint;  // 是否使用错切参考点
		double shearRefX;   // 错切参考点X坐标（相对于坐标系原点）
		double shearRefY;   // 错切参考点Y坐标（相对于坐标系原点）
		double reflectA;    // 对称变换直线参数 a（直线方程 ax + by + c = 0）
		double reflectB;    // 对称变换直线参数 b
		double reflectC;    // 对称变换直线参数 c
		bool hasReflect;    // 是否有对称变换
		double rotateAngle; // 旋转角度（弧度，逆时针为正，顺时针为负）
		bool hasRotate;     // 是否有旋转变换
		bool useRefPoint;   // 是否使用参考点进行变换
		double refPointX;   // 参考点X坐标（相对于坐标系原点）
		double refPointY;   // 参考点Y坐标（相对于坐标系原点）
		
		// 沿任意方向拉升变换参数
		bool hasDirStretch;  // 是否有沿任意方向的拉升变换
		double dirStretchA;  // 直线参数 a（直线方程 ax + by + c = 0）
		double dirStretchB;  // 直线参数 b
		double dirStretchC;  // 直线参数 c
		double dirStretchFactor;  // 拉升系数（沿直线方向的拉升倍数）
		
		// 填充相关参数
		bool isFilled;  // 是否填充
		COLORREF fillColor;  // 填充颜色
		
		WeiCharInfo() : offset(100, -300), color(RGB(255, 0, 0)), isOriginal(true), scaleX(1.0), scaleY(1.0), shearX(0.0), shearY(0.0), useShearRefPoint(false), shearRefX(0.0), shearRefY(0.0), reflectA(0.0), reflectB(0.0), reflectC(0.0), hasReflect(false), rotateAngle(0.0), hasRotate(false), useRefPoint(false), refPointX(0.0), refPointY(0.0), hasDirStretch(false), dirStretchA(0.0), dirStretchB(0.0), dirStretchC(0.0), dirStretchFactor(1.0), isFilled(false), fillColor(RGB(255, 0, 0)) {}
		WeiCharInfo(CPoint off, COLORREF col, bool orig, double sx = 1.0, double sy = 1.0, double shx = 0.0, double shy = 0.0, bool useRef = false, double refX = 0.0, double refY = 0.0, double ra = 0.0, double rb = 0.0, double rc = 0.0, bool hasRefl = false, double rotAngle = 0.0, bool hasRot = false, bool useRefPt = false, double refPtX = 0.0, double refPtY = 0.0, bool hasDirStr = false, double dirStrA = 0.0, double dirStrB = 0.0, double dirStrC = 0.0, double dirStrFactor = 1.0, bool filled = false, COLORREF fillCol = RGB(255, 0, 0)) 
			: offset(off), color(col), isOriginal(orig), scaleX(sx), scaleY(sy), shearX(shx), shearY(shy), useShearRefPoint(useRef), shearRefX(refX), shearRefY(refY), reflectA(ra), reflectB(rb), reflectC(rc), hasReflect(hasRefl), rotateAngle(rotAngle), hasRotate(hasRot), useRefPoint(useRefPt), refPointX(refPtX), refPointY(refPtY), hasDirStretch(hasDirStr), dirStretchA(dirStrA), dirStretchB(dirStrB), dirStretchC(dirStrC), dirStretchFactor(dirStrFactor), isFilled(filled), fillColor(fillCol) {}
	};
	std::vector<WeiCharInfo> weiCharList;  // 所有魏字实例列表
	// 曲线绘制状态
	bool isDrawingBezier;  // 是否正在绘制Bezier曲线
	bool isDrawingBSpline;  // 是否正在绘制B样条曲线
	bool isDrawingSplineJoin;  // 是否正在绘制曲线拼接
	std::vector<CPoint> curveControlPoints;  // 曲线控制点列表
	int currentCurveType;  // 当前曲线类型：0=Bezier, 1=BSpline, 2=SplineJoin
	std::vector<std::vector<CPoint>> splineSegments;  // 曲线拼接的段列表
	std::vector<int> splineSegmentDegrees;  // 每段曲线的次数
	std::vector<COLORREF> splineSegmentColors;  // 每段曲线的颜色
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);  // 双击事件
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);  // 设置鼠标光标
	void ClearDrawing();
	void SavePainting();
	void ResetPolygonDrawing();  // 重置多边形绘制状态
	// 直线绘制算法
	void DrawLineDDA(CDC* pdc, int x1, int y1, int x2, int y2);
	void DrawLineMidBresenham(CDC* pdc, int x1, int y1, int x2, int y2);
	void DrawLineBresenham(CDC* pdc, int x1, int y1, int x2, int y2);
	// 坐标系和镂空字绘制
	void DrawCoordinateSystem(CDC* pdc);
	void DrawHollowWei(CDC* pdc);
	CString saveFilePath;
	
	// 图形选中功能
	CArray<CShape*, CShape*> m_shapes;  // 图形数组
	CShape* m_pSelectedShape;           // 当前选中的图形
	bool m_bSelectMode;                  // 是否处于选中模式
	bool m_bDragging;                    // 是否正在拖拽
	bool m_bResizing;                    // 是否正在调整大小
	CPoint m_dragStartPoint;            // 拖拽起始点
	int m_resizeHandleIndex;            // 调整大小的控制点索引（-1表示非调整大小）
	
	// 图形管理函数
	void AddShape(CShape* pShape);
	CShape* FindShapeAtPoint(CPoint point);
	void SelectShape(CShape* pShape);
	void ClearAllShapes();
	void DeleteSelectedShape();
	int HitTestResizeHandle(CPoint point, CRect rect);  // 检测是否点击了调整大小的控制点
	
	// 菜单消息处理函数
	afx_msg void OnSelectMode();
	afx_msg void OnSelectClearAll();
	afx_msg void OnSelectDelete();
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);  // 键盘消息处理
	// 菜单更新处理函数（启用/禁用菜单项）
	afx_msg void OnUpdateSelectMode(CCmdUI* pCmdUI);
	afx_msg void OnUpdateSelectClearAll(CCmdUI* pCmdUI);
	afx_msg void OnUpdateSelectDelete(CCmdUI* pCmdUI);
	
	// 直线裁剪功能
	bool isClippingLine;  // 是否正在裁剪直线
	bool hasLineToClip;  // 是否已确定待裁剪直线
	CPoint lineStart;  // 待裁剪直线的起点
	CPoint lineEnd;  // 待裁剪直线的终点
	std::vector<CPoint> clipWindowPoints;  // 裁剪窗口的顶点列表（矩形需要2个点：左上角和右下角）
	bool hasClipResult;  // 是否有裁剪结果
	CPoint clippedLineStart;  // 裁剪后的直线起点
	CPoint clippedLineEnd;  // 裁剪后的直线终点
	bool isLineVisible;  // 直线是否可见（是否在裁剪窗口内）
	
	// Liang-Barsky 裁剪算法
	bool LiangBarskyClip(int x0, int y0, int x1, int y1, 
		int xmin, int ymin, int xmax, int ymax,
		int& outX0, int& outY0, int& outX1, int& outY1);
	void ResetLineClipping();  // 重置直线裁剪状态
	void PerformLineClipping();  // 执行直线裁剪
	
	// 图形填充功能
	bool isFillingWei;  // 是否正在填充魏字模式
	COLORREF selectedFillColor;  // 选择的填充颜色
	
	// 多边形裁剪功能
	bool isClippingPolygon;  // 是否正在裁剪多边形
	bool hasPolygonToClip;  // 是否已确定待裁剪多边形
	std::vector<CPoint> polygonToClip;  // 待裁剪多边形的顶点列表
	std::vector<CPoint> clipWindowPointsPolygon;  // 裁剪窗口的顶点列表（矩形需要2个点）
	bool hasPolygonClipResult;  // 是否有裁剪结果
	std::vector<CPoint> clippedPolygon;  // 裁剪后的多边形顶点列表
	bool isPolygonVisible;  // 多边形是否可见（是否在裁剪窗口内）
	
	// Sutherland-Hodgeman 裁剪算法
	void SutherlandHodgemanClip(const std::vector<CPoint>& inputPolygon,
		int xmin, int ymin, int xmax, int ymax,
		std::vector<CPoint>& outputPolygon);
	void ClipAgainstEdge(const std::vector<CPoint>& inputPolygon,
		int x1, int y1, int x2, int y2,
		std::vector<CPoint>& outputPolygon);
	bool IsPointInsideEdge(CPoint point, int x1, int y1, int x2, int y2);  // 判断点是否在裁剪边的内部
	CPoint ComputeIntersection(CPoint p1, CPoint p2, int x1, int y1, int x2, int y2);  // 计算线段与裁剪边的交点
	void ResetPolygonClipping();  // 重置多边形裁剪状态
	void PerformPolygonClipping();  // 执行多边形裁剪
	
	// 撤销/恢复功能
	struct HistoryState
	{
		CArray<CShape*, CShape*> shapes;  // 图形数组的副本
		
		HistoryState() {}
		
		// 深拷贝构造函数
		HistoryState(const CArray<CShape*, CShape*>& srcShapes)
		{
			CopyShapes(srcShapes, shapes);
		}
		
		// 深拷贝赋值
		void CopyFrom(const CArray<CShape*, CShape*>& srcShapes)
		{
			ClearShapes();
			CopyShapes(srcShapes, shapes);
		}
		
		// 清理形状
		void ClearShapes()
		{
			for (int i = 0; i < shapes.GetCount(); i++)
			{
				delete shapes[i];
			}
			shapes.RemoveAll();
		}
		
		// 析构函数
		~HistoryState()
		{
			ClearShapes();
		}
		
	public:
		// 辅助函数：深拷贝图形数组
		static void CopyShapes(const CArray<CShape*, CShape*>& src, CArray<CShape*, CShape*>& dst);
	};
	
	std::vector<HistoryState*> m_undoStack;  // 撤销栈（最多5个状态）
	std::vector<HistoryState*> m_redoStack;  // 恢复栈（最多5个状态）
	const int MAX_UNDO_STEPS = 5;  // 最大撤销步数
	
	// 撤销/恢复相关函数
	void SaveCurrentState();  // 保存当前状态到撤销栈
	void Undo();  // 撤销
	void Redo();  // 恢复
	bool CanUndo() const { return !m_undoStack.empty(); }  // 是否可以撤销
	bool CanRedo() const { return !m_redoStack.empty(); }  // 是否可以恢复
	void ClearUndoRedo();  // 清空撤销/恢复栈
	
	// 撤销/恢复消息处理函数
	afx_msg void OnEditUndo();
	afx_msg void OnUpdateEditUndo(CCmdUI* pCmdUI);
	afx_msg void OnEditRedo();
	afx_msg void OnUpdateEditRedo(CCmdUI* pCmdUI);
};

#ifndef _DEBUG  // MFCPaintView.cpp 中的调试版本
inline CMFCPaintDoc* CMFCPaintView::GetDocument() const
   { return reinterpret_cast<CMFCPaintDoc*>(m_pDocument); }
#endif

