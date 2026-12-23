//==================================================================================
//
//  プレイヤー [player.cpp]
//  Author : NAGATE
//
//==================================================================================
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "player.h"
#include "object2D.h"
#include "DebugProc.h"
#include "manager.h"
#include "renderer.h"
#include "objectX.h"
#include "util.h"
#include "effect.h"
#include <cmath>
#include "effect_model.h"
#include "particle_model.h"
#include "particle.h"
#include "texture.h"
#include "enemy.h"
#include "game.h"
#include "sound.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define CONTROL_1					// WADは向きと移動を同時に担当する
//#undef  CONTROL_1

#define QUATERNION					// クォータニオンで動かす
#define SPEED			(0.5f)		// 移動速度
#define SENSITIVITY		(0.04f)		// 回転慣性
#define ROTATION_SPEED	(0.5f)		// 回転速度
#define RADIUS			(25.0f)		// 半径
#define NUM_LIGHT		(3)			// ライトの数
#define MAX_FIELD_RANGE	(10000.0f)	// 移動範囲
#define JUMP_HEIGHT		(50.0f)		// ジャンプ高さ
#define MOVEY_INERTIA	(0.5f)		// Y軸慣性
#define GRAVITY D3DXVECTOR3(0.0f, 7.0f, 0.0f)		// 重力
#define MAX_JUMP		(2)			// 着地までに何回までジャンプ出来るか
#define GAMEEND_TIME	(240)		// 死亡カウント開始から遷移までの時間
#define LAUNCH_TURN_MIN		(3.0f)		// 飛ばされた横の勢いがこれ以上なら、飛ぶ方向へ向きを変える (真上に近いときは変えない)
#define AIR_SPEED_RATE		(0.1f)		// 空中でWを押したときの速さの割合 (地上の速さに掛ける、0で空中では進めない)
#define LAUNCH_AIR_DECAY	(0.96f)		// 飛ばされた横の勢いが、空中で1フレームごとに残る割合
#define LAUNCH_LAND_DECAY	(0.6f)		// 飛ばされた横の勢いが、着地中に1フレームごとに残る割合
#define MOVEY_DECAY		(0.2f)		// 縦の勢いが、1フレームごとに弱まる割合

#define TURN_SPEED			(0.05f)		// 通常時、止まっているときにA/Dで向きを変える速さ
#define TURN_SPEED_FAST		(0.015f)	// 通常時、全速で転がっているときにA/Dで向きを変える速さ (速いほど曲がりにくい)
#define STEER_ROT			(0.0f)		// 通常時、Wを押している間にA/Dで進む向きを左右にずらせる最大の角度 (0でずらさない)
#define STEER_FOLLOW		(0.1f)		// 進む向きのずれが目標に近づく速さ (A/Dを離すとまっすぐに戻る)
#define DRIFT_TURN_SPEED	(0.01f)		// ドリフト中の旋回速度 (自動でドリフト方向に曲がる)
#define GRIP_FOLLOW			(0.3f)		// 通常時、進む向きが顔の向きに追いつく速さ
#define DRIFT_TURN_TIGHT	(0.032f)	// ドリフト中に内側へ入力したときの旋回速度 (きつく曲がる)
#define DRIFT_TURN_LOOSE	(0.008f)	// ドリフト中に外側へ入力したときの旋回速度 (ゆるく曲がる、0より大きく)
#define DRIFT_SPEED_RATE	(0.8f)		// ドリフト中の速さの割合 (通常の速さに掛ける)
#define DRIFT_FOLLOW		(0.04f)		// ドリフト中、進む向きが顔の向きに追いつく速さ (小さいほど滑る)
#define DRIFT_RAMP_FRAME	(10)		// ドリフトに入ってから角度が付ききるまでの時間 (フレーム)
#define DRIFT_EXIT_FOLLOW	(0.12f)		// ドリフト後の立ち上がり中、進む向きがカメラの方向に追いつく速さ
#define DRIFT_EXIT_FRAME	(20)		// ドリフト後の立ち上がりの長さ (フレーム)

#define DRIFT_BOOST_MIN		(30)		// 加速するのに必要なドリフト時間 (フレーム)
#define DRIFT_BOOST_FULL	(120)		// 加速が最大になるドリフト時間 (フレーム)
#define DRIFT_BOOST_MAX		(0.4f)		// ドリフト後の最大加速量 (回転量に加算)

#define DRIFT_PARTICLE_SIZE		(5.0f)		// ドリフトの火花の太さ
#define DRIFT_PARTICLE_LIFE		(20)		// ドリフトの火花の寿命 (フレーム)
#define DRIFT_PARTICLE_NUM		(6)			// ドリフトの火花を1フレームに出す数
#define DRIFT_PARTICLE_SPEED	(4.5f)		// ドリフトの火花が飛び散る速さ
#define DRIFT_PARTICLE_GRAVITY	(0.3f)		// ドリフトの火花にかかる重力
#define DRIFT_PARTICLE_STRETCH	(3.0f)		// ドリフトの火花が進む向きに伸びる長さ (移動量に掛ける)
#define DRIFT_PARTICLE_RANDOM	(0.6f)		// ドリフトの火花の速さ・太さ・寿命のばらつき (0.0～1.0)
#define DRIFT_PARTICLE_TRAIL	(0.3f)		// 火花が進行方向の後ろへ流れる割合
#define DRIFT_COL_NONE		D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.6f)	// 加速しない長さの火花の色
#define DRIFT_COL_BOOST		D3DXCOLOR(1.0f, 0.5f, 0.1f, 1.0f)	// 加速する長さの火花の色
#define DRIFT_COL_FULL		D3DXCOLOR(0.3f, 0.6f, 1.0f, 1.0f)	// 加速が最大の火花の色
#define DRIFT_SOUND_FADE		(8)			// ドリフトをやめたとき、ドリフト音を消すフレーム数

//**********************************************************************************
//グローバル変数
//**********************************************************************************

