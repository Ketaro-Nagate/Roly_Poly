//==================================================================================
//
//  3Dオブジェクト（当たり判定付き）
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

	bool IntersectsSphere(const D3DXVECTOR3 center, const float radius);
};

#endif // !_COBJECT3D_HIT_H_
