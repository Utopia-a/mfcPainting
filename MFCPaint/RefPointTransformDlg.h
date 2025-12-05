#pragma once

// RefPointTransformDlg 对话框

class RefPointTransformDlg : public CDialogEx
{
	DECLARE_DYNAMIC(RefPointTransformDlg)

public:
	RefPointTransformDlg(CWnd* pParent = nullptr);   // 标准构造函数
	virtual ~RefPointTransformDlg();

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_REF_POINT_TRANSFORM_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	
	// 参考点坐标
	double m_refPointX;
	double m_refPointY;
	CString m_strRefPointX;
	CString m_strRefPointY;
	
	// 旋转参数
	double m_rotateAngle;  // 旋转角度（弧度，内部使用）
	double m_rotateAngleDegrees;  // 旋转角度（度数，用户输入）
	CString m_strRotateAngle;  // 角度字符串（度数）
};


