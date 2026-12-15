//==================================================================================
//
//  メッシュフィールド [mesh_field.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _MESH_FIELD_H_
#define _MESH_FIELD_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object_mesh.h"
#include <vector>

//**********************************************************************************
// クラス定義
//**********************************************************************************
// XZ平面に広がる、起伏を付けられる地面
class CMeshField : public CObjectMesh
{
public:
	CMeshField();
	~CMeshField();

	static CMeshField* Create(D3DXVECTOR3 pos, D3DXVECTOR2 size, int nDivX, int nDivZ, LPDIRECT3DTEXTURE9 pTex);

	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR2 size, int nDivX, int nDivZ, LPDIRECT3DTEXTURE9 pTex);
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	bool GetHeight(D3DXVECTOR3 pos, float* pHeight, D3DXVECTOR3* pNor = nullptr);	// 足元のポリゴンから高さ(と法線)を出す。範囲外ならfalse
	bool Collision(D3DXVECTOR3* pPos, D3DXVECTOR3 posOld, float fWidth = 0.0f);		// 地面より下にいたら上に乗せる。乗ったらtrue
	void SetVtxHeight(int nX, int nZ, float fHeight);								// 頂点の高さを変えて起伏を付ける
	float GetVtxHeight(int nX, int nZ) const;

	D3DXVECTOR2 GetSize(void) const { return m_size; }

protected:
	void CalcVertex(int nX, int nY, D3DXVECTOR3* pPos, D3DXVECTOR2* pTex) override;

private:
	D3DXVECTOR2 m_size;				// 全体の横(X)・奥行き(Z)の大きさ
	std::vector<float> m_aHeight;	// 各頂点の高さ
};

#endif // !_MESH_FIELD_H_
