//==================================================================================
//
//	3Dモデル[objectX.cpp]
//
//==================================================================================
//==================================================================================
//	ファイルインクルード
//==================================================
#include "objectX.h"
#include "main.h"
#include "manager.h"
#include "renderer.h"
#include "texture.h"

//==================================================
//	マクロ定義
//==================================================

//==================================================
//	構造体
//==================================================

//==================================================================================
// コンストラクタ
//==================================================================================
CObjectX::CObjectX()
{
	m_pos = NULL_D3DXVECTOR3;
	m_rot = NULL_D3DXVECTOR3;
	m_pBuffMat = NULL;
	m_dwNumMat = NULL;
	m_pMesh = NULL;
	m_bScaling = false;
	m_fAlpha = 1.0f;
	m_bOcclusion = true;
	m_Scaling = D3DXVECTOR3(1.0f, 1.0f, 1.0f);
	m_vtxMin = NULL_D3DXVECTOR3;
	m_vtxMax = NULL_D3DXVECTOR3;
}

//==================================================================================
// デストラクタ
//==================================================================================
CObjectX::~CObjectX()
{
	
}

//==================================================================================
// 生成
//==================================================================================
CObjectX* CObjectX::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot)
{
	// オブジェクト3Dの作成
	CObjectX* pObjectX = new CObjectX;

	// 引数の座標を代入
	pObjectX->SetPos(pos);

	// 初期化
	pObjectX->Init();

	return pObjectX;

	//--- 生成に失敗 ---/
	return NULL;
}

//==================================================================================
// 生成( オーバーロード )
//==================================================================================
CObjectX* CObjectX::Create(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot, const char* pFileName)
{
	// オブジェクト3Dの作成
	CObjectX* pObjectX = new CObjectX;

	// 初期化
	pObjectX->Init(pos, rot, pFileName);

	return pObjectX;

	//--- 生成に失敗 ---/
	return NULL;
}

//==================================================================================
//	3Dモデルの初期化
//==================================================================================
HRESULT CObjectX::Init(void)
{
	// デバイスを取得
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	// Xファイル読み込み
	D3DXLoadMeshFromX("data\\MODEL\\airplane000.x",
					D3DXMESH_SYSTEMMEM,
					pDevice,
					NULL,
					&m_pBuffMat,
					NULL,
					&m_dwNumMat,
					&m_pMesh);

	D3DXMATERIAL* pMat;

	//マテリアルデータへのポインタを取得
	pMat = (D3DXMATERIAL*)m_pBuffMat->GetBufferPointer();

	for (int nCntMdl = 0; nCntMdl < m_dwNumMat; nCntMdl++)
	{//テクスチャファイルを読み込む
		if (pMat[nCntMdl].pTextureFilename != NULL)
		{//テクスチャファイルが存在する
			//D3DXCreateTextureFromFile(pDevice, pMat[nCntMdl].pTextureFilename, &m_aTexture[nCntMdl]); 
			m_vnTexIdx.push_back(pManager->GetTexture()->Register(pMat[nCntMdl].pTextureFilename));
		}
		else
		{
			m_vnTexIdx.push_back(-1);
		}

	}

	// 半透明判定に使う、モデルを囲む箱を求める
	ComputeBoundingBox();

	return S_OK;
}

//==================================================================================
//	3Dモデルの初期化( オーバーロード )
//==================================================================================
HRESULT CObjectX::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, const char* pFileName)
{
	m_pos = pos;
	m_rot = rot;

	// デバイスを取得
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	// Xファイル読み込み
	D3DXLoadMeshFromX(pFileName,
		D3DXMESH_SYSTEMMEM,
		pDevice,
		NULL,
		&m_pBuffMat,
		NULL,
		&m_dwNumMat,
		&m_pMesh);

	D3DXMATERIAL* pMat;

	//マテリアルデータへのポインタを取得
	pMat = (D3DXMATERIAL*)m_pBuffMat->GetBufferPointer();

	for (int nCntMdl = 0; nCntMdl < m_dwNumMat; nCntMdl++)
	{//テクスチャファイルを読み込む
		if (pMat[nCntMdl].pTextureFilename != NULL)
		{//テクスチャファイルが存在する
			m_vnTexIdx.push_back(pManager->GetTexture()->Register(pMat[nCntMdl].pTextureFilename));
		}
		else
		{
			m_vnTexIdx.push_back(-1);
		}
	}

	// 半透明判定に使う、モデルを囲む箱を求める
	ComputeBoundingBox();

	return S_OK;
}

