#pragma once

extern int Shape_Type;   //��״ 1��ֱ�� 2������ 3����Բ 4����Բ 5������ 6������
extern bool isfill;      //��� true����� false�������
extern int Line_Type;    //���� 0��ʵ�� 1������
extern int Line_Width;   //�߿�
extern COLORREF Line_Color; //������ɫ
extern COLORREF Fill_Color;	//填充颜色
extern CString Text;	//
extern int Line_Algorithm;  //直线算法 0:DDA算法 1:中点Bresenham算法 2:Bresenham算法����