#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <algorithm>
#include <vector>
#include <math.h>
#include "globalfunctions.h"
#include "LayoutManagement.h"
#include "LayoutConstraint_Distance.h"
#include "LayoutConstraint_Angle.h"
#include "LayoutConstraint_Crossing.h"
#include "LayoutConstraint_Boardline.h"
#include "LayoutConstraint_Rectangle.h"
#include "MoveWireHarnessSegment.h"
#include "time.h"
#include <fstream>
#include <ctime>

extern bool EasyXLinePaint(WireHarnessSegmentPointer pSegments[], int nSize);
extern bool ShowHarnessSegmentTree(WireHarnessSegmentPointer pSegments[], int nSize);

CLayoutManagement::CLayoutManagement()
{
	m_pRootSegment = NULL;
	m_SegmentList.clear();
	//约束相关内容；
	m_layoutConstraintList.clear();
	m_layoutConstraintList.push_back(LayoutConstraintPointer(new LayoutConstraint_Distance));
	m_layoutConstraintList.push_back(LayoutConstraintPointer(new LayoutConstraint_Angle));
	m_layoutConstraintList.push_back(LayoutConstraintPointer(new LayoutConstraint_Crossing));
    m_layoutConstraintList.push_back(LayoutConstraintPointer(new LayoutConstraint_Boardline));
	InitConstraintListParameter();
}

CLayoutManagement::~CLayoutManagement()
{

}

/**
 * @brief 实现参数从json文件加载
 * @param graphData 初始化布局的所有参数
 * @return
 */
bool CLayoutManagement::InitConstraintListParameter()
{
	Json::Reader reader;
	Json::Value root;
	std::ifstream is;
	char strFileName[] = "InitParameter.json";
	is.open(strFileName, std::ios::binary);
	if (!is.is_open())
	{
		GenerateParameter();
	}
	if (reader.parse(is, root))
	{
		m_fRectangleGap = root["m_fRectangleGap"].asDouble();
		m_nMaxIterationSGD = root["m_nMaxIterationSGD"].asInt();
		m_fMaxStepSize = root["m_fMaxStepSize"].asDouble();
		m_fMinStepSize = root["m_fMinStepSize"].asDouble();
		m_nMaxBackTime = root["m_nMaxBackTime"].asInt();
		m_nIfMoveUpOrDown = root["m_nIfMoveUpOrDown"].asInt();
		//标注框处理的相关参数
		m_fEdgeVerticalSize  =  root["m_fEdgeVerticalSize"].asDouble();
		m_fPointVerticalSize = root["m_fPointVerticalSize"].asDouble();
		m_fPointParallelSize = root["m_fPointParallelSize"].asDouble();
		m_fRectangleMoveStep = root["m_fRectangleMoveStep"].asDouble();
		for (int i = 0; i < m_layoutConstraintList.size(); i++)
		{
			m_layoutConstraintList[i]->InitConfiguration(root);
		}
	}
	else
	{
		return false;
	}
	is.close();
	return true;
}

/**
 * @brief 实现把布局参数写入json
 * @param graphData 生成json配置文件
 * @return
 */
bool CLayoutManagement::GenerateParameter()
{
	Json::Value root;
	Json::FastWriter writer;
	char strFileName[] = "InitParameter.json";
	//把SDG迭代相关的参数
	m_nMaxIterationSGD = 100;
	m_fMaxStepSize = 1.0;
	m_fMinStepSize = 0.1;
	//distance约束的参数
	double m_fMinAllowedDist = 30.0;
	double m_fDesiredDist = 50.0;
	double m_fDistanceWeightForHardConstraint = 0.6;
	double m_fDistanceWeightForSoftConstraint = 0.1;
	double m_FDistanceWeight = 1.0;
	////Angle约束的参数
	double m_fMaxAllowedAngle = PI / 4.0;
	double m_fDesiredAngle = PI / 6.0;
	double m_fAngleScaling = 3.0 * PI / 180.0;
	double m_fAngleWeightForHardConstraint = 1.0;
	double m_fAngleWeightForSoftConstraint = 1.0 / 3.0;
	double m_FAngleWeight = 1.0;
	//Boardline约束的参数
	double m_fBoardWidth = 1400.0;
	double m_fMaxAllowedHeight = 700;
	double m_fMinAllowedHeight = -700;
	double m_fDesiredDistance = 30;
	double m_fBoardlineWeightForHardConstraint = 1.0;
	double m_fBoardlineWeightForSoftConstraint = 1.0 / 2.0;
	double m_FBoardlineWeight = 1.0;
	double m_fVerticalSize = 50;
	//装载json
	root["m_nMaxIterationSGD"] = m_nMaxIterationSGD;
	root["m_fMaxStepSize"] = m_fMaxStepSize;
	root["m_fMinStepSize"] = m_fMinStepSize;
	root["m_fVerticalSize"] = m_fVerticalSize;
	root["Distance"]["m_fMinAllowedDist"] = m_fMinAllowedDist;
	root["Distance"]["m_fDesiredDist"] = m_fDesiredDist;
	root["Distance"]["m_fWeightForHardConstraint"] = m_fDistanceWeightForHardConstraint;
	root["Distance"]["m_fWeightForSoftConstraint"] = m_fDistanceWeightForSoftConstraint;
	root["Distance"]["m_FDistanceWeight"] = m_FDistanceWeight;
	root["Angle"]["m_fMaxAllowedAngle"] = m_fMaxAllowedAngle;
	root["Angle"]["m_fDesiredAngle"] = m_fDesiredAngle;
	root["Angle"]["m_fAngleScaling"] = m_fAngleScaling;
	root["Angle"]["m_fWeightForHardConstraint"] = m_fAngleWeightForHardConstraint;
	root["Angle"]["m_fWeightForSoftConstraint"] = m_fAngleWeightForSoftConstraint;
	root["Angle"]["m_FAngleWeight"] = m_FAngleWeight;
	root["Boardline"]["m_fBoardWidth"] = m_fBoardWidth;
	root["Boardline"]["m_fMaxAllowedHeight"] = m_fMaxAllowedHeight;
	root["Boardline"]["m_fMinAllowedHeight"] = m_fMinAllowedHeight;
	root["Boardline"]["m_fDesiredDistance"] = m_fDesiredDistance;
	root["Boardline"]["m_fWeightForHardConstraint"] = m_fBoardlineWeightForHardConstraint;
	root["Boardline"]["m_fWeightForSoftConstraint"] = m_fBoardlineWeightForSoftConstraint;
	root["Boardline"]["m_FBoardlineWeight"] = m_FBoardlineWeight;
	string data = writer.write(root);
	std::ofstream os(strFileName);
	os << data;
	os.close();
	return true;
}

void CLayoutManagement::SetSegmentTree(std::shared_ptr<CWireHarnessSegment>  pRootSegment)
{
	if (pRootSegment != NULL)
	{
		m_pRootSegment = pRootSegment;
	}

	//initalize  m_SegmentList;
	m_SegmentList.clear();
	AddTreeToSegmentList(m_pRootSegment);
	return;
}

void CLayoutManagement::AddTreeToSegmentList(std::shared_ptr<CWireHarnessSegment> pRootNode)
{
	if (NULL == pRootNode)
	{
		return;
	}
	m_SegmentList.push_back(pRootNode);
	for (int i = 0; i < pRootNode->GetChildrenCount(); i++)
	{
		std::shared_ptr<CWireHarnessSegment>  pChild;

		pChild = pRootNode->GetChild(i);
		AddTreeToSegmentList(pChild);
	}
	return;
}

std::shared_ptr<CWireHarnessSegment> CLayoutManagement::GetRootSegment()
{
	return m_pRootSegment;
}

