//==================================================================================
//
//  メッシュフィールド [mesh_field.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "mesh_field.h"
#include "manager.h"
#include "scene.h"
#include "player.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MESHFIELD_CLIMB		(50.0f)		// 1フレームで地面に吸い付ける高さ (坂を登るときの段差の許容量)

//==================================================================================
// コンストラクタ
//==================================================================================
CMeshField::CMeshField()
{
	m_size = D3DXVECTOR2(0.0f, 0.0f);
}

//==================================================================================
// デストラクタ
//==================================================================================
CMeshField::~CMeshField()
{
}

//==================================================================================
// 生成
//==================================================================================
CMeshField* CMeshField::Create(D3DXVECTOR3 pos, D3DXVECTOR2 size, int nDivX, int nDivZ, LPDIRECT3DTEXTURE9 pTex)
{
	// インスタンス生成
	CMeshField* pMeshField = new CMeshField;

	// 初期化に失敗したら破棄してnullptrを返す
	if (FAILED(pMeshField->Init(pos, size, nDivX, nDivZ, pTex)))
	{
		pMeshField->Uninit();
		return nullptr;
	}

	return pMeshField;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CMeshField::Init(D3DXVECTOR3 pos, D3DXVECTOR2 size, int nDivX, int nDivZ, LPDIRECT3DTEXTURE9 pTex)
{
	// 頂点を作る前に、CalcVertexで使う値を用意しておく
	m_size = size;

	// 分割数が正しいときだけ高さの配列を用意する (平らな状態)
	if (nDivX > 0 && nDivZ > 0)
	{
		m_aHeight.assign((nDivX + 1) * (nDivZ + 1), 0.0f);
	}

	// テクスチャを設定する
	BindTexture(pTex);

	// メッシュの初期化 (ここでバッファが作られ、頂点が書き込まれる)
	return CObjectMesh::Init(pos, NULL_D3DXVECTOR3, nDivX, nDivZ);
}

//==================================================================================
// 終了処理
//==================================================================================
void CMeshField::Uninit(void)
{
	// メッシュの終了処理
	CObjectMesh::Uninit();
}

//==================================================================================
// 更新処理
//==================================================================================
void CMeshField::Update(void)
{
	// プレイヤーを取得
	CManager* pManager = CManager::GetManager();
	CScene* pScene = pManager->GetScene();
	CPlayer* pPlayer = (pScene != nullptr) ? pScene->GetPlayer() : nullptr;

	// メッシュの更新処理
	CObjectMesh::Update();

	// プレイヤーがいて、地面に乗ったとき
	if (pPlayer != nullptr && Collision(pPlayer->GetPPos(), pPlayer->GetPosDest(), pPlayer->GetRadius()))
	{
		// ジャンプ回数を戻す
		pPlayer->ResetJumpCount();

		// 地面に立っていることをプレイヤーへ知らせる
		pPlayer->SetLanding();
	}
}

//==================================================================================
// 描画処理
//==================================================================================
void CMeshField::Draw(void)
{
	// メッシュの描画処理
	CObjectMesh::Draw();
}

//==================================================================================
// 頂点の位置とUVを決める
//==================================================================================
void CMeshField::CalcVertex(int nX, int nY, D3DXVECTOR3* pPos, D3DXVECTOR2* pTex)
{
	float fCellX = m_size.x / GetDivX();		// 1マスの横幅
	float fCellZ = m_size.y / GetDivY();		// 1マスの奥行き

	// 左奥(-X, +Z)から右手前(+X, -Z)へ並べる
	pPos->x = -m_size.x * 0.5f + fCellX * nX;
	pPos->y = GetVtxHeight(nX, nY);
	pPos->z = m_size.y * 0.5f - fCellZ * nY;

	// テクスチャは1マスに1枚ずつ繰り返す
	pTex->x = (float)nX;
	pTex->y = (float)nY;
}

//==================================================================================
// 頂点の高さを設定
//==================================================================================
void CMeshField::SetVtxHeight(int nX, int nZ, float fHeight)
{
	// 範囲外の頂点は無視する
	if (nX < 0 || nX > GetDivX() || nZ < 0 || nZ > GetDivY())
	{
		return;
	}

	// 高さを保存する
	m_aHeight[GetVtxIdx(nX, nZ)] = fHeight;

	// 頂点と法線を書き直す
	UpdateVertex();
}

//==================================================================================
// 頂点の高さを取得
//==================================================================================
float CMeshField::GetVtxHeight(int nX, int nZ) const
{
	int nIdx = GetVtxIdx(nX, nZ);

	// 範囲外の頂点は高さ0として扱う
	if (nX < 0 || nX > GetDivX() || nZ < 0 || nZ > GetDivY() || nIdx >= (int)m_aHeight.size())
	{
		return 0.0f;
	}

	return m_aHeight[nIdx];
}

//==================================================================================
// 高さ取得
//==================================================================================
bool CMeshField::GetHeight(D3DXVECTOR3 pos, float* pHeight, D3DXVECTOR3* pNor)
{
	// 分割数が無い (初期化前) なら判定できない
	if (GetDivX() <= 0 || GetDivY() <= 0)
	{
		return false;
	}

	//--- ワールド座標をフィールドのローカル座標に直す ---//
	D3DXMATRIX mtxWorld, mtxInv;
	D3DXVECTOR3 posLocal;

	// ワールドマトリックスと、その逆行列を作る
	CalcWorldMatrix(&mtxWorld);
	D3DXMatrixInverse(&mtxInv, NULL, &mtxWorld);

	// 位置をローカル座標に変換する
	D3DXVec3TransformCoord(&posLocal, &pos, &mtxInv);

	//--- どのマスの上にいるか求める ---//
	float fCellX = m_size.x / GetDivX();		// 1マスの横幅
	float fCellZ = m_size.y / GetDivY();		// 1マスの奥行き
	float fGridX = (posLocal.x + m_size.x * 0.5f) / fCellX;		// 格子で数えた横の位置
	float fGridY = (m_size.y * 0.5f - posLocal.z) / fCellZ;		// 格子で数えた縦の位置

	// フィールドの外にいるときは高さが無い
	if (fGridX < 0.0f || fGridX > (float)GetDivX() || fGridY < 0.0f || fGridY > (float)GetDivY())
	{
		return false;
	}

	// マスの番号 (右端・手前端ちょうどのときは最後のマスにする)
	int nX = min((int)fGridX, GetDivX() - 1);
	int nY = min((int)fGridY, GetDivY() - 1);

	// マスの中での割合 (0.0 ～ 1.0)
	float fRateX = fGridX - nX;
	float fRateY = fGridY - nY;

	//--- マスの4頂点の位置 ---//
	D3DXVECTOR3 posU0, posU1, posL0, posL1;
	D3DXVECTOR2 tex;		// CalcVertexの引数用 (使わない)
	CalcVertex(nX, nY, &posU0, &tex);			// 上の行の左
	CalcVertex(nX + 1, nY, &posU1, &tex);		// 上の行の右
	CalcVertex(nX, nY + 1, &posL0, &tex);		// 下の行の左
	CalcVertex(nX + 1, nY + 1, &posL1, &tex);	// 下の行の右

	//--- 乗っている三角形から高さと法線を出す ---//
	// 描画と同じく、U0-L1 の対角線でマスを分けている
	float fHeight = 0.0f;
	D3DXVECTOR3 vec1, vec2, nor;

	// 対角線より左下 (三角形A: L0, U0, L1) にいるとき
	if (fRateY >= fRateX)
	{
		fHeight = posU0.y + fRateX * (posL1.y - posL0.y) + fRateY * (posL0.y - posU0.y);
		vec1 = posU0 - posL0;
		vec2 = posL1 - posL0;
	}
	// 対角線より右上 (三角形B: U0, U1, L1) にいるとき
	else
	{
		fHeight = posU0.y + fRateX * (posU1.y - posU0.y) + fRateY * (posL1.y - posU1.y);
		vec1 = posU1 - posU0;
		vec2 = posL1 - posU0;
	}

	// ローカルの高さの点をワールド座標に戻して、高さを返す
	D3DXVECTOR3 posSurface = D3DXVECTOR3(posLocal.x, fHeight, posLocal.z);
	D3DXVec3TransformCoord(&posSurface, &posSurface, &mtxWorld);
	*pHeight = posSurface.y;

	// 法線がほしいとき
	if (pNor != nullptr)
	{
		// 面の法線を求め、ワールドの向きに直して正規化する
		D3DXVec3Cross(&nor, &vec1, &vec2);
		D3DXVec3TransformNormal(&nor, &nor, &mtxWorld);
		D3DXVec3Normalize(pNor, &nor);
	}

	return true;
}

//==================================================================================
// 当たり判定
//==================================================================================
bool CMeshField::Collision(D3DXVECTOR3* pPos, D3DXVECTOR3 posOld, float fWidth)
{
	float fHeight = 0.0f;		// 足元の地面の高さ

	// 位置が無い、またはフィールドの外にいるときは当たらない
	if (pPos == nullptr || GetHeight(*pPos, &fHeight) == false)
	{
		return false;
	}

	// 地面より下にめり込んでいて、前のフレームは地面の近く(より上)にいたとき
	// (坂を登るときは前の位置も少し下になるので、MESHFIELD_CLIMBまでは許す)
	if (pPos->y - fWidth <= fHeight && posOld.y - fWidth >= fHeight - MESHFIELD_CLIMB)
	{
		// 地面の上に乗せる
		pPos->y = fHeight + fWidth;
		return true;
	}

	return false;
}
