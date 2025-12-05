#pragma once

// RotateDlg 对话框

class RotateDlg : public CDialogEx
{
	DECLARE_DYNAMIC(RotateDlg)

public:
	RotateDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~RotateDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ROTATE_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	double m_angle;  // 旋转角度（弧度，内部使用）
	double m_angleDegrees;  // 旋转角度（度数，用户输入）
	CString m_strAngle;  // 角度字符串（度数）
};

