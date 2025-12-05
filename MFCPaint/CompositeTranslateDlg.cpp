// CompositeTranslateDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "CompositeTranslateDlg.h"
#include "afxdialogex.h"


// CompositeTranslateDlg 对话框

IMPLEMENT_DYNAMIC(CompositeTranslateDlg, CDialogEx)

CompositeTranslateDlg::CompositeTranslateDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_COMPOSITE_TRANSLATE_DLG, pParent)
	, m_deltaX1(0.0)
	, m_deltaY1(0.0)
	, m_strDeltaX1(_T("0"))
	, m_strDeltaY1(_T("0"))
	, m_deltaX2(0.0)
	, m_deltaY2(0.0)
	, m_strDeltaX2(_T("0"))
	, m_strDeltaY2(_T("0"))
{
}

CompositeTranslateDlg::~CompositeTranslateDlg()
{
}

void CompositeTranslateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_DELTAX1, m_strDeltaX1);
	DDX_Text(pDX, IDC_EDIT_DELTAY1, m_strDeltaY1);
	DDX_Text(pDX, IDC_EDIT_DELTAX2, m_strDeltaX2);
	DDX_Text(pDX, IDC_EDIT_DELTAY2, m_strDeltaY2);
}

BEGIN_MESSAGE_MAP(CompositeTranslateDlg, CDialogEx)
END_MESSAGE_MAP()


// CompositeTranslateDlg 消息处理程序

BOOL CompositeTranslateDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置对话框标题
	SetWindowText(_T("复合平移变换"));

	// 设置默认值
	m_strDeltaX1 = _T("0");
	m_strDeltaY1 = _T("0");
	m_strDeltaX2 = _T("0");
	m_strDeltaY2 = _T("0");
	UpdateData(FALSE);

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CompositeTranslateDlg::OnOK()
{
	UpdateData(TRUE);

	// 将字符串转换为浮点数
	m_deltaX1 = _ttof(m_strDeltaX1);
	m_deltaY1 = _ttof(m_strDeltaY1);
	m_deltaX2 = _ttof(m_strDeltaX2);
	m_deltaY2 = _ttof(m_strDeltaY2);

	CDialogEx::OnOK();
}