std::shared_ptr<CWireHarnessSegment> CLayoutManagement::GetSegment(int nIndex)
{
	if ((nIndex >= 0) && (nIndex < m_SegmentList.size()))
	{
		return m_SegmentList[nIndex];
	}
	else
	{
		return NULL;
	}
}

int CLayoutManagement::GetSegmentCount()
{
	return int(m_SegmentList.size());
}

//================开始进行布局的代码================================================================//

//===================================================================================================
// Function：采用SGD方法进行布局优化；
// Author：罗月童
// Create Date: 2022-12-07
// 
// 《Graph Drawing by Stochastic Gradient Decent》, P3, Eq. 12
//===================================================================================================
bool CLayoutManagement::PerformSGD()
{	
	if (!InitSegmentListConstrainParameter())
	{
		return false;
	}
	srand(1);
	double fStepSize = 0.1;
	double fAlpha = 0.1;
	//保存日志路径和时间,基于当前系统的当前日期/时间
	const clock_t start_time = clock();
	time_t now = time(0);
	char* dt = ctime(&now);
	string logDir = "log/LayoutManagement";
	double marknumber = double(now);
	string logName = logDir.append(to_string(marknumber)) + "-log.txt";
	ofstream os(logName, ios::trunc);
	os << "layout start time:" << dt << endl;
	os << "线束数量:" << m_SegmentList.size() << endl;
	os << "m_fMaxStepSize=" << m_fMaxStepSize << "," << "m_fMinStepSize=" << m_fMinStepSize << "," << "m_nMaxIterationSGD=" << m_nMaxIterationSGD << endl;
	if (!AdjustConstraintListParameter())
	{
		return false;
	}
	MarkAccordingToBreakingConstraint();
	if (!MoveWholeSegmentLayoutUpOrDown())
	{
		return false;
	}
	for (int iter = 0; iter < m_nMaxIterationSGD; iter++)
	{
		fStepSize = CalculateStepSize(iter);
		fAlpha = CalculateAlpha(iter);
        const clock_t begin_time = clock();
		if (!PerformSGD_OneIteration(fStepSize, fAlpha, iter))
		{
			return false;
		}
		double seconds = double(clock() - begin_time) / 1000;//此处1000指的是每秒为1000个时钟周期，所以要想得到以秒为单位的时间，需要除以1000.
		if (!MarkAccordingToBreakingConstraint())
		{
			return false;
		}
		if (!ShowResultAfterOneIteration(iter))
		{
			return false;
		}
		if (!CalculateEnergy(fStepSize))
		{
			return false;
		}
		//if (!SGDBreak(iter))
		//{
		//	os << "布局消耗轮次" << iter + 1 << endl;
		//	break;
		//}
	}
	ShowResultAfterOneIteration(m_nMaxIterationSGD - 1);
	double spendTime = double(clock() - start_time) / 1000;
	os << "布局总耗时" << spendTime << endl;
	os << "布局设置的轮次" << m_nMaxIterationSGD << endl;
	os.close();
	return true;
	}

//===============================================================================
// Function：根据当前轮次各线束段的调整量和步长计算本轮的平均调整量和最大调整量
// Author：罗睿明
// Create Date: 2023-03-25
//===============================================================================
bool CLayoutManagement::CalculateEnergy(double fStepSize)
{
	//平均调整量计算
	double CurIterAverAdjust = 0.0;
	CurIterAverAdjust = AverageAdjustment(m_MoveVectorListThisIteration, fStepSize);
	m_EnergyListEveryIteration.push_back(CurIterAverAdjust);

	//最大调整量计算
	double CurIterMaxAdjust = 0.0;
	CurIterMaxAdjust = MaxAdjustment(m_MoveVectorListThisIteration, fStepSize);
	m_MaxAdjustListEveryIteration.push_back(CurIterMaxAdjust);

	return true;
}

//=====================================================================================
// Function：为线束插入矩形框,一根线束多个点边标识的情况
// Author：陈绩
// Create Date: 2023-06-21
//=====================================================================================
bool CLayoutManagement::InsertRectangleBoxAll()
{
	LayoutConstraint_Rectangle* RectangleConstraint = new LayoutConstraint_Rectangle();
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		if (m_SegmentList[i]->m_nNegativePlateNum != -1)
		{
			continue;
		}
		for (int j = 0; j < m_SegmentList[i]->GetRectangleNum(); j++)
		{
			RectangleBox *CurRectangle = m_SegmentList[i]->GetRectangleBox(j);
			bool flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, m_SegmentList[i], CurRectangle);
			if (!flag)
			{
				continue;
			}
			else
			{
				InsertOneRectangleBox(m_SegmentList[i], CurRectangle);
			}
		}
	}
	return true;
}
//=====================================================================================
// Function：为线束插入一个矩形框
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
bool CLayoutManagement::InsertOneRectangleBox(WireHarnessSegmentPointer &I_Segment, RectangleBox *CurRectangle)
{
	bool insertRes = false;
	if (CurRectangle->m_Attribute==true)
	{
		insertRes = InsertOneEdgeRectangleBox(I_Segment, CurRectangle);
	}
	if (CurRectangle->m_Attribute == false)
	{
		insertRes = InsertOnePointRectangleBox(I_Segment, CurRectangle);
	}
	return insertRes;
}

