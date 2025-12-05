#pragma once

// ScaleDlg 对话框

class ScaleDlg : public CDialogEx
{
	DECLARE_DYNAMIC(ScaleDlg)

public:
	ScaleDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~ScaleDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_SCALE_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	double m_sx;  // x方向比例因子
	double m_sy;  // y方向比例因子
	CString m_strSx;  // x方向比例因子字符串
	CString m_strSy;  // y方向比例因子字符串
};

