//==================================================================================
//
//  敵クラスの処理 [enemy.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "enemy.h"
#include "manager.h"
#include "player.h"
#include "game.h"
#include "enemy_manager.h"
#include "prop.h"
#include "object_cube.h"
#include "object_ball.h"

//==================================================================================
// コンストラクタ
//==================================================================================
CEnemy::CEnemy()
{
	m_pos = NULL_D3DXVECTOR3;
	m_rot = NULL_D3DXVECTOR3;
	m_fRadius = 0.0f;
}

//==================================================================================
// デストラクタ
//==================================================================================
CEnemy::~CEnemy()
{
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CEnemy::Init(void)
{
	return S_FALSE;
}
//==================================================================================
// 初期化(オーバーロード)
//==================================================================================
HRESULT CEnemy::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot)
{
	m_pos = pos;		// 位置
	m_rot = rot;		// 角度

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CEnemy::Uninit(void)
{
	// オブジェクトの終了処理
	CObject::Release();
}

//==================================================================================
// 更新
//==================================================================================
void CEnemy::Update(void)
{

}

//==================================================================================
// 描画
//==================================================================================
void CEnemy::Draw(void)
{
}

//==================================================================================
// マネージャーからプレイヤーを取得
//==================================================================================
CPlayer* CEnemy::GetPlayer(void)
{
	CManager* pManager = CManager::GetManager();				// マネージャへのポインタ
	CGame* pGame = dynamic_cast<CGame*>(pManager->GetScene());	// ゲームシーンへのポインタ

	// ゲームシーン以外ではプレイヤーがいない
	if (pGame == nullptr)
	{
		return nullptr;
	}

	CPlayer* pPlayer = pGame->GetPlayer();						// プレイヤーへのポインタ

	// プレイヤーへのポインタを返す
	return pPlayer;
}

//==================================================================================
// 敵同士の当たり判定
// (重なっていたら自分を重なりの半分だけ押し出す。相手も同じ処理で半分押し出すので、お互いに離れる)
// 高さは見ず、横方向の円どうしで判定する
//==================================================================================
bool CEnemy::CollisionEnemy(void)
{
	// ゲームシーンを取得
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());

	// ゲームシーン以外、または敵マネージャーがないときは判定しない
	if (pGame == nullptr || pGame->GetEnemyManager() == nullptr)
	{
		return false;
	}

	// 当たり判定に使う自分の位置を取得
	D3DXVECTOR3* pPos = GetHitPosition();

	// 敵の一覧を取得
	const std::vector<CEnemy*>* pvEnemy = pGame->GetEnemyManager()->GetAllEnemy();
	bool bHit = false;

	for (CEnemy* pOther : *pvEnemy)
	{
		// 自分自身と、空の要素は判定しない
		if (pOther == nullptr || pOther == this)
		{
			continue;
		}

		// 相手から自分へのベクトル (高さは見ない)
		D3DXVECTOR3 vec = *pPos - *pOther->GetHitPosition();
		vec.y = 0.0f;
		float fLength = D3DXVec3Length(&vec);
		const float fRange = m_fRadius + pOther->GetRadius();	// 当たる距離 (半径の合計)

		// 離れていれば当たっていない
		if (fLength >= fRange)
		{
			continue;
		}

		// ぴったり同じ位置だと押し出す向きが決まらないので、アドレスの大小で左右に分ける
		if (fLength < 0.0001f)
		{
			vec = D3DXVECTOR3((this < pOther) ? 1.0f : -1.0f, 0.0f, 0.0f);
			fLength = 1.0f;
		}

		// 重なっている量の半分だけ、相手と反対向きに押し出す
		*pPos += vec / fLength * ((fRange - fLength) * 0.5f);
		bHit = true;
	}

	return bHit;
}

//==================================================================================
// マップのオブジェクト (箱・球) との当たり判定
// (めり込んでいたら外へ押し出す。高さは見ず、横方向だけで判定する)
//==================================================================================
bool CEnemy::CollisionMap(void)
{
	// ゲームシーンを取得
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());

	// ゲームシーン以外、または配置がないときは判定しない
	if (pGame == nullptr || pGame->GetProp() == nullptr)
	{
		return false;
	}

	CProp* pProp = pGame->GetProp();
	D3DXVECTOR3* pPos = GetHitPosition();		// 当たり判定に使う自分の位置
	bool bHit = false;

	//--- 箱オブジェクト ---//
	for (CCubeObject* pCube : *pProp->GetCubes())
	{
		// 空の要素は判定しない
		if (pCube == nullptr)
		{
			continue;
		}

		// 箱の判定で押し出す (箱の判定は横方向だけを見る)
		if (pCube->CubeCollision(pPos, *pPos, m_fRadius, m_fRadius))
		{
			bHit = true;
		}
	}

	//--- 球オブジェクト ---//
	for (CBallObject* pBall : *pProp->GetBalls())
	{
		// 空の要素は判定しない
		if (pBall == nullptr)
		{
			continue;
		}

		// 高さを球に合わせて判定し、横方向だけ押し出す (上下には動かさない)
		D3DXVECTOR3 pos = *pPos;
		pos.y = pBall->GetPos()->y;

		// 球の判定で押し出す
		if (pBall->BallCollision(&pos, m_fRadius))
		{
			pPos->x = pos.x;
			pPos->z = pos.z;
			bHit = true;
		}
	}

	return bHit;
}

//==================================================================================
// 追いかけている間の、マップのオブジェクト (箱・球) との当たり判定
// (高さも見て判定し、上から来たときは箱の上に乗せるので、そのまま上を通れる)
// posOld : 動く前の位置、bDrop : trueなら箱の上に乗せず横へ押し出す
// 戻り値 : 箱の横、または球に触れているか (箱の上に乗っているだけならfalse)
//==================================================================================
bool CEnemy::CollisionMapChase(D3DXVECTOR3 posOld, bool bDrop)
{
	// ゲームシーンを取得
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());

	// ゲームシーン以外、または配置がないときは判定しない
	if (pGame == nullptr || pGame->GetProp() == nullptr)
	{
		return false;
	}

	CProp* pProp = pGame->GetProp();
	D3DXVECTOR3* pPos = GetHitPosition();		// 当たり判定に使う自分の位置
	bool bTouch = false;

	//--- 箱オブジェクト ---//
	for (CCubeObject* pCube : *pProp->GetCubes())
	{
		// 空の要素は判定しない
		if (pCube == nullptr)
		{
			continue;
		}

		bool bLand = false;		// 箱の上に乗ったか

		// 箱の判定で押し出す (降りるとき以外は、上から来たら箱の上に乗せる)
		const bool bHit = pCube->CubeCollision(pPos, posOld, m_fRadius, m_fRadius, bDrop ? nullptr : &bLand);

		// 上に乗ったのではなく、横から触れていたら覚える
		if (bHit == true && bLand == false)
		{
			bTouch = true;
		}
	}

	//--- 球オブジェクト ---//
	for (CBallObject* pBall : *pProp->GetBalls())
	{
		// 空の要素は判定しない
		if (pBall == nullptr)
		{
			continue;
		}

		// 球の判定で押し出す (高さも含めて押し出すので、球の表面に沿って越えられる)
		if (pBall->BallCollision(pPos, m_fRadius))
		{
			bTouch = true;
		}
	}

	return bTouch;
}
