// TranslateDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "TranslateDlg.h"
#include "afxdialogex.h"


// TranslateDlg 对话框

IMPLEMENT_DYNAMIC(TranslateDlg, CDialogEx)

TranslateDlg::TranslateDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_TRANSLATE_DLG, pParent)
	, m_deltaX(0.0)
	, m_deltaY(0.0)
	, m_strDeltaX(_T("0"))
	, m_strDeltaY(_T("0"))
{
}

TranslateDlg::~TranslateDlg()
{
}

void TranslateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_DELTAX, m_strDeltaX);
	DDX_Text(pDX, IDC_EDIT_DELTAY, m_strDeltaY);
}

BEGIN_MESSAGE_MAP(TranslateDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL TranslateDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("平移变换"));
	
	// 设置默认值
	m_strDeltaX = _T("0");
	m_strDeltaY = _T("0");
	UpdateData(FALSE);
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void TranslateDlg::OnOK()
{
	UpdateData(TRUE);
	
	// 将字符串转换为浮点数
	m_deltaX = _ttof(m_strDeltaX);
	m_deltaY = _ttof(m_strDeltaY);
	
	CDialogEx::OnOK();
}

