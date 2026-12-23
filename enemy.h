//==================================================================================
//
//   敵クラス [enemy.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _ENEMY_H_
#define _ENEMY_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CPlayer;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CEnemy :public CObject
{
public:
	CEnemy();
	~CEnemy();

	static CPlayer* GetPlayer(void);

	virtual HRESULT Init(void);
	virtual HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot);
	virtual void Uninit(void);
	virtual void Update(void);
	virtual void Draw(void);

	D3DXVECTOR3* GetPosition(void) { return &m_pos; }
	D3DXVECTOR3* GetRotation(void) { return &m_rot; }
	bool GetDead(void) { return m_bDead; }
	float GetRadius(void) { return m_fRadius; }					// 当たり判定の半径を取得
	void SetRadius(float fRadius) { m_fRadius = fRadius; }	// 当たり判定の半径を設定
	virtual D3DXVECTOR3* GetHitPosition(void) { return &m_pos; }	// 敵同士・マップのオブジェクトとの当たり判定に使う位置 (敵ごとに変えられる)
	virtual void UninitAll(void) { Uninit(); }					// 見た目の部品(モデルなど)ごと終了する (設置モードで消すとき用)
	virtual void ResetSearch(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move) { m_pos = pos; m_rot = rot; (void)move; }	// 配置した場所に戻して探索からやり直す
	virtual bool IsChasing(void) { return false; }				// プレイヤーを追いかけている最中か
	virtual void SetAlpha(float fAlpha) { (void)fAlpha; }		// 見た目の透明度を変える (設置モードの削除範囲の表示用)

protected:
	bool CollisionEnemy(void);		// 敵同士の当たり判定 (重なったら押し出す)
	bool CollisionMap(void);		// マップのオブジェクトとの当たり判定 (めり込んだら押し出す)
	bool CollisionMapChase(D3DXVECTOR3 posOld, bool bDrop);	// 追いかけている間のマップのオブジェクトとの当たり判定 (高さも見て、箱の上も通れる)

private:
	D3DXVECTOR3 m_pos;			// 位置
	D3DXVECTOR3 m_rot;			// 角度
	bool m_bDead;				// 生きているか
	float m_fRadius;			// 当たり判定の半径 (横方向の円で判定する)

};


#endif // !_ENEMY_H_