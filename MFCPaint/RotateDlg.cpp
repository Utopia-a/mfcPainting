// RotateDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "RotateDlg.h"
#include "afxdialogex.h"


// RotateDlg 对话框

IMPLEMENT_DYNAMIC(RotateDlg, CDialogEx)

RotateDlg::RotateDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_ROTATE_DLG, pParent)
	, m_angle(0.0)
	, m_angleDegrees(0.0)
	, m_strAngle(_T("0"))
{
}

RotateDlg::~RotateDlg()
{
}

void RotateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_ANGLE, m_strAngle);
}

BEGIN_MESSAGE_MAP(RotateDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL RotateDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("旋转变换"));
	
	// 设置默认值（0度）
	m_strAngle = _T("0");
	UpdateData(FALSE);
	
	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void RotateDlg::OnOK()
{
	UpdateData(TRUE);
	
	// 将字符串转换为浮点数（度数）
	m_angleDegrees = _ttof(m_strAngle);
	
	// 将度数转换为弧度（内部计算使用弧度）
	// 注意：逆时针为正，顺时针为负
	// 度数转弧度：弧度 = 度数 * π / 180
	const double PI = 3.14159265358979323846;
	m_angle = m_angleDegrees * PI / 180.0;
	
	CDialogEx::OnOK();
}

