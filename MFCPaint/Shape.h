#pragma once

#include <afxwin.h>
#include <vector>

// ==================== 图形基类定义 ====================
class CShape
{
public:
	CShape() : m_bSelected(FALSE) {}
	virtual ~CShape() {}

	// 纯虚函数
	virtual void Draw(CDC* pDC) = 0;
	virtual BOOL HitTest(CPoint point) = 0;  // 点击测试
	virtual CRect GetBoundingRect() = 0;     // 获取包围矩形

	// 选中状态
	void SetSelected(BOOL bSelected) { m_bSelected = bSelected; }
	BOOL IsSelected() const { return m_bSelected; }

protected:
	BOOL m_bSelected;
};

// ==================== 具体图形类：矩形 ====================
class CRectShape : public CShape
{
public:
	CRectShape(CRect rect, COLORREF color = RGB(0, 0, 255))
		: m_rect(rect), m_color(color) {}

	virtual void Draw(CDC* pDC) override
	{
		if (m_bSelected)
		{
			// 选中时：加粗边框 + 高亮颜色
			CPen pen(PS_SOLID, 3, RGB(255, 0, 0));  // 红色粗边框
			CBrush brush(RGB(255, 200, 200));       // 浅红色填充
			CPen* pOldPen = pDC->SelectObject(&pen);
			CBrush* pOldBrush = pDC->SelectObject(&brush);
			
			pDC->Rectangle(m_rect);
			
			// 绘制选择控制点（四个角的小方块）
			DrawSelectionHandles(pDC);
			
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBrush);
		}
		else
		{
			// 未选中时：正常绘制
			CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
			CBrush brush(m_color);
			CPen* pOldPen = pDC->SelectObject(&pen);
			CBrush* pOldBrush = pDC->SelectObject(&brush);
			
			pDC->Rectangle(m_rect);
			
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBrush);
		}
	}

	virtual BOOL HitTest(CPoint point) override
	{
		return m_rect.PtInRect(point);
	}

	virtual CRect GetBoundingRect() override
	{
		return m_rect;
	}

	void SetRect(CRect rect)
	{
		m_rect = rect;
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		m_rect.OffsetRect((int)deltaX, (int)deltaY);
	}

private:
	void DrawSelectionHandles(CDC* pDC)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		// 四个角的控制点
		CPoint corners[4] = {
			CPoint(m_rect.left, m_rect.top),
			CPoint(m_rect.right, m_rect.top),
			CPoint(m_rect.left, m_rect.bottom),
			CPoint(m_rect.right, m_rect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	CRect m_rect;
	COLORREF m_color;
};

// ==================== 具体图形类：椭圆 ====================
class CEllipseShape : public CShape
{
public:
	CEllipseShape(CRect rect, COLORREF color = RGB(0, 255, 0))
		: m_rect(rect), m_color(color), m_lineType(PS_SOLID), m_lineWidth(1), 
		m_lineColor(RGB(0, 0, 0)), m_fill(true) {}
	
	CEllipseShape(CRect rect, int lineType, int lineWidth, COLORREF lineColor, bool fill, COLORREF fillColor)
		: m_rect(rect), m_lineType(lineType), m_lineWidth(lineWidth), 
		m_lineColor(lineColor), m_fill(fill), m_color(fillColor) {}

	virtual void Draw(CDC* pDC) override
	{
		if (m_bSelected)
		{
			CPen pen(PS_SOLID, 3, RGB(255, 0, 0));
			CBrush brush(RGB(255, 255, 200));
			CPen* pOldPen = pDC->SelectObject(&pen);
			CBrush* pOldBrush = pDC->SelectObject(&brush);
			
			pDC->Ellipse(m_rect);
			DrawBoundingBox(pDC);
			
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBrush);
		}
		else
		{
			CPen pen;
			pen.CreatePen(m_lineType, m_lineWidth, m_lineColor);
			CPen* pOldPen = pDC->SelectObject(&pen);
			
			if (m_fill)
			{
				CBrush brush(m_color);
				CBrush* pOldBrush = pDC->SelectObject(&brush);
				pDC->Ellipse(m_rect);
				pDC->SelectObject(pOldBrush);
			}
			else
			{
				pDC->SelectStockObject(NULL_BRUSH);
				pDC->Ellipse(m_rect);
			}
			
			pDC->SelectObject(pOldPen);
		}
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 椭圆的点击测试：计算点到椭圆中心的距离
		int cx = (m_rect.left + m_rect.right) / 2;
		int cy = (m_rect.top + m_rect.bottom) / 2;
		int rx = m_rect.Width() / 2;
		int ry = m_rect.Height() / 2;
		if (rx == 0 || ry == 0) return FALSE;
		double dx = (double)(point.x - cx) / rx;
		double dy = (double)(point.y - cy) / ry;
		return (dx * dx + dy * dy) <= 1.0;
	}

	virtual CRect GetBoundingRect() override
	{
		return m_rect;
	}

	void SetRect(CRect rect)
	{
		m_rect = rect;
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		m_rect.OffsetRect((int)deltaX, (int)deltaY);
	}

private:
	void DrawBoundingBox(CDC* pDC)
	{
		CPen pen(PS_DOT, 1, RGB(128, 128, 128));
		CPen* pOldPen = pDC->SelectObject(&pen);
		pDC->SelectStockObject(NULL_BRUSH);
		
		pDC->Rectangle(m_rect);
		
		pDC->SelectObject(pOldPen);
	}

	CRect m_rect;
	COLORREF m_color;
	int m_lineType;
	int m_lineWidth;
	COLORREF m_lineColor;
	bool m_fill;
};

// ==================== 具体图形类：直线 ====================
class CLineShape : public CShape
{
public:
	CLineShape(CPoint start, CPoint end, int lineType, int lineWidth, COLORREF color, int algorithm)
		: m_start(start), m_end(end), m_lineType(lineType), m_lineWidth(lineWidth), m_color(color), m_algorithm(algorithm) {}

