// ReflectDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "ReflectDlg.h"
#include "afxdialogex.h"


// ReflectDlg 对话框

IMPLEMENT_DYNAMIC(ReflectDlg, CDialogEx)

ReflectDlg::ReflectDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_REFLECT_DLG, pParent)
	, m_a(1.0)
	, m_b(0.0)
	, m_c(0.0)
	, m_strA(_T("1.0"))
	, m_strB(_T("0.0"))
	, m_strC(_T("0.0"))
{
}

ReflectDlg::~ReflectDlg()
{
}

void ReflectDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_A, m_strA);
	DDX_Text(pDX, IDC_EDIT_B, m_strB);
	DDX_Text(pDX, IDC_EDIT_C, m_strC);
}

BEGIN_MESSAGE_MAP(ReflectDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL ReflectDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("对称变换"));
	
	// 设置默认值（直线 x = 0，即 x = 0，y 任意）
	m_strA = _T("1.0");
	m_strB = _T("0.0");
	m_strC = _T("0.0");
	UpdateData(FALSE);
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void ReflectDlg::OnOK()
{
	UpdateData(TRUE);
	
	// 将字符串转换为浮点数
	m_a = _ttof(m_strA);
	m_b = _ttof(m_strB);
	m_c = _ttof(m_strC);
	
	// 验证：a 和 b 不能同时为 0
	if (m_a == 0.0 && m_b == 0.0)
	{
		CString strMsg;
		strMsg = _T("直线参数 a 和 b 不能同时为 0！");
		CString strTitle;
		strTitle = _T("错误");
		MessageBox(strMsg, strTitle, MB_OK | MB_ICONWARNING);
		return;
	}
	
	CDialogEx::OnOK();
}