//==================================================================================
//	3Dモデルの終了処理
//==================================================================================
void CObjectX::Uninit(void)
{
	// メッシュ破棄
	if (m_pMesh != NULL)
	{
		m_pMesh->Release();
		m_pMesh = NULL;
	}

	// マテリアルの破棄
	if (m_pBuffMat != NULL)
	{
		m_pBuffMat->Release();
		m_pBuffMat = NULL;
	}

	CObject::Release();
}

//==================================================================================
//	3Dモデルの更新処理
//==================================================================================
void CObjectX::Update(void)
{

}
//==================================================================================
// モデルの一番下と一番上のワールドYを求める (X・Z軸の傾きも入れる)
//==================================================================================
void CObjectX::GetRangeY(float* pBottom, float* pTop)
{
	const D3DXVECTOR3 scale = (m_bScaling == true) ? m_Scaling : D3DXVECTOR3(1.0f, 1.0f, 1.0f);	// モデルの倍率
	D3DXMATRIX mtxRot;		// モデルの回転
	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);

	// モデルを囲む箱の8つの角を回し、一番下と一番上を調べる
	for (int nCnt = 0; nCnt < 8; nCnt++)
	{
		const float x = ((nCnt & 1) ? m_vtxMax.x : m_vtxMin.x) * scale.x;	// 角のX
		const float y = ((nCnt & 2) ? m_vtxMax.y : m_vtxMin.y) * scale.y;	// 角のY
		const float z = ((nCnt & 4) ? m_vtxMax.z : m_vtxMin.z) * scale.z;	// 角のZ
		const float worldY = m_pos.y + x * mtxRot._12 + y * mtxRot._22 + z * mtxRot._32;	// 回した後のワールドY

		// 最初の角か、今までより下・上なら更新する
		if (nCnt == 0 || worldY < *pBottom) *pBottom = worldY;
		if (nCnt == 0 || worldY > *pTop) *pTop = worldY;
	}
}

//==================================================================================
//	3Dモデルの描画処理
//==================================================================================
void CObjectX::Draw(void)
{
	// Alphaが0なら描画を省略し、深度バッファにも影響させない。
	if (m_fAlpha <= 0.0f) return;

	if (m_bScaling == false)
	{
		// デバイスを取得
		CManager* pManager = CManager::GetManager();
		CRenderer* pRenderer = pManager->GetRenderer();
		LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();
		CTexture* pTexture = pManager->GetTexture();

		// 半透明モデルの描画中だけ深度書き込みを止め、元の設定を保存する。
		DWORD dwZWriteEnable = TRUE;
		const bool bTransparent = (m_fAlpha < 1.0f);
		if (bTransparent)
		{
			pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &dwZWriteEnable);
			pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		}

		D3DXMATRIX mtxRot, mtxTrans;	// 計算用マトリックス
		D3DMATERIAL9 matDef;			// 現在のマテリアル保存用
		D3DXMATERIAL* pMat;				// マテリアルデータへのポインタ

		// ワールドマトリックスの初期化
		D3DXMatrixIdentity(&m_mtxWorld);

		//法線の正規化
		pDevice->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);

		// 向きを反映
		D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
		D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

		// 位置を反映
		D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
		D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

		// ワールドマトリックスの設定
		pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

		// 現在のマテリアルを取得
		pDevice->GetMaterial(&matDef);

		// マテリアルデータへのポインタを取得
		pMat = (D3DXMATERIAL*)m_pBuffMat->GetBufferPointer();

		for (int nCntMat = 0; nCntMat < (int)m_dwNumMat; nCntMat++)
		{
			// マテリアルの設定
			D3DMATERIAL9 material = pMat[nCntMat].MatD3D;
		material.Diffuse.a *= m_fAlpha;
		pDevice->SetMaterial(&material);

			// テクスチャの設定
			if (m_vnTexIdx[nCntMat] != -1)
			{
				this;
				pDevice->SetTexture(0, pTexture->GetAddress(m_vnTexIdx[nCntMat]));
			}
			else
			{
				pDevice->SetTexture(0, NULL);

			}

			// モデル(パーツ)の描画
			m_pMesh->DrawSubset(nCntMat);
		}

		// 保存していたマテリアルを戻す
		pDevice->SetMaterial(&matDef);

		// 描画後に深度書き込み設定を元へ戻す。
		if (bTransparent) pDevice->SetRenderState(D3DRS_ZWRITEENABLE, dwZWriteEnable);
	}
	else
	{
		// サイズ変更描画
		DrawScaling(m_Scaling);
	}
}