//=====================================================================================
// Function：为线束插入一个边矩形框
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
bool CLayoutManagement::InsertOneEdgeRectangleBox(WireHarnessSegmentPointer &I_Segment, RectangleBox *CurRectangle)
{
	LayoutConstraint_Rectangle* RectangleConstraint = new LayoutConstraint_Rectangle();
	if (CurRectangle->m_nAdjustType == 0)
	{
		return RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
	}
	else if (CurRectangle->m_nAdjustType == 1)
	{
		double point[2];
		I_Segment->GetStartPoint(point);
		Point2D startP,endP;
		startP.m_x = point[0];
		startP.m_y = point[1];
		I_Segment->GetEndPoint(point);
		endP.m_x = point[0];
		endP.m_y = point[1];
		double MoveStep;
		if ((startP.m_x - endP.m_x) <= 0)
		{
			MoveStep = m_fRectangleMoveStep;
		}
		else
		{
			MoveStep = -m_fRectangleMoveStep;
		}
		bool flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
		//保存初始位置
		Point2D originpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		//用于用于位移
		Point2D oldpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		Point2D newpoint;
		int step = m_fEdgeVerticalSize / m_fRectangleMoveStep;
		for (int i = 0; i < step; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			newpoint.m_y = oldpoint.m_y + MoveStep;
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
		}
		oldpoint = originpoint;
		for (int i = 0; i < step; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			newpoint.m_y = oldpoint.m_y - MoveStep;
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
		}
		CurRectangle->SetCoordinateToWireHarnessSegment(originpoint);
		CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
		return false;
	}
	else
	{
		double start[2];
		I_Segment->GetStartPoint(start);
		Point2D startP;
		startP.m_x = start[0];
		startP.m_y = start[1];
		bool flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
		//保存初始位置
		Point2D originpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		//用于用于位移
		Point2D oldpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		Point2D newpoint;
		int step = m_fEdgeVerticalSize / m_fRectangleMoveStep;
		for (int i = 0; i < step; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			newpoint.m_y = oldpoint.m_y + m_fRectangleMoveStep;
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
			while (flag && ((oldpoint.m_x + CurRectangle->GetRectangleBoxLengthX() / 2) < I_Segment->GetLength()))
			{
				newpoint.m_x = oldpoint.m_x + m_fRectangleMoveStep;
				newpoint.m_y = oldpoint.m_y;
				CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
				CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
				oldpoint = newpoint;
				flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
				if (flag == false)
				{
					return true;
				}
			}
			while (flag && ((oldpoint.m_x - CurRectangle->GetRectangleBoxLengthX() / 2) >= 0))
			{
				newpoint.m_x = oldpoint.m_x - m_fRectangleMoveStep;
				newpoint.m_y = oldpoint.m_y;
				CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
				CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
				oldpoint = newpoint;
				flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
				if (flag == false)
				{
					return true;
				}
			}
		}
		oldpoint = originpoint;
		for (int i = 0; i < step; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			newpoint.m_y = oldpoint.m_y - m_fRectangleMoveStep;
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
			while (flag && ((oldpoint.m_x + CurRectangle->GetRectangleBoxLengthX() / 2) < I_Segment->GetLength()))
			{
				newpoint.m_x = oldpoint.m_x + m_fRectangleMoveStep;
				newpoint.m_y = oldpoint.m_y;
				CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
				CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
				oldpoint = newpoint;
				flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
				if (flag == false)
				{
					return true;
				}
			}
			while (flag && ((oldpoint.m_x - CurRectangle->GetRectangleBoxLengthX() / 2) >= 0))
			{
				newpoint.m_x = oldpoint.m_x - m_fRectangleMoveStep;
				newpoint.m_y = oldpoint.m_y;
				CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
				CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
				oldpoint = newpoint;
				flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
				if (flag == false)
				{
					return true;
				}
			}
		}
		CurRectangle->SetCoordinateToWireHarnessSegment(originpoint);
		CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
		return false;
	}
	return false;
}
//=====================================================================================
// Function：为线束插入一个点矩形框
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
bool CLayoutManagement::InsertOnePointRectangleBox(WireHarnessSegmentPointer &I_Segment, RectangleBox *CurRectangle)
{
	LayoutConstraint_Rectangle* RectangleConstraint = new LayoutConstraint_Rectangle();
	if (CurRectangle->m_nAdjustType == 0)
	{
		return RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
	}
	else if (CurRectangle->m_nAdjustType == 1)
	{
		double point[2];
		Point2D startP, endP;
		I_Segment->GetStartPoint(point);
		startP.m_x = point[0];
		startP.m_y = point[1];
		I_Segment->GetEndPoint(point);
		endP.m_x = point[0];
		endP.m_y = point[1];
		double MoveStep;
		if ((startP.m_x - endP.m_x )>= 0)
		{
			MoveStep = m_fRectangleMoveStep;
		}
		else
		{
			MoveStep = -m_fRectangleMoveStep;
		}
		bool flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
		//保存初始位置
		Point2D originpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		//用于用于位移
		Point2D oldpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		Point2D newpoint;
		int step = m_fPointVerticalSize / m_fRectangleMoveStep;
		for (int i = 0; i < step; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			newpoint.m_y = oldpoint.m_y + MoveStep;
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
		}
		oldpoint = originpoint;
		for (int i = 0; i < step; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			newpoint.m_y = oldpoint.m_y - MoveStep;
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
		}
		CurRectangle->SetCoordinateToWireHarnessSegment(originpoint);
		CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
		return false;
	}
	else
	{
		double start[2];
		I_Segment->GetStartPoint(start);
		Point2D startP;
		startP.m_x = start[0];
		startP.m_y = start[1];
		bool flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
		//保存初始位置
		Point2D originpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		//用于用于位移
		Point2D oldpoint = CurRectangle->GetCoordinateToWireHarnessSegment();
		Point2D newpoint;
		int stepY = m_fPointVerticalSize / m_fRectangleMoveStep;
		int stepX = m_fPointParallelSize / m_fRectangleMoveStep;
		for (int i = 0; i < stepY; i++)
		{
			newpoint.m_x = oldpoint.m_x ;
			if (i == 0)
			{
				newpoint.m_y = oldpoint.m_y;
			}
			else
			{
				newpoint.m_y = oldpoint.m_y + m_fRectangleMoveStep;
			}
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
			for (int j = 0; j < stepX; j++)
			{
				newpoint.m_x = oldpoint.m_x + m_fRectangleMoveStep;
				newpoint.m_y = oldpoint.m_y;
				CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
				CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
				oldpoint = newpoint;
				flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
				if (flag == false)
				{
					return true;
				}
			}
		}
		oldpoint = originpoint;
		for (int i = 0; i < stepY; i++)
		{
			newpoint.m_x = oldpoint.m_x;
			if (i == 0)
			{
				newpoint.m_y = oldpoint.m_y;
			}
			else
			{
				newpoint.m_y = oldpoint.m_y + m_fRectangleMoveStep;
			}
			CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
			CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
			oldpoint = newpoint;
			flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
			if (flag == false)
			{
				return true;
			}
			for (int j = 0; j < stepX; j++)
			{
				newpoint.m_x = oldpoint.m_x + m_fRectangleMoveStep;
				newpoint.m_y = oldpoint.m_y;
				CurRectangle->SetCoordinateToWireHarnessSegment(newpoint);
				CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
				oldpoint = newpoint;
				flag = RectangleConstraint->JudgeRectangleAllCross(m_SegmentList, I_Segment, CurRectangle);
				if (flag == false)
				{
					return true;
				}
			}
		}
		CurRectangle->SetCoordinateToWireHarnessSegment(originpoint);
		CurRectangle->UpDateExtraData(startP, I_Segment->GetAngleToXAxis());
		return false;
	}

}
//=====================================================================================
// Function：在布局之前为有标注框并且上方有线束遮挡的情况下，为两根线束单独设置更大的距离参数
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
bool CLayoutManagement::AdjustConstraintListParameter()
{
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		for (int j = 0; j < m_SegmentList[i]->GetRectangleNum(); j++)
		{
			RectangleBox* rectangle = m_SegmentList[i]->GetRectangleBox(j);
			if (rectangle->m_nDirection == 1 && m_SegmentList[i]->m_nNegativePlateNum != -1)
			{
				Point2D oldpoint = rectangle->GetCoordinateToWireHarnessSegment();
				oldpoint.m_y = oldpoint.m_y + m_fRectangleGap;
				rectangle->SetCoordinateToWireHarnessSegment(oldpoint);
				double start[2];
				m_SegmentList[i]->GetStartPoint(start);
				Point2D startP;
				startP.m_x = start[0];
				startP.m_y = start[1];
				rectangle->UpDateExtraData(startP, m_SegmentList[i]->GetAngleToXAxis());
			}
		}
		if (m_SegmentList[i]->m_nNegativePlateNum >= 0)
		{
			for (int j = 0; j < m_SegmentList.size(); j++)
			{
				SpecialListConfiguration* specialConfig = new SpecialListConfiguration();
				specialConfig->m_fMinAllowedDist = 50;
				specialConfig->m_fDesiredDist = 70;
				if (m_SegmentList[j] != m_SegmentList[i])
				{
					(m_SegmentList[j]->m_SpecialListSegmentList).insert(make_pair(i, specialConfig));
				}
			}
		}

		//找到当前线束插入矩形框过程中会造成影响的上方线束
		WireHarnessSegmentPointer J_Segment = GetToubleBrotherSegment(m_SegmentList[i]);
		RectangleBox* rectangle = IfThisSegmentHaveEdgeIdentifyings(m_SegmentList[i]);
		//无需插入调整的情况
		if (J_Segment == nullptr)
		{
			continue;
		}
		if (rectangle == nullptr)
		{
			continue;
		}
		if ((tan(PI / 6) * rectangle->GetRectangleBoxLengthX() + rectangle->GetRectangleBoxLengthY() + 5) > 30)
		{
			SpecialAdjustConstraintForTwoSegment(m_SegmentList[i], J_Segment);
		}
	}
	return true;
}

