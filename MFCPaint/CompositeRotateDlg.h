#pragma once

// CompositeRotateDlg 

class CompositeRotateDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CompositeRotateDlg)

public:
	CompositeRotateDlg(CWnd* pParent = nullptr);   // 鏍囧噯鏋勯€犲嚱鏁?
	virtual ~CompositeRotateDlg();

// 瀵硅瘽妗嗘暟鎹?
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_COMPOSITE_ROTATE_DLG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 鏀寔

	DECLARE_MESSAGE_MAP()

public:
	virtual BOOL OnInitDialog();
	virtual void OnOK();

	// 绗竴娆℃棆杞弬鏁?
	double m_angle1;  // 绗竴娆℃棆杞搴︼紙寮у害锛屽唴閮ㄤ娇鐢級
	double m_angleDegrees1;  // 绗竴娆℃棆杞搴︼紙搴︽暟锛岀敤鎴疯緭鍏ワ級
	CString m_strAngle1;  // 绗竴娆¤搴﹀瓧绗︿覆锛堝害鏁帮級

	// 绗簩娆℃棆杞弬鏁?
	double m_angle2;  // 绗簩娆℃棆杞搴︼紙寮у害锛屽唴閮ㄤ娇鐢級
	double m_angleDegrees2;  // 绗簩娆℃棆杞搴︼紙搴︽暟锛岀敤鎴疯緭鍏ワ級
	CString m_strAngle2;  // 绗簩娆¤搴﹀瓧绗︿覆锛堝害鏁帮級
};