//==================================================================================
// ドリフトの効き具合 (入り始め0.0 → DRIFT_RAMP_FRAMEで1.0、途中は滑らかに増える)
//==================================================================================
static float CalcDriftRate(int nDriftCount)
{
	float fRate = (float)nDriftCount / (float)DRIFT_RAMP_FRAME;

	// 時間が経ったら最大で止める
	if (fRate > 1.0f)
	{
		fRate = 1.0f;
	}

	// 始めと終わりがなめらかになるように曲線にする
	return fRate * fRate * (3.0f - 2.0f * fRate);
}

//==================================================================================
// コンストラクタ
//==================================================================================
CPlayer::CPlayer()
{
	//--- メンバ変数初期化 ---//
	m_fValueRot = 0.0f;
	m_pos = NULL_D3DXVECTOR3;
	m_move = NULL_D3DXVECTOR3;
	m_moveDirection = NULL_D3DXVECTOR3;
	m_posDest = NULL_D3DXVECTOR3;
	m_posStart = NULL_D3DXVECTOR3;
	m_rotStart = NULL_D3DXVECTOR3;
	m_vecAxis = NULL_D3DXVECTOR3;
	memset(m_aTexture, NULL, sizeof(m_aTexture));
	m_fSensitivity = SENSITIVITY;
	m_fRotationSpeed = ROTATION_SPEED;
	m_fRadius = RADIUS;
	m_vGravity = GRAVITY;
	m_bGravity = true;
	m_bRun = false;
	m_nCntJump = 0;

	m_rot = NULL_D3DXVECTOR3;
	m_rotDest = NULL_D3DXVECTOR3;

	m_pOrbit = nullptr;
	m_Particle = nullptr;
	m_pKiller = nullptr;
	m_state = STATE_NONE;
	m_bControl = true;
	m_nDeathCount = 0;
	m_fRotMove = 0.0f;
	m_bDrift = false;
	m_bDriftSound = false;
	m_nDriftCount = 0;
	m_nDriftDir = 0;
	m_nExitCount = 0;
	m_fSteerRot = 0.0f;
	m_bLanding = false;
	m_bLandingNext = false;
	m_nCntDriftBoost = 0;
	m_nCntBounce = 0;
	m_bLaunchAir = false;
	m_bLaunchLock = false;
	m_bLaunchUp = false;
	m_nCntItem = 0;
	m_moveLaunch = NULL_D3DXVECTOR3;
	m_pDriftParticle = nullptr;
}

//==================================================================================
// デストラクタ
//==================================================================================
CPlayer::~CPlayer()
{

}

//==================================================================================
// プレイヤー生成
//==================================================================================
CPlayer* CPlayer::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot)
{
	// インスタンス生成
	CPlayer *pPlayer = new CPlayer;

	// 初期化
	pPlayer->Init(pos, rot);

	// ポインタを返す
	return pPlayer;
}

//==================================================================================
// プレイヤー生成 (引数なし)
//==================================================================================
CPlayer *CPlayer::Create(void)
{
	// インスタンス生成
	CPlayer *pPlayer = new CPlayer;

	// 初期化
	pPlayer->Init();

	// ポインタを返す
	return pPlayer;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CPlayer::Init(void)
{
	// デバイスを取得
	CManager *pManager = CManager::GetManager();
	CRenderer *pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	// Xファイル読み込み
	D3DXLoadMeshFromX("data\\MODEL\\player.x",
		D3DXMESH_SYSTEMMEM,
		pDevice,
		NULL,
		&m_pBuffMat,
		NULL,
		&m_dwNumMat,
		&m_pMesh);

	D3DXMATERIAL *pMat;

	//マテリアルデータへのポインタを取得
	pMat = (D3DXMATERIAL *)m_pBuffMat->GetBufferPointer();

	for (int nCntMdl = 0; nCntMdl < (int)m_dwNumMat && nCntMdl < MAX_XTEXTURE; nCntMdl++)
	{//テクスチャファイルを読み込む
		if (pMat[nCntMdl].pTextureFilename != NULL)
		{//テクスチャファイルが存在する
			D3DXCreateTextureFromFile(pDevice, pMat[nCntMdl].pTextureFilename, &m_aTexture[nCntMdl]);
		}

	}

	D3DXMatrixIdentity(&m_mtxRot);

	//========= 初期位置設定 =========//
	m_pos.y += 30.0f;
	m_pos.z -= 3390.0f;
	m_rot.y = D3DX_PI;;
	m_rotDest = m_rot;
	m_fRotMove = m_rot.y;

	// やり直すときに戻る場所として覚えておく
	m_posStart = m_pos;
	m_rotStart = m_rot;

	// オービット生成
	if (m_pOrbit == nullptr)
	{
		m_pOrbit = COrbit::Create(&m_pos, 10.0f, 10.0f, BLUE, D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f), 2, 0);
	}

	return S_OK;
}

