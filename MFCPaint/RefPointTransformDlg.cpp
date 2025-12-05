// RefPointTransformDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "MFCPaint.h"
#include "RefPointTransformDlg.h"
#include "afxdialogex.h"


// RefPointTransformDlg 对话框

IMPLEMENT_DYNAMIC(RefPointTransformDlg, CDialogEx)

RefPointTransformDlg::RefPointTransformDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_REF_POINT_TRANSFORM_DLG, pParent)
	, m_refPointX(0.0)
	, m_refPointY(0.0)
	, m_strRefPointX(_T("0.0"))
	, m_strRefPointY(_T("0.0"))
	, m_rotateAngle(0.0)
	, m_rotateAngleDegrees(0.0)
	, m_strRotateAngle(_T("0"))
{
}

RefPointTransformDlg::~RefPointTransformDlg()
{
}

void RefPointTransformDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	// 绑定参考点坐标和旋转角度
	DDX_Text(pDX, IDC_EDIT_REF_POINT_X, m_strRefPointX);
	DDX_Text(pDX, IDC_EDIT_REF_POINT_Y, m_strRefPointY);
	DDX_Text(pDX, IDC_EDIT_REF_ROTATE_ANGLE, m_strRotateAngle);
}

BEGIN_MESSAGE_MAP(RefPointTransformDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL RefPointTransformDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();
	
	// 设置对话框标题
	SetWindowText(_T("相对参考点的旋转变换"));
	
	// 设置默认值
	m_strRefPointX = _T("0.0");
	m_strRefPointY = _T("0.0");
	m_strRotateAngle = _T("0");
	
	UpdateData(FALSE);
	
	return TRUE;
}


void RefPointTransformDlg::OnOK()
{
	UpdateData(TRUE);  // 更新参考点坐标和旋转角度
	
	// 读取参考点坐标
	m_refPointX = _ttof(m_strRefPointX);
	m_refPointY = _ttof(m_strRefPointY);
	
	// 读取旋转角度（度数）
	m_rotateAngleDegrees = _ttof(m_strRotateAngle);
	// 将度数转换为弧度（内部计算使用弧度）
	const double PI = 3.14159265358979323846;
	m_rotateAngle = m_rotateAngleDegrees * PI / 180.0;
	
	CDialogEx::OnOK();
}


