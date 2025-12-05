#pragma once

// TranslateDlg 对话框

class TranslateDlg : public CDialogEx
{
	DECLARE_DYNAMIC(TranslateDlg)

public:
	TranslateDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~TranslateDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_TRANSLATE_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	double m_deltaX;  // x轴平移量
	double m_deltaY;  // y轴平移量
	CString m_strDeltaX;  // x轴平移量字符串
	CString m_strDeltaY;  // y轴平移量字符串
};

