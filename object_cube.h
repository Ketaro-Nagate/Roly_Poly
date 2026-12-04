//==================================================================================
//
//  箱判定をもつオブジェクト [object_cube.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _COBJECTCUBE_H_
#define _COBJECTCUBE_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "objectX.h"
#include "particle.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
struct RECT_CORNER_LINK;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CCubeObject :public CObjectX
{
public:
	CCubeObject();
	~CCubeObject();

	static CCubeObject *Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot,D3DXVECTOR2 fSize, const char* pFileName);
	HRESULT Init(void);
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 fSize, const char* pFileName);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	bool CubeCollision(D3DXVECTOR3* pos, float fRadius);
	bool ContainsPointXZ(const D3DXVECTOR3 pos, const float fMargin);		// XZ平面で点が箱の中にあるか

	D3DXVECTOR3* GetPos(void) { return &m_pos; }
	D3DXVECTOR3* GetRot(void) { return &m_rot; }

    void SetModelIdx(int value) { m_nModelIdx = value; }
    int GetModelIdx(void) const { return m_nModelIdx; }

    D3DXVECTOR2 GetSize(void) const { return m_size; }

private:
	void GetCornerLink(RECT_CORNER_LINK* pLink, const float fRadius);		// 4つの角が隣の箱で隠れているか調べる

	D3DXVECTOR3 m_pos;		// 位置
	D3DXVECTOR3 m_rot;		// 角度
	D3DXVECTOR3 m_move;		// 移動量
	D3DXVECTOR2 m_size;		// 横縦の幅
	int m_nModelIdx;		// 使用するモデルのインデックス
};

#endif // !_COBJECTCUBE_H_
