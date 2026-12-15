//==================================================================================
//
//  メッシュオブジェクト [object_mesh.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "object_mesh.h"
#include "manager.h"
#include "renderer.h"
#include <vector>

//==================================================================================
// コンストラクタ
//==================================================================================
CObjectMesh::CObjectMesh(int nPriority) : CObject(nPriority)
{
	m_pVtxBuff = nullptr;
	m_pIdxBuff = nullptr;
	m_pTexture = nullptr;
	D3DXMatrixIdentity(&m_mtxWorld);
	m_pos = NULL_D3DXVECTOR3;
	m_rot = NULL_D3DXVECTOR3;
	m_col = WHITE;
	m_nDivX = 0;
	m_nDivY = 0;
	m_nNumVtx = 0;
	m_nNumIdx = 0;
	m_nNumPolygon = 0;
}

//==================================================================================
// デストラクタ
//==================================================================================
CObjectMesh::~CObjectMesh()
{
}

//==================================================================================
// 初期化処理 (分割数が分からないので使わない)
//==================================================================================
HRESULT CObjectMesh::Init(void)
{
	return E_FAIL;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CObjectMesh::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, int nDivX, int nDivY)
{
	// 分割数が0以下だとポリゴンが作れないので失敗にする
	if (nDivX <= 0 || nDivY <= 0)
	{
		return E_FAIL;
	}

	// デバイスの取得
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	// 値を保存
	m_pos = pos;
	m_rot = rot;
	m_nDivX = nDivX;
	m_nDivY = nDivY;

	// 頂点数・インデックス数・ポリゴン数を求める
	// 1行ぶんのストリップは (分割X + 1) * 2 個、行のつなぎ目に縮退用のインデックスを2個足す
	m_nNumVtx = (m_nDivX + 1) * (m_nDivY + 1);
	m_nNumIdx = (m_nDivX + 1) * 2 * m_nDivY + (m_nDivY - 1) * 2;
	m_nNumPolygon = m_nNumIdx - 2;

	// 16bitインデックスで指せる頂点数を超えたら作れないので失敗にする
	if (m_nNumVtx > 65535)
	{
		return E_FAIL;
	}

	// 頂点バッファの生成
	if (FAILED(pDevice->CreateVertexBuffer(sizeof(VERTEX_3D) * m_nNumVtx,
		D3DUSAGE_WRITEONLY,
		FVF_VERTEX_3D,
		D3DPOOL_MANAGED,
		&m_pVtxBuff,
		NULL)))
	{
		return E_FAIL;
	}

	// インデックスバッファの生成
	if (FAILED(pDevice->CreateIndexBuffer(sizeof(WORD) * m_nNumIdx,
		D3DUSAGE_WRITEONLY,
		D3DFMT_INDEX16,
		D3DPOOL_MANAGED,
		&m_pIdxBuff,
		NULL)))
	{
		return E_FAIL;
	}

	//--- インデックスの設定 ---//
	WORD* pIdx = nullptr;		// インデックス情報へのポインタ

	// インデックスバッファをロックする
	m_pIdxBuff->Lock(0, 0, (void**)&pIdx, 0);

	int nCnt = 0;
	for (int nY = 0; nY < m_nDivY; nY++)
	{
		// 2行目以降は、前の行の最後と次の行の最初をつなぐ縮退ポリゴンを入れる
		if (nY > 0)
		{
			pIdx[nCnt++] = (WORD)GetVtxIdx(m_nDivX, nY);
			pIdx[nCnt++] = (WORD)GetVtxIdx(0, nY + 1);
		}

		// 下の行 → 上の行 の順に交互に並べる (時計回りが表になる)
		for (int nX = 0; nX <= m_nDivX; nX++)
		{
			pIdx[nCnt++] = (WORD)GetVtxIdx(nX, nY + 1);
			pIdx[nCnt++] = (WORD)GetVtxIdx(nX, nY);
		}
	}

	// インデックスバッファをアンロックする
	m_pIdxBuff->Unlock();

	// 派生クラスの形で頂点を書き込む
	UpdateVertex();

	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CObjectMesh::Uninit(void)
{
	// 頂点バッファの破棄
	if (m_pVtxBuff != nullptr)
	{
		m_pVtxBuff->Release();
		m_pVtxBuff = nullptr;
	}

	// インデックスバッファの破棄
	if (m_pIdxBuff != nullptr)
	{
		m_pIdxBuff->Release();
		m_pIdxBuff = nullptr;
	}

	// テクスチャは借り物なので参照だけ外す
	m_pTexture = nullptr;

	// オブジェクトを破棄
	CObject::Release();
}

//==================================================================================
// 更新処理
//==================================================================================
void CObjectMesh::Update(void)
{
}

//==================================================================================
// 描画処理
//==================================================================================
void CObjectMesh::Draw(void)
{
	// バッファが無いときは描画できないので何もしない
	if (m_pVtxBuff == nullptr || m_pIdxBuff == nullptr)
	{
		return;
	}

	// デバイスの取得
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	// ワールドマトリックスを作って設定する
	CalcWorldMatrix(&m_mtxWorld);
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	// 頂点バッファ・インデックスバッファ・頂点フォーマットを設定する
	pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_3D));
	pDevice->SetIndices(m_pIdxBuff);
	pDevice->SetFVF(FVF_VERTEX_3D);

	// テクスチャの設定
	pDevice->SetTexture(0, m_pTexture);

	// ポリゴンの描画
	pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLESTRIP, 0, 0, m_nNumVtx, 0, m_nNumPolygon);
}