//=====================================================================================
// Function：为两根线束单独设置约束计算参数
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
bool CLayoutManagement::SpecialAdjustConstraintForTwoSegment(WireHarnessSegmentPointer &I_Segment, WireHarnessSegmentPointer &J_Segment)
{
	SpecialListConfiguration* specialConfig = new SpecialListConfiguration();
	specialConfig->m_fMinAllowedDist = 40;
	specialConfig->m_fDesiredDist = 50;
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		if (m_SegmentList[i] == J_Segment)
		{
			(I_Segment->m_SpecialListSegmentList).insert(make_pair(i, specialConfig));
		}
	}
	return true;
}
//=====================================================================================
// Function：找到子线束中可能阻挡当前线束标注框的线束
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
WireHarnessSegmentPointer CLayoutManagement::GetToubleChildSegment(const WireHarnessSegmentPointer& I_Segment)
{
	int minIndex = -1;
	double minAngle = PI;
	for (int i = 0; i < I_Segment->GetChildrenCount(); i++)
	{
		WireHarnessSegmentPointer childSegment = I_Segment->GetChild(i);
		if (childSegment->GetAngle() < PI && childSegment->GetAngle() > PI / 2)
		{
			double Anglediffer = PI - childSegment->GetAngle();
			if (Anglediffer < minAngle)
			{
				minAngle = Anglediffer;
				minIndex = i;
			}
		}
	}
	if (minIndex == -1)
	{
		return nullptr;
	}
	return I_Segment->GetChild(minIndex);
}
//=====================================================================================
// Function：找到兄弟线束中可能阻挡当前线束标注框的线束
// Author：陈绩
// Create Date: 2023-06-27
//=====================================================================================
WireHarnessSegmentPointer CLayoutManagement::GetToubleBrotherSegment(WireHarnessSegmentPointer I_Segment)
{
	WireHarnessSegmentPointer parentSegment = I_Segment->GetParent();
	map<int, double> anglemap;
	double minAngle = PI;
	int minIndex = -1;
	I_Segment->SetQuadrant();
	if (parentSegment && parentSegment->GetChildrenCount() > 1)
	{
		for (int i = 0; i < parentSegment->GetChildrenCount(); i++)
		{
			WireHarnessSegmentPointer brotherSegment = parentSegment->GetChild(i);
			brotherSegment->SetQuadrant();
			if (I_Segment->GetQuadrant() == 1 && I_Segment != brotherSegment)
			{
				double angleDiffer = brotherSegment->GetAngleToXAxis() - I_Segment->GetAngleToXAxis();
				anglemap.insert(make_pair(i, angleDiffer));
			}
			else if (I_Segment->GetQuadrant() == 2 && I_Segment != brotherSegment)
			{
				double angleDiffer = brotherSegment->GetAngleToXAxis() - I_Segment->GetAngleToXAxis();
				anglemap.insert(make_pair(i, -angleDiffer));
			}
			else if (I_Segment->GetQuadrant() == 3 && I_Segment != brotherSegment)
			{
				if (brotherSegment->GetQuadrant() == 3)
				{
					double angleDiffer = brotherSegment->GetAngleToXAxis() - I_Segment->GetAngleToXAxis();
					anglemap.insert(make_pair(i, -angleDiffer));
				}
				if (brotherSegment->GetQuadrant() == 2)
				{
					double angleDiffer = (PI - brotherSegment->GetAngleToXAxis()) + (PI + I_Segment->GetAngleToXAxis());
					anglemap.insert(make_pair(i, angleDiffer));
				}
			}
			else if (I_Segment->GetQuadrant() == 4 && I_Segment != brotherSegment)
			{
				double angleDiffer = brotherSegment->GetAngleToXAxis() - I_Segment->GetAngleToXAxis();
				anglemap.insert(make_pair(i, angleDiffer));
			}
		}
		for (auto it : anglemap)
		{
			if (it.second < minAngle && it.second>0)
			{
				minAngle = it.second;
				minIndex = it.first;
			}
		}
		if (minIndex == -1 || minAngle > PI / 2)
		{
			return nullptr;
		}
		return parentSegment->GetChild(minIndex);
	}
	return nullptr;
}

//========================================
// Function：判断当前线束段有无边矩形框
// Author：罗睿明
// Create Date: 2023-04-19
//========================================
RectangleBox* CLayoutManagement::IfThisSegmentHaveEdgeIdentifyings(WireHarnessSegmentPointer pSegment)
{
	for (int i = 0; i < pSegment->GetRectangleNum(); i++)
	{
		if (pSegment->GetRectangleBox(i)->m_Attribute == true)
		{
			return pSegment->GetRectangleBox(i);
		}
	}
	return nullptr;
}

//============================================
// Function：算法满足一定条件，就跳出
// Author：罗睿明
// Create Date: 2023-01-30
//============================================
bool CLayoutManagement::SGDBreak(int iter)
{
	//判断标准一：线束段全部满足约束要求
	int num = 0;
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		WireHarnessSegmentPointer p = m_SegmentList[i];
		if (p->m_status_angle == true && p->m_status_cross == true && p->m_status_distance == true)
		{
			num++;
		}
	}
	if (num == m_SegmentList.size())
	{
		return false;
	}

	//判断标准二：最大调整量和平均调整量满足一定要求便可跳出
	double yita = 1.03;   //η
	double max_move = 21.0;
	if (iter > 5)
	{
		//（1）平均调整量达到稳定（布局达到稳定）
		if (m_EnergyListEveryIteration[iter - 5] / m_EnergyListEveryIteration[iter] < yita)
		{
			//（2）最大调整量小于某个值
			if (m_MaxAdjustListEveryIteration[iter] < max_move)
			{
				return false;
			}
		}
	}

	//判断标准三：约束满足比 + 轮次百分比 >100%时提前退出
	double x = double(num) / double(m_SegmentList.size());
	double y = double(iter) / double(m_nMaxIterationSGD) / 5.0;
	if (x + y >= 1.0 && iter > m_nMaxIterationSGD / 2)
	{
		return false;
	}
	return true;
}

//==================================================
// Function：单论调试后标记各约束状态是否满足
// Author：罗睿明
// Create Date: 2023-02-09
//==================================================
bool CLayoutManagement::MarkAccordingToBreakingConstraint()
{
	if (!InitMark())
	{
		return false;
	}
	if (!MarkAccordingToCross())
	{
		return false;
	}
	if (!MarkAccordingToAngle())
	{
		return false;
	}
	if (!MarkAccordingToDistance())
	{
		return false;
	}

	//int distance_error = 0;
	//int angle_error = 0;
	//int cross_error = 0;
	//int boardline_error = 0;
	//for (int i = 0; i < m_SegmentList.size(); i++)
	//{
	//	WireHarnessSegmentPointer p = m_SegmentList[i];
	//	if (p->m_status_distance == false)
	//	{
	//		distance_error++;
	//	}
	//	if (p->m_status_angle == false)
	//	{
	//		angle_error++;
	//	}
	//	if (p->m_status_cross == false)
	//	{
	//		cross_error++;
	//	}
	//	double end[2];
	//	p->GetEndPoint(end);
	//	if (end[1] > 700 || end[1] < -700)
	//	{
	//		boardline_error++;
	//	}
	//}
	//cout << distance_error << "," << angle_error << "," << cross_error << "," << boardline_error << endl;

	return true;
}

