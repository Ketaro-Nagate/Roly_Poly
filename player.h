//==================================================================================
// 
// プレイヤー [player.h]
// Author : Nagate
//==================================================================================
#ifndef _PLAYER_H_
#define _PLAYER_H_

//==================================================================================
//	インクルードファイル
//==================================================================================
#include "object.h"
#include "main.h"
#include "input.h"
#include "camera.h"
#include "orbit.h"

//==================================================================================
//	マクロ定義
//==================================================================================
#define MAX_XTEXTURE (8)		//テクスチャの最大数

//==================================================================================
//	前方宣言
//==================================================================================
class CObjectX;
class CModelParticle;
class CParticle;
class CEnemy;

//==================================================
//	クラス定義
//==================================================
class CPlayer :public CObject
{
public:
	typedef enum
	{
		STATE_NONE = 0,
		STATE_DEATH,
		STATE_MAX
	}STATE;

	CPlayer();
	~CPlayer();

	HRESULT Init(void);
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	static CPlayer* Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot);
	static CPlayer *Create(void);
	bool Control(CInputKeyboard *pkey, CInputMouse *pMouse, CCamera *pCamera);
	void MotionRange(void);
	void ResetJumpCount(void) { m_nCntJump = 0; }
	void Move(void);
	void SetState(STATE setstate) { m_state = setstate; }
	void ResistKiller(CEnemy* pKiller) { m_pKiller = pKiller; }
	void DeadProcessing(void);
	void Respawn(void);					// スタート地点に戻し、動きと状態を最初に戻す (モデルは読み直さない)
	void DriftBoost(void);
	void UpdateDriftParticle(void);
	void UpdateDriftSound(void);			// ドリフト中だけドリフト音を鳴らす
	void StopDriftSound(void);			// ドリフト音を止める

	D3DXVECTOR3 GetPos(void) { return m_pos; }
	D3DXVECTOR3* GetPPos(void) { return &m_pos; }
	D3DXVECTOR3* GetRot(void) { return &m_rot; }
	D3DXVECTOR3* GetRotDest(void) { return &m_rotDest; }
	D3DXVECTOR3 GetPosDest(void) { return m_posDest; }
	float GetRadius(void) { return m_fRadius; }
	void SetPos(D3DXVECTOR3 set) { m_pos = set; }
	void SetPosY(float set) { m_pos.y = set; }
	void SetRot(D3DXVECTOR3 set) { m_rot = set; }
	void SwitchControl(bool bControl);
	STATE GetState(void) { return m_state; }
	void UseGravity(bool bUse) { m_bGravity = bUse; }
	bool IsDrift(void) { return m_bDrift; }
	void SetLanding(void) { m_bLandingNext = true; }	// 地面や足場に立ったことを知らせる (床・花弁から呼ぶ)
	bool IsLanding(void) { return m_bLanding; }			// 地面に立っているか (浮いていないか)
	bool IsLaunchAir(void) { return m_bLaunchAir; }		// 花弁などに飛ばされて、まだ着地していないか
	void Bounce(D3DXVECTOR3 move);						// 指定した勢いで飛ばす (上向き・横向き両方)
	static void StepLaunch(D3DXVECTOR3* pPos, float* pMoveY, D3DXVECTOR3* pLaunch, bool bLanding);	// 飛ばされた後の動きを1フレーム分だけ進める (花弁の予測線で使う)
	int GetDriftDir(void) { return m_nDriftDir; }
	int GetDriftStage(void);							// ドリフトの溜め段階 (0:していない / 1:加速なし / 2:加速あり / 3:加速最大)
	float GetBoostRate(void);							// ドリフト後の加速が残っている割合 (0.0:加速していない ～ 1.0:最大の加速)
	bool IsControl(void) { return m_bControl; }			// 操作できるか (配置モード・カメラ操作モード中はfalse)
	int GetDriftBoostCount(void) { return m_nCntDriftBoost; }	// ドリフト後の加速を出した回数 (チュートリアルで使う)
	int GetBounceCount(void) { return m_nCntBounce; }			// 花弁などで飛ばされた回数 (チュートリアルで使う)
	int GetItemCount(void) { return m_nCntItem; }				// アイテムを取った回数 (チュートリアルで使う)
	void AddItemCount(void) { m_nCntItem++; }					// アイテムを取ったことを知らせる (アイテムから呼ぶ)