//==================================================================================
// 初期化 ( 位置 / 角度を指定 )
//==================================================================================
HRESULT CPlayer::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot)
{
	// デバイスを取得
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	// Xファイル読み込み
	D3DXLoadMeshFromX("data\\MODEL\\player.x",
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

	for (int nCntMdl = 0; nCntMdl < (int)m_dwNumMat && nCntMdl < MAX_XTEXTURE; nCntMdl++)
	{//テクスチャファイルを読み込む
		if (pMat[nCntMdl].pTextureFilename != NULL)
		{//テクスチャファイルが存在する
			D3DXCreateTextureFromFile(pDevice, pMat[nCntMdl].pTextureFilename, &m_aTexture[nCntMdl]);
		}

	}

	D3DXMatrixIdentity(&m_mtxRot);

	//========= 初期位置設定 =========//
	m_pos = pos;
	m_rot = rot;;
	m_fRotMove = m_rot.y;

	// やり直すときに戻る場所として覚えておく
	m_posStart = m_pos;
	m_rotStart = m_rot;

	// オービット生成
	if (m_pOrbit == nullptr)
	{
		m_pOrbit = COrbit::Create(&m_pos, 10.0f, 10.0f, BLUE, D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f), 2, 0);
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CPlayer::Uninit(void)
{
	// メッシュ破棄
	if (m_pMesh != nullptr)
	{
		m_pMesh->Release();
		m_pMesh = nullptr;
	}

	// マテリアルの破棄
	if (m_pBuffMat != nullptr)
	{
		m_pBuffMat->Release();
		m_pBuffMat = nullptr;
	}

	for (int nCnt = 0; nCnt < MAX_XTEXTURE; nCnt++)
	{
		if (m_aTexture[nCnt] != nullptr)
		{
			m_aTexture[nCnt]->Release();
			m_aTexture[nCnt] = nullptr;
		}
	}

	// オービットの破棄
	if (m_pOrbit != nullptr)
	{
		m_pOrbit->Uninit();
		m_pOrbit = nullptr;
	}

	// パーティクルの破棄
	if (m_Particle != nullptr)
	{
		m_Particle->Uninit();
		m_Particle = nullptr;
	}

	// ドリフト音が鳴っていれば止める
	StopDriftSound();

	// ドリフトのパーティクルは自分の位置を参照しているので、先に破棄する
	if (m_pDriftParticle != nullptr)
	{
		m_pDriftParticle->Uninit();
		m_pDriftParticle = nullptr;
	}

	CObject::Release();
}

//==================================================================================
// 更新
//==================================================================================
void CPlayer::Update(void)
{
	CManager *pManager = CManager::GetManager();
	CDebugProc *pDebugProc = pManager->GetDebugProc();
	
	CInputKeyboard *pKey = pManager->GetInputKeyboard();
	CInputMouse *pMouse = pManager->GetInputMouse();
	CCamera *pCamera = pManager->GetCamera();

	// 位置保存
	m_posDest = m_pos;

	// 床や足場から届いた着地の知らせを受け取り、次の知らせを待つ
	// (床・花弁の更新がプレイヤーより先でも後でも、1フレーム以内に反映される)
	m_bLanding = m_bLandingNext;
	m_bLandingNext = false;

	// 着地したら、飛ばされて飛んでいる状態を終える
	if (m_bLanding == true)
	{
		m_bLaunchAir = false;
		m_bLaunchLock = false;		// Wで進めるように戻す
		m_bLaunchUp = false;
	}

	// 重力負荷
	if(m_bGravity)m_pos -= m_vGravity;

	//==========================//
	//--- プレイヤー操作処理 ---//
	bool bMove = false;			// 移動キーが押されたか
	if (m_bControl == true)
	{// 操作権確認
		bMove = Control(pKey, pMouse, pCamera);
	}
	else
	{
		// 操作できない間はドリフトを解除する
		m_bDrift = false;
		m_nDriftCount = 0;
		m_nDriftDir = 0;
		m_nExitCount = 0;
		m_fSteerRot = 0.0f;
	}

	//==========================//
	//--- モデル回転量設定 ---//
	if (bMove == true)
	{// 目標回転速度に近づける
		float fTargetSpeed = m_fRotationSpeed;

		// ドリフト中は目標の速さを下げて、少しずつ減速させる
		if (m_bDrift == true)
		{
			fTargetSpeed *= DRIFT_SPEED_RATE;
		}

		// 空中では少ししか進めないように、目標の速さを大きく下げる
		if (m_bLanding == false)
		{
			fTargetSpeed *= AIR_SPEED_RATE;
		}

		m_fValueRot += (fTargetSpeed - m_fValueRot) * m_fSensitivity;
	}
	if (bMove == false)
	{// 0に近づける
		m_fValueRot += (0.0f - m_fValueRot) * m_fSensitivity;
	}

	//==========================//
	//-------- 移動処理 --------//
	Move();

	//==========================//
	//--- ドリフトのパーティクル ---//
	UpdateDriftParticle();

	// ドリフト中だけドリフト音を鳴らす
	UpdateDriftSound();

	//==========================//
	//------- 死亡時処理 -------//
	if (m_state == STATE_DEATH)
	{
		DeadProcessing();
	}

	// 操作できるときだけ、回転速度・感度を調整する
	// (配置モード中はR/F/T/Gをモデルの回転に使うので、ここでは反応させない)
	if (m_bControl == true)
	{
		// 回転速度の操作
		if (pKey->GetTrigger(DIK_R))
		{
			m_fRotationSpeed += 0.01;
		}
		else if (pKey->GetTrigger(DIK_F))
		{
			m_fRotationSpeed -= 0.01;
		}

		// 回転感度の操作
		if (pKey->GetTrigger(DIK_T))
		{
			m_fSensitivity += 0.001;
		}
		else if (pKey->GetTrigger(DIK_G))
		{
			m_fSensitivity -= 0.001;
		}
	}

	// プレイヤーを操作しているときだけ、プレイヤーの状態と操作を表示する
	// (配置モード・カメラ操作モードでは使わないので出さない)
	if (m_bControl == true)
	{
		pDebugProc->PrintDebug("[プレイヤー] 位置 X:%.1f Y:%.1f Z:%.1f  移動量 X:%.1f Y:%.1f Z:%.1f\n", m_pos.x, m_pos.y, m_pos.z, m_move.x, m_move.y, m_move.z);
		pDebugProc->PrintDebug("[プレイヤー] 回転量:%.3f  回転速度:%.2f (R+ / F-)  回転感性:%.3f (T+ / G-)\n", m_fValueRot, m_fRotationSpeed, m_fSensitivity);
		pDebugProc->PrintDebug("[プレイヤー] 着地中:%d  ドリフト中:%d  時間:%d\n", m_bLanding, m_bDrift, m_nDriftCount);
		pDebugProc->PrintDebug("[操作] W 前進 / A・D 向きを変える (W中は進む向きも少しずれる) /←→↑↓ カメラ / SPACE ブレーキ / W + A・D + SPACE ドリフト (W + SPACE で継続、離すと加速)\n");
	}

	//========================
	// 強制床処理
	if (m_pos.y <= -10.0f)
	{
		m_pos.y = -10.0f;
		m_move.y += 50.0f;

		// 強制床に触れたときも地面に立っている扱いにする
		SetLanding();
	}
}

//==================================================================================
// 描画
//==================================================================================
void CPlayer::Draw(void)
{
	//--- デバイスを取得 ---//
	CManager *pManager = CManager::GetManager();
	CRenderer *pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	D3DXMATRIX mtxRot, mtxTrans, mtxScl;	// 計算用マトリックス
	D3DXMATERIAL *pMat;						// マテリアルデータへのポインタ
	D3DMATERIAL9 matDef;					// 現在のマテリアル保存用

	//--- ワールドマトリックスの初期化 ---//
	D3DXMatrixIdentity(&m_mtxWorld);

	//--- スケーリング ---//
	D3DXMatrixScaling(&mtxScl, 2.0f, 2.0f, 2.0f);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxScl);

	// クォータニオンを使用していない時、使用
#ifndef QUATERNION
	////--- 向きを反映 ---//
	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);
#endif // !QUATERNION

	// 回転軸における指定の回転軸からクォータニオンを作成
	D3DXQuaternionRotationAxis(&m_quat, &m_vecAxis, m_fValueRot);

	// クォータニオンから回転マトリックスを作成
	D3DXMatrixRotationQuaternion(&mtxRot, &m_quat);
	D3DXMatrixMultiply(&m_mtxRot, &m_mtxRot, &mtxRot);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &m_mtxRot);

	//--- 位置を反映---//
	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	//--- ワールドマトリックスの設定 ---//
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	//--- 現在のマテリアルを取得 ---//
	pDevice->GetMaterial(&matDef);

	//--- マテリアルデータへのポインタを取得 ---//
	pMat = (D3DXMATERIAL *)m_pBuffMat->GetBufferPointer();

	for (int nCntMat = 0; nCntMat < (int)m_dwNumMat; nCntMat++)
	{
		// マテリアルの設定
		pDevice->SetMaterial(&pMat[nCntMat].MatD3D);

		// マテリアルに対応したテクスチャを設定
		if (nCntMat < MAX_XTEXTURE && m_aTexture[nCntMat] != NULL)
		{
			// テクスチャの設定
			pDevice->SetTexture(0, m_aTexture[nCntMat]);
		}
		else
		{
			pDevice->SetTexture(0, NULL);
		}

		// モデル(パーツ)の描画
		m_pMesh->DrawSubset(nCntMat);
	}

	//--- 保存していたマテリアルを戻す ---//
	pDevice->SetMaterial(&matDef);

}

