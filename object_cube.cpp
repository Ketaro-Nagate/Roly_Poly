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
#define CORNER_LINK_INSET	(2.0f)		// 隣の箱を調べる点を、角から箱の内側へずらす距離
#define CORNER_LINK_MARGIN	(0.5f)		// 隣の箱の中にあるとみなす余裕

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

	// プレイヤーがいるときだけ、箱から押し出す
	if (pPlayer != nullptr)
	{
		CubeCollision(pPlayer->GetPPos(), pPlayer->GetRadius());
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
bool CCubeObject::CubeCollision(D3DXVECTOR3* pos, float fRadius)
{
	// 押し出す位置がなければ判定しない
	if (pos == nullptr)
	{
		return false;
	}

	// 箱のサイズは中心から辺までの距離として、まず重なっているかだけ調べる
	if (!PushCircleOutOfRectXZ(m_pos, m_rot.y, m_size.x, m_size.y, *pos, fRadius, nullptr))
	{
		return false;
	}

	// 重なったときだけ、つなぎ目の角が隣の箱で隠れているか調べる
	RECT_CORNER_LINK link;
	GetCornerLink(&link, fRadius);

	D3DXVECTOR3 push(0.0f, 0.0f, 0.0f);	// 押し出し量

	// 隠れた角は面として扱い、押し出す量を求める
	PushCircleOutOfRectXZ(m_pos, m_rot.y, m_size.x, m_size.y, *pos, fRadius, &push, &link);

	// めり込んだ分だけプレイヤーを押し戻す
	pos->x += push.x;
	pos->z += push.z;
	return true;
}

//==================================================================================
// XZ平面で点が箱の中にあるか
//==================================================================================
bool CCubeObject::ContainsPointXZ(const D3DXVECTOR3 pos, const float fMargin)
{
	const float cosY = cosf(m_rot.y);			// Y軸回転角のコサイン
	const float sinY = sinf(m_rot.y);			// Y軸回転角のサイン

	// 点を箱の回転に合わせてローカル座標へ変換する
	const float offsetX = pos.x - m_pos.x;
	const float offsetZ = pos.z - m_pos.z;
	const float localX = offsetX * cosY - offsetZ * sinY;
	const float localZ = offsetX * sinY + offsetZ * cosY;

	// 箱の範囲（中心から辺までの距離）に余裕を足した中にあるか
	return fabsf(localX) <= fabsf(m_size.x) + fMargin && fabsf(localZ) <= fabsf(m_size.y) + fMargin;
}

//==================================================================================
// 4つの角が隣の箱で隠れているか調べる
// 角から外へ少し進んだ点が別の箱の中にあれば、その向きは隣の箱でふさがっている
//==================================================================================
void CCubeObject::GetCornerLink(RECT_CORNER_LINK* pLink, const float fRadius)
{
	// 結果の入れ先がなければ何もしない
	if (pLink == nullptr)
	{
		return;
	}

	// まずは全部の角を「隠れていない」にしておく
	for (int nCnt = 0; nCnt < 4; nCnt++)
	{
		pLink->abAlongX[nCnt] = false;
		pLink->abAlongZ[nCnt] = false;
	}

	// 配置した箱の一覧を取得する
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());

	// ゲームシーン以外では隣を調べない
	if (pGame == nullptr || pGame->GetProp() == nullptr)
	{
		return;
	}

	const std::vector<CCubeObject*>& vpCube = pGame->GetProp()->GetCubeList();

	const float halfX = fabsf(m_size.x);							// 中心からX方向の端までの距離
	const float halfZ = fabsf(m_size.y);							// 中心からZ方向の端までの距離
	const float insetX = (halfX * 0.5f < CORNER_LINK_INSET) ? halfX * 0.5f : CORNER_LINK_INSET;	// 角からX方向に内側へずらす距離（薄い箱では半分まで）
	const float insetZ = (halfZ * 0.5f < CORNER_LINK_INSET) ? halfZ * 0.5f : CORNER_LINK_INSET;	// 角からZ方向に内側へずらす距離（薄い箱では半分まで）
	const float probe = fRadius * 2.0f;								// 角から外へ調べる距離（円が通れない隙間まで）
	const float cosY = cosf(m_rot.y);								// Y軸回転角のコサイン
	const float sinY = sinf(m_rot.y);								// Y軸回転角のサイン

	for (int nCorner = 0; nCorner < 4; nCorner++)
	{
		const float signX = (nCorner & 1) ? 1.0f : -1.0f;			// 角のX側の向き
		const float signZ = (nCorner & 2) ? 1.0f : -1.0f;			// 角のZ側の向き

		// 角からX方向・Z方向へ外に出た点を、ローカル座標で決める
		const float aLocalX[2] = { signX * (halfX + probe), signX * (halfX - insetX) };
		const float aLocalZ[2] = { signZ * (halfZ - insetZ), signZ * (halfZ + probe) };

		for (int nAxis = 0; nAxis < 2; nAxis++)
		{
			// ローカル座標の点をワールド座標へ戻す
			const D3DXVECTOR3 point(
				m_pos.x + aLocalX[nAxis] * cosY + aLocalZ[nAxis] * sinY,
				m_pos.y,
				m_pos.z - aLocalX[nAxis] * sinY + aLocalZ[nAxis] * cosY);

			bool bLinked = false;	// その点が別の箱の中にあるか

			for (size_t nCnt = 0; nCnt < vpCube.size(); nCnt++)
			{
				CCubeObject* pCube = vpCube[nCnt];

				// 自分自身、空の要素、破棄待ちの箱は調べない
				if (pCube == this || pCube == nullptr || pCube->IsDead()) continue;

				// 点が隣の箱の中にあれば、この向きはふさがっている
				if (pCube->ContainsPointXZ(point, CORNER_LINK_MARGIN))
				{
					bLinked = true;
					break;
				}
			}

			// 調べた向きごとに結果を保存する
			if (nAxis == 0)
			{
				pLink->abAlongX[nCorner] = bLinked;
			}
			else
			{
				pLink->abAlongZ[nCorner] = bLinked;
			}
		}
	}
}
#if 0

	bool bInside = false;		// 内側にいるか

	// 箱の内外判定
	if (pos->x + fRange >= m_pos.x - m_size.x && pos->x - fRange <= m_pos.x + m_size.x &&
		pos->z + fRange >= m_pos.z - m_size.y && pos->z - fRange <= m_pos.z + m_size.y)
	{// 内側にいる
		bInside = true;
	}

	// 押し返す向きの判定
	if (bInside == true)
	{
		if (posold.x - fRange >= m_pos.x + m_size.x)		// 右
		{
			//pos->x = posold.x;
			pos->x = m_pos.x + m_size.x + fRange;
		}

		if (posold.x + fRange <= m_pos.x - m_size.x)	// 左
		{
			//pos->x = posold.x;
			pos->x = m_pos.x - m_size.x - fRange;
		}

		if (posold.z - fRange >= m_pos.z + m_size.y)	// 奥
		{
			//pos->z = posold.z;
			pos->z = m_pos.z + m_size.y + fRange;
		}
		
		if (posold.z + fRange <= m_pos.z - m_size.y)	// 手前
		{
			//pos->z = posold.z;
			pos->z = m_pos.z - m_size.y - fRange;
		}

		return true;
	}

	// 接触しなかった
	return false;
#endif
