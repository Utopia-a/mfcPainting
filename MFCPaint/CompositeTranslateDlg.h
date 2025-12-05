#pragma once

// CompositeTranslateDlg 对话框

class CompositeTranslateDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CompositeTranslateDlg)

public:
	CompositeTranslateDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~CompositeTranslateDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_COMPOSITE_TRANSLATE_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();

	// 第一次平移参数
	double m_deltaX1;  // 第一次x轴平移量
	double m_deltaY1;  // 第一次y轴平移量
	CString m_strDeltaX1;  // 第一次x轴平移量字符串
	CString m_strDeltaY1;  // 第一次y轴平移量字符串

	// 第二次平移参数
	double m_deltaX2;  // 第二次x轴平移量
	double m_deltaY2;  // 第二次y轴平移量
	CString m_strDeltaX2;  // 第二次x轴平移量字符串
	CString m_strDeltaY2;  // 第二次y轴平移量字符串
};