//==================================================================================
// 操作 (Sキー削除済)
//==================================================================================
bool CPlayer::Control(CInputKeyboard *pkey, CInputMouse *pMouse, CCamera *pCamera)
{
	CManager* pManager = CManager::GetManager();
	float fCamRotY = pManager->GetCamera()->GetRot().y;
	bool bMove = false;		// 移動入力しているか

	//--- 入力 (キーボードとパッドのどちらでも操作できる) ---//
	bool bAccel = pkey->GetPress(DIK_W);			// 前進 (W / RT)
	bool bLeft = pkey->GetPress(DIK_A);				// 左 (A / 左スティック)
	bool bRight = pkey->GetPress(DIK_D);			// 右 (D / 左スティック)
	bool bBrake = pkey->GetPress(DIK_SPACE);		// ブレーキ・ドリフト (SPACE / LT・A)
	float fTurnInput = 0.0f;						// 向きを変える強さ (-1.0:左 〜 1.0:右)

	// Aで左、Dで右 (両方押したら打ち消し合う)
	if (bLeft == true)
	{
		fTurnInput -= 1.0f;
	}
	if (bRight == true)
	{
		fTurnInput += 1.0f;
	}

	CInputJoypad* pPad = pManager->GetInputJoypad();

	// パッドがあれば、パッドの入力も合わせる
	if (pPad != nullptr)
	{
		const float fStickX = pPad->GetLeftStick().x;		// 左スティックの左右の傾き

		// RTで前進、LTかAでブレーキ・ドリフト
		bAccel = bAccel || pPad->GetPressRT();
		bBrake = bBrake || pPad->GetPressLT() || pPad->GetPress(JOYKEY_A);

		// ドリフトの操作では、ある程度倒したらA/Dを押したのと同じ扱いにする
		bLeft = bLeft || fStickX <= -JOYPAD_STICK_DIGITAL;
		bRight = bRight || fStickX >= JOYPAD_STICK_DIGITAL;

		// 普段の旋回は倒した分だけ曲がる (キーと合わせても全力を超えないようにする)
		fTurnInput += fStickX;
		fTurnInput = max(-1.0f, min(1.0f, fTurnInput));
	}

//=== WADで向きの変更と移動を同時に行う ===//
#ifndef CONTROL_1
	//--- プレイヤー移動 ---//
	if (bAccel)
	{
		if (bLeft)
		{// WA
			m_rotDest.y = RotCorrection(D3DX_PI * 0.75f + fCamRotY);
		}
		else if (bRight)
		{// WD
			m_rotDest.y = RotCorrection(D3DX_PI * -0.75f + fCamRotY);
		}
		else
		{// W
			m_rotDest.y = RotCorrection(D3DX_PI + fCamRotY);
		}
		bMove = true;			// 移動判定TRUE
	}
	else if (bLeft)
	{// A
		m_rotDest.y = RotCorrection(D3DX_PI * 0.5f + fCamRotY);
		bMove = true;			// 移動判定TRUE

	}
	else if (bRight)
	{// D
		m_rotDest.y = RotCorrection(D3DX_PI * -0.5f + fCamRotY);
		bMove = true;			// 移動判定TRUE
	}
#else
	//--- プレイヤー移動 ---//
	// Wで前進する (空中での速さはUpdateで弱める。花弁に飛ばされたら、着地するまで進めない)
	if (bAccel && m_bLaunchLock == false)
	{
		bMove = true;			// 移動判定TRUE
	}

	// ドリフト中は自動でドリフト方向に曲がり、A/Dで曲がり具合をきつく・ゆるくする
	if (m_bDrift == true)
	{
		// ドリフト方向のキーが内側、逆のキーが外側
		bool bIn = (m_nDriftDir < 0) ? bLeft : bRight;
		bool bOut = (m_nDriftDir < 0) ? bRight : bLeft;
		float fTurn = DRIFT_TURN_SPEED;

		// 内側だけ押しているなら、きつく曲がる
		if (bIn == true && bOut == false)
		{
			fTurn = DRIFT_TURN_TIGHT;
		}
		// 外側だけ押しているなら、ゆるく曲がる (逆には曲がらない)
		else if (bOut == true && bIn == false)
		{
			fTurn = DRIFT_TURN_LOOSE;
		}


		// ドリフト方向へ向きを変える (左は-、右は+、入り始めは弱く徐々に強く)
		m_rotDest.y += fTurn * (float)m_nDriftDir * CalcDriftRate(m_nDriftCount);
	}
#endif // !CONTROL_1

	//--- 進む向きのずれ ---//
	// Wで進んでいる間は、向きを変えるのに加えて進む向きも少し左右にずらす
	float fSteerDest = 0.0f;		// 何も押していなければまっすぐ

	// ドリフトしていないときにWで進んでいる間だけ、A/Dの入力を受け付ける (ドリフト中のA/Dはドリフトの操作)
	if (m_bDrift == false && bAccel)
	{
		// 左は-、右は+へ、入力の強さに合わせてずらす
		fSteerDest += STEER_ROT * fTurnInput;
	}

	// ドリフトしていなければ、Wを押していてもいなくてもA/Dで向きそのものを変える (ドリフト中のA/Dはドリフトの操作)
	if (m_bDrift == false)
	{
		// 今の転がる速さが全速の何割か (0.0:止まっている 〜 1.0:全速)
		float fSpeedRate = 0.0f;

		// 全速が0以下だと割り算できないので、そのときは止まっている扱いにする
		if (m_fRotationSpeed > 0.0f)
		{
			fSpeedRate = fabsf(m_fValueRot) / m_fRotationSpeed;
		}

		// ドリフト後の加速で全速を超えても、全速と同じ曲がりにくさで止める
		if (fSpeedRate > 1.0f)
		{
			fSpeedRate = 1.0f;
		}

		// 速いほど旋回をゆるくする (止まっているときTURN_SPEED → 全速でTURN_SPEED_FAST)
		float fTurn = TURN_SPEED + (TURN_SPEED_FAST - TURN_SPEED) * fSpeedRate;

		// 左は-、右は+へ、入力の強さに合わせて向きを変える
		m_rotDest.y += fTurn * fTurnInput;
	}

	// 急に曲がらないよう、少しずつ目標のずれへ近づける
	m_fSteerRot += (fSteerDest - m_fSteerRot) * STEER_FOLLOW;

	//--- ドリフト ---//
	bool bDriftInput = false;

	// ドリフト中は W + SPACE を押している間続ける (A/Dは離してもよい)
	if (m_bDrift == true)
	{
		bDriftInput = bAccel && bBrake;
	}
	// ドリフトしていなければ、W + (A か D) + SPACE で始める
	else
	{
		bDriftInput = bAccel && (bLeft || bRight) && bBrake;
	}

	// 浮いているときはドリフトを使えない
	if (m_bLanding == false)
	{
		// ドリフト中に浮いたら、加速なしでドリフトをやめる
		if (m_bDrift == true)
		{
			m_bDrift = false;
			m_nDriftCount = 0;
			m_nDriftDir = 0;
		}

		bDriftInput = false;
	}

	// ドリフトの入力があれば、ドリフトを始める・続ける
	if (bDriftInput == true)
	{
		// ドリフトを始めた瞬間に押していた向きを、ドリフト方向として覚える
		if (m_bDrift == false)
		{
			// Dだけ押していれば右、それ以外は左にドリフトする
			if (bRight && !bLeft)
			{
				m_nDriftDir = 1;
			}
			else
			{
				m_nDriftDir = -1;
			}

			// 普段の旋回で目標角度が先に進みすぎていると入った瞬間に角度が付きすぎるので、今の向きから始める
			m_rotDest.y = m_rot.y;
		}

		m_bDrift = true;
		m_nDriftCount++;
	}
	else
	{
		// ドリフトをやめた瞬間なら、続けた時間に応じて加速する
		if (m_bDrift == true)
		{
			// ドリフト終了時の加速
			DriftBoost();
		}

		m_bDrift = false;
		m_nDriftCount = 0;
		m_nDriftDir = 0;

		//========= ブレーキ =========//
		// ドリフトしていないときのSPACEはブレーキにする
		if (bBrake)
		{
			m_fValueRot += (0.0f - m_fValueRot) * m_fSensitivity;
		}
	}

	// 目標角度正規化
	RotCorrection(&m_rotDest);

	return bMove;
}

//==================================================================================
// 行動範囲制限
//==================================================================================
void CPlayer::MotionRange(void)
{
	if (m_pos.x + m_fRadius >= MAX_FIELD_RANGE)
	{
		m_pos.x = MAX_FIELD_RANGE - m_fRadius;
	}

	if (m_pos.x - m_fRadius <= -MAX_FIELD_RANGE)
	{
		m_pos.x = -MAX_FIELD_RANGE + m_fRadius;
	}

	if (m_pos.z + m_fRadius >= MAX_FIELD_RANGE)
	{
		m_pos.z = MAX_FIELD_RANGE - m_fRadius;
	}

	if (m_pos.z - m_fRadius <= -MAX_FIELD_RANGE)
	{
		m_pos.z = -MAX_FIELD_RANGE + m_fRadius;
	}
}

//==================================================================================
// 始動処理
//==================================================================================
void CPlayer::Move(void)
{
	//==========================//
	//--- 移動 / 感性設定 ---//
	// 移動量設定
	float fMove = (m_fValueRot / DOUBLE_PI) * (m_fRadius * DOUBLE_PI);	// 移動量

	// ドリフト中は進む向きがゆっくり追いつくので、横に滑りながら曲がる
	float fFollow = GRIP_FOLLOW;
	if (m_bDrift == true)
	{
		// 入り始めはグリップに近く、徐々にドリフトの滑りへ変える
		float fRate = CalcDriftRate(m_nDriftCount);
		fFollow = GRIP_FOLLOW + (DRIFT_FOLLOW - GRIP_FOLLOW) * fRate;

		// ドリフトし直したら立ち上がりは終わり
		m_nExitCount = 0;
	}
	// ドリフト後の立ち上がり中は、弧を描くようにゆっくり進む向きを合わせる
	else if (m_nExitCount > 0)
	{
		fFollow = DRIFT_EXIT_FOLLOW;
		m_nExitCount--;
	}

	// 進む向きを顔の向き (A/Dでずらした分を足す) に近づける
	m_fRotMove = RotFollow(RotCorrection(m_rot.y + m_fSteerRot), m_fRotMove, fFollow);

	// 進む向きに移動量を設定
	m_move.x = fMove * -sinf(m_fRotMove);
	m_move.z = fMove * -cosf(m_fRotMove);
	m_move.y += (0.0f - m_move.y) * MOVEY_DECAY;

	// 移動方向設定
	D3DXVECTOR3 NormalizeMove = VectorNormalize(m_move);

	// ドリフト中は、移動はそのままで、モデルだけ曲がりたい向きへ転がす
	if (m_bDrift == true)
	{
		// 回転量が負なら逆向きに転がっているので、向きも合わせる
		float fSign = 1.0f;
		if (fMove < 0.0f)
		{
			fSign = -1.0f;
		}

		// 進む向きから曲がりたい向き (目標角度) へ、入り始めは少しだけ・徐々に大きく転がる向きを寄せる
		float fRollRot = m_fRotMove + RotCorrection(m_rotDest.y - m_fRotMove) * CalcDriftRate(m_nDriftCount);
		NormalizeMove = D3DXVECTOR3(-sinf(fRollRot) * fSign, 0.0f, -cosf(fRollRot) * fSign);
	}

	m_vecAxis.x = NormalizeMove.z;
	m_vecAxis.z = -NormalizeMove.x;

	//==================================//
	// 移動しているかテスト
	if (std::abs(m_move.x) + std::abs(m_move.z) > 0.01f)
	{
		// 移動確認・真
		m_bRun = true;
	}
	else
	{
		// 移動確認・偽
		m_bRun = false;
	}

	// 補正確度を求める
	float fRotDiff = RotCorrection(m_rotDest.y - m_rot.y);

	// 角度補正
	if (fRotDiff >= D3DX_PI / 1.05f || fRotDiff <= -D3DX_PI / 1.05f)
	{
		// 角度差が180度以上なら即座に変更
		m_rot.y = m_rotDest.y;
		m_fValueRot *= -1.0f;

		// 回転量を反転して同じ方向へ進み続けるので、進む向きも合わせる
		m_fRotMove = m_rot.y;
	}
	else
	{
		// それ以外は徐々に近づける
		m_rot.y = RotFollow(m_rotDest.y, m_rot.y, 0.03f);
	}

	//--- 移動 ---//
	m_pos += m_move;

	// 花弁などに飛ばされた横の勢いで動かす (転がる移動とは別に足す)
	m_pos += m_moveLaunch;

	// 横の勢いを弱める (空中ではゆっくり、着地したらすぐ止まるように)
	m_moveLaunch *= (m_bLanding == true) ? LAUNCH_LAND_DECAY : LAUNCH_AIR_DECAY;

	// ほとんど止まったら0にする
	if (D3DXVec3LengthSq(&m_moveLaunch) < 0.01f)
	{
		m_moveLaunch = NULL_D3DXVECTOR3;
	}
}

