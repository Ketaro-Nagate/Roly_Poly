//==================================================================================
//
//  花弁オブジェクト (乗ってSPACEでバウンドする) [object_petal.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _COBJECTPETAL_H_
#define _COBJECTPETAL_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object_cube.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
// 横から見ると ／----＼ の形の当たり判定をもつ。
// 配置・削除・選択・保存は箱オブジェクトと同じ仕組みを使うため、CCubeObjectを継承する。
// 箱としてのサイズ(GetSize)は、斜面まで含めた足場全体の半幅・半奥行きになる。
class CPetalObject :public CCubeObject
{
public:
	CPetalObject();
	~CPetalObject();

	static CPetalObject* Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName);
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	bool PetalCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRadius, bool* pOnFlat);	// 上に乗る当たり判定

private:
	bool GetSurfaceHeight(float x, float z, float* pHeight, bool* pOnFlat);	// 指定位置の足場の高さを求める

	D3DXVECTOR2 m_flatSize;		// 真ん中の平らな面の半幅X・半奥行きZ
	float m_fSlopeWidth;		// 斜面の横の長さ
	float m_fSlopeHeight;		// 斜面の高さ (平らな面の高さ)
	bool m_bRide;				// 前のフレームでプレイヤーが乗っていたか
};

#endif // !_COBJECTPETAL_H_