//==================================================
// Function：初始化线束列表中所有线束的约束参数
// Author：陈绩
// Create Date: 2023-4-19
//==================================================
bool CLayoutManagement::InitSegmentListConstrainParameter()
{
	Json::Reader reader;
	Json::Value root;
	std::ifstream is;
	char strFileName[] = "InitParameter.json";
	is.open(strFileName, std::ios::binary);
	if (!is.is_open())
	{
		GenerateParameter();
	}
	if (reader.parse(is, root))
	{	
		double MaxAllowedAngle = root["Angle"]["m_fMaxAllowedAngle"].asDouble();        
		double DesiredAngle = root["Angle"]["m_fDesiredAngle"].asDouble();             
		double MinAllowedDist = root["Distance"]["m_fMinAllowedDist"].asDouble();
		double DesiredDist = root["Distance"]["m_fDesiredDist"].asDouble();;
		double AngleWeight = root["Angle"]["m_FAngleWeight"].asDouble();             
		double DistanceWeight = root["Distance"]["m_FDistanceWeight"].asDouble();          
		double BoardlineWeight = root["Boardline"]["m_FBoardlineWeight"].asDouble();
		double CrossWeight = 1.1;
		for (int i = 0; i <m_SegmentList.size(); i++)
		{
			m_SegmentList[i]->SetMaxAllowedAngle(MaxAllowedAngle);
			m_SegmentList[i]->SetDesiredAngle(DesiredAngle);
			m_SegmentList[i]->SetMinAllowedDist(MinAllowedDist);
			m_SegmentList[i]->SetDesireDist(DesiredDist);
			m_SegmentList[i]->SetAngleWeight(AngleWeight);
			m_SegmentList[i]->SetDistanceWeight(DistanceWeight);
			m_SegmentList[i]->SetBoardlineWeight(BoardlineWeight);
			m_SegmentList[i]->SetCrossWeight(CrossWeight);
		}
	}
	else
	{
		return false;
	}
	is.close();
	if (!HandleSecondaryHarnessSegment())//处理次级主干
	{
		return false;
	}
	return true;
}

//==================================================
// Function：单轮迭代后显示界面和调整结果
// Author：罗睿明
// Create Date: 2022-12-27
//==================================================
bool CLayoutManagement::ShowResultAfterOneIteration(int iter)
{
	cout << "please input a random character:";
	char show; cin >> show;
	cout << "The " << iter + 1 << " round result is shown below:" << endl;

	WireHarnessSegmentPointer* pRoot = &m_SegmentList[0];
	//if (!ShowHarnessSegmentTree(pRoot, m_SegmentList.size()))
	//{
	//	return false;
	//}
	if (!EasyXLinePaint(pRoot, m_SegmentList.size()))
	{
		return false;
	}
	return true;
}

//===================================================
// Function：更新步长；
// Author：罗月童
// Create Date: 2022-12-07
// 
// 《Graph Drawing by Stochastic Gradient Decent》, P3, Eq. 12
//==================================================
double CLayoutManagement::CalculateStepSize(int iter)
{
	double a = m_fMaxStepSize;
	double b = log(m_fMaxStepSize / m_fMinStepSize) / double(m_nMaxIterationSGD - 1);
	double fStepSize = a * pow(2.71828, -b * iter); //e = 2.71828;
	return fStepSize;
}

//===============================================================
//Function：计算向上传递参数
//Author：高景一
//Create Date：2023-02-17
//===============================================================
double CLayoutManagement::CalculateAlpha(int iter)
{
	//todo
	double fAlpha;
	double a = 0.1;
	double b = log(m_fMaxStepSize / m_fMinStepSize) / double(m_nMaxIterationSGD - 1);
	fAlpha = a - a * pow(2.71828, -b * iter); //e = 2.71828;
	return fAlpha * 0.0;
}

//===============================================================
//Function：1.5生成二维随机序列（i，j）    i！=j 用于线束的两两调整
//Author：高景一
//Create Date：2023-02-17
//===============================================================
bool CLayoutManagement::RandomList(int nCount, std::vector<pair<int,int>> &moveLineList)
{
	//初始化列表；
	moveLineList.clear();
	for (int i = 0; i < nCount; i++)
	{
		for (int j = 0; j < nCount; j++)
		{
			pair<int,int> points = make_pair(i,j);
			moveLineList.push_back(points);
		}
	}
	//随机调换顺序；
	for (int i = 0; i < (nCount * nCount) / 2; i++)
	{
		int x = rand() % (nCount * nCount);
		int y = rand() % (nCount * nCount);
		if (x != y)
		{
			pair<int, int> points;
			points.first = moveLineList[x].first;
			points.second = moveLineList[x].second;
			moveLineList[x].first = moveLineList[y].first;
			moveLineList[x].second = moveLineList[y].second;
			moveLineList[y].first =  points.first;
			moveLineList[y].second = points .second;
		}
	}
	return true;
}

//===================================================
// Function：执行一轮迭代；
// Author：罗月童
// Create Date: 2022-12-07
//==================================================
bool CLayoutManagement::PerformSGD_OneIteration(double fCurStepSize, double alpha,int iter)
{
	SetWeight4SpacialSegment(iter);//初始化次级主干参数
	int nCount = this->GetSegmentCount();
	std::vector<pair<int, int>> moveLineList;//调整线束表
	//第一步，生成随机顺序序列；
	if (!RandomList(nCount, moveLineList))
	{
		return false;
	}
	m_MoveVectorListThisIteration.clear();//全局数组，每次使用需要清空
	for (int i = 0; i < nCount * nCount; i++)
	{
		int nIndex = moveLineList[i].first;
		int nJndex = moveLineList[i].second;
		Vector2D movementVector2D;
		//第二步：计算各个约束下的移动矢量的加权和
		if (!CalculateMovementVector(nIndex, nJndex, movementVector2D))
		{
			continue;
		}
		movementVector2D = fCurStepSize * movementVector2D;
		//①修正：避免线束朝向发生改变
		if (!TwiceCalibrateMoveVector2D(nIndex, movementVector2D))
		{
			continue;
		}
		m_MoveVectorListThisIteration.push_back(movementVector2D);
		//②优化：移动几乎为 0 时，忽略不计算，降低时间开销
		if (movementVector2D.length() < 1.0e-3)
		{
			continue;
		}
		//第三步：根据移动矢量大小和方向①按照最小变动思想调整单个线束及其后续相关联线束，②向上传递调整祖先结点，得到调整后的结果
		if (!MoveWireHarnessSegement(nIndex, movementVector2D, alpha))
		{
			return false;
		}
	}
	return true;
}

//===================================================
// Function：按照一次配对结果计算其调整矢量
// Author：罗月童
// Create Date: 2022-12-07
//==================================================
bool CLayoutManagement::CalculateMovementVector(int nIndex, int nJndex, Vector2D& MovementVector2D)
{
	if (nIndex != nJndex)
	{
		if (!BoundingBoxJudge(nIndex, nJndex))
		{
			return false;
		}
		for (int i = 0; i < m_layoutConstraintList.size(); i++)
		{
			LayoutConstraintPointer pConstraint = m_layoutConstraintList[i];
			pConstraint->SetConfiguration(m_SegmentList[nIndex]);
			if (!pConstraint->CalculateMoveVector2D(nIndex, nJndex, m_SegmentList))
			{
				return false;
			}
			MovementVector2D = MovementVector2D + (pConstraint->GetWeight()) * (pConstraint->GetMoveVector2D());
		}
	}
	return true;
}

