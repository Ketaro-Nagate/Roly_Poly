//==================================================================================
//
//   鳥クラス [enemy_bird.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _ENEMY_BIRD_H_
#define _ENEMY_BIRD_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "enemy.h"
#include "texture.h"
#include "objectX.h"
#include "object3D.h"

//**********************************************************************************
// マクロ定義 (設置モードのプレビューでも同じ見た目にするため、ヘッダーに置く)
//**********************************************************************************
#define BIRD_HEIGHT			(300.0f)			// 鳥が旋回する高さ
#define POLYGON_SIZE		(200.0f)			// 警告ポリゴンのサイズ
#define BIRD_MODEL_SCALE	(3.0f)				// 鳥のモデルの拡大率

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CPlayer;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CEnemyBird :public CEnemy
{
public:
	// 索敵タイプ
	typedef enum
	{
		STYPE_UTURN = 0,		// いったりきたり
		STYPE_ROTATION,			// 回る
		STYPE_BOX,				// 正方形に回る
		STYPE_MAX
	}SERCH_TYPE;

	// 状態
	typedef enum
	{
		STATE_SERCH = 0,		// 探索
		STATE_PREDATION,		// 捕食
		STATE_LEAVE,			// 去る
		STATE_RETURN,			// 追うのをやめて元の場所へ戻る
		STATE_MAX
	}STATE;

	CEnemyBird();
	~CEnemyBird();

	static CEnemyBird* Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move, int nType, int nInterval,const char* pModelFile);
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move, int nType, int nInterval, const char* pModelFile);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	
	void Search_UTurn(void);
	void Search_Rotation(void);
	void Search_Box(void);
	bool Collision(D3DXVECTOR3* Ppos, float fPRadius, D3DXVECTOR3* EPos);
	void PredationPlayer(CPlayer* pPlayer);
	D3DXVECTOR3* GetHitPosition(void) override;	// 敵同士・マップのオブジェクトとの当たり判定に使う位置 (モデルの位置)
	void UninitAll(void) override;				// モデルと警告ポリゴンごと終了する (設置モードで消すとき用)
	bool IsChasing(void) override { return m_state == STATE_PREDATION; }	// プレイヤーを追いかけている最中か
	void SetAlpha(float fAlpha) override;		// モデルの透明度を変える
	void ResetSearch(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move) override;	// 配置した場所に戻して探索からやり直す (モデルは読み直さない)

private:
	void StartTurn(float fAngle);	// 指定した角度だけ曲がり始める
	void UpdateTurn(void);			// 曲がっている途中の回転
	void SyncModelRot(void);		// モデルの向きを進んでいる向きに合わせる
	void SyncSearchPosition(void);	// 探索中、モデルと警告ポリゴンの横の位置を敵そのものの位置に合わせる
	D3DXVECTOR3 PushOutModel(void);	// モデルの位置で敵同士・マップのオブジェクトと判定して押し出す (押し出した量を返す)
	void PushOutChase(const D3DXVECTOR3* pPlayerPos, D3DXVECTOR3 posOld);	// 追いかけている間の当たり判定 (ブロックに触れていたら上昇して越える)
	void StopChase(CPlayer* pPlayer);	// 追うのをやめて、元の場所へ戻り始める
	void ReturnHome(void);			// 元の場所 (警告ポリゴンの真上) へ戻る
	bool IsOtherChasing(void);		// 自分のほかに、プレイヤーを追いかけている敵がいるか
	CObject3D* m_pWarning;	// 警告表示ポリゴンへのポインタ
	CObjectX* m_pBird;		// モデルへのポインタ
	float m_fSize;			// 警告テクスチャの大きさ(攻撃の範囲)
	float m_nRotateCount;	// モデルの回転カウント
	float m_fHitRange;		// 攻撃の範囲
	STATE m_state;			// 状態

	D3DXVECTOR3 m_offpos;	// 回るときの中心 (回り始めた位置)
	bool m_bRotationStart;	// 回り始めたか (中心を決めたか)
	float m_fRotationRadius;	// 今の回る半径 (回り始めに少しずつ広がる)
	D3DXVECTOR3 m_boxStartPos;	// 四角に回るときの始点 (回り始めた位置)
	float m_fBoxStartRot;	// 四角に回り始めたときの向き
	int m_nBoxCorner;		// 1周の中で曲がった角の数
	bool m_bBoxStart;		// 四角に回り始めたか (始点を決めたか)
	D3DXVECTOR2 m_move;		// 移動量
	int m_nMoveCount;		// 移動時間カウント
	int m_nTurnInterval;	// ターンまでの時間
	bool m_bTurn;			// Uターン中か
	bool m_bCatchBGMWait;	// 捕まえた後、画面が動き出したら連れていくBGMを流すか
	int m_nChaseCount;		// 追いかけている時間 (フレーム)
	float m_fUturnRot;		// Uターン先角度
	float m_fTurnRemain;	// 曲がり終わるまでに残っている回転量
	SERCH_TYPE m_sType;		// 探すときの動き方

};


#endif // !_ENEMY_BIRD_H_