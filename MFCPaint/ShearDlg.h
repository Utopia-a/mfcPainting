#pragma once

// ShearDlg 对话框

class ShearDlg : public CDialogEx
{
	DECLARE_DYNAMIC(ShearDlg)

public:
	ShearDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~ShearDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_SHEAR_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	double m_shx;  // x方向错切系数
	double m_shy;  // y方向错切系数
	CString m_strShx;  // x方向错切系数字符串
	CString m_strShy;  // y方向错切系数字符串
};