	virtual void Draw(CDC* pDC) override
	{
		if (m_bSelected)
		{
			// 选中时：加粗红色边框
			CPen pen(PS_SOLID, 3, RGB(255, 0, 0));
			CPen* pOldPen = pDC->SelectObject(&pen);

			// 根据算法绘制直线
			switch (m_algorithm)
			{
			case 0:  // DDA算法
				DrawLineDDA(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
				break;
			case 1:  // 中点Bresenham算法
				DrawLineMidBresenham(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
				break;
			case 2:  // Bresenham算法
				DrawLineBresenham(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
				break;
			default:
				DrawLineDDA(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
				break;
			}

			// 绘制选择控制点
			DrawSelectionHandles(pDC);
			
			// 绘制包围矩形（虚线）
			DrawBoundingBox(pDC);

			pDC->SelectObject(pOldPen);
		}
		else
		{
			// 未选中时：正常绘制
			CPen pen;
			pen.CreatePen(m_lineType, m_lineWidth, m_color);
			CPen* pOldPen = pDC->SelectObject(&pen);

			// 如果需要线型（虚线）或粗细，使用GDI方法（支持画笔设置）
			// 否则使用自定义算法（保持原有功能）
			bool useGDI = (m_lineWidth > 1) || (m_lineType != PS_SOLID);
			
			if (useGDI)
			{
				// 使用GDI方法，可以正确应用线型和粗细
				pDC->MoveTo(m_start);
				pDC->LineTo(m_end);
			}
			else
			{
				// 使用自定义算法（线宽为1且实线时）
				switch (m_algorithm)
				{
				case 0:  // DDA算法
					DrawLineDDA(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
					break;
				case 1:  // 中点Bresenham算法
					DrawLineMidBresenham(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
					break;
				case 2:  // Bresenham算法
					DrawLineBresenham(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
					break;
				default:
					DrawLineDDA(pDC, m_start.x, m_start.y, m_end.x, m_end.y);
					break;
				}
			}

			pDC->SelectObject(pOldPen);
		}
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 点到直线的距离测试
		const int HIT_TOLERANCE = 5;
		int dx = m_end.x - m_start.x;
		int dy = m_end.y - m_start.y;
		int lengthSq = dx * dx + dy * dy;
		
		if (lengthSq == 0)
		{
			// 点
			int distSq = (point.x - m_start.x) * (point.x - m_start.x) + 
						(point.y - m_start.y) * (point.y - m_start.y);
			return distSq <= HIT_TOLERANCE * HIT_TOLERANCE;
		}

		int t = ((point.x - m_start.x) * dx + (point.y - m_start.y) * dy) / lengthSq;
		if (t < 0) t = 0;
		if (t > 1) t = 1;

		int nearestX = m_start.x + t * dx;
		int nearestY = m_start.y + t * dy;
		int distSq = (point.x - nearestX) * (point.x - nearestX) + 
					(point.y - nearestY) * (point.y - nearestY);
		
		return distSq <= HIT_TOLERANCE * HIT_TOLERANCE;
	}

	virtual CRect GetBoundingRect() override
	{
		CRect rect;
		rect.left = min(m_start.x, m_end.x);
		rect.top = min(m_start.y, m_end.y);
		rect.right = max(m_start.x, m_end.x);
		rect.bottom = max(m_start.y, m_end.y);
		return rect;
	}

	void SetPoints(CPoint start, CPoint end)
	{
		m_start = start;
		m_end = end;
	}

	CPoint GetStart() const { return m_start; }
	CPoint GetEnd() const { return m_end; }

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		m_start.x += (int)deltaX;
		m_start.y += (int)deltaY;
		m_end.x += (int)deltaX;
		m_end.y += (int)deltaY;
	}

private:
	void DrawSelectionHandles(CDC* pDC)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		// 起点和终点的控制点
		CPoint points[2] = { m_start, m_end };
		
		for (int i = 0; i < 2; i++)
		{
			CRect handleRect(points[i].x - HANDLE_SIZE/2,
						   points[i].y - HANDLE_SIZE/2,
						   points[i].x + HANDLE_SIZE/2,
						   points[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		// 包围矩形的四个角
		CRect boundingRect = GetBoundingRect();
		CPoint corners[4] = {
			CPoint(boundingRect.left, boundingRect.top),
			CPoint(boundingRect.right, boundingRect.top),
			CPoint(boundingRect.left, boundingRect.bottom),
			CPoint(boundingRect.right, boundingRect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	void DrawBoundingBox(CDC* pDC)
	{
		CPen pen(PS_DOT, 1, RGB(128, 128, 128));
		CPen* pOldPen = pDC->SelectObject(&pen);
		pDC->SelectStockObject(NULL_BRUSH);
		
		CRect boundingRect = GetBoundingRect();
		pDC->Rectangle(boundingRect);
		
		pDC->SelectObject(pOldPen);
	}
	// DDA算法绘制直线
	void DrawLineDDA(CDC* pdc, int x1, int y1, int x2, int y2)
	{
		int dx = x2 - x1;
		int dy = y2 - y1;
		int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
		
		if (steps == 0)
		{
			pdc->SetPixel(x1, y1, m_color);
			return;
		}
		
		float xIncrement = (float)dx / steps;
		float yIncrement = (float)dy / steps;
		
		float x = (float)x1;
		float y = (float)y1;
		
		for (int i = 0; i <= steps; i++)
		{
			pdc->SetPixel((int)(x + 0.5), (int)(y + 0.5), m_color);
			x += xIncrement;
			y += yIncrement;
		}
	}

	// 中点Bresenham算法绘制直线
	void DrawLineMidBresenham(CDC* pdc, int x1, int y1, int x2, int y2)
	{
		int dx = abs(x2 - x1);
		int dy = abs(y2 - y1);
		int sx = (x1 < x2) ? 1 : -1;
		int sy = (y1 < y2) ? 1 : -1;
		int err = dx - dy;
		
		int x = x1;
		int y = y1;
		
		while (true)
		{
			pdc->SetPixel(x, y, m_color);
			
			if (x == x2 && y == y2)
				break;
			
			int e2 = 2 * err;
			
			if (e2 > -dy)
			{
				err -= dy;
				x += sx;
			}
			
			if (e2 < dx)
			{
				err += dx;
				y += sy;
			}
		}
	}

	// Bresenham算法绘制直线
	void DrawLineBresenham(CDC* pdc, int x1, int y1, int x2, int y2)
	{
		int dx = abs(x2 - x1);
		int dy = abs(y2 - y1);
		int sx = (x1 < x2) ? 1 : -1;
		int sy = (y1 < y2) ? 1 : -1;
		int err = dx - dy;
		
		int x = x1;
		int y = y1;
		
		while (true)
		{
			pdc->SetPixel(x, y, m_color);
			
			if (x == x2 && y == y2)
				break;
			
			int e2 = 2 * err;
			
			if (e2 > -dy)
			{
				err -= dy;
				x += sx;
			}
			
			if (e2 < dx)
			{
				err += dx;
				y += sy;
			}
		}
	}

	CPoint m_start;
	CPoint m_end;
	int m_lineType;
	int m_lineWidth;
	COLORREF m_color;
	int m_algorithm;
};

// ==================== 具体图形类：圆 ====================
class CCircleShape : public CShape
{
public:
	CCircleShape(CPoint center, int radius, int lineType, int lineWidth, COLORREF lineColor, bool fill, COLORREF fillColor)
		: m_center(center), m_radius(radius), m_lineType(lineType), m_lineWidth(lineWidth), 
		m_lineColor(lineColor), m_fill(fill), m_fillColor(fillColor) {}

	virtual void Draw(CDC* pDC) override
	{
		CRect rect(m_center.x - m_radius, m_center.y - m_radius, 
				  m_center.x + m_radius, m_center.y + m_radius);

		CPen pen;
		pen.CreatePen(m_lineType, m_lineWidth, m_lineColor);
		CPen* pOldPen = pDC->SelectObject(&pen);

		pDC->Ellipse(rect);

		if (m_fill)
		{
			CBrush brush;
			brush.CreateSolidBrush(m_fillColor);
			CBrush* pOldBrush = pDC->SelectObject(&brush);
			pDC->Ellipse(rect);
			pDC->SelectObject(pOldBrush);
		}

		pDC->SelectObject(pOldPen);
	}

	virtual BOOL HitTest(CPoint point) override
	{
		int dx = point.x - m_center.x;
		int dy = point.y - m_center.y;
		int distSq = dx * dx + dy * dy;
		int radiusSq = m_radius * m_radius;
		return distSq <= radiusSq;
	}

	virtual CRect GetBoundingRect() override
	{
		return CRect(m_center.x - m_radius, m_center.y - m_radius, 
					m_center.x + m_radius, m_center.y + m_radius);
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		m_center.x += (int)deltaX;
		m_center.y += (int)deltaY;
	}

private:
	CPoint m_center;
	int m_radius;
	int m_lineType;
	int m_lineWidth;
	COLORREF m_lineColor;
	bool m_fill;
	COLORREF m_fillColor;
};

// ==================== 具体图形类：弧线 ====================
class CArcShape : public CShape
{
public:
	CArcShape(CRect rect, CPoint start, CPoint end, int lineType, int lineWidth, COLORREF color)
		: m_rect(rect), m_start(start), m_end(end), m_lineType(lineType), m_lineWidth(lineWidth), m_color(color) {}

	virtual void Draw(CDC* pDC) override
	{
		CPen pen;
		pen.CreatePen(m_lineType, m_lineWidth, m_color);
		CPen* pOldPen = pDC->SelectObject(&pen);

		pDC->Arc(m_rect, m_start, m_end);

		pDC->SelectObject(pOldPen);
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 弧线的点击测试：检查点是否在边界矩形内
		return m_rect.PtInRect(point);
	}

	virtual CRect GetBoundingRect() override
	{
		return m_rect;
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		m_rect.OffsetRect((int)deltaX, (int)deltaY);
		m_start.x += (int)deltaX;
		m_start.y += (int)deltaY;
		m_end.x += (int)deltaX;
		m_end.y += (int)deltaY;
	}

private:
	CRect m_rect;
	CPoint m_start;
	CPoint m_end;
	int m_lineType;
	int m_lineWidth;
	COLORREF m_color;
};

// ==================== 具体图形类：文字 ====================
class CTextShape : public CShape
{
public:
	CTextShape(CPoint position, CString text, COLORREF color, int fontSize = 250, CString fontName = _T("宋体"))
		: m_position(position), m_text(text), m_color(color), m_fontSize(fontSize), m_fontName(fontName)
	{
		// 初始化文字大小（使用估计值，实际大小会在Draw时计算）
		m_textSize.cx = 200;
		m_textSize.cy = 50;
	}

	virtual void Draw(CDC* pDC) override
	{
		CFont font;
		VERIFY(font.CreatePointFont(m_fontSize, m_fontName, pDC));
		CFont* pOldFont = pDC->SelectObject(&font);
		
		// 计算文字实际大小
		CSize actualSize = pDC->GetTextExtent(m_text);
		if (actualSize.cx > 0 && actualSize.cy > 0)
		{
			m_textSize = actualSize;
		}
		
		if (m_bSelected)
		{
			// 选中时：高亮文字
			pDC->SetTextColor(RGB(255, 0, 0));  // 红色文字
			pDC->TextOut(m_position.x, m_position.y, m_text);
			
			// 绘制选择边框
			CRect textRect(m_position.x, m_position.y, 
						  m_position.x + m_textSize.cx, 
						  m_position.y + m_textSize.cy);
			CPen pen(PS_SOLID, 2, RGB(255, 0, 0));
			CPen* pOldPen = pDC->SelectObject(&pen);
			pDC->SelectStockObject(NULL_BRUSH);
			pDC->Rectangle(textRect);
			
			// 绘制选择控制点
			DrawSelectionHandles(pDC, textRect);
			
			pDC->SelectObject(pOldPen);
		}
		else
		{
			// 未选中时：正常绘制
			pDC->SetTextColor(m_color);
			pDC->TextOut(m_position.x, m_position.y, m_text);
		}
		
		pDC->SelectObject(pOldFont);
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 文字的点击测试：检查点是否在文字区域内
		CRect textRect(m_position.x, m_position.y, 
					  m_position.x + m_textSize.cx, 
					  m_position.y + m_textSize.cy);
		return textRect.PtInRect(point);
	}

	virtual CRect GetBoundingRect() override
	{
		// 返回文字的包围矩形
		return CRect(m_position.x, m_position.y, 
					m_position.x + m_textSize.cx, 
					m_position.y + m_textSize.cy);
	}

	void SetPosition(CPoint position)
	{
		m_position = position;
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		m_position.x += (int)deltaX;
		m_position.y += (int)deltaY;
	}

	void SetFontSize(int fontSize)
	{
		m_fontSize = fontSize;
		// 重新计算文字大小（使用估计值，实际大小会在Draw时计算）
		// 字体大小与文字大小成正比，这里使用一个简单的比例
		m_textSize.cx = (int)(m_textSize.cx * (double)fontSize / 250.0);
		m_textSize.cy = (int)(m_textSize.cy * (double)fontSize / 250.0);
	}

	void ScaleToRect(CRect newRect)
	{
		// 根据新的包围矩形调整文字
		// 获取当前的包围矩形
		CRect oldRect = GetBoundingRect();
		
		if (oldRect.Height() > 0 && oldRect.Width() > 0)
		{
			// 计算缩放比例（使用高度，因为文字高度更准确）
			double scaleFactor = (double)newRect.Height() / oldRect.Height();
			
			// 根据高度变化调整字体大小
			int newFontSize = (int)(m_fontSize * scaleFactor);
			if (newFontSize < 10) newFontSize = 10;  // 最小字体大小
			if (newFontSize > 1000) newFontSize = 1000;  // 最大字体大小
			m_fontSize = newFontSize;
			
			// 更新文字大小（根据缩放比例）
			m_textSize.cx = (int)(m_textSize.cx * scaleFactor);
			m_textSize.cy = (int)(m_textSize.cy * scaleFactor);
		}
		
		// 更新位置
		m_position = newRect.TopLeft();
	}

private:
	void DrawSelectionHandles(CDC* pDC, CRect rect)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		// 四个角的控制点
		CPoint corners[4] = {
			CPoint(rect.left, rect.top),
			CPoint(rect.right, rect.top),
			CPoint(rect.left, rect.bottom),
			CPoint(rect.right, rect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	CPoint m_position;
	CString m_text;
	COLORREF m_color;
	int m_fontSize;
	CString m_fontName;
	mutable CSize m_textSize;  // 文字大小（在Draw时计算）
};

// ==================== 具体图形类：多边形 ====================
class CPolygonShape : public CShape
{
public:
	CPolygonShape(const std::vector<CPoint>& points, int lineType, int lineWidth, COLORREF lineColor, bool fill, COLORREF fillColor)
		: m_points(points), m_lineType(lineType), m_lineWidth(lineWidth), 
		m_lineColor(lineColor), m_fill(fill), m_fillColor(fillColor)
	{
		// 计算包围矩形
		if (m_points.size() > 0)
		{
			m_boundingRect.left = m_boundingRect.right = m_points[0].x;
			m_boundingRect.top = m_boundingRect.bottom = m_points[0].y;
			
			for (size_t i = 1; i < m_points.size(); i++)
			{
				if (m_points[i].x < m_boundingRect.left)
					m_boundingRect.left = m_points[i].x;
				if (m_points[i].x > m_boundingRect.right)
					m_boundingRect.right = m_points[i].x;
				if (m_points[i].y < m_boundingRect.top)
					m_boundingRect.top = m_points[i].y;
				if (m_points[i].y > m_boundingRect.bottom)
					m_boundingRect.bottom = m_points[i].y;
			}
		}
	}

	virtual void Draw(CDC* pDC) override
	{
		if (m_points.size() < 3)
			return;
		
		// 创建点数组
		CPoint* points = new CPoint[m_points.size()];
		for (size_t i = 0; i < m_points.size(); i++)
		{
			points[i] = m_points[i];
		}
		
		if (m_bSelected)
		{
			// 选中时：加粗边框 + 高亮颜色
			CPen pen(PS_SOLID, 3, RGB(255, 0, 0));  // 红色粗边框
			CPen* pOldPen = pDC->SelectObject(&pen);
			
			if (m_fill)
			{
				CBrush brush(RGB(255, 200, 200));  // 浅红色填充
				CBrush* pOldBrush = pDC->SelectObject(&brush);
				pDC->Polygon(points, (int)m_points.size());
				pDC->SelectObject(pOldBrush);
			}
			else
			{
				pDC->SelectStockObject(NULL_BRUSH);
				pDC->Polygon(points, (int)m_points.size());
			}
			
			// 绘制选择控制点（四个角的小方块）
			DrawSelectionHandles(pDC);
			
			// 绘制包围矩形（虚线）
			DrawBoundingBox(pDC);
			
			pDC->SelectObject(pOldPen);
		}
		else
		{
			// 未选中时：正常绘制
			CPen pen;
			pen.CreatePen(m_lineType, m_lineWidth, m_lineColor);
			CPen* pOldPen = pDC->SelectObject(&pen);
			
			if (m_fill)
			{
				CBrush brush;
				brush.CreateSolidBrush(m_fillColor);
				CBrush* pOldBrush = pDC->SelectObject(&brush);
				pDC->Polygon(points, (int)m_points.size());
				pDC->SelectObject(pOldBrush);
			}
			else
			{
				pDC->SelectStockObject(NULL_BRUSH);
				pDC->Polygon(points, (int)m_points.size());
			}
			
			pDC->SelectObject(pOldPen);
		}
		
		delete[] points;
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 多边形的点击测试：先检查包围矩形
		if (!m_boundingRect.PtInRect(point))
			return FALSE;
		
		// 使用更精确的点在多边形内测试
		int nPoints = (int)m_points.size();
		if (nPoints < 3)
			return FALSE;
		
		// 射线法判断点是否在多边形内
		bool inside = false;
		for (int i = 0, j = nPoints - 1; i < nPoints; j = i++)
		{
			int yi = m_points[i].y;
			int yj = m_points[j].y;
			int xi = m_points[i].x;
			int xj = m_points[j].x;
			
			// 检查射线是否与边相交
			if ((yi > point.y) != (yj > point.y))
			{
				// 避免除零错误
				if (yj != yi)
				{
					double x = (double)(xj - xi) * (point.y - yi) / (yj - yi) + xi;
					if (point.x < x)
					{
						inside = !inside;
					}
				}
			}
		}
		return inside ? TRUE : FALSE;
	}

	virtual CRect GetBoundingRect() override
	{
		return m_boundingRect;
	}

	void SetPoints(const std::vector<CPoint>& points)
	{
		m_points = points;
		// 重新计算包围矩形
		UpdateBoundingRect();
	}

	void Offset(CPoint offset)
	{
		// 移动所有顶点
		for (size_t i = 0; i < m_points.size(); i++)
		{
			m_points[i].x += offset.x;
			m_points[i].y += offset.y;
		}
		// 重新计算包围矩形
		UpdateBoundingRect();
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		Offset(CPoint((int)deltaX, (int)deltaY));
	}

	void Scale(CRect oldRect, CRect newRect)
	{
		// 计算缩放比例
		if (oldRect.Width() == 0 || oldRect.Height() == 0)
			return;
		
		double scaleX = (double)newRect.Width() / oldRect.Width();
		double scaleY = (double)newRect.Height() / oldRect.Height();
		
		// 获取原包围矩形的中心点
		CPoint oldCenter((oldRect.left + oldRect.right) / 2, (oldRect.top + oldRect.bottom) / 2);
		
		// 缩放所有顶点（相对于原中心点）
		for (size_t i = 0; i < m_points.size(); i++)
		{
			// 相对于中心点的偏移
			CPoint offsetFromCenter(m_points[i].x - oldCenter.x, m_points[i].y - oldCenter.y);
			
			// 应用缩放
			offsetFromCenter.x = (int)(offsetFromCenter.x * scaleX);
			offsetFromCenter.y = (int)(offsetFromCenter.y * scaleY);
			
			// 计算新位置（相对于新中心点）
			CPoint newCenter((newRect.left + newRect.right) / 2, (newRect.top + newRect.bottom) / 2);
			m_points[i] = newCenter + offsetFromCenter;
		}
		
		// 重新计算包围矩形
		UpdateBoundingRect();
	}

private:
	void UpdateBoundingRect()
	{
		if (m_points.size() > 0)
		{
			m_boundingRect.left = m_boundingRect.right = m_points[0].x;
			m_boundingRect.top = m_boundingRect.bottom = m_points[0].y;
			
			for (size_t i = 1; i < m_points.size(); i++)
			{
				if (m_points[i].x < m_boundingRect.left)
					m_boundingRect.left = m_points[i].x;
				if (m_points[i].x > m_boundingRect.right)
					m_boundingRect.right = m_points[i].x;
				if (m_points[i].y < m_boundingRect.top)
					m_boundingRect.top = m_points[i].y;
				if (m_points[i].y > m_boundingRect.bottom)
					m_boundingRect.bottom = m_points[i].y;
			}
		}
	}
	void DrawSelectionHandles(CDC* pDC)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		// 四个角的控制点
		CPoint corners[4] = {
			CPoint(m_boundingRect.left, m_boundingRect.top),
			CPoint(m_boundingRect.right, m_boundingRect.top),
			CPoint(m_boundingRect.left, m_boundingRect.bottom),
			CPoint(m_boundingRect.right, m_boundingRect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	void DrawBoundingBox(CDC* pDC)
	{
		CPen pen(PS_DOT, 1, RGB(128, 128, 128));
		CPen* pOldPen = pDC->SelectObject(&pen);
		pDC->SelectStockObject(NULL_BRUSH);
		
		pDC->Rectangle(m_boundingRect);
		
		pDC->SelectObject(pOldPen);
	}

	std::vector<CPoint> m_points;
	int m_lineType;
	int m_lineWidth;
	COLORREF m_lineColor;
	bool m_fill;
	COLORREF m_fillColor;
	CRect m_boundingRect;
};

// ==================== 具体图形类：Bezier曲线 ====================
class CBezierShape : public CShape
{
public:
	CBezierShape(const std::vector<CPoint>& controlPoints, int lineType, int lineWidth, COLORREF curveColor, COLORREF polygonColor)
		: m_controlPoints(controlPoints), m_lineType(lineType), m_lineWidth(lineWidth), 
		m_curveColor(curveColor), m_polygonColor(polygonColor)
	{
		// 计算包围矩形
		UpdateBoundingRect();
	}

	virtual void Draw(CDC* pDC) override
	{
		if (m_controlPoints.size() < 2)
			return;

		// 绘制控制多边形（虚线，不同颜色）
		CPen polygonPen(PS_DASH, 1, m_polygonColor);
		CPen* pOldPen = pDC->SelectObject(&polygonPen);
		pDC->SelectStockObject(NULL_BRUSH);
		
		// 确保从第一个控制点开始绘制，避免连接到之前的画笔位置
		if (m_controlPoints.size() >= 2)
		{
			CPoint* points = new CPoint[m_controlPoints.size()];
			for (size_t i = 0; i < m_controlPoints.size(); i++)
			{
				points[i] = m_controlPoints[i];
			}
			// 先移动到第一个点，确保只绘制控制点之间的连线
			pDC->MoveTo(points[0]);
			pDC->Polyline(points, (int)m_controlPoints.size());
			delete[] points;
		}
		
		// 绘制控制点（小圆圈）和编号
		CBrush controlBrush(RGB(255, 255, 0));  // 黄色控制点
		CBrush* pOldBrush = pDC->SelectObject(&controlBrush);
		CPen controlPen(PS_SOLID, 1, RGB(0, 0, 0));
		CPen* pOldControlPen = pDC->SelectObject(&controlPen);
		
		CFont font;
		font.CreatePointFont(80, _T("Arial"), pDC);
		CFont* pOldFont = pDC->SelectObject(&font);
		pDC->SetTextColor(RGB(0, 0, 255));  // 蓝色文字
		pDC->SetBkMode(TRANSPARENT);
		
		for (size_t i = 0; i < m_controlPoints.size(); i++)
		{
			// 绘制控制点圆圈
			CRect pointRect(m_controlPoints[i].x - 5, m_controlPoints[i].y - 5,
						   m_controlPoints[i].x + 5, m_controlPoints[i].y + 5);
			pDC->Ellipse(pointRect);
			
			// 绘制控制点编号
			CString label;
			label.Format(_T("P%d"), (int)i);
			pDC->TextOut(m_controlPoints[i].x + 8, m_controlPoints[i].y - 8, label);
		}
		
		pDC->SelectObject(pOldFont);
		pDC->SelectObject(pOldControlPen);
		pDC->SelectObject(pOldBrush);
		
		// 绘制Bezier曲线（实线，不同颜色）
		if (m_controlPoints.size() >= 2)
		{
			CPen curvePen;
			if (m_bSelected)
			{
				curvePen.CreatePen(PS_SOLID, m_lineWidth + 2, RGB(255, 0, 0));  // 选中时红色加粗
			}
			else
			{
				curvePen.CreatePen(m_lineType, m_lineWidth, m_curveColor);
			}
			pDC->SelectObject(&curvePen);
			
			// 绘制Bezier曲线
			DrawBezierCurve(pDC);
			
			if (m_bSelected)
			{
				// 绘制选择控制点
				DrawSelectionHandles(pDC);
			}
			
			pDC->SelectObject(&curvePen);
		}
		
		pDC->SelectObject(pOldPen);
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 检查点是否在包围矩形内
		if (!m_boundingRect.PtInRect(point))
			return FALSE;
		
		// 检查点是否在曲线上（简化：检查是否在控制点附近或曲线上）
		const int HIT_TOLERANCE = 8;
		
		// 先检查控制点
		for (size_t i = 0; i < m_controlPoints.size(); i++)
		{
			int dx = point.x - m_controlPoints[i].x;
			int dy = point.y - m_controlPoints[i].y;
			if (dx * dx + dy * dy <= HIT_TOLERANCE * HIT_TOLERANCE)
				return TRUE;
		}
		
		// 检查点是否在曲线上（采样检查）
		for (double t = 0.0; t <= 1.0; t += 0.01)
		{
			CPoint curvePoint = EvaluateBezier(t);
			int dx = point.x - curvePoint.x;
			int dy = point.y - curvePoint.y;
			if (dx * dx + dy * dy <= HIT_TOLERANCE * HIT_TOLERANCE)
				return TRUE;
		}
		
		return FALSE;
	}

	virtual CRect GetBoundingRect() override
	{
		return m_boundingRect;
	}

	void SetControlPoints(const std::vector<CPoint>& points)
	{
		m_controlPoints = points;
		UpdateBoundingRect();
	}

	void Offset(CPoint offset)
	{
		for (size_t i = 0; i < m_controlPoints.size(); i++)
		{
			m_controlPoints[i] += offset;
		}
		UpdateBoundingRect();
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		Offset(CPoint((int)deltaX, (int)deltaY));
	}

private:
	void DrawBezierCurve(CDC* pDC)
	{
		if (m_controlPoints.size() < 2)
			return;
		
		// 使用De Casteljau算法绘制Bezier曲线
		std::vector<CPoint> curvePoints;
		
		// 采样曲线上的点
		for (int i = 0; i <= 100; i++)
		{
			double t = i / 100.0;
			CPoint pt = EvaluateBezier(t);
			curvePoints.push_back(pt);
		}
		
		// 绘制曲线
		if (curvePoints.size() > 0)
		{
			CPoint* points = new CPoint[curvePoints.size()];
			for (size_t i = 0; i < curvePoints.size(); i++)
			{
				points[i] = curvePoints[i];
			}
			// 先移动到第一个点，确保曲线不会连接到之前的画笔位置
			pDC->MoveTo(points[0]);
			pDC->Polyline(points, (int)curvePoints.size());
			delete[] points;
		}
	}

	CPoint EvaluateBezier(double t)
	{
		// De Casteljau算法计算Bezier曲线上的点
		int n = (int)m_controlPoints.size() - 1;
		std::vector<CPoint> points = m_controlPoints;
		
		for (int level = n; level > 0; level--)
		{
			for (int i = 0; i < level; i++)
			{
				points[i].x = (int)(points[i].x * (1 - t) + points[i + 1].x * t);
				points[i].y = (int)(points[i].y * (1 - t) + points[i + 1].y * t);
			}
		}
		
		return points[0];
	}

	void UpdateBoundingRect()
	{
		if (m_controlPoints.size() > 0)
		{
			m_boundingRect.left = m_boundingRect.right = m_controlPoints[0].x;
			m_boundingRect.top = m_boundingRect.bottom = m_controlPoints[0].y;
			
			for (size_t i = 1; i < m_controlPoints.size(); i++)
			{
				if (m_controlPoints[i].x < m_boundingRect.left)
					m_boundingRect.left = m_controlPoints[i].x;
				if (m_controlPoints[i].x > m_boundingRect.right)
					m_boundingRect.right = m_controlPoints[i].x;
				if (m_controlPoints[i].y < m_boundingRect.top)
					m_boundingRect.top = m_controlPoints[i].y;
				if (m_controlPoints[i].y > m_boundingRect.bottom)
					m_boundingRect.bottom = m_controlPoints[i].y;
			}
			
			// 扩大一点以包含曲线
			m_boundingRect.InflateRect(10, 10);
		}
	}

	void DrawSelectionHandles(CDC* pDC)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		// 包围矩形的四个角
		CPoint corners[4] = {
			CPoint(m_boundingRect.left, m_boundingRect.top),
			CPoint(m_boundingRect.right, m_boundingRect.top),
			CPoint(m_boundingRect.left, m_boundingRect.bottom),
			CPoint(m_boundingRect.right, m_boundingRect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	std::vector<CPoint> m_controlPoints;
	int m_lineType;
	int m_lineWidth;
	COLORREF m_curveColor;
	COLORREF m_polygonColor;
	CRect m_boundingRect;
};

// ==================== 具体图形类：B样条曲线 ====================
class CBSplineShape : public CShape
{
public:
	CBSplineShape(const std::vector<CPoint>& controlPoints, int degree, int lineType, int lineWidth, COLORREF curveColor, COLORREF polygonColor)
		: m_controlPoints(controlPoints), m_degree(degree), m_lineType(lineType), m_lineWidth(lineWidth),
		m_curveColor(curveColor), m_polygonColor(polygonColor)
	{
		// 计算包围矩形
		UpdateBoundingRect();
		// 生成节点向量
		GenerateKnotVector();
	}

	virtual void Draw(CDC* pDC) override
	{
		if (m_controlPoints.size() < (size_t)(m_degree + 1))
			return;

		// 绘制控制多边形（虚线，不同颜色）
		CPen polygonPen(PS_DASH, 1, m_polygonColor);
		CPen* pOldPen = pDC->SelectObject(&polygonPen);
		pDC->SelectStockObject(NULL_BRUSH);
		
		// 确保从第一个控制点开始绘制，避免连接到之前的画笔位置
		if (m_controlPoints.size() >= 2)
		{
			CPoint* points = new CPoint[m_controlPoints.size()];
			for (size_t i = 0; i < m_controlPoints.size(); i++)
			{
				points[i] = m_controlPoints[i];
			}
			// 先移动到第一个点，确保只绘制控制点之间的连线
			pDC->MoveTo(points[0]);
			pDC->Polyline(points, (int)m_controlPoints.size());
			delete[] points;
		}
		
		// 绘制控制点（小圆圈）和编号
		CBrush controlBrush(RGB(0, 255, 255));  // 青色控制点
		CBrush* pOldBrush = pDC->SelectObject(&controlBrush);
		CPen controlPen(PS_SOLID, 1, RGB(0, 0, 0));
		CPen* pOldControlPen = pDC->SelectObject(&controlPen);
		
		CFont font;
		font.CreatePointFont(80, _T("Arial"), pDC);
		CFont* pOldFont = pDC->SelectObject(&font);
		pDC->SetTextColor(RGB(0, 0, 255));  // 蓝色文字
		pDC->SetBkMode(TRANSPARENT);
		
		for (size_t i = 0; i < m_controlPoints.size(); i++)
		{
			// 绘制控制点圆圈
			CRect pointRect(m_controlPoints[i].x - 5, m_controlPoints[i].y - 5,
						   m_controlPoints[i].x + 5, m_controlPoints[i].y + 5);
			pDC->Ellipse(pointRect);
			
			// 绘制控制点编号
			CString label;
			label.Format(_T("P%d"), (int)i);
			pDC->TextOut(m_controlPoints[i].x + 8, m_controlPoints[i].y - 8, label);
		}
		
		pDC->SelectObject(pOldFont);
		pDC->SelectObject(pOldControlPen);
		pDC->SelectObject(pOldBrush);
		
		// 绘制B样条曲线（实线，不同颜色）
		CPen curvePen;
		if (m_bSelected)
		{
			curvePen.CreatePen(PS_SOLID, m_lineWidth + 2, RGB(255, 0, 0));  // 选中时红色加粗
		}
		else
		{
			curvePen.CreatePen(m_lineType, m_lineWidth, m_curveColor);
		}
		pDC->SelectObject(&curvePen);
		
		// 绘制B样条曲线
		DrawBSplineCurve(pDC);
		
		if (m_bSelected)
		{
			// 绘制选择控制点
			DrawSelectionHandles(pDC);
		}
		
		pDC->SelectObject(&curvePen);
		pDC->SelectObject(pOldPen);
	}

	virtual BOOL HitTest(CPoint point) override
	{
		// 检查点是否在包围矩形内
		if (!m_boundingRect.PtInRect(point))
			return FALSE;
		
		const int HIT_TOLERANCE = 8;
		
		// 检查控制点
		for (size_t i = 0; i < m_controlPoints.size(); i++)
		{
			int dx = point.x - m_controlPoints[i].x;
			int dy = point.y - m_controlPoints[i].y;
			if (dx * dx + dy * dy <= HIT_TOLERANCE * HIT_TOLERANCE)
				return TRUE;
		}
		
		// 检查点是否在曲线上
		double uMin = m_knots[m_degree];
		double uMax = m_knots[m_controlPoints.size()];
		for (double u = uMin; u <= uMax; u += 0.01)
		{
			CPoint curvePoint = EvaluateBSpline(u);
			int dx = point.x - curvePoint.x;
			int dy = point.y - curvePoint.y;
			if (dx * dx + dy * dy <= HIT_TOLERANCE * HIT_TOLERANCE)
				return TRUE;
		}
		
		return FALSE;
	}

	virtual CRect GetBoundingRect() override
	{
		return m_boundingRect;
	}

	void SetControlPoints(const std::vector<CPoint>& points)
	{
		m_controlPoints = points;
		UpdateBoundingRect();
		GenerateKnotVector();
	}

	void Offset(CPoint offset)
	{
		for (size_t i = 0; i < m_controlPoints.size(); i++)
		{
			m_controlPoints[i] += offset;
		}
		UpdateBoundingRect();
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		Offset(CPoint((int)deltaX, (int)deltaY));
	}

private:
	void DrawBSplineCurve(CDC* pDC)
	{
		if (m_controlPoints.size() < (size_t)(m_degree + 1))
			return;
		
		std::vector<CPoint> curvePoints;
		
		// 采样曲线上的点
		double uMin = m_knots[m_degree];
		double uMax = m_knots[m_controlPoints.size()];
		for (int i = 0; i <= 200; i++)
		{
			double u = uMin + (uMax - uMin) * i / 200.0;
			CPoint pt = EvaluateBSpline(u);
			curvePoints.push_back(pt);
		}
		
		// 绘制曲线
		if (curvePoints.size() > 0)
		{
			CPoint* points = new CPoint[curvePoints.size()];
			for (size_t i = 0; i < curvePoints.size(); i++)
			{
				points[i] = curvePoints[i];
			}
			// 先移动到第一个点，确保曲线不会连接到之前的画笔位置
			pDC->MoveTo(points[0]);
			pDC->Polyline(points, (int)curvePoints.size());
			delete[] points;
		}
	}

	CPoint EvaluateBSpline(double u)
	{
		// 找到u所在的节点区间
		int k = FindKnotSpan(u);
		
		// 计算B样条基函数
		std::vector<double> N(m_degree + 1);
		N[0] = 1.0;
		
		for (int j = 1; j <= m_degree; j++)
		{
			double saved = 0.0;
			for (int r = 0; r < j; r++)
			{
				double temp = N[r] / (m_knots[k + 1 + r] - m_knots[k + 1 + r - j]);
				N[r] = saved + (m_knots[k + 1 + r] - u) * temp;
				saved = (u - m_knots[k + 1 + r - j]) * temp;
			}
			N[j] = saved;
		}
		
		// 计算曲线上的点
		CPoint result(0, 0);
		for (int j = 0; j <= m_degree; j++)
		{
			int idx = k - m_degree + j;
			if (idx >= 0 && idx < (int)m_controlPoints.size())
			{
				result.x += (int)(N[j] * m_controlPoints[idx].x);
				result.y += (int)(N[j] * m_controlPoints[idx].y);
			}
		}
		
		return result;
	}

	int FindKnotSpan(double u)
	{
		int n = (int)m_controlPoints.size() - 1;
		if (u >= m_knots[n + 1])
			return n;
		if (u <= m_knots[m_degree])
			return m_degree;
		
		int low = m_degree;
		int high = n + 1;
		int mid = (low + high) / 2;
		
		while (u < m_knots[mid] || u >= m_knots[mid + 1])
		{
			if (u < m_knots[mid])
				high = mid;
			else
				low = mid;
			mid = (low + high) / 2;
		}
		
		return mid;
	}

	void GenerateKnotVector()
	{
		// 生成均匀节点向量
		int n = (int)m_controlPoints.size() - 1;
		int m = n + m_degree + 1;
		m_knots.clear();
		m_knots.resize(m + 1);
		
		// 均匀节点向量（开节点）
		for (int i = 0; i <= m_degree; i++)
			m_knots[i] = 0.0;
		
		for (int i = m_degree + 1; i <= n; i++)
			m_knots[i] = (double)(i - m_degree) / (n - m_degree + 1);
		
		for (int i = n + 1; i <= m; i++)
			m_knots[i] = 1.0;
	}

	void UpdateBoundingRect()
	{
		if (m_controlPoints.size() > 0)
		{
			m_boundingRect.left = m_boundingRect.right = m_controlPoints[0].x;
			m_boundingRect.top = m_boundingRect.bottom = m_controlPoints[0].y;
			
			for (size_t i = 1; i < m_controlPoints.size(); i++)
			{
				if (m_controlPoints[i].x < m_boundingRect.left)
					m_boundingRect.left = m_controlPoints[i].x;
				if (m_controlPoints[i].x > m_boundingRect.right)
					m_boundingRect.right = m_controlPoints[i].x;
				if (m_controlPoints[i].y < m_boundingRect.top)
					m_boundingRect.top = m_controlPoints[i].y;
				if (m_controlPoints[i].y > m_boundingRect.bottom)
					m_boundingRect.bottom = m_controlPoints[i].y;
			}
			
			m_boundingRect.InflateRect(10, 10);
		}
	}

	void DrawSelectionHandles(CDC* pDC)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		CPoint corners[4] = {
			CPoint(m_boundingRect.left, m_boundingRect.top),
			CPoint(m_boundingRect.right, m_boundingRect.top),
			CPoint(m_boundingRect.left, m_boundingRect.bottom),
			CPoint(m_boundingRect.right, m_boundingRect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	std::vector<CPoint> m_controlPoints;
	int m_degree;  // 曲线次数
	std::vector<double> m_knots;  // 节点向量
	int m_lineType;
	int m_lineWidth;
	COLORREF m_curveColor;
	COLORREF m_polygonColor;
	CRect m_boundingRect;
};

// ==================== 具体图形类：曲线拼接 ====================
class CSplineJoinShape : public CShape
{
public:
	CSplineJoinShape(const std::vector<std::vector<CPoint>>& segments, 
					const std::vector<int>& degrees,
					const std::vector<COLORREF>& colors,
					int lineType, int lineWidth, COLORREF polygonColor)
		: m_segments(segments), m_degrees(degrees), m_segmentColors(colors),
		m_lineType(lineType), m_lineWidth(lineWidth), m_polygonColor(polygonColor)
	{
		UpdateBoundingRect();
	}

	virtual void Draw(CDC* pDC) override
	{
		// 【关键修复】先收集所有段的曲线点，然后一次性连续绘制
		std::vector<CPoint> allCurvePoints;
		std::vector<size_t> segmentEndIndices;  // 记录每段的结束索引，用于分段着色
		
		// 绘制每段曲线的控制多边形和控制点
		for (size_t seg = 0; seg < m_segments.size(); seg++)
		{
			if (m_segments[seg].size() < 2)
				continue;
			
			const std::vector<CPoint>& controlPoints = m_segments[seg];
			int degree = m_degrees[seg];
			COLORREF color = m_segmentColors[seg];
			
			// 计算该段的曲线点
			std::vector<CPoint> segmentCurvePoints;
			for (int i = 0; i <= 100; i++)
			{
				double t = i / 100.0;
				CPoint pt = EvaluateBezierSegment(controlPoints, t);
				segmentCurvePoints.push_back(pt);
			}
			
			// 将该段的曲线点添加到总曲线点列表
			// 注意：从第二段开始，跳过第一个点（因为它和上一段的最后一个点重合）
			size_t startIdx = (seg == 0) ? 0 : 1;
			for (size_t i = startIdx; i < segmentCurvePoints.size(); i++)
			{
				allCurvePoints.push_back(segmentCurvePoints[i]);
			}
			segmentEndIndices.push_back(allCurvePoints.size() - 1);
			
			// 绘制控制多边形
			CPen polygonPen(PS_DASH, 1, m_polygonColor);
			CPen* pOldPen = pDC->SelectObject(&polygonPen);
			pDC->SelectStockObject(NULL_BRUSH);
			
			if (controlPoints.size() >= 2)
			{
				CPoint* points = new CPoint[controlPoints.size()];
				for (size_t i = 0; i < controlPoints.size(); i++)
				{
					points[i] = controlPoints[i];
				}
				pDC->MoveTo(points[0]);
				pDC->Polyline(points, (int)controlPoints.size());
				delete[] points;
			}
			
			// 绘制控制点和编号
			CBrush controlBrush(RGB(255, 255, 0));
			CBrush* pOldBrush = pDC->SelectObject(&controlBrush);
			CPen controlPen(PS_SOLID, 1, RGB(0, 0, 0));
			CPen* pOldControlPen = pDC->SelectObject(&controlPen);
			
			CFont font;
			font.CreatePointFont(80, _T("Arial"), pDC);
			CFont* pOldFont = pDC->SelectObject(&font);
			pDC->SetTextColor(RGB(0, 0, 255));
			pDC->SetBkMode(TRANSPARENT);
			
			for (size_t i = 0; i < controlPoints.size(); i++)
			{
				CRect pointRect(controlPoints[i].x - 5, controlPoints[i].y - 5,
							   controlPoints[i].x + 5, controlPoints[i].y + 5);
				pDC->Ellipse(pointRect);
				
				CString label;
				label.Format(_T("P%d"), (int)i);
				pDC->TextOut(controlPoints[i].x + 8, controlPoints[i].y - 8, label);
			}
			
			pDC->SelectObject(pOldFont);
			pDC->SelectObject(pOldControlPen);
			pDC->SelectObject(pOldBrush);
			pDC->SelectObject(pOldPen);
		}
		
		// 【关键修复】连续绘制所有段的曲线，确保平滑拼接
		if (allCurvePoints.size() > 0)
		{
			// 如果选中，使用单一颜色（红色）绘制
			if (m_bSelected)
			{
				CPen curvePen(PS_SOLID, m_lineWidth + 2, RGB(255, 0, 0));
				CPen* pOldPen = pDC->SelectObject(&curvePen);
				
				CPoint* points = new CPoint[allCurvePoints.size()];
				for (size_t i = 0; i < allCurvePoints.size(); i++)
				{
					points[i] = allCurvePoints[i];
				}
				pDC->MoveTo(points[0]);
				pDC->Polyline(points, (int)allCurvePoints.size());
				delete[] points;
				
				pDC->SelectObject(pOldPen);
			}
			else
			{
				// 未选中时，分段绘制不同颜色，但要确保连续性
				size_t startIdx = 0;
				for (size_t seg = 0; seg < segmentEndIndices.size(); seg++)
				{
					size_t endIdx = segmentEndIndices[seg];
					COLORREF color = m_segmentColors[seg];
					
					CPen curvePen(m_lineType, m_lineWidth, color);
					CPen* pOldPen = pDC->SelectObject(&curvePen);
					
					// 绘制该段
					if (seg == 0)
					{
						// 第一段：MoveTo起点
						pDC->MoveTo(allCurvePoints[startIdx]);
					}
					// 后续段：不需要MoveTo，因为画笔已经在上一段的终点
					
					// 绘制该段的所有点
					for (size_t i = startIdx + 1; i <= endIdx; i++)
					{
						pDC->LineTo(allCurvePoints[i]);
					}
					
					pDC->SelectObject(pOldPen);
					startIdx = endIdx;  // 下一段从当前段的终点开始
				}
			}
		}
		
		if (m_bSelected)
		{
			DrawSelectionHandles(pDC);
		}
	}

	virtual BOOL HitTest(CPoint point) override
	{
		if (!m_boundingRect.PtInRect(point))
			return FALSE;
		
		const int HIT_TOLERANCE = 8;
		
		// 检查所有控制点
		for (size_t seg = 0; seg < m_segments.size(); seg++)
		{
			for (size_t i = 0; i < m_segments[seg].size(); i++)
			{
				int dx = point.x - m_segments[seg][i].x;
				int dy = point.y - m_segments[seg][i].y;
				if (dx * dx + dy * dy <= HIT_TOLERANCE * HIT_TOLERANCE)
					return TRUE;
			}
		}
		
		// 检查曲线
		for (size_t seg = 0; seg < m_segments.size(); seg++)
		{
			for (double t = 0.0; t <= 1.0; t += 0.01)
			{
				CPoint curvePoint = EvaluateBezierSegment(m_segments[seg], t);
				int dx = point.x - curvePoint.x;
				int dy = point.y - curvePoint.y;
				if (dx * dx + dy * dy <= HIT_TOLERANCE * HIT_TOLERANCE)
					return TRUE;
			}
		}
		
		return FALSE;
	}

	virtual CRect GetBoundingRect() override
	{
		return m_boundingRect;
	}

	void Offset(CPoint offset)
	{
		for (size_t seg = 0; seg < m_segments.size(); seg++)
		{
			for (size_t i = 0; i < m_segments[seg].size(); i++)
			{
				m_segments[seg][i] += offset;
			}
		}
		UpdateBoundingRect();
	}

	// 平移变换
	void Translate(double deltaX, double deltaY)
	{
		Offset(CPoint((int)deltaX, (int)deltaY));
	}

private:
	void DrawBezierSegment(CDC* pDC, const std::vector<CPoint>& controlPoints, int degree)
	{
		std::vector<CPoint> curvePoints;
		
		for (int i = 0; i <= 100; i++)
		{
			double t = i / 100.0;
			CPoint pt = EvaluateBezierSegment(controlPoints, t);
			curvePoints.push_back(pt);
		}
		
		if (curvePoints.size() > 0)
		{
			CPoint* points = new CPoint[curvePoints.size()];
			for (size_t i = 0; i < curvePoints.size(); i++)
			{
				points[i] = curvePoints[i];
			}
			// 先移动到第一个点，确保曲线不会连接到之前的画笔位置
			pDC->MoveTo(points[0]);
			pDC->Polyline(points, (int)curvePoints.size());
			delete[] points;
		}
	}

	CPoint EvaluateBezierSegment(const std::vector<CPoint>& controlPoints, double t)
	{
		int n = (int)controlPoints.size() - 1;
		std::vector<CPoint> points = controlPoints;
		
		for (int level = n; level > 0; level--)
		{
			for (int i = 0; i < level; i++)
			{
				points[i].x = (int)(points[i].x * (1 - t) + points[i + 1].x * t);
				points[i].y = (int)(points[i].y * (1 - t) + points[i + 1].y * t);
			}
		}
		
		return points[0];
	}

	void UpdateBoundingRect()
	{
		m_boundingRect.SetRectEmpty();
		
		for (size_t seg = 0; seg < m_segments.size(); seg++)
		{
			for (size_t i = 0; i < m_segments[seg].size(); i++)
			{
				if (m_boundingRect.IsRectEmpty())
				{
					m_boundingRect.left = m_boundingRect.right = m_segments[seg][i].x;
					m_boundingRect.top = m_boundingRect.bottom = m_segments[seg][i].y;
				}
				else
				{
					if (m_segments[seg][i].x < m_boundingRect.left)
						m_boundingRect.left = m_segments[seg][i].x;
					if (m_segments[seg][i].x > m_boundingRect.right)
						m_boundingRect.right = m_segments[seg][i].x;
					if (m_segments[seg][i].y < m_boundingRect.top)
						m_boundingRect.top = m_segments[seg][i].y;
					if (m_segments[seg][i].y > m_boundingRect.bottom)
						m_boundingRect.bottom = m_segments[seg][i].y;
				}
			}
		}
		
		m_boundingRect.InflateRect(10, 10);
	}

	void DrawSelectionHandles(CDC* pDC)
	{
		const int HANDLE_SIZE = 6;
		CBrush brush(RGB(255, 255, 255));
		CPen pen(PS_SOLID, 1, RGB(0, 0, 0));
		
		CBrush* pOldBrush = pDC->SelectObject(&brush);
		CPen* pOldPen = pDC->SelectObject(&pen);
		
		CPoint corners[4] = {
			CPoint(m_boundingRect.left, m_boundingRect.top),
			CPoint(m_boundingRect.right, m_boundingRect.top),
			CPoint(m_boundingRect.left, m_boundingRect.bottom),
			CPoint(m_boundingRect.right, m_boundingRect.bottom)
		};
		
		for (int i = 0; i < 4; i++)
		{
			CRect handleRect(corners[i].x - HANDLE_SIZE/2,
						   corners[i].y - HANDLE_SIZE/2,
						   corners[i].x + HANDLE_SIZE/2,
						   corners[i].y + HANDLE_SIZE/2);
			pDC->Rectangle(handleRect);
		}
		
		pDC->SelectObject(pOldBrush);
		pDC->SelectObject(pOldPen);
	}

	std::vector<std::vector<CPoint>> m_segments;  // 各段控制点
	std::vector<int> m_degrees;  // 各段次数
	std::vector<COLORREF> m_segmentColors;  // 各段颜色
	int m_lineType;
	int m_lineWidth;
	COLORREF m_polygonColor;
	CRect m_boundingRect;
};

