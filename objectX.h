//==================================================
//
// オブジェクト(Xファイル) [objectX.h]
//
//==================================================
#ifndef _OBJECTX_H_
#define _OBJECTX_H_

//==================================================
//	インクルードファイル
//==================================================
#include "object.h"
#include "main.h"
#include <vector>

//==================================================
//	マクロ定義
//==================================================
#define MAX_XTEXTURE (8)		//テクスチャの最大数

//==================================================
//	クラス定義
//==================================================
class CObjectX:public CObject
{
public:
	CObjectX();
	~CObjectX();

	HRESULT Init(void);
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, const char* pFileName);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	void DrawScaling(D3DXVECTOR3 size);
	static CObjectX* Create(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot);
	static CObjectX* Create(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot,const char* pFileName);
	/*static CObjectX* */

	D3DXVECTOR3* GetPosition(void) { return &m_pos; }
	D3DXVECTOR3* GetRotation(void) { return &m_rot; }

	void SetPos(const D3DXVECTOR3 pos) { m_pos = pos; }
	void SetRot(const D3DXVECTOR3 rot) { m_rot = rot; }
	void SetScale(D3DXVECTOR3 scale) { m_Scaling = scale; }
	void SwitchScaling(bool bScaling) { m_bScaling = bScaling; }
	void SetAlpha(float alpha) { m_fAlpha = (alpha < 0.0f) ? 0.0f : ((alpha > 1.0f) ? 1.0f : alpha); }
	float GetAlpha(void) { return m_fAlpha; }
	bool IsTranslucent(void) override { return (m_fAlpha > 0.0f && m_fAlpha < 1.0f); }	// 半透明か (不透明を描いたあとに描いてもらう)
	void SetOcclusion(bool bOcclusion) { m_bOcclusion = bOcclusion; }	// カメラとプレイヤーの間にあるとき半透明にするか
	bool IsOcclusion(void) { return m_bOcclusion; }
	bool IsHitSegment(const D3DXVECTOR3& start, const D3DXVECTOR3& end, float fMargin);	// 線分がモデルの箱に当たっているか
	float GetTopY(void) { return m_pos.y + m_vtxMax.y * ((m_bScaling == true) ? m_Scaling.y : 1.0f); }		// モデルの一番上のワールドY (Y軸回転だけの前提)
	float GetBottomY(void) { return m_pos.y + m_vtxMin.y * ((m_bScaling == true) ? m_Scaling.y : 1.0f); }	// モデルの一番下のワールドY (Y軸回転だけの前提)
	void GetRangeY(float* pBottom, float* pTop);	// モデルの一番下と一番上のワールドYを求める (X・Z軸の傾きも入れる)

private:
	void ComputeBoundingBox(void);		// モデルを囲む箱を求める

	D3DXVECTOR3 m_vtxMin;				// モデルを囲む箱の最小 (モデル基準)
	D3DXVECTOR3 m_vtxMax;				// モデルを囲む箱の最大 (モデル基準)

	LPD3DXMESH m_pMesh;					// メッシュ（頂点情報）へのポインタ
	LPD3DXBUFFER m_pBuffMat;			// マテリアルへのポインタ
	DWORD m_dwNumMat;					// マテリアルの数
	std::vector<int>m_vnTexIdx;			// テクスチャの番号

	D3DXVECTOR3 m_pos;					// 位置
	D3DXVECTOR3 m_rot;					// 向き
	D3DXMATRIX m_mtxWorld;				// ワールドマトリックス

	D3DXVECTOR3 m_Scaling;				// モデルのサイズ倍率
	bool m_bScaling;					// モデルのサイズ変更を行うか
	float m_fAlpha;						// モデルの透明度
	bool m_bOcclusion;					// カメラとプレイヤーの間にあるとき半透明にするか (プレイヤーが触るものはfalse)
};

#endif // !_OBJECTX_H_

