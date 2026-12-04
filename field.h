//==================================================================================
//
//  地面 [field.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _FIELD_H_
#define _FIELD_H_
//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object3D.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CField : public CObject3D
{
public:
	CField();
	~CField();

	static CField *Create(D3DXVECTOR3 pos, D3DXVECTOR3 size, LPDIRECT3DTEXTURE9 texture, const float fTexSplit);

	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size, LPDIRECT3DTEXTURE9 texture, const float fTexSplit);
	void uninit(void);
	void Update(void);
	void Draw(void);

	bool Collision(D3DXVECTOR3 *pos, D3DXVECTOR3 posold, float fWidth);

    void SetTexIdx(int value) { m_nTexIdx = value; }
    int GetTexIdx(void) const { return m_nTexIdx; }

private:
	D3DXVECTOR3 m_pos;			// 位置
	D3DXVECTOR3 m_rot;			// 角度
	D3DXVECTOR3 m_size;			// 大きさ
	int m_nTexIdx;				// 使用するテクスチャのインデックス

};

#endif // !_FIELD_H_
