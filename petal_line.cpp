//==================================================================================
//
//  花弁の飛び先の予測線 [petal_line.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "petal_line.h"
#include "manager.h"
#include "renderer.h"
#include "camera.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define LINE_HALF_WIDTH	(4.0f)		// 線の太さの半分
#define LINE_COLOR		D3DCOLOR_RGBA(255, 160, 0, 220)	// 線の色
#define MARK_COLOR		D3DCOLOR_RGBA(255, 60, 60, 150)	// 着地する場所の円の色
#define MARK_SPLIT		(24)		// 円の分割数
#define MARK_OFFSET		(1.0f)		// 円を床から浮かせる高さ
#define ITEM_MARK_COLOR	D3DCOLOR_RGBA(255, 255, 0, 255)	// アイテムを置く位置の印の色
#define ITEM_MARK_SIZE	(14.0f)		// アイテムを置く位置の印の大きさ (中心から端まで)

//==================================================================================
// コンストラクタ
//==================================================================================
CPetalLine::CPetalLine() : CObject(PRIORITY_UI - 1)
{
	m_bShow = false;
	m_bLand = false;
	m_fRadius = 0.0f;
}

//==================================================================================
// デストラクタ
//==================================================================================
CPetalLine::~CPetalLine()
{
}

//==================================================================================
// 生成
//==================================================================================
CPetalLine* CPetalLine::Create(void)
{
	CPetalLine* pLine = new CPetalLine;		// 予測線

	// 初期化処理
	pLine->Init();
	return pLine;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CPetalLine::Init(void)
{
	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CPetalLine::Uninit(void)
{
	// オブジェクトの破棄を予約する
	Release();
}

//==================================================================================
// 更新
//==================================================================================
void CPetalLine::Update(void)
{
}

//==================================================================================
// 線の点・アイテムの位置・着地の円を設定して表示する
//==================================================================================
void CPetalLine::SetLine(const std::vector<D3DXVECTOR3>& vPoint, const std::vector<D3DXVECTOR3>& vItemPos, bool bLand, float fRadius)
{
	m_vPoint = vPoint;
	m_vItemPos = vItemPos;
	m_bLand = bLand;
	m_fRadius = fRadius;
	m_bShow = true;
}

//==================================================================================
// 描画
//==================================================================================
void CPetalLine::Draw(void)
{
	// 隠しているときと、線にならない点の数のときは描かない
	if (m_bShow == false || m_vPoint.size() < 2)
	{
		return;
	}

	// デバイスの取得
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	//--- 変える前の描画設定を覚えておく ---//
	DWORD dwLighting, dwCull, dwZFunc, dwZWrite;	// 元の描画設定
	pDevice->GetRenderState(D3DRS_LIGHTING, &dwLighting);
	pDevice->GetRenderState(D3DRS_CULLMODE, &dwCull);
	pDevice->GetRenderState(D3DRS_ZFUNC, &dwZFunc);
	pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &dwZWrite);

	// 光の影響を受けず、裏からも見えて、いつも手前に出るようにする
	pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
	pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);

	// 点はワールド座標で持っているので、ワールドマトリックスは何もしないものにする
	D3DXMATRIX mtxWorld;		// ワールドマトリックス
	D3DXMatrixIdentity(&mtxWorld);
	pDevice->SetTransform(D3DTS_WORLD, &mtxWorld);

	// 頂点フォーマットとテクスチャの設定 (テクスチャは使わない)
	pDevice->SetFVF(FVF_VERTEX_3D);
	pDevice->SetTexture(0, nullptr);

	// 着地する場所の円を、線の下に描く
	if (m_bLand == true)
	{
		DrawMark(pDevice);
	}

	// 軌道の帯を描く
	DrawLine(pDevice);

	// アイテムを置く位置の印を、線の上に描く
	DrawItemMark(pDevice);

	//--- 描画設定を元に戻す ---//
	pDevice->SetRenderState(D3DRS_LIGHTING, dwLighting);
	pDevice->SetRenderState(D3DRS_CULLMODE, dwCull);
	pDevice->SetRenderState(D3DRS_ZFUNC, dwZFunc);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, dwZWrite);
}