private:
	D3DXVECTOR3 m_pos;					// 位置
	D3DXVECTOR3 m_move;					// 移動量
	D3DXVECTOR3 m_moveDirection;		// 移動方向
	D3DXVECTOR3 m_posDest;				// 位置
	D3DXVECTOR3 m_posStart;				// スタート地点の位置
	D3DXVECTOR3 m_rotStart;				// スタート地点での角度
	D3DXMATRIX m_mtxRot;				// 回転マトリックス
	D3DXQUATERNION m_quat;				// クオータニオン
	D3DXVECTOR3 m_vecAxis;				// 回転軸
	float m_fValueRot;					// 回転角(回転量)
	float m_fSensitivity;				// 回転感性
	float m_fRotationSpeed;				// 回転速度
	float m_fRadius;					// 半径
	D3DXVECTOR3 m_vGravity;				// 重力のベクトル
	bool m_bGravity;					// 重力をかけるか
	bool m_bRun;						// 移動しているか
	int m_nCntJump;						// 使用したジャンプ回数のカウント
	STATE m_state;						// 状態
	CEnemy* m_pKiller;					// 自身を殺害した敵を記憶
	bool m_bControl;					// 操作可能か
	float m_fRotMove;					// 実際に進む向き (ドリフト中は向きより遅れて曲がる)
	bool m_bDrift;						// ドリフト中か
	bool m_bDriftSound;					// ドリフト音を鳴らしているか
	int m_nDriftCount;					// ドリフトを続けているフレーム数
	int m_nDriftDir;					// ドリフト方向 (左-1 / 右1 / ドリフトしていない0)
	int m_nExitCount;					// ドリフト後の立ち上がりの残りフレーム数
	float m_fSteerRot;					// A/Dで進む向きをずらしている角度 (左- / 右+、向きそのものは変えない)
	bool m_bLanding;					// 地面に立っているか (このフレームの判定に使う)
	bool m_bLandingNext;				// 床や足場から届いた着地の知らせ (次の更新でm_bLandingへ移す)
	bool m_bLaunchAir;					// 花弁などに飛ばされて、まだ着地していないか
	bool m_bLaunchLock;			// 花弁に飛ばされて、着地するまでWで進めない状態か
	bool m_bLaunchUp;			// 最後に飛ばされたのがほぼ真上で、まだ着地していないか
	D3DXVECTOR3 m_moveLaunch;			// 花弁などに飛ばされた横の勢い (転がる移動とは別に足す)
	int m_nCntDriftBoost;				// ドリフト後の加速を出した回数
	int m_nCntBounce;					// 花弁などで飛ばされた回数
	int m_nCntItem;						// アイテムを取った回数

	D3DXVECTOR3 m_rot;					// 角度
	D3DXVECTOR3 m_rotDest;				// 目標角度
	D3DXMATRIX m_mtxWorld;				// ワールドマトリックス
	CObjectX* m_pModel;					// モデル(X)

	LPD3DXMESH m_pMesh;					// メッシュ（頂点情報）へのポインタ
	LPD3DXBUFFER m_pBuffMat;			// マテリアルへのポインタ
	DWORD m_dwNumMat;					// マテリアルの数
	LPDIRECT3DTEXTURE9 m_aTexture[MAX_XTEXTURE];	// テクスチャへのポインタ

	COrbit* m_pOrbit;					// オービット
	CModelParticle* m_Particle;			// パーティクル
	CParticle* m_pDriftParticle;		// ドリフト中に出すパーティクル
	int m_nDeathCount;					// 死亡カウント

};

#endif // !_PLAYER_H_