//==================================================================================
// 色の設定
//==================================================================================
void CObjectMesh::SetColor(D3DXCOLOR col)
{
	// 色を保存する
	m_col = col;

	// 頂点を書き直して色を反映する
	UpdateVertex();
}

//==================================================================================
// 頂点の更新 (位置・UV・色・法線)
//==================================================================================
void CObjectMesh::UpdateVertex(void)
{
	// 頂点バッファが無いときは書き込めないので何もしない
	if (m_pVtxBuff == nullptr)
	{
		return;
	}

	//--- 位置とUVを派生クラスから受け取る ---//
	std::vector<D3DXVECTOR3> aPos(m_nNumVtx);		// 法線計算用に位置を覚えておく
	std::vector<D3DXVECTOR2> aTex(m_nNumVtx);
	std::vector<D3DXVECTOR3> aNor(m_nNumVtx, NULL_D3DXVECTOR3);

	for (int nY = 0; nY <= m_nDivY; nY++)
	{
		for (int nX = 0; nX <= m_nDivX; nX++)
		{
			int nIdx = GetVtxIdx(nX, nY);

			// 派生クラスに頂点の位置とUVを決めてもらう
			CalcVertex(nX, nY, &aPos[nIdx], &aTex[nIdx]);
		}
	}

	//--- 法線を周りの面から求める ---//
	// 1マスを U0-L1 の対角線で2枚の三角形に分け、面の法線を頂点に足していく
	for (int nY = 0; nY < m_nDivY; nY++)
	{
		for (int nX = 0; nX < m_nDivX; nX++)
		{
			int nU0 = GetVtxIdx(nX, nY);			// 上の行の左
			int nU1 = GetVtxIdx(nX + 1, nY);		// 上の行の右
			int nL0 = GetVtxIdx(nX, nY + 1);		// 下の行の左
			int nL1 = GetVtxIdx(nX + 1, nY + 1);	// 下の行の右
			D3DXVECTOR3 vec1, vec2, nor;

			// 三角形A (L0, U0, L1) の法線
			vec1 = aPos[nU0] - aPos[nL0];
			vec2 = aPos[nL1] - aPos[nL0];
			D3DXVec3Cross(&nor, &vec1, &vec2);
			aNor[nL0] += nor;
			aNor[nU0] += nor;
			aNor[nL1] += nor;

			// 三角形B (U0, U1, L1) の法線
			vec1 = aPos[nU1] - aPos[nU0];
			vec2 = aPos[nL1] - aPos[nU0];
			D3DXVec3Cross(&nor, &vec1, &vec2);
			aNor[nU0] += nor;
			aNor[nU1] += nor;
			aNor[nL1] += nor;
		}
	}

	//--- 頂点バッファへ書き込む ---//
	VERTEX_3D* pVtx = LockVtx();

	// ロックに失敗したら書き込めないので終了する
	if (pVtx == nullptr)
	{
		return;
	}

	for (int nCnt = 0; nCnt < m_nNumVtx; nCnt++)
	{
		pVtx[nCnt].pos = aPos[nCnt];
		pVtx[nCnt].tex = aTex[nCnt];
		pVtx[nCnt].col = m_col;

		// 足し合わせた法線を正規化する
		D3DXVec3Normalize(&pVtx[nCnt].nor, &aNor[nCnt]);
	}

	// 頂点バッファをアンロックする
	UnlockVtx();
}

//==================================================================================
// ワールドマトリックスの計算
//==================================================================================
void CObjectMesh::CalcWorldMatrix(D3DXMATRIX* pMtx)
{
	D3DXMATRIX mtxRot, mtxTrans;	// 計算用マトリックス

	// ワールドマトリックスの初期化
	D3DXMatrixIdentity(pMtx);

	// 向きを反映
	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixMultiply(pMtx, pMtx, &mtxRot);

	// 位置を反映
	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
	D3DXMatrixMultiply(pMtx, pMtx, &mtxTrans);
}

//==================================================================================
// 頂点バッファのロック
//==================================================================================
VERTEX_3D* CObjectMesh::LockVtx(void)
{
	VERTEX_3D* pVtx = nullptr;

	// 頂点バッファが無いときはロックできないのでnullptrを返す
	if (m_pVtxBuff == nullptr)
	{
		return nullptr;
	}

	// 頂点バッファをロックする
	if (FAILED(m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0)))
	{
		return nullptr;
	}

	return pVtx;
}

//==================================================================================
// 頂点バッファのアンロック
//==================================================================================
void CObjectMesh::UnlockVtx(void)
{
	// 頂点バッファがあるときだけアンロックする
	if (m_pVtxBuff != nullptr)
	{
		m_pVtxBuff->Unlock();
	}
}