//==================================================================================
// 飛ばされた後の動きを1フレーム分だけ進める (花弁の予測線で使う)
// 転がる移動は入れない。Update・Moveの重力と勢いの弱まり方を変えたら、ここも合わせる
//==================================================================================
void CPlayer::StepLaunch(D3DXVECTOR3* pPos, float* pMoveY, D3DXVECTOR3* pLaunch, bool bLanding)
{
	// 重力で下げる
	*pPos -= GRAVITY;

	// 縦の勢いを弱めてから、縦と横の勢いで動かす
	*pMoveY += (0.0f - *pMoveY) * MOVEY_DECAY;
	pPos->y += *pMoveY;
	*pPos += *pLaunch;

	// 横の勢いを弱める (空中ではゆっくり、着地したらすぐ止まる)
	*pLaunch *= (bLanding == true) ? LAUNCH_LAND_DECAY : LAUNCH_AIR_DECAY;

	// ほとんど止まったら0にする
	if (D3DXVec3LengthSq(pLaunch) < 0.01f)
	{
		*pLaunch = NULL_D3DXVECTOR3;
	}
}

//==================================================================================
// ドリフト終了時の加速 (長くドリフトするほど強く加速する)
//==================================================================================
void CPlayer::DriftBoost(void)
{
	// 短いドリフトでは加速しない
	if (m_nDriftCount < DRIFT_BOOST_MIN)
	{
		return;
	}

	// ドリフト時間から加速の割合を求める (最大1.0)
	float fRate = (float)m_nDriftCount / (float)DRIFT_BOOST_FULL;
	if (fRate > 1.0f)
	{
		fRate = 1.0f;
	}

	// 加速を出した回数を数える (チュートリアルのクリア判定に使う)
	m_nCntDriftBoost++;

	// サウンドがあれば、加速する音を鳴らす
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->Play(CSound::LABEL_SE_DRIFT_BOOST);
	}

	//--- 加速する向きをカメラの向いている方向にする ---//
	CCamera* pCamera = CManager::GetManager()->GetCamera();

	// 向きをカメラの方向にして、立ち上がりで進む向きを合わせる
	// カメラがあれば、その見ている方向へ向きを揃える
	if (pCamera != nullptr)
	{
		// カメラは自分の後ろから前を見ているので、カメラの角度の反対がプレイヤーの向き
		float fRot = RotCorrection(pCamera->GetViewRot() + D3DX_PI);

		// 逆向きに転がっていたなら、実際に進んでいる向きは反対なので進む向きも反対にする
		if (m_fValueRot < 0.0f)
		{
			m_fRotMove = RotCorrection(m_fRotMove + D3DX_PI);
		}

		// 向きを揃えるので、逆向きに転がっていた分は正の向きに直す
		m_fValueRot = fabsf(m_fValueRot);

		// 顔の向きと目標の向きだけカメラの方向にし、進む向きは立ち上がりの間に少しずつ合わせる
		m_rot.y = fRot;
		m_rotDest.y = fRot;
		m_nExitCount = DRIFT_EXIT_FRAME;

		// カメラのドリフト分のずれは向きに含めたので、ずれを解除する
		pCamera->ResetDriftRot();
	}

	// 回転量が負なら逆向きに転がっているので、加速も同じ向きに足す
	float fSign = 1.0f;
	if (m_fValueRot < 0.0f)
	{
		fSign = -1.0f;
	}

	// 回転量に加算する (Updateで通常の速度へ徐々に戻る)
	m_fValueRot += DRIFT_BOOST_MAX * fRate * fSign;
}

//==================================================================================
// ドリフトのパーティクル更新 (ドリフト中だけ足元から火花を出す)
//==================================================================================
void CPlayer::UpdateDriftParticle(void)
{
	// まだ無ければ、出さない状態でパーティクルを作っておく
	if (m_pDriftParticle == nullptr)
	{
		// パーティクルの生成 (寿命は下でフレーム指定するので仮に1秒、色は寿命までに透明にする)
		m_pDriftParticle = CParticle::Create(&m_pos, DRIFT_PARTICLE_SIZE, DRIFT_PARTICLE_SIZE, DRIFT_COL_NONE, D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f), 1, CTexture::TEX_SPARK);

		// 足元から少しだけ跳ねて落ちる、小さくなって消える火花にする
		m_pDriftParticle->SetEmit(false);
		m_pDriftParticle->SetLifeFrame(DRIFT_PARTICLE_LIFE);
		m_pDriftParticle->SetEmitNum(DRIFT_PARTICLE_NUM);
		m_pDriftParticle->SetSpeed(DRIFT_PARTICLE_SPEED);
		m_pDriftParticle->SetGravity(DRIFT_PARTICLE_GRAVITY);
		m_pDriftParticle->SetShrink(true);
		m_pDriftParticle->SetStretch(DRIFT_PARTICLE_STRETCH);
		m_pDriftParticle->SetRandom(DRIFT_PARTICLE_RANDOM);
		m_pDriftParticle->SetOffset(D3DXVECTOR3(0.0f, -m_fRadius * 0.9f, 0.0f));
	}

	// ドリフト中だけ出す
	m_pDriftParticle->SetEmit(m_bDrift);

	// ドリフトしていなければ色や流れを変える必要が無い
	if (m_bDrift == false)
	{
		return;
	}

	// 進行方向の後ろへ流す
	m_pDriftParticle->SetBaseMove(D3DXVECTOR3(-m_move.x, 0.0f, -m_move.z) * DRIFT_PARTICLE_TRAIL);

	// ドリフト時間で色を変えて、加速の強さが分かるようにする
	if (m_nDriftCount >= DRIFT_BOOST_FULL)
	{
		// 加速が最大
		m_pDriftParticle->SetColor(DRIFT_COL_FULL);
	}
	else if (m_nDriftCount >= DRIFT_BOOST_MIN)
	{
		// 加速する
		m_pDriftParticle->SetColor(DRIFT_COL_BOOST);
	}
	else
	{
		// まだ加速しない
		m_pDriftParticle->SetColor(DRIFT_COL_NONE);
	}
}

//==================================================================================
// 操作できるかの切り替え (操作できなくなったら、ドリフト音もすぐ止める)
//==================================================================================
void CPlayer::SwitchControl(bool bControl)
{
	m_bControl = bControl;

	// 捕まったときなどは画面が止まって更新されないので、ここでドリフト音を止める
	if (bControl == false)
	{
		StopDriftSound();
	}
}

//==================================================================================
// ドリフト中だけドリフト音を鳴らす
//==================================================================================
void CPlayer::UpdateDriftSound(void)
{
	// ドリフトを始めたら、ドリフト音をループで鳴らし始める
	if (m_bDrift == true && m_bDriftSound == false)
	{
		CSound* pSound = CManager::GetManager()->GetSound();

		// サウンドがあれば鳴らす
		if (pSound != nullptr)
		{
			pSound->PlayLoop(CSound::LABEL_SE_DRIFT);
		}

		m_bDriftSound = true;
	}
	// ドリフトをやめたら、ドリフト音を少しずつ消す
	else if (m_bDrift == false && m_bDriftSound == true)
	{
		CSound* pSound = CManager::GetManager()->GetSound();

		// サウンドがあれば消す
		if (pSound != nullptr)
		{
			pSound->StopLoop(CSound::LABEL_SE_DRIFT, DRIFT_SOUND_FADE);
		}

		m_bDriftSound = false;
	}
}

//==================================================================================
// ドリフト音を止める (鳴らしていなければ何もしない)
//==================================================================================
void CPlayer::StopDriftSound(void)
{
	// ドリフト音を鳴らしていなければ止めるものが無い
	if (m_bDriftSound == false)
	{
		return;
	}

	CSound* pSound = CManager::GetManager()->GetSound();

	// サウンドがあれば、すぐ止める
	if (pSound != nullptr)
	{
		pSound->StopLoop(CSound::LABEL_SE_DRIFT);
	}

	m_bDriftSound = false;
}

//==================================================================================
// 死亡時処理
//==================================================================================
void CPlayer::DeadProcessing(void)
{
	if (m_pKiller != nullptr)
	{// 殺された相手が登録済みか
		// キラーの位置を取得
		D3DXVECTOR3* pKPos = m_pKiller->GetPosition();

		// 連れていかれる
		m_pos = *pKPos;
		m_pos.y -= m_fRadius;

		// 死亡カウント
		m_nDeathCount++;

		// カウント終了でスタート地点からやり直し
		if (m_nDeathCount > GAMEEND_TIME)
		{
			CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());	// ゲームシーンへのポインタ

			// ゲームシーンのときだけ、暗転してスタート地点に戻すよう頼む
			if (pGame != nullptr)
			{
				pGame->RequestRespawn();
			}
		}
	}
}

//==================================================================================
// スタート地点に戻し、動きと状態を最初に戻す (モデルは読み直さない)
//==================================================================================
void CPlayer::Respawn(void)
{
	//--- 位置と向き ---//
	m_pos = m_posStart;
	m_posDest = m_posStart;
	m_rot = m_rotStart;
	m_rotDest = m_rotStart;
	m_fRotMove = m_rotStart.y;

	//--- 動き ---//
	// 転がる勢い・飛ばされた勢いを無くす
	m_move = NULL_D3DXVECTOR3;
	m_moveLaunch = NULL_D3DXVECTOR3;
	m_vecAxis = NULL_D3DXVECTOR3;
	m_fValueRot = 0.0f;
	m_fSteerRot = 0.0f;
	m_bRun = false;
	m_nCntJump = 0;

	// 転がって傾いたモデルを元の姿勢に戻す
	D3DXMatrixIdentity(&m_mtxRot);

	// 着地の判定をやり直す
	m_bLanding = false;
	m_bLandingNext = false;
	m_bLaunchAir = false;
	m_bLaunchLock = false;
	m_bLaunchUp = false;

	//--- ドリフト ---//
	// ドリフト音が鳴っていれば止めて、ドリフトをやめる
	StopDriftSound();
	m_bDrift = false;
	m_nDriftCount = 0;
	m_nDriftDir = 0;
	m_nExitCount = 0;

	//--- 状態 ---//
	// 捕まえた敵を忘れて、生きている状態に戻す
	m_pKiller = nullptr;
	m_nDeathCount = 0;
	m_state = STATE_NONE;
}

//==================================================================================
// 指定した勢いで飛ばす (花弁などから呼ぶ)
//==================================================================================
void CPlayer::Bounce(D3DXVECTOR3 move)
{
	// 上向きの勢いを入れる (毎フレーム重力と減衰で弱まっていく)
	m_move.y = move.y;

	// 横の勢いを入れる (転がる移動は毎フレーム作り直されるので、別の移動量として持つ)
	m_moveLaunch = D3DXVECTOR3(move.x, 0.0f, move.z);

	// 横に飛ばされるなら、飛ぶ方向へ向きを変える (ほぼ真上に飛ぶときは今の向きのまま)
	if (D3DXVec3Length(&m_moveLaunch) >= LAUNCH_TURN_MIN)
	{
		// 角度0で-Z方向へ進むので、符号を反対にして角度を求める
		float fRot = atan2f(-move.x, -move.z);

		// 逆向きに転がっていたなら、実際に進んでいる向きを保ったまま正の回転に直す
		if (m_fValueRot < 0.0f)
		{
			m_fRotMove = RotCorrection(m_fRotMove + D3DX_PI);
			m_fValueRot = -m_fValueRot;
		}

		// 顔の向きと目標の向きを飛ぶ方向にする (着地後もそのままWで進めるように)
		m_rot.y = fRot;
		m_rotDest.y = fRot;

		// カメラがあれば、飛ぶ方向の後ろへ回り込ませる
		CCamera* pCamera = CManager::GetManager()->GetCamera();
		if (pCamera != nullptr)
		{
			pCamera->TurnToLaunch(fRot);
		}
	}

	// 跳んだ瞬間から浮いている扱いにする
	m_bLanding = false;
	m_bLandingNext = false;

	// 着地するまで、飛ばされて飛んでいる状態にする (カメラを引くのに使う)
	m_bLaunchAir = true;

	// 飛ばされたら、着地するまでWで進めないようにする
	// (着地せずに続けてほぼ真上へ飛んだときは、同じ花弁で跳ね続けて抜け出せなくなるので、少しだけ進めるようにする)
	bool bLaunchUp = (D3DXVec3Length(&m_moveLaunch) < LAUNCH_TURN_MIN);		// 今回ほぼ真上に飛ぶか
	m_bLaunchLock = !(bLaunchUp == true && m_bLaunchUp == true);
	m_bLaunchUp = bLaunchUp;

	// 飛ばされた回数を数える (チュートリアルのクリア判定に使う)
	m_nCntBounce++;
}

//==================================================================================
// ドリフトの溜め段階 (火花の色と同じ区切り。カメラの演出に使う)
//==================================================================================
int CPlayer::GetDriftStage(void)
{
	// ドリフトしていなければ段階なし
	if (m_bDrift == false)
	{
		return 0;
	}

	// 加速が最大になる長さまで溜めた
	if (m_nDriftCount >= DRIFT_BOOST_FULL)
	{
		return 3;
	}

	// 加速する長さまで溜めた
	if (m_nDriftCount >= DRIFT_BOOST_MIN)
	{
		return 2;
	}

	// まだ加速しない長さ
	return 1;
}

//==================================================================================
// ドリフト後の加速が残っている割合 (通常の速さを超えている分を、最大の加速量で割る)
//==================================================================================
float CPlayer::GetBoostRate(void)
{
	// 通常の速さを超えている分が、ドリフト後の加速で増えた分
	float fRate = (fabsf(m_fValueRot) - m_fRotationSpeed) / DRIFT_BOOST_MAX;

	// 通常の速さ以下なら加速していない
	if (fRate < 0.0f)
	{
		fRate = 0.0f;
	}
	// 最大を超えないようにする
	else if (fRate > 1.0f)
	{
		fRate = 1.0f;
	}

	return fRate;
}