//========================================================================================================
// Function：对每次计算出的结果进行再约束，维持同级线束段的相对位置关系，从而保证线束段的初始朝向不发生改变
// Author：罗睿明
// Create Date: 2023-05-24
//========================================================================================================
bool CLayoutManagement::TwiceCalibrateMoveVector2D(int nIndex, Vector2D &movementVector2D)
{
	WireHarnessSegmentPointer curSegment = m_SegmentList[nIndex];
	if (curSegment == NULL) 
	{
		return true;
	}
	WireHarnessSegmentPointer parentSegment = curSegment->GetParent();
	if (parentSegment == NULL)
	{
		return true;
	}
	if (curSegment->GetAngle() < PI / 2 && curSegment->GetAngle() >= -PI / 2) // 1、4象限
	{
		TwiceCalibrateMoveVectorIn1And4Quadrant(curSegment, parentSegment, movementVector2D);
	}
	else
	{
		TwiceCalibrateMoveVectorIn2And3Quadrant(curSegment, parentSegment, movementVector2D);
	}
	return true;
}

bool CLayoutManagement::TwiceCalibrateMoveVectorIn2And3Quadrant(WireHarnessSegmentPointer curSegment, WireHarnessSegmentPointer parentSegment, Vector2D& movementVector2D)
{
	//第一步，找出其上最近的线束段角度值，没有默认3 * PI/4
	WireHarnessSegmentPointer upSegment = curSegment;
	double minUpAngle = 3 * PI / 4;
	for (int n = 0; n < parentSegment->GetChildrenCount(); n++)
	{
		if (parentSegment->GetChild(n)->GetAngle() > minUpAngle &&
			parentSegment->GetChild(n)->GetAngle() < curSegment->GetAngle() - 1.0e-5)
		{
			upSegment = parentSegment->GetChild(n);
			minUpAngle = parentSegment->GetChild(n)->GetAngle();
		}
	}

	//第二步，找到其下最近的线束段角度值，没有默认-3 * PI/4
	WireHarnessSegmentPointer downSegment = curSegment;
	double minDownAngle = -3 * PI / 4;
	for (int n = 0; n < parentSegment->GetChildrenCount(); n++)
	{
		if (parentSegment->GetChild(n)->GetAngle() < minDownAngle &&
			parentSegment->GetChild(n)->GetAngle() > curSegment->GetAngle() + 1.0e-5)
		{
			downSegment = parentSegment->GetChild(n);
			minDownAngle = parentSegment->GetChild(n)->GetAngle();
		}
	}

	//第三步，计算出move后预期位置的角度
	double OldEndPt[2], NewExpertEndPt[2], StartPt[2];
	curSegment->GetEndPoint(OldEndPt);
	curSegment->GetStartPoint(StartPt);
	NewExpertEndPt[0] = OldEndPt[0] + movementVector2D.X();
	NewExpertEndPt[1] = OldEndPt[1] + movementVector2D.Y();

	double fNewAngleToAxis = atan2(NewExpertEndPt[1] - StartPt[1], NewExpertEndPt[0] - StartPt[0]);
	double fNewAngle = fNewAngleToAxis - parentSegment->GetAngleToXAxis();
	//修正角度
	if (fNewAngle > PI)
	{
		fNewAngle = fNewAngle - 2 * PI;
	}
	if (fNewAngle < -PI)
	{
		fNewAngle = fNewAngle + 2 * PI;
	}

	double k = 0.95;

	//第四步，判断当前move后是否在范围(-PI, MinDownAngle]或者[MinUpAngle, PI)内，如果不是，将movementVector2D约束在此范围内
	if (fNewAngle <= minDownAngle - (1 - k) * PI / 4 || fNewAngle >= minUpAngle + (1 - k) * PI / 4) // 符合要求
	{
		return true;
	}
	else if (fNewAngle > minDownAngle - (1 - k) * PI / 4  && fNewAngle < -PI / 2)	// 第三象限不符合要求的部分
	{
		fNewAngle = minDownAngle - (1 - k) * PI / 4;
	}
	else																			// 第二象限不符合要求的部分
	{
		fNewAngle = minUpAngle + (1 - k) * PI / 4;
	}

	//fDeltaAngle和fRealNewAngleToXAxis的计算结果可能超过(-PI, PI)的范围，但后续只有cos和sin计算，故无影响
	double fDeltaAngle = fNewAngle - curSegment->GetAngle();
	double fCurAngleToXAxis = curSegment->GetAngleToXAxis();
	double fRealNewAngleToXAxis = fCurAngleToXAxis + fDeltaAngle; 
	double fLength = curSegment->GetLength();

	double deltaX, deltaY;
	deltaX = fLength * (cos(fRealNewAngleToXAxis) - cos(fCurAngleToXAxis));
	deltaY = fLength * (sin(fRealNewAngleToXAxis) - sin(fCurAngleToXAxis));
	movementVector2D.SetXY(deltaX, deltaY);
	return true;
}

bool CLayoutManagement::TwiceCalibrateMoveVectorIn1And4Quadrant(WireHarnessSegmentPointer curSegment, WireHarnessSegmentPointer parentSegment, Vector2D& movementVector2D)
{ 
	//第一步，找出其上最近的线束段角度值，没有默认PI/4
	WireHarnessSegmentPointer upSegment = curSegment;
	double minUpAngle = PI / 4;
	for (int n = 0; n < parentSegment->GetChildrenCount(); n++)
	{
		if (parentSegment->GetChild(n)->GetAngle() < minUpAngle &&
			parentSegment->GetChild(n)->GetAngle() > curSegment->GetAngle() + 1.0e-5)
		{
			upSegment = parentSegment->GetChild(n);
			minUpAngle = parentSegment->GetChild(n)->GetAngle();
		}
	}

	//第二步，找到其下最近的线束段角度值，没有默认-PI/4
	WireHarnessSegmentPointer downSegment = curSegment;
	double minDownAngle = -PI / 4;
	for (int n = 0; n < parentSegment->GetChildrenCount(); n++)
	{
		if (parentSegment->GetChild(n)->GetAngle() > minDownAngle &&
			parentSegment->GetChild(n)->GetAngle() < curSegment->GetAngle() - 1.0e-5)
		{
			downSegment = parentSegment->GetChild(n);
			minDownAngle = parentSegment->GetChild(n)->GetAngle();
		}
	}

	//第三步，计算出move后预期位置的角度
	double OldEndPt[2], NewExpertEndPt[2], StartPt[2];
	curSegment->GetEndPoint(OldEndPt);
	curSegment->GetStartPoint(StartPt);
	NewExpertEndPt[0] = OldEndPt[0] + movementVector2D.X();
	NewExpertEndPt[1] = OldEndPt[1] + movementVector2D.Y();

	double fNewAngleToAxis = atan2(NewExpertEndPt[1] - StartPt[1], NewExpertEndPt[0] - StartPt[0]);
	double fNewAngle = fNewAngleToAxis - parentSegment->GetAngleToXAxis();
	//修正角度
	if (fNewAngle > PI)
	{
		fNewAngle = fNewAngle - 2 * PI;
	}
	if (fNewAngle < -PI)
	{
		fNewAngle = fNewAngle + 2 * PI;
	}

	//第四步，判断当前move后是否在范围(MinDownAngle, MinUpAngle)内，如果不是，将movementVector2D约束在此范围内
	double k = 0.95;
	if (k * minDownAngle < fNewAngle && fNewAngle < k * minUpAngle)
	{
		return true;
	}
	else if (k * minDownAngle >= fNewAngle)
	{
		fNewAngle = k * minDownAngle;
	}
	else
	{
		fNewAngle = k * minUpAngle;
	}

	double fDeltaAngle = fNewAngle - curSegment->GetAngle();
	double fCurAngleToXAxis = curSegment->GetAngleToXAxis();
	double fRealNewAngleToXAxis = fCurAngleToXAxis + fDeltaAngle;
	double fLength = curSegment->GetLength();

	double deltaX, deltaY;
	deltaX = fLength * (cos(fRealNewAngleToXAxis) - cos(fCurAngleToXAxis));
	deltaY = fLength * (sin(fRealNewAngleToXAxis) - sin(fCurAngleToXAxis));
	movementVector2D.SetXY(deltaX, deltaY);
	return true;
}

