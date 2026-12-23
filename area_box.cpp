//==================================================================================
//
//  範囲を見せる箱 (削除・複数選択の範囲) [area_box.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "area_box.h"
#include "manager.h"
#include "renderer.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define FACE_ALPHA	(0.16f)		// 面の透明度
#define EDGE_ALPHA	(1.0f)		// 枠線の透明度
#define NUM_CORNER	(8)			// 角の数
#define NUM_FACE	(12)		// 面の三角形の数
#define NUM_EDGE	(12)		// 枠線の数

//==================================================================================
// コンストラクタ
//==================================================================================
CAreaBox::CAreaBox() : CObject(PRIORITY_UI - 1)
{
	m_min = NULL_D3DXVECTOR3;
	m_max = NULL_D3DXVECTOR3;
	m_col = WHITE;
	m_bShow = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CAreaBox::~CAreaBox()
{
}

//==================================================================================
// 生成
//==================================================================================
CAreaBox* CAreaBox::Create(void)
{
	CAreaBox* pBox = new CAreaBox;		// 範囲の箱

	// 初期化処理
	pBox->Init();
	return pBox;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CAreaBox::Init(void)
{
	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CAreaBox::Uninit(void)
{
	// オブジェクトの破棄を予約する
	Release();
}

//==================================================================================
// 更新
//==================================================================================
void CAreaBox::Update(void)
{
}

//==================================================================================
// 描画
//==================================================================================
void CAreaBox::Draw(void)
{
	// 隠しているときは描かない
	if (m_bShow == false)
	{
		return;
	}

	// デバイスの取得
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	// 角の番号は、1の位がX・2の位がY・4の位がZの大きい側を表す
	const WORD aFace[NUM_FACE * 3] =
	{
		0, 1, 3,  0, 3, 2,		// 手前
		4, 5, 7,  4, 7, 6,		// 奥
		0, 2, 6,  0, 6, 4,		// 左
		1, 3, 7,  1, 7, 5,		// 右
		0, 1, 5,  0, 5, 4,		// 下
		2, 3, 7,  2, 7, 6,		// 上
	};
	const WORD aEdge[NUM_EDGE * 2] =
	{
		0, 1,  2, 3,  4, 5,  6, 7,		// X方向
		0, 2,  1, 3,  4, 6,  5, 7,		// Y方向
		0, 4,  1, 5,  2, 6,  3, 7,		// Z方向
	};

	//--- 角の頂点を作る ---//
	VERTEX_3D aFaceVtx[NUM_CORNER];		// 面の頂点
	VERTEX_3D aEdgeVtx[NUM_CORNER];		// 枠線の頂点
	for (int nCnt = 0; nCnt < NUM_CORNER; nCnt++)
	{
		aFaceVtx[nCnt].pos.x = (nCnt & 1) ? m_max.x : m_min.x;
		aFaceVtx[nCnt].pos.y = (nCnt & 2) ? m_max.y : m_min.y;
		aFaceVtx[nCnt].pos.z = (nCnt & 4) ? m_max.z : m_min.z;
		aFaceVtx[nCnt].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		aFaceVtx[nCnt].col = D3DXCOLOR(m_col.r, m_col.g, m_col.b, FACE_ALPHA);
		aFaceVtx[nCnt].tex = D3DXVECTOR2(0.0f, 0.0f);

		// 枠線は透明度だけ変える
		aEdgeVtx[nCnt] = aFaceVtx[nCnt];
		aEdgeVtx[nCnt].col = D3DXCOLOR(m_col.r, m_col.g, m_col.b, EDGE_ALPHA);
	}

	//--- 変える前の描画設定を覚えておく ---//
	DWORD dwLighting, dwCull, dwZFunc, dwZWrite;	// 元の描画設定
	pDevice->GetRenderState(D3DRS_LIGHTING, &dwLighting);
	pDevice->GetRenderState(D3DRS_CULLMODE, &dwCull);
	pDevice->GetRenderState(D3DRS_ZFUNC, &dwZFunc);
	pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &dwZWrite);

	// 光の影響を受けず、内側からも見えるようにする
	pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
	pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);

	// 角はワールド座標で持っているので、ワールドマトリックスは何もしないものにする
	D3DXMATRIX mtxWorld;		// ワールドマトリックス
	D3DXMatrixIdentity(&mtxWorld);
	pDevice->SetTransform(D3DTS_WORLD, &mtxWorld);

	// 頂点フォーマットとテクスチャの設定 (テクスチャは使わない)
	pDevice->SetFVF(FVF_VERTEX_3D);
	pDevice->SetTexture(0, nullptr);

	// 面の描画 (モデルに隠れるところは隠し、どの高さにあるか分かるようにする)
	pDevice->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, NUM_CORNER, NUM_FACE, aFace, D3DFMT_INDEX16, aFaceVtx, sizeof(VERTEX_3D));

	// 枠線の描画 (モデルに隠れても見えるようにする)
	pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
	pDevice->DrawIndexedPrimitiveUP(D3DPT_LINELIST, 0, NUM_CORNER, NUM_EDGE, aEdge, D3DFMT_INDEX16, aEdgeVtx, sizeof(VERTEX_3D));

	//--- 描画設定を元に戻す ---//
	pDevice->SetRenderState(D3DRS_LIGHTING, dwLighting);
	pDevice->SetRenderState(D3DRS_CULLMODE, dwCull);
	pDevice->SetRenderState(D3DRS_ZFUNC, dwZFunc);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, dwZWrite);
}
