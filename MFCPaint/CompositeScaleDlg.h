#pragma once

// CompositeScaleDlg 对话�?

class CompositeScaleDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CompositeScaleDlg)

public:
	CompositeScaleDlg(CWnd* pParent = nullptr);   
	virtual ~CompositeScaleDlg();

#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_COMPOSITE_SCALE_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();

	// 第一次比例参�?
	double m_scaleX1;  // 第一次x方向比例因子
	double m_scaleY1;  // 第一次y方向比例因子
	CString m_strScaleX1;  // 第一次x方向比例因子字符�?
	CString m_strScaleY1;  // 第一次y方向比例因子字符�?

	// 第二次比例参�?
	double m_scaleX2;  // 第二次x方向比例因子
	double m_scaleY2;  // 第二次y方向比例因子
	CString m_strScaleX2;  // 第二次x方向比例因子字符�?
	CString m_strScaleY2;  // 第二次y方向比例因子字符�?
};