//==================================================================================
// 軌道の帯を描く (どこから見ても太さが見えるように、カメラの方へ向ける)
//==================================================================================
void CPetalLine::DrawLine(LPDIRECT3DDEVICE9 pDevice)
{
	const D3DXVECTOR3 posV = CManager::GetManager()->GetCamera()->GetPosV();	// カメラの位置
	const size_t nNumPoint = m_vPoint.size();		// 点の数
	std::vector<VERTEX_3D> vVtx(nNumPoint * 2);		// 帯の頂点 (1つの点につき左右の2つ)
	D3DXVECTOR3 side(1.0f, 0.0f, 0.0f);				// 帯を広げる向き

	for (size_t nCnt = 0; nCnt < nNumPoint; nCnt++)
	{
		// 前後の点から、線の進む向きを求める (端の点は自分を使う)
		const size_t nPrev = (nCnt > 0) ? nCnt - 1 : nCnt;					// 前の点
		const size_t nNext = (nCnt + 1 < nNumPoint) ? nCnt + 1 : nCnt;		// 次の点
		const D3DXVECTOR3 dir = m_vPoint[nNext] - m_vPoint[nPrev];			// 線の進む向き
		const D3DXVECTOR3 toCamera = posV - m_vPoint[nCnt];					// カメラへの向き

		// 線とカメラの向きの両方に垂直な向きへ広げる
		D3DXVECTOR3 cross;		// 両方に垂直な向き
		D3DXVec3Cross(&cross, &dir, &toCamera);

		// 線がカメラの方を向いていて求められないときは、前の点と同じ向きを使う
		if (D3DXVec3LengthSq(&cross) > 0.0001f)
		{
			D3DXVec3Normalize(&side, &cross);
		}

		// 左右の頂点を設定する
		for (int nSide = 0; nSide < 2; nSide++)
		{
			VERTEX_3D& vtx = vVtx[nCnt * 2 + nSide];		// 設定する頂点
			vtx.pos = m_vPoint[nCnt] + side * ((nSide == 0) ? -LINE_HALF_WIDTH : LINE_HALF_WIDTH);
			vtx.nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
			vtx.col = LINE_COLOR;
			vtx.tex = D3DXVECTOR2(0.0f, 0.0f);
		}
	}

	// 帯の描画
	pDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vVtx.size() - 2), &vVtx[0], sizeof(VERTEX_3D));
}

//==================================================================================
// アイテムを置く位置の印 (ひし形) を描く
//==================================================================================
void CPetalLine::DrawItemMark(LPDIRECT3DDEVICE9 pDevice)
{
	// 置く位置がなければ描かない
	if (m_vItemPos.empty())
	{
		return;
	}

	// ビューマトリックスから、画面の右と上の向きを取り出す (いつもカメラの方へ向けるため)
	D3DXMATRIX mtxView;		// ビューマトリックス
	pDevice->GetTransform(D3DTS_VIEW, &mtxView);
	const D3DXVECTOR3 right = D3DXVECTOR3(mtxView._11, mtxView._21, mtxView._31) * ITEM_MARK_SIZE;	// 画面の右
	const D3DXVECTOR3 up = D3DXVECTOR3(mtxView._12, mtxView._22, mtxView._32) * ITEM_MARK_SIZE;		// 画面の上

	for (size_t nCnt = 0; nCnt < m_vItemPos.size(); nCnt++)
	{
		const D3DXVECTOR3& pos = m_vItemPos[nCnt];		// 印の中心
		VERTEX_3D aVtx[4];								// ひし形の頂点

		// 上・右・左・下の順に並べる
		aVtx[0].pos = pos + up;
		aVtx[1].pos = pos + right;
		aVtx[2].pos = pos - right;
		aVtx[3].pos = pos - up;

		for (int nVtx = 0; nVtx < 4; nVtx++)
		{
			aVtx[nVtx].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
			aVtx[nVtx].col = ITEM_MARK_COLOR;
			aVtx[nVtx].tex = D3DXVECTOR2(0.0f, 0.0f);
		}

		// ひし形の描画
		pDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, aVtx, sizeof(VERTEX_3D));
	}
}

//==================================================================================
// 着地する場所の円を描く
//==================================================================================
void CPetalLine::DrawMark(LPDIRECT3DDEVICE9 pDevice)
{
	VERTEX_3D aVtx[MARK_SPLIT + 2];		// 円の頂点 (中心 + 周り + 最初の点へ戻る分)

	// 最後の点はプレイヤーの中心なので、半径の分だけ下げて足元にする
	D3DXVECTOR3 center = m_vPoint.back();		// 円の中心
	center.y += MARK_OFFSET - m_fRadius;

	for (int nCnt = 0; nCnt < MARK_SPLIT + 2; nCnt++)
	{
		aVtx[nCnt].pos = center;
		aVtx[nCnt].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		aVtx[nCnt].col = MARK_COLOR;
		aVtx[nCnt].tex = D3DXVECTOR2(0.0f, 0.0f);

		// 最初の頂点は中心のまま、残りを円の周りに並べる
		if (nCnt > 0)
		{
			const float fRot = DOUBLE_PI * (nCnt - 1) / MARK_SPLIT;		// 周りの点の角度
			aVtx[nCnt].pos.x += sinf(fRot) * m_fRadius;
			aVtx[nCnt].pos.z += cosf(fRot) * m_fRadius;
		}
	}

	// 円の描画
	pDevice->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, MARK_SPLIT, aVtx, sizeof(VERTEX_3D));
}
