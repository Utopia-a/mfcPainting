// ScaleDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "ScaleDlg.h"
#include "afxdialogex.h"


// ScaleDlg 对话框

IMPLEMENT_DYNAMIC(ScaleDlg, CDialogEx)

ScaleDlg::ScaleDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_SCALE_DLG, pParent)
	, m_sx(1.0)
	, m_sy(1.0)
	, m_strSx(_T("1.0"))
	, m_strSy(_T("1.0"))
{
}

ScaleDlg::~ScaleDlg()
{
}

void ScaleDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_SX, m_strSx);
	DDX_Text(pDX, IDC_EDIT_SY, m_strSy);
}

BEGIN_MESSAGE_MAP(ScaleDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL ScaleDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("比例变换"));
	
	// 设置默认值
	m_strSx = _T("1.0");
	m_strSy = _T("1.0");
	UpdateData(FALSE);
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void ScaleDlg::OnOK()
{
	UpdateData(TRUE);
	
	// 将字符串转换为浮点数
	m_sx = _ttof(m_strSx);
	m_sy = _ttof(m_strSy);
	
	// 验证比例因子不为0
	if (m_sx == 0.0 || m_sy == 0.0)
	{
		CString strMsg;
		strMsg = _T("Scale factor cannot be 0!");
		MessageBox(strMsg, _T("Error"), MB_OK | MB_ICONWARNING);
		return;
	}
	
	CDialogEx::OnOK();
}
