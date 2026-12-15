//==================================================================================
//
//  メッシュオブジェクト [object_mesh.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _OBJECT_MESH_H_
#define _OBJECT_MESH_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
// 格子状に頂点を並べたメッシュの共通クラス
// 派生クラスは CalcVertex で各頂点の位置とUVを決めるだけで形を作れる
class CObjectMesh : public CObject
{
public:
	CObjectMesh(int nPriority = 3);
	virtual ~CObjectMesh();

	HRESULT Init(void) override;
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, int nDivX, int nDivY);
	void Uninit(void) override;
	void Update(void) override;
	void Draw(void) override;

	void BindTexture(LPDIRECT3DTEXTURE9 pTex) { m_pTexture = pTex; }
	void SetPos(D3DXVECTOR3 pos) { m_pos = pos; }
	void SetRot(D3DXVECTOR3 rot) { m_rot = rot; }
	void SetColor(D3DXCOLOR col);

	D3DXVECTOR3 GetPos(void) const { return m_pos; }
	D3DXVECTOR3 GetRot(void) const { return m_rot; }
	D3DXCOLOR GetColor(void) const { return m_col; }

protected:
	// 派生クラスが実装する：格子(nX, nY)の頂点のローカル位置とUV
	// 法線は (L0→U0) × (L0→L1) の向き (Yが下の行) で自動計算される
	virtual void CalcVertex(int nX, int nY, D3DXVECTOR3* pPos, D3DXVECTOR2* pTex) = 0;

	void UpdateVertex(void);					// 全頂点にCalcVertexを呼んで書き込み、法線も計算する
	void CalcWorldMatrix(D3DXMATRIX* pMtx);		// 位置と向きからワールドマトリックスを作る
	int GetDivX(void) const { return m_nDivX; }
	int GetDivY(void) const { return m_nDivY; }
	int GetVtxIdx(int nX, int nY) const { return nY * (m_nDivX + 1) + nX; }
	VERTEX_3D* LockVtx(void);					// 派生クラスで頂点を直接いじりたいとき用
	void UnlockVtx(void);

private:
	LPDIRECT3DVERTEXBUFFER9 m_pVtxBuff;		// 頂点バッファ
	LPDIRECT3DINDEXBUFFER9 m_pIdxBuff;		// インデックスバッファ
	LPDIRECT3DTEXTURE9 m_pTexture;			// テクスチャ (借り物なので解放しない)
	D3DXMATRIX m_mtxWorld;					// ワールドマトリックス
	D3DXVECTOR3 m_pos;						// 位置
	D3DXVECTOR3 m_rot;						// 向き
	D3DXCOLOR m_col;						// 頂点カラー
	int m_nDivX;							// 横の分割数
	int m_nDivY;							// 縦の分割数
	int m_nNumVtx;							// 頂点数
	int m_nNumIdx;							// インデックス数
	int m_nNumPolygon;						// ポリゴン数 (縮退ポリゴン込み)
};

#endif // !_OBJECT_MESH_H_
