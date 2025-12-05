
// MainFrm.h: CMainFrame 类的接口
//

#pragma once

// 前向声明
class CMFCPaintView;

class CMainFrame : public CFrameWnd
{
	
protected: // 仅从序列化创建
	CMainFrame() noexcept;
	DECLARE_DYNCREATE(CMainFrame)

	// 特性
public:
	CStatusBar        m_wndStatusBar;
	// 操作
public:
	CSplitterWnd m_wndSplitter;
	CView* GetUpPane();
// 重写
public:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

// 实现
public:
	virtual ~CMainFrame();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:  // 控件条嵌入成员
	CToolBar          m_wndToolBar;

// 生成的消息映射函数
protected:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	DECLARE_MESSAGE_MAP()
	virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);
	
	// 基本图形绘制菜单消息处理函数
	afx_msg void OnBasicLine();
	afx_msg void OnBasicCircleEllipse();
	afx_msg void OnBasicPolygon();
	afx_msg void OnBasicText();
	
	// 图形变换菜单消息处理函数（暂时为空实现）
	afx_msg void OnTransformBasicShape();
	afx_msg void OnTransformTranslate();
	afx_msg void OnTransformScale();
	afx_msg void OnTransformShear();
	afx_msg void OnTransformReflect();
	afx_msg void OnTransformRotate();
	afx_msg void OnTransformCompositeTranslate();
	afx_msg void OnTransformCompositeScale();
	afx_msg void OnTransformCompositeRotate();
	afx_msg void OnTransformArbitraryPoint();
	afx_msg void OnTransformArbitraryDir();
	
	// 自由曲线绘制菜单消息处理函数
	afx_msg void OnCurveBezier();
	afx_msg void OnCurveBSpline();
	afx_msg void OnCurveSpline();
	
	// 图形裁剪菜单消息处理函数
	afx_msg void OnClipLine();
	afx_msg void OnClipPolygon();
	
	// 图形填充菜单消息处理函数
	afx_msg void OnFillShape();
};


