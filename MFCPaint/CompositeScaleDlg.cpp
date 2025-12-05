// CompositeScaleDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "CompositeScaleDlg.h"
#include "afxdialogex.h"


// CompositeScaleDlg 对话框

IMPLEMENT_DYNAMIC(CompositeScaleDlg, CDialogEx)

CompositeScaleDlg::CompositeScaleDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_COMPOSITE_SCALE_DLG, pParent)
	, m_scaleX1(1.0)
	, m_scaleY1(1.0)
	, m_strScaleX1(_T("1.0"))
	, m_strScaleY1(_T("1.0"))
	, m_scaleX2(1.0)
	, m_scaleY2(1.0)
	, m_strScaleX2(_T("1.0"))
	, m_strScaleY2(_T("1.0"))
{
}

CompositeScaleDlg::~CompositeScaleDlg()
{
}

void CompositeScaleDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_SCALEX1, m_strScaleX1);
	DDX_Text(pDX, IDC_EDIT_SCALEY1, m_strScaleY1);
	DDX_Text(pDX, IDC_EDIT_SCALEX2, m_strScaleX2);
	DDX_Text(pDX, IDC_EDIT_SCALEY2, m_strScaleY2);
}

BEGIN_MESSAGE_MAP(CompositeScaleDlg, CDialogEx)
END_MESSAGE_MAP()


// CompositeScaleDlg 消息处理程序

BOOL CompositeScaleDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置对话框标题
	SetWindowText(_T("复合比例变换"));

	// 设置默认值
	m_strScaleX1 = _T("1.0");
	m_strScaleY1 = _T("1.0");
	m_strScaleX2 = _T("1.0");
	m_strScaleY2 = _T("1.0");
	UpdateData(FALSE);

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CompositeScaleDlg::OnOK()
{
	UpdateData(TRUE);

	// 将字符串转换为浮点数
	m_scaleX1 = _ttof(m_strScaleX1);
	m_scaleY1 = _ttof(m_strScaleY1);
	m_scaleX2 = _ttof(m_strScaleX2);
	m_scaleY2 = _ttof(m_strScaleY2);

	// 验证比例因子不为0
	if (m_scaleX1 == 0.0 || m_scaleY1 == 0.0 || m_scaleX2 == 0.0 || m_scaleY2 == 0.0)
	{
		MessageBox(_T("比例因子不能为0！"), _T("错误"), MB_OK | MB_ICONWARNING);
		return;
	}

	CDialogEx::OnOK();
}

