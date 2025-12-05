#pragma once

// ReflectDlg 对话框

class ReflectDlg : public CDialogEx
{
	DECLARE_DYNAMIC(ReflectDlg)

public:
	ReflectDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~ReflectDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_REFLECT_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	double m_a;  // 直线参数 a
	double m_b;  // 直线参数 b
	double m_c;  // 直线参数 c
	CString m_strA;  // 直线参数 a 字符串
	CString m_strB;  // 直线参数 b 字符串
	CString m_strC;  // 直线参数 c 字符串
};

