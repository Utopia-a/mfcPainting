// CompositeRotateDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "CompositeRotateDlg.h"
#include "afxdialogex.h"


// CompositeRotateDlg 对话框

IMPLEMENT_DYNAMIC(CompositeRotateDlg, CDialogEx)

CompositeRotateDlg::CompositeRotateDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_COMPOSITE_ROTATE_DLG, pParent)
	, m_angle1(0.0)
	, m_angleDegrees1(0.0)
	, m_strAngle1(_T("0"))
	, m_angle2(0.0)
	, m_angleDegrees2(0.0)
	, m_strAngle2(_T("0"))
{
}

CompositeRotateDlg::~CompositeRotateDlg()
{
}

void CompositeRotateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_ANGLE1, m_strAngle1);
	DDX_Text(pDX, IDC_EDIT_ANGLE2, m_strAngle2);
}

BEGIN_MESSAGE_MAP(CompositeRotateDlg, CDialogEx)
END_MESSAGE_MAP()


// CompositeRotateDlg 消息处理程序

BOOL CompositeRotateDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置对话框标题
	SetWindowText(_T("复合旋转变换"));

	// 设置默认值（0度）
	m_strAngle1 = _T("0");
	m_strAngle2 = _T("0");
	UpdateData(FALSE);

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CompositeRotateDlg::OnOK()
{
	UpdateData(TRUE);

	// 将字符串转换为浮点数（度数）
	m_angleDegrees1 = _ttof(m_strAngle1);
	m_angleDegrees2 = _ttof(m_strAngle2);

	// 将度数转换为弧度（内部计算使用弧度）
	// 注意：逆时针为正，顺时针为负
	// 度数转弧度：弧度 = 度数 * π / 180
	const double PI = 3.14159265358979323846;
	m_angle1 = m_angleDegrees1 * PI / 180.0;
	m_angle2 = m_angleDegrees2 * PI / 180.0;

	CDialogEx::OnOK();
}

