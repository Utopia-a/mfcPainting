#pragma once

// ArbitraryDirTransformDlg 对话框

class ArbitraryDirTransformDlg : public CDialogEx
{
	DECLARE_DYNAMIC(ArbitraryDirTransformDlg)

public:
	ArbitraryDirTransformDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~ArbitraryDirTransformDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ARBITRARY_DIR_TRANSFORM_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	// 直线参数（直线方程 ax + by + c = 0）
	double m_a;  // 直线参数 a
	double m_b;  // 直线参数 b
	double m_c;  // 直线参数 c
	CString m_strA;  // 直线参数 a 字符串
	CString m_strB;  // 直线参数 b 字符串
	CString m_strC;  // 直线参数 c 字符串
	
	// 拉升系数
	double m_stretchFactor;  // 拉升系数（沿直线方向的拉升倍数）
	CString m_strStretchFactor;  // 拉升系数字符串
};

