// ArbitraryDirTransformDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "ArbitraryDirTransformDlg.h"
#include "afxdialogex.h"


// ArbitraryDirTransformDlg 对话框

IMPLEMENT_DYNAMIC(ArbitraryDirTransformDlg, CDialogEx)

ArbitraryDirTransformDlg::ArbitraryDirTransformDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_ARBITRARY_DIR_TRANSFORM_DLG, pParent)
	, m_a(1.0)
	, m_b(0.0)
	, m_c(0.0)
	, m_strA(_T("1.0"))
	, m_strB(_T("0.0"))
	, m_strC(_T("0.0"))
	, m_stretchFactor(1.0)
	, m_strStretchFactor(_T("1.0"))
{
}

ArbitraryDirTransformDlg::~ArbitraryDirTransformDlg()
{
}

void ArbitraryDirTransformDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_DIR_A, m_strA);
	DDX_Text(pDX, IDC_EDIT_DIR_B, m_strB);
	DDX_Text(pDX, IDC_EDIT_DIR_C, m_strC);
	DDX_Text(pDX, IDC_EDIT_STRETCH_FACTOR, m_strStretchFactor);
}

BEGIN_MESSAGE_MAP(ArbitraryDirTransformDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL ArbitraryDirTransformDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("相对任意方向的拉升变换"));
	
	// 设置默认值（直线 x = 0，即 x = 0，y 任意）
	m_strA = _T("1.0");
	m_strB = _T("0.0");
	m_strC = _T("0.0");
	m_strStretchFactor = _T("1.0");
	UpdateData(FALSE);
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void ArbitraryDirTransformDlg::OnOK()
{
	UpdateData(TRUE);
	
	// 将字符串转换为浮点数
	m_a = _ttof(m_strA);
	m_b = _ttof(m_strB);
	m_c = _ttof(m_strC);
	m_stretchFactor = _ttof(m_strStretchFactor);
	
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
	
	// 验证：拉升系数不能为0
	if (m_stretchFactor == 0.0)
	{
		CString strMsg;
		strMsg = _T("拉升系数不能为 0！");
		CString strTitle;
		strTitle = _T("错误");
		MessageBox(strMsg, strTitle, MB_OK | MB_ICONWARNING);
		return;
	}
	
	CDialogEx::OnOK();
}

