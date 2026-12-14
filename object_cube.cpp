//==================================================================================
//
//  箱判定をもつオブジェクト [object_cube.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object_cube.h"
#include "manager.h"
#include "game.h"
#include "objectX.h"
#include "player.h"
#include "score.h"
#include "util.h"
#include "prop.h"
#include "scene.h"

//**********************************************************************************
//	マクロ定義
//**********************************************************************************
#define CUBE_LAND_MARGIN	(5.0f)		// 前のフレームの足元が上面よりこれだけ下でも、上から来た扱いにする余裕

//==================================================================================
// コンストラクタ
//==================================================================================
CCubeObject::CCubeObject()
{
    m_nModelIdx = 0;
	m_pos = NULL_D3DXVECTOR3;		// 位置
	m_rot = NULL_D3DXVECTOR3;		// 角度
	m_size = D3DXVECTOR2(0.0f, 0.0f);
}

//==================================================================================
// デストラクタ
//==================================================================================
CCubeObject::~CCubeObject()
{
}

//==================================================================================
// 生成( 生成モデルのファイル指定 )
//==================================================================================
CCubeObject* CCubeObject::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 fSize,const char* pFileName)
{
	// インスタンス生成
	CCubeObject* pItem = new CCubeObject;

	// 初期化
	pItem->Init(pos, rot, fSize, pFileName);

	// ポインタをかえす
	return pItem;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CCubeObject::Init(void)
{
	return S_FALSE;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CCubeObject::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 fSize, const char* pFileName)
{
	// Xモデルの初期化
	CObjectX::Init(pos, rot, pFileName);

	// 位置角度の保存
	m_pos = pos;
	m_rot = rot;
	m_size = fSize;

	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CCubeObject::Uninit(void)
{
	CObjectX::Uninit();
}
//==================================================================================
// 更新処理
//==================================================================================
void CCubeObject::Update(void)
{
	// プレイヤーを取得
	CManager* pManager = CManager::GetManager();
	CScene* pScene = pManager->GetScene();
	CPlayer* pPlayer = pScene->GetPlayer();

	// 当たり判定
	if (pPlayer != nullptr)
	{
		bool bLand = false;		// 箱の上に乗ったか

		// 横の押し出しと、上に乗る判定
		CubeCollision(pPlayer->GetPPos(), pPlayer->GetPosDest(), pPlayer->GetRadius(), pPlayer->GetRadius(), &bLand);

		// 上に乗ったなら、地面に立っている扱いにする (ドリフトやジャンプ回数のため)
		if (bLand == true)
		{
			pPlayer->SetLanding();
			pPlayer->ResetJumpCount();
		}
	}
}

//==================================================================================
// 描画処理呼び出し
//==================================================================================
void CCubeObject::Draw(void)
{
	CObjectX::Draw();
}

//==================================================================================
// 当たり判定(箱)
//==================================================================================
bool CCubeObject::CubeCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRange, float fRadius, bool* pLand)
{
    // 乗っていない状態から始める
    if (pLand != nullptr)
    {
        *pLand = false;
    }

    //--- 上下の位置関係を調べる ---//
    const float top = GetTopY();						// 箱の上面の高さ
    const float bottom = GetBottomY();					// 箱の底面の高さ
    const float footY = pos->y - fRadius;				// 相手の一番下
    const float footOldY = posold.y - fRadius;			// 前のフレームの相手の一番下

    // 足元が上面より上なら、箱の上を通っているので当たらない
    if (footY >= top)
    {
        return false;
    }

    // 頭が底面より下なら、箱の下を通っているので当たらない
    if (pos->y + fRadius <= bottom)
    {
        return false;
    }

    // ボックスのサイズを、中心から各辺までの距離（半幅・半奥行き）として扱う。
    const float halfX = (m_size.x < 0.0f) ? -m_size.x : m_size.x;		// ボックス中心からX方向の端までの距離
    const float halfZ = (m_size.y < 0.0f) ? -m_size.y : m_size.y;		// ボックス中心からZ方向の端までの距離
    const float cosY = cosf(m_rot.y); // Y軸回転角のコサイン
    const float sinY = sinf(m_rot.y); // Y軸回転角のサイン

    //--- プレイヤーの中心位置を、ボックスの回転に合わせてローカル座標へ変換する。---//
    const float offsetX = pos->x - m_pos.x;								// ボックス中心からプレイヤー中心までのX距離
    const float offsetZ = pos->z - m_pos.z;								// ボックス中心からプレイヤー中心までのZ距離
    const float localX = offsetX * cosY - offsetZ * sinY;				// ボックス基準に変換したプレイヤー中心のX座標
    const float localZ = offsetX * sinY + offsetZ * cosY;				// ボックス基準に変換したプレイヤー中心のZ座標

    // ローカル座標上の矩形を回転なしとして、プレイヤー中心に最も近い点を求める。
    float closestX = localX;						// プレイヤー中心に最も近い点のX座標
    float closestZ = localZ;						// プレイヤー中心に最も近い点のZ座標
    if (closestX < -halfX) closestX = -halfX;
    if (closestX > halfX) closestX = halfX;
    if (closestZ < -halfZ) closestZ = -halfZ;
    if (closestZ > halfZ) closestZ = halfZ;

    const float dx = localX - closestX;				// 最近点からプレイヤー中心までのX距離
    const float dz = localZ - closestZ;				// 最近点からプレイヤー中心までのZ距離
    const float distSq = dx * dx + dz * dz;			// 最近点との距離の二乗
    const float rangeSq = fRange * fRange;			// プレイヤーの当たり判定半径の二乗

    if (distSq > rangeSq)
    {
        return false;
    }

    // 乗れる相手で、前のフレームは上面より上にいたなら、横に押し出さずに上面へ乗せる
    if (pLand != nullptr && footOldY >= top - CUBE_LAND_MARGIN)
    {
        pos->y = top + fRadius;
        *pLand = true;
        return true;
    }

    float correctionX = 0.0f;						// X方向の押し出し量
    float correctionZ = 0.0f;						// Z方向の押し出し量

    if (distSq > 0.0001f)
    {
        const float dist = sqrtf(distSq);			// プレイヤー中心と矩形の最近点との距離
        const float penetration = fRange - dist;	// 矩形にめり込んでいる距離
        correctionX = dx / dist * penetration;
        correctionZ = dz / dist * penetration;
    }
    else
    {
        //プレイヤー中心が矩形内にあるため、最も近い辺の外側へ押し出す量を求める。
        const float dLeft = localX + halfX;			// 左辺までの距離
        const float dRight = halfX - localX;		// 右辺までの距離
        const float dFront = localZ + halfZ;		// 手前辺までの距離
        const float dBack = halfZ - localZ;			// 奥辺までの距離
        float minDist = dLeft;						// 最も近い辺までの距離
        int direction = 0;							// 押し出す辺（0:左、1:右、2:手前、3:奥）

        if (dRight < minDist) { minDist = dRight; direction = 1; }
        if (dFront < minDist) { minDist = dFront; direction = 2; }
        if (dBack < minDist) { direction = 3; }

        switch (direction)
        {
        case 0: correctionX = -halfX - fRange - localX; break;
        case 1: correctionX = halfX + fRange - localX; break;
        case 2: correctionZ = -halfZ - fRange - localZ; break;
        case 3: correctionZ = halfZ + fRange - localZ; break;
        }
    }

    // ローカル座標で求めた押し出し量を、ボックスの回転に合わせてワールド座標へ戻す。
    pos->x += correctionX * cosY + correctionZ * sinY;
    pos->z += -correctionX * sinY + correctionZ * cosY;
    return true;
}