//==================================================================================
//	3Dモデルの描画処理
//==================================================================================
void CObjectX::DrawScaling(D3DXVECTOR3 size)
{
	// Alphaが0なら描画を省略し、深度バッファにも影響させない。
	if (m_fAlpha <= 0.0f) return;

	// デバイスを取得
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();
	CTexture* pTexture = pManager->GetTexture();

	// 半透明モデルの描画中だけ深度書き込みを止め、元の設定を保存する。
	DWORD dwZWriteEnable = TRUE;
	const bool bTransparent = (m_fAlpha < 1.0f);
	if (bTransparent)
	{
		pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &dwZWriteEnable);
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	}

	D3DXMATRIX mtxRot, mtxTrans;	// 計算用マトリックス
	D3DMATERIAL9 matDef;			// 現在のマテリアル保存用
	D3DXMATERIAL* pMat;				// マテリアルデータへのポインタ

	// ワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);

	// モデルを拡縮
	D3DXMATRIX matScale;
	D3DXMatrixScaling(&matScale, size.x, size.y, size.z);
	m_mtxWorld = matScale;

	//法線の正規化
	pDevice->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);

	// 向きを反映
	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

	// 位置を反映
	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	// ワールドマトリックスの設定
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	// 現在のマテリアルを取得
	pDevice->GetMaterial(&matDef);

	// マテリアルデータへのポインタを取得
	pMat = (D3DXMATERIAL*)m_pBuffMat->GetBufferPointer();

	for (int nCntMat = 0; nCntMat < (int)m_dwNumMat; nCntMat++)
	{
		// マテリアルの設定
		D3DMATERIAL9 material = pMat[nCntMat].MatD3D;
		material.Diffuse.a *= m_fAlpha;
		pDevice->SetMaterial(&material);

		// テクスチャの設定
		if (m_vnTexIdx[nCntMat] != -1)
		{
			pDevice->SetTexture(0, pTexture->GetAddress(m_vnTexIdx[nCntMat]));
		}
		else
		{
			pDevice->SetTexture(0, NULL);

		}

		// モデル(パーツ)の描画
		m_pMesh->DrawSubset(nCntMat);
	}

	// 保存していたマテリアルを戻す
	pDevice->SetMaterial(&matDef);

	// 描画後に深度書き込み設定を元へ戻す。
	if (bTransparent) pDevice->SetRenderState(D3DRS_ZWRITEENABLE, dwZWriteEnable);
}

