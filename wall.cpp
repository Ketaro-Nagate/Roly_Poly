//==================================================================================
//
//  壁 [wall.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "main.h"
#include "wall.h"
#include "manager.h"
#include "player.h"
#include "input.h"
#include "util.h"

//==================================================================================
// コンストラクタ
//==================================================================================
CWall::CWall()
{
    m_nTexIdx = 0;
	m_pos = NULL_D3DXVECTOR3;
	m_rot = NULL_D3DXVECTOR3;
	m_vecNor = NULL_D3DXVECTOR3;
	m_fHeight = 0.0f;
	m_fWidth = 0.0f;
}

//==================================================================================
// デストラクタ
//==================================================================================
CWall::~CWall()
{
}

//==================================================================================
// 生成(テクスチャ指定)
//==================================================================================
CWall* CWall::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 size, LPDIRECT3DTEXTURE9 texture)
{
	// インスタンス生成
	CWall *pWall = new CWall;

	// 初期化
	pWall->Init(pos, rot, size, texture);

	// ポインタを返す
	return pWall;
}

//==================================================================================
// 初期化(テクスチャ指定)
//==================================================================================
HRESULT CWall::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 size, LPDIRECT3DTEXTURE9 texture)
{
	// 3Dオブジェクトの初期化処理
	if (CObject3D::InitWall(pos, rot, size, texture) == S_OK)
	{
		// 情報保存
		m_pos = pos;
		m_rot = rot;
		m_fHeight = size.y / 2.0f;
		m_fWidth = size.x / 2.0f;
		return S_OK;
	}

	return S_FALSE;
}

//==================================================================================
// 終了処理
//==================================================================================
void CWall::uninit(void)
{
	// 3Dオブジェクトの終了処理
	CObject3D::Uninit();
}

//==================================================================================
// 更新
//==================================================================================
void CWall::Update(void)
{
	CObject3D::Update();

	// マネージャーから必要な情報を取得
	CManager* pManager = CManager::GetManager();
	CScene* pScene = pManager->GetScene();
	CPlayer* pPlayer = pScene->GetPlayer();
	CInputKeyboard *pKey = pManager->GetInputKeyboard();

	// 1・2キーで壁を回転させ、法線を計算し直す(デバッグ用)
	// ※ VisualStudioでは DEBUG ではなく _DEBUG が定義されるため、現状このブロックはコンパイルされない
#ifdef DEBUG
	if (pKey->GetPress(DIK_1))
	{
		m_rot.y += 0.01f;
		D3DXVECTOR3 v0, v1;

		v0.x = (m_pos.x - m_fWidth * cosf(-m_rot.y));
		v0.y = 0.0f;
		v0.z = (m_pos.z - m_fWidth * sinf(-m_rot.y));

		v1.x = (m_pos.x + m_fWidth * cosf(-m_rot.y));
		v1.y = 0.0f;
		v1.z = (m_pos.z + m_fWidth * sinf(-m_rot.y));

		D3DXVECTOR3 vecline = v1 - v0;

		m_vecNor = D3DXVECTOR3(vecline.z, 0.0f, -vecline.x);
		m_vecNor = VectorNormalize(m_vecNor);
	}

	if (pKey->GetPress(DIK_2))
	{
		m_rot.y -= 0.01f;
		D3DXVECTOR3 v0, v1;

		v0.x = (m_pos.x - m_fWidth * cosf(-m_rot.y));
		v0.y = 0.0f;
		v0.z = (m_pos.z - m_fWidth * sinf(-m_rot.y));

		v1.x = (m_pos.x + m_fWidth * cosf(-m_rot.y));
		v1.y = 0.0f;
		v1.z = (m_pos.z + m_fWidth * sinf(-m_rot.y));

		D3DXVECTOR3 vecline = v1 - v0;

		m_vecNor = D3DXVECTOR3(vecline.z, 0.0f, -vecline.x);
		m_vecNor = VectorNormalize(m_vecNor);
	}
#endif // DEBUG

	// プレイヤーがいるときだけ、壁から押し出す
	if (pPlayer != nullptr)
	{
		Collision(pPlayer->GetPPos(), pPlayer->GetRadius());
	}

}

//==================================================================================
// 描画
//==================================================================================
void CWall::Draw(void)
{
	CObject3D::Draw();
}

//==================================================================================
// 当たり判定
// 壁を厚み0の回転付き線分として扱い、どの角度の壁でも円を押し出す
//==================================================================================
bool CWall::Collision(D3DXVECTOR3* pos, float fRadius)
{
	// 押し出す位置がなければ判定しない
	if (pos == nullptr)
	{
		return false;
	}

	// 壁の上下の端より外にいれば当たらない（壁は位置を中心に上下へ広がる）
	if (pos->y + fRadius < m_pos.y - m_fHeight || pos->y - fRadius > m_pos.y + m_fHeight)
	{
		return false;
	}

	D3DXVECTOR3 push;	// 押し出し量

	// 壁の幅方向を矩形のX、奥行きを0として、円を押し出す量を求める
	if (!PushCircleOutOfRectXZ(m_pos, m_rot.y, m_fWidth, 0.0f, *pos, fRadius, &push))
	{
		return false;
	}

	// めり込んだ分だけ押し戻す
	pos->x += push.x;
	pos->z += push.z;
	return true;
}