//================================================================
// Function：包围盒判断是否配对有效，无效则跳过后续步骤，降低时间开销
// Author：罗睿明
// Create Date: 2023-05-15
//================================================================
bool CLayoutManagement::BoundingBoxJudge(int nIndex, int nJndex)
{
	double IStartPt[2], IEndPt[2];
	double JStartPt[2], JEndPt[2];
	m_SegmentList[nIndex]->GetStartPoint(IStartPt);
	m_SegmentList[nIndex]->GetEndPoint(IEndPt);
	m_SegmentList[nJndex]->GetStartPoint(JStartPt);
	m_SegmentList[nJndex]->GetEndPoint(JEndPt);

	double IMiddlePt[2], JMiddlePt[2];
	IMiddlePt[0] = (IStartPt[0] + IEndPt[0]) / 2;
	IMiddlePt[1] = (IStartPt[1] + IEndPt[1]) / 2;
	JMiddlePt[0] = (JStartPt[0] + JEndPt[0]) / 2;
	JMiddlePt[1] = (JStartPt[1] + JEndPt[1]) / 2;
	double fRealDistance = sqrt(pow(IMiddlePt[0] - JMiddlePt[0], 2) + pow(IMiddlePt[1] - JMiddlePt[1], 2));               //实际中点间距离
	double fConstraintDistance = m_SegmentList[nIndex]->GetLength() / 2 + m_SegmentList[nJndex]->GetLength() / 2 + 50.0;  //约束要求距离
	if (fRealDistance > fConstraintDistance)
	{
		return false;
	}
	return true;
}

bool CLayoutManagement::MoveWireHarnessSegement(int nIndex, Vector2D MovementVector2D, double alpha)
{	
	WireHarnessSegmentPointer pSegment = m_SegmentList[nIndex];
	bool bRet;
	bRet = MoveWireHarnessSegement::Move(pSegment, m_SegmentList, MovementVector2D, alpha);
	return bRet;
}

//=============================================
// Function：次级主干识别
// Author：罗睿明
// Create Date: 2023-04-24
//=============================================
bool CLayoutManagement::HandleSecondaryHarnessSegment()
{
	//①从主干出发给所有的线束段设置深度
	int depth = 0;
	SetAllDepth(m_pRootSegment, depth);
	//②找出每条路上的次级主干入口线束段
	vector<WireHarnessSegmentPointer> pBranchBeginList;
	for (int nCount = 0; nCount < m_SegmentList.size(); nCount++)
	{
		if (m_SegmentList[nCount]->GetDepth() == 1)
		{
			pBranchBeginList.push_back(m_SegmentList[nCount]);
		}
	}
	//③按照入口线束段向下遍历，找出每个分支下最深的线束段
	vector<WireHarnessSegmentPointer> pDepthestSegmentList;
	for (int i = 0; i < pBranchBeginList.size(); i++)
	{
		WireHarnessSegmentPointer pDepthestSegment = m_pRootSegment;
		FindDepthestSegmentThisBranch(pBranchBeginList[i], pDepthestSegment);
		pDepthestSegmentList.push_back(pDepthestSegment);
	}
	//④从各分支最深的线束段开始向根节点遍历，途径线束段均为次级主干
	for (int i = 0; i < pDepthestSegmentList.size(); i++)
	{
		WireHarnessSegmentPointer pCurSegment = pDepthestSegmentList[i]->GetParent();
		while (pCurSegment != NULL && pCurSegment->m_bfrozen == false)
		{
			//⑤给各次级主干设置标志位
			pCurSegment->m_bIfSecondMainHarness = true;
			pCurSegment = pCurSegment->GetParent();
		}
	}
	return true;
}

//================================
// Function：设置所有的线束段深度
// Author：罗睿明
// Create Date: 2023-04-24
//================================
bool CLayoutManagement::SetAllDepth(WireHarnessSegmentPointer pRoot, int Depth)
{
	if (NULL == pRoot)
	{
		return false;
	}

	pRoot->SetDepth(Depth);
	if (pRoot->m_bfrozen == false)//递归经过主干线束就不会加1
	{
		Depth++;
	}

	for (int i = 0; i < pRoot->GetChildrenCount(); i++)
	{
		WireHarnessSegmentPointer pChild;
		pChild = pRoot->GetChild(i);
		SetAllDepth(pChild, Depth);
	}
	return true;
}

//============================================
// Function：从当前次级分支中寻找出最深的线束段
// Author：罗睿明
// Create Date: 2023-04-25
//============================================
bool CLayoutManagement::FindDepthestSegmentThisBranch(WireHarnessSegmentPointer pSecondRoot, WireHarnessSegmentPointer& pDepthestSegment)
{
	if (pSecondRoot == NULL)
	{
		return false;
	}

	if (pDepthestSegment->GetDepth() < pSecondRoot->GetDepth())
	{
		pDepthestSegment = pSecondRoot;
	}

	for (int i = 0; i < pSecondRoot->GetChildrenCount(); i++)
	{
		WireHarnessSegmentPointer pChild;
		pChild = pSecondRoot->GetChild(i);
		FindDepthestSegmentThisBranch(pChild, pDepthestSegment);
	}
}

//===================================================================
// Function：给特殊线束设置单独的调整权重和参数：次级主干/负线板根线束段/短线束段
// Author：罗睿明
// Create Date: 2023-04-25
//===================================================================
bool CLayoutManagement::SetWeight4SpacialSegment(int iter)
{
	double nBeginiter = 10.0;	//开始变化轮次
	double nEnditer = 100.0;	//结束变化轮次			用double类型：后续有除法操作，避免舍去小数部分导致精度损失
	double fCrossWeight = 1.1;
	double fDistanceWeight = 0.9;
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		//（1）次级主干参数重设置
		if (m_SegmentList[i]->m_bIfSecondMainHarness == true)
		{
			if (iter < nBeginiter)
			{
				m_SegmentList[i]->SetCrossWeight(0);
				m_SegmentList[i]->SetDistanceWeight(0);
			}
			else if (iter < nEnditer)
			{

				m_SegmentList[i]->SetCrossWeight((iter - nBeginiter) / (nEnditer - nBeginiter) * fCrossWeight);
				m_SegmentList[i]->SetDistanceWeight((iter - nBeginiter) / (nEnditer - nBeginiter) * fDistanceWeight);
			}
			else
			{
				m_SegmentList[i]->SetCrossWeight(fCrossWeight);
				m_SegmentList[i]->SetDistanceWeight(fDistanceWeight);
			}
			//角度和边界约束权重按照默认值来处理
		}

		//（2）负线板根线束段参数重设置
		if (m_SegmentList[i]->m_nNegativePlateNum == -1 && m_SegmentList[i]->GetChildrenCount() > 0)
		{
			if (m_SegmentList[i]->GetChild(0)->m_nNegativePlateNum >= 0)
			{
				m_SegmentList[i]->SetDesireDist(70);
				m_SegmentList[i]->SetMinAllowedDist(50);
				//其他参数不用重新设置
				if (iter == 0)
				{
					m_SegmentList[i]->SetDistanceWeight(m_SegmentList[i]->GetDistanceWeight() * 2);
				}
			}
		}

		//（3）短线束段参数重设置
		if (m_SegmentList[i]->GetLength() < 100.0 && iter == 0)
		{
			m_SegmentList[i]->SetDistanceWeight(m_SegmentList[i]->GetDistanceWeight() * 2);
		}

	}
	return true;
}

//=======================================================================
// Function：寻找纵坐标最大和最小的点，按照中点纵坐标，上下平移整个布局结果
// Author：罗睿明
// Create Date: 2023-05-02
//=======================================================================
bool CLayoutManagement::MoveWholeSegmentLayoutUpOrDown()
{
	if (m_nIfMoveUpOrDown == 1)//标志位为1时才可以平移
	{
		double fMinY = 99999.0;
		double fMaxY = -99999.0;
		for (int nCount = 0; nCount < m_SegmentList.size(); nCount++)
		{
			double EndPoint[2];
			m_SegmentList[nCount]->GetEndPoint(EndPoint);
			if (EndPoint[1] > fMaxY)
			{
				fMaxY = EndPoint[1];
			}
			if (EndPoint[1] < fMinY)
			{
				fMinY = EndPoint[1];
			}
		}
		double fnewY = -(fMaxY + fMinY) / 2;
		for (int nCount = 0; nCount < m_SegmentList.size(); nCount++)
		{
			m_SegmentList[nCount]->SetMainHarnessY(fnewY);
		}
	}
	return true;
}


//================用于测试判断是否满足约束的代码================================================================//

//===============================================================
//Function：旧版本测试代码：每次判断是否满足约束前全部初始化为true
//Author：罗睿明
//Create Date：2023-02-09
//===============================================================
bool CLayoutManagement::InitMark()
{
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		m_SegmentList[i]->m_status_cross = true;
		m_SegmentList[i]->m_status_angle = true;
		m_SegmentList[i]->m_status_distance = true;
	}
	return true;
}

//==========================================
//Function：旧版本测试代码：①交叉约束判断
//Author：罗睿明
//Create Date：2022-12-28
//==========================================
struct Line {
	double x1;
	double y1;
	double x2;
	double y2;
};

bool intersection(const Line& l1, const Line& l2) //判断两线段是否相交
{
	if (max(l1.x1, l1.x2) < min(l2.x1, l2.x2) || max(l2.x1, l2.x2) < min(l1.x1, l1.x2) ||
		max(l1.y1, l1.y2) < min(l2.y1, l2.y2) || max(l2.y1, l2.y2) < min(l1.y1, l1.y2))
	{
		return false;
	}
	if ((((l1.x1 - l2.x1) * (l2.y2 - l2.y1) - (l1.y1 - l2.y1) * (l2.x2 - l2.x1)) *
		((l1.x2 - l2.x1) * (l2.y2 - l2.y1) - (l1.y2 - l2.y1) * (l2.x2 - l2.x1))) > 0 ||
		(((l2.x1 - l1.x1) * (l1.y2 - l1.y1) - (l2.y1 - l1.y1) * (l1.x2 - l1.x1)) *
			((l2.x2 - l1.x1) * (l1.y2 - l1.y1) - (l2.y2 - l1.y1) * (l1.x2 - l1.x1))) > 0)
	{
		return false;
	}
	return true;
}

bool CLayoutManagement::MarkAccordingToCross()
{
	if (m_SegmentList.size() <= 0)
	{
		return false;
	}

	for (int i = 0; i < m_SegmentList.size(); i++)	//遍历全部线束树中结点（排除掉父子和兄弟的相交）
	{
		for (int j = i + 1; j < m_SegmentList.size(); j++)
		{
			if (m_SegmentList[i] == m_SegmentList[j]->GetParent())//判断父子关系
				continue;
			if (i > 0 && m_SegmentList[i]->GetParent() == m_SegmentList[j]->GetParent())//判断兄弟关系
				continue;
			double L1start[2], L2start[2], L1end[2], L2end[2];
			m_SegmentList[i]->GetStartPoint(L1start);
			m_SegmentList[i]->GetEndPoint(L1end);
			m_SegmentList[j]->GetStartPoint(L2start);
			m_SegmentList[j]->GetEndPoint(L2end);
			Line l1, l2;
			l1.x1 = L1start[0]; l1.y1 = L1start[1];
			l1.x2 = L1end[0];   l1.y2 = L1end[1];
			l2.x1 = L2start[0]; l2.y1 = L2start[1];
			l2.x2 = L2end[0];   l2.y2 = L2end[1];
			if (intersection(l1, l2) == true)
			{
				m_SegmentList[i]->m_status_cross = false;
				m_SegmentList[j]->m_status_cross = false;
			}
		}
	}
	return true;
}

//==========================================
//Function：旧版本测试代码：②角度约束判断
//Author：罗睿明
//Create Date：2022-12-28
//==========================================
bool CLayoutManagement::MarkAccordingToAngle()
{
	if (m_SegmentList.size() <= 0)
	{
		return false;
	}

	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		if (PI / 4 < fabs(m_SegmentList[i]->GetAngle()) && fabs(m_SegmentList[i]->GetAngle()) < 3 * PI / 4)
		{
			m_SegmentList[i]->m_status_angle = false;
		}
	}

	return true;
}

//==========================================
//Function：旧版本测试代码：③距离约束判断
//Author：罗睿明
//Create Date：2022-12-28
//==========================================
double CLayoutManagement::CaculatePoint2LineDistance(WireHarnessSegmentPointer I_Segment, WireHarnessSegmentPointer J_Segment)
{
	Vector2D OneVector;
	double i_end[2], j_start[2], j_end[2];
	I_Segment->GetEndPoint(i_end);
	J_Segment->GetStartPoint(j_start);
	J_Segment->GetEndPoint(j_end);
	Point2D A, P, B, C;
	A.m_x = j_start[0]; A.m_y = j_start[1];
	B.m_x = j_end[0];   B.m_y = j_end[1];
	P.m_x = i_end[0];   P.m_y = i_end[1];

	double ab = sqrt(pow((B.m_x - A.m_x), 2) + pow((B.m_y - A.m_y), 2)); // |AB|长度
	double r = 0;
	r = ((P.m_x - A.m_x) * (B.m_x - A.m_x) + (P.m_y - A.m_y) * (B.m_y - A.m_y)) / pow(ab, 2);
	if (r >= 1)     //向量BP
	{
		OneVector.SetXY(P.m_x - B.m_x, P.m_y - B.m_y);
	}
	else if (r <= 0)//向量AP
	{
		OneVector.SetXY(P.m_x - A.m_x, P.m_y - A.m_y);
	}
	else            //向量CP(PC为P到AB垂线)                 
	{
		C.m_x = A.m_x + r * (B.m_x - A.m_x);
		C.m_y = A.m_y + r * (B.m_y - A.m_y);
		OneVector.SetXY(P.m_x - C.m_x, P.m_y - C.m_y);
	}
	return OneVector.length();
}

bool CLayoutManagement::MarkAccordingToDistance()
{
	if (m_SegmentList.size() <= 0)
	{
		return false;
	}
	//常规线束判断逻辑
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		for (int j = 0; j < m_SegmentList.size(); j++)
		{
			if (j == i || m_SegmentList[i] == m_SegmentList[j]->GetParent() || m_SegmentList[j]->m_nNegativePlateNum >= 0)//三种情况排除在外
			{
				continue;
			}
			double CurDistance = CaculatePoint2LineDistance(m_SegmentList[i], m_SegmentList[j]);
			if (CurDistance < min(30.0, m_SegmentList[i]->GetLength() * tan(PI / 6)))//标准修改为min{ 30.0 , Length * tanθ }
			{
				m_SegmentList[i]->m_status_distance = false;
			}
		}
	}
	//让主干线束单独设置为true
	for (int i = 0; i < m_SegmentList.size(); i++)
	{
		if (m_SegmentList[i]->m_bfrozen == true && m_SegmentList[i]->m_nNegativePlateNum == -1) 
		{
			m_SegmentList[i]->m_status_distance = true;
		}
	}
	return true;
}