//==================================================================================
//	モデルを囲む箱を求める (メッシュの全頂点から最小・最大を取る)
//==================================================================================
void CObjectX::ComputeBoundingBox(void)
{
	m_vtxMin = NULL_D3DXVECTOR3;
	m_vtxMax = NULL_D3DXVECTOR3;

	// メッシュが読み込めていなければ箱は作れない
	if (m_pMesh == NULL)
	{
		return;
	}

	BYTE* pVtx = NULL;

	// 頂点を読むために頂点バッファをロックし、できなければ箱は作らない
	if (FAILED(m_pMesh->LockVertexBuffer(D3DLOCK_READONLY, (void**)&pVtx)))
	{
		return;
	}

	// 全頂点を囲む箱を求める
	D3DXComputeBoundingBox((D3DXVECTOR3*)pVtx, m_pMesh->GetNumVertices(), D3DXGetFVFVertexSize(m_pMesh->GetFVF()), &m_vtxMin, &m_vtxMax);

	// 頂点バッファのロックを解除
	m_pMesh->UnlockVertexBuffer();
}

//==================================================================================
//	線分がモデルの箱に当たっているか (fMarginだけ箱を大きくして判定する)
//==================================================================================
bool CObjectX::IsHitSegment(const D3DXVECTOR3& start, const D3DXVECTOR3& end, float fMargin)
{
	//--- 線分をモデル基準の座標に変換する ---//
	D3DXMATRIX mtxWorld, mtxRot, mtxTrans, mtxInv;

	// 描画と同じ順番 (拡縮→回転→位置) でワールドマトリックスを作る
	D3DXMatrixIdentity(&mtxWorld);

	// 拡縮して描画しているなら、拡縮も含める
	if (m_bScaling == true)
	{
		D3DXMatrixScaling(&mtxWorld, m_Scaling.x, m_Scaling.y, m_Scaling.z);
	}

	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixMultiply(&mtxWorld, &mtxWorld, &mtxRot);
	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
	D3DXMatrixMultiply(&mtxWorld, &mtxWorld, &mtxTrans);

	// 逆行列が作れなければ判定できない
	if (D3DXMatrixInverse(&mtxInv, NULL, &mtxWorld) == NULL)
	{
		return false;
	}

	// 線分の始点・終点をモデル基準に変換
	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &start, &mtxInv);
	D3DXVec3TransformCoord(&localEnd, &end, &mtxInv);

	//--- 箱と線分の交差判定 (軸ごとに線分が箱の中にいる範囲を絞り込む) ---//
	const float aStart[3] = { localStart.x, localStart.y, localStart.z };
	const float aDir[3] = { localEnd.x - localStart.x, localEnd.y - localStart.y, localEnd.z - localStart.z };
	const float aMin[3] = { m_vtxMin.x - fMargin, m_vtxMin.y - fMargin, m_vtxMin.z - fMargin };
	const float aMax[3] = { m_vtxMax.x + fMargin, m_vtxMax.y + fMargin, m_vtxMax.z + fMargin };
	float fEnter = 0.0f;		// 線分が箱に入る位置 (0が始点)
	float fExit = 1.0f;			// 線分が箱から出る位置 (1が終点)

	for (int nAxis = 0; nAxis < 3; nAxis++)
	{
		// この軸に沿って動かない線分なら、範囲の外にいた時点で当たらない
		if (fabsf(aDir[nAxis]) < 0.0001f)
		{
			// 箱の範囲外にいるなら当たらない
			if (aStart[nAxis] < aMin[nAxis] || aStart[nAxis] > aMax[nAxis])
			{
				return false;
			}
			continue;
		}

		// 箱の両面を通る位置を求める
		float fT1 = (aMin[nAxis] - aStart[nAxis]) / aDir[nAxis];
		float fT2 = (aMax[nAxis] - aStart[nAxis]) / aDir[nAxis];

		// 入る側を小さい方にそろえる
		if (fT1 > fT2)
		{
			float fTemp = fT1;
			fT1 = fT2;
			fT2 = fTemp;
		}

		// 全ての軸で箱の中にいる範囲だけ残す
		if (fT1 > fEnter)
		{
			fEnter = fT1;
		}

		// 出る位置も早い方を残す
		if (fT2 < fExit)
		{
			fExit = fT2;
		}

		// 入る前に出てしまうなら当たっていない
		if (fEnter > fExit)
		{
			return false;
		}
	}

	return true;
}