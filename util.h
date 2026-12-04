//==================================================================================
//
//  ユーティリティ [util.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _UTIL_H_
#define _UTIL_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"

//**********************************************************************************
// 構造体定義
//**********************************************************************************
// 矩形の角が、隣に並べた物体で隠れているか（PushCircleOutOfRectXZ に渡す）
// 角の番号は (ローカルX が正なら 1) + (ローカルZ が正なら 2)
struct RECT_CORNER_LINK
{
	bool abAlongX[4];		// 角からX方向の先に隣の物体がある
	bool abAlongZ[4];		// 角からZ方向の先に隣の物体がある
};

//**********************************************************************************
// プロトタイプ宣言
//**********************************************************************************
float RotCorrection(float rot);
void RotCorrection(D3DXVECTOR3* rot);
float RotFollow(float Dest, float Now, float speed);
float CrossProduct2D(D3DXVECTOR3 vec1, D3DXVECTOR3 vec2);
bool InsideTriangle(const D3DXVECTOR3 pos, const D3DXVECTOR3* pVtx, const bool bLR);
D3DXVECTOR3 VectorNormalize(D3DXVECTOR3 A, D3DXVECTOR3 B);
float VectorSize(D3DXVECTOR3 vec);
D3DXVECTOR3 VectorNormalize(D3DXVECTOR3 vec);
D3DXVECTOR3 CrossProduct(D3DXVECTOR3 vectorA, D3DXVECTOR3 vectorB);
D3DXVECTOR3 Random3D(int Min, int Max);
bool IntersectSphere(const D3DXVECTOR3 posA, const float fRadiusA, const D3DXVECTOR3 posB, const float fRadiusB);	// 球どうしの交差判定
bool PushOutSphere(D3DXVECTOR3* pPos, const float fRadius, const D3DXVECTOR3 center, const float fRadiusTarget);		// 球を相手の球の外へ押し出す
bool PushCircleOutOfRectXZ(const D3DXVECTOR3 rectPos, const float fRotY, const float fHalfX, const float fHalfZ,
	const D3DXVECTOR3 circlePos, const float fRadius, D3DXVECTOR3* pPush, const RECT_CORNER_LINK* pLink = nullptr);	// 回転付きXZ矩形から円を押し出す量

#endif // !_UTIL_H_
