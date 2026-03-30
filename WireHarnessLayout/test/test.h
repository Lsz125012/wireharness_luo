#pragma once
#include "../WireHarnessSegment.h"
#include "easyx.h"
#include "graphics.h"
#include<json/json.h>
#include<conio.h>
#include "../Node.h"
void test001();
void test002();
void test003();
void test004();
void test005();
void jsontest();


bool EasyXLinePaint(WireHarnessSegmentPointer pSegments[], int nSize);
bool ShowHarnessSegmentTree(WireHarnessSegmentPointer pSegments[], int nSize);

vector<CNode*> LoadJsonToNodes(char* strFileName,vector<EdgeIdentifying> &EdgeRectangles,vector<PointIdentifying> &PointRectangles);
bool SaveNodesToJson(char* strFileName, vector<CNode*> nodes, WireHarnessSegmentPointerList pSegments);
int  CalculateEndNodeType(WireHarnessSegmentPointer pSegment, vector<CNode*>& nodes);
bool ExtractInfoFromWireHarnessSegmentsToNodes(WireHarnessSegmentPointerList pSegments, vector<CNode*>& nodes);
bool ExtractInfoFromNodesToWireHarnessSegments(vector<CNode*> nodes, WireHarnessSegmentPointerList& pSegments, vector<EdgeIdentifying> EdgeRectangles, vector<PointIdentifying> PointRectangles);

CNode* FindRoot(vector<CNode*> nodes);
void CreateHarnessList(CNode* p, vector<CNode*> nodes, WireHarnessSegmentPointerList& pSegments, vector<double>& fAngleToAxisList);
bool CreateKinship(WireHarnessSegmentPointerList& pSegments);
bool JudegWhichElder(CNode* p, CNode* q, WireHarnessSegmentPointerList pSegments);
bool HandlingEdgeIdentifyings(WireHarnessSegmentPointerList& pSegments, vector<EdgeIdentifying> EdgeRectangles);
bool HandlingPointIdentifyings(WireHarnessSegmentPointerList& pSegments, vector<PointIdentifying> PointRectangles);
bool HandlingMultiNegativePlate(WireHarnessSegmentPointerList& pSegments);