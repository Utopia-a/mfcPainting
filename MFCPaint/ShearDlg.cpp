// ShearDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "ShearDlg.h"
#include "afxdialogex.h"


// ShearDlg 对话框

IMPLEMENT_DYNAMIC(ShearDlg, CDialogEx)

ShearDlg::ShearDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_SHEAR_DLG, pParent)
	, m_shx(0.0)
	, m_shy(0.0)
	, m_strShx(_T("0.0"))
	, m_strShy(_T("0.0"))
{
}

ShearDlg::~ShearDlg()
{
}

void ShearDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_SHX, m_strShx);
	DDX_Text(pDX, IDC_EDIT_SHY, m_strShy);
	// 已移除参考点相关控件，不再需要绑定
}

BEGIN_MESSAGE_MAP(ShearDlg, CDialogEx)
	// 已移除参考点复选框，不再需要消息处理
END_MESSAGE_MAP()

BOOL ShearDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("错切变换"));
	
	// 设置默认值
	m_strShx = _T("0.0");
	m_strShy = _T("0.0");
	UpdateData(FALSE);
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void ShearDlg::OnOK()
{
	UpdateData(TRUE);
	
	// 将字符串转换为浮点数
	m_shx = _ttof(m_strShx);
	m_shy = _ttof(m_strShy);
	
	// 错切系数可以为任意值（包括0），无需验证
	
	CDialogEx::OnOK();
}

