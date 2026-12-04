//==================================================================================
//
//  当たり判定付き3Dオブジェクト [CObject3D_Hit.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _COBJECT3D_HIT_H_
#define _COBJECT3D_HIT_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "object3D.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CObject3D_Hit : public CObject3D
{
public:
	CObject3D_Hit();
	~CObject3D_Hit();

	static CObject3D_Hit* Create(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot, const D3DXVECTOR3 size, const LPDIRECT3DTEXTURE9 pTexture);
	HRESULT Init(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot, const D3DXVECTOR3 size, const LPDIRECT3DTEXTURE9 pTexture);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	bool IntersectsSphere(const D3DXVECTOR3 center, const float fRadius, D3DXVECTOR3* pPush = nullptr);		// 球との交差判定（押し出し量も求められる）
	bool IntersectsRectXZ(const D3DXVECTOR3 center, const float fHalfX, const float fHalfZ, const float fRotY);	// XZ平面の回転付き矩形との交差判定

	D3DXVECTOR3 GetHitSize(void) { return m_sizeHit; }

private:
	D3DXVECTOR3 m_sizeHit;		// 当たり判定の大きさ（描画は厚み0の板）
};

#endif // !_COBJECT3D_HIT_H_
