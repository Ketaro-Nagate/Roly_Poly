//==================================================================================
//
// カメラ[camera.cpp]
// Author : Nagate
//
//==================================================================================
//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "camera.h"
#include "input.h"
#include "manager.h"
#include "renderer.h"
#include "input.h"
#include "util.h"
#include "DebugProc.h"
#include "player.h"
#include "scene.h"
#include "game.h"
#include "prop.h"

//#include "scene.h"

//**********************************************************************************
//	マクロ定義
//**********************************************************************************
#define POSV_FROM_PLAYER	// 視点の基準をプレイヤーにする
//#undef POSV_FROM_PLAYER

#define MAX_CAMERA (1)						// カメラの最大数
#define CAM_OFSET (1000.0f)					// 注視点と対象物の差
#define CAM_MOVE_SPEED (4.0f)				// カメラの移動速度
#define CAM_FOLLOW_SPEED (0.4f)				// カメラ追従の減速係数	
#define POSR_Y			(50.0f)				// プレイヤーより少し上に
#define PR_DISTANCE		(300.0f)			// 視点・注視点の距離
#define PLAYER_POSR_DISTANCE	(300.0f)	// プレイヤーと注視点の距離

#define START_ROTX		(0.3f)				// 開始時のカメラの角度.x
#define MAX_UP_ROTX		(1.0f)				// 角度.xの最大値
#define MIN_DOWN_ROTX	(1.0f)				// 角度.xの最小値

#define CONTROL_SPEED	(5.0f)				// 視点移動の速度

#define DRIFT_CAM_ROT		(0.15f)			// ドリフト中、プレイヤーの進みたい向きよりさらにドリフト方向へ向ける角度
#define DRIFT_CAM_FOLLOW	(0.05f)			// ドリフトの角度へ近づく速さ (小さいほどゆっくり)

#define DRIFT_ZOOM_STEP		(0.06f)			// ドリフトの溜めが1段階進むごとに、プレイヤーへ寄せる距離の割合 (3段階で18%寄る)
#define BOOST_ZOOM_OUT		(0.25f)			// ドリフト後の加速が最大のとき、プレイヤーから離す距離の割合
#define LAUNCH_ZOOM_OUT		(0.3f)			// 花弁などで飛ばされてから着地するまで、プレイヤーから離す距離の割合
#define ZOOM_FOLLOW			(0.06f)			// 寄せる・離す距離が目標に近づく速さ (小さいほどゆっくり)

#define LAUNCH_CAM_FOLLOW	(0.1f)			// 花弁などで飛ばされたとき、飛ぶ方向へ回り込む速さ (小さいほどゆっくり)

#define LOOK_MAX_ROTY		(0.6f)			// ←→で左右に見回せる最大の角度
#define LOOK_MAX_ROTX		(0.25f)			// ↑↓で上下に見回せる最大の角度
#define LOOK_ACCEL			(0.004f)		// 見回す速さが1フレームに増える・減る量 (小さいほど重い動き)
#define LOOK_MAX_SPEED		(0.05f)			// 見回す速さの上限 (1フレームに動く最大の角度)

//==================================================================================
// 慣性つきで目標の角度へ近づける (等加速度で動き出し、止まる位置に合わせて等加速度で減速する)
//==================================================================================
static void MoveWithInertia(float* pRot, float* pSpeed, float fDest, float fAccel, float fMaxSpeed)
{
	float fDiff = fDest - *pRot;		// 目標までの残り

	// 今の位置から、目標でちょうど止まれる速さ (v = √(2・a・距離)) を求める
	float fStopSpeed = sqrtf(2.0f * fAccel * fabsf(fDiff));

	// 上限の速さを超えないようにする
	if (fStopSpeed > fMaxSpeed)
	{
		fStopSpeed = fMaxSpeed;
	}

	// 目標の向きへ進む速さにする (左・下側ならマイナス)
	float fSpeedDest = (fDiff < 0.0f) ? -fStopSpeed : fStopSpeed;

	// 速さは1フレームにfAccelまでしか変えない (これで動きが二次関数的になる)
	float fSpeedDiff = fSpeedDest - *pSpeed;

	// 増やしすぎ・減らしすぎないよう、変化量をfAccelまでに抑える
	if (fSpeedDiff > fAccel)
	{
		fSpeedDiff = fAccel;
	}
	else if (fSpeedDiff < -fAccel)
	{
		fSpeedDiff = -fAccel;
	}

	*pSpeed += fSpeedDiff;
	*pRot += *pSpeed;

	// 目標を通り過ぎたら、目標でぴったり止める
	if ((fDest - *pRot) * fDiff <= 0.0f)
	{
		*pRot = fDest;
		*pSpeed = 0.0f;
	}
}

//==================================================================================
// コンストラクタ
//==================================================================================
CCamera::CCamera()
{
	m_posV = NULL_D3DXVECTOR3;
	m_posVDest = NULL_D3DXVECTOR3;
	m_posR = NULL_D3DXVECTOR3;
	m_posRDest = NULL_D3DXVECTOR3;
	m_vecU = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	m_rot = NULL_D3DXVECTOR3;
	m_rotDest = NULL_D3DXVECTOR3;
	D3DXMatrixIdentity(&m_mtxProjection);
	D3DXMatrixIdentity(&m_mtxView);
	m_PRDistance = PR_DISTANCE;
	m_fPTRot = 0.0f;
	m_fOffset = CAM_OFSET;
	m_fDriftRot = 0.0f;
	m_fLaunchRot = 0.0f;
	m_fZoomRate = 1.0f;
	ResetLook();

	m_bControl = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CCamera::~CCamera()
{

}

//==================================================================================
// カメラの初期化処理
//==================================================================================
void CCamera::Init(void)
{
	m_rot.x = START_ROTX;
	m_rot.y = 0.0f;
	m_rot.z = 0.0f;

	m_PRDistance = PR_DISTANCE;

	m_posV.x = 0.0f;
	m_posV.y = 150.0f;
	m_posV.z = -150.0f;			//視点
	m_posVDest.x = 0.0f;
	m_posVDest.y = 0.0f;
	m_posVDest.z = 0.0f;		//目的の視点

	m_posR = NULL_D3DXVECTOR3;
	m_posRDest = NULL_D3DXVECTOR3;

	m_fPTRot = 0.0f;
	m_rotDest = NULL_D3DXVECTOR3;

	m_vecU = D3DXVECTOR3(0.0f, 1.0f, 0.0f);		//上方向ベクトル
	m_fOffset = CAM_OFSET;
	m_fDriftRot = 0.0f;
	m_fLaunchRot = 0.0f;
	m_fZoomRate = 1.0f;
	ResetLook();
}

//==================================================================================
// カメラの終了処理
//==================================================================================
void CCamera::Uninit(void)
{

}

//==================================================================================
// カメラの更新処理
//==================================================================================
void CCamera::Update(void)
{
	CManager* pManager = CManager::GetManager();
	CInputKeyboard* pKey = pManager->GetInputKeyboard();
	CScene* pScene = pManager->GetScene();
	CDebugProc *pDebugProc = pManager->GetDebugProc();

	CPlayer *pPlayer = (pScene != nullptr) ? pScene->GetPlayer() : nullptr;		// プレイヤーを取得

	if (pPlayer != nullptr)
	{
#ifdef _DEBUG
		if (pKey->GetTrigger(DIK_F3))					// カメラ操作切り替え
		{
			m_bControl ^= true;
			pPlayer->SwitchControl(!m_bControl);		// プレイヤーの操作権を切る
		}
#endif // DEBUG

		//----- 視点基準変更 -----//
		if (m_bControl == false)
		{// プレイヤー追従
			D3DXVECTOR3 pPPos = pPlayer->GetPos();		// プレイヤーの位置

			//====== プレイヤー状態 =====//
			if (pPlayer->GetState() != CPlayer::STATE_DEATH)		// 生存中処理
			{
				// 方向キーで見回す
				LookAround(pKey);

				PlayerAlive(pPlayer);
			}
			else if(pPlayer->GetState() == CPlayer::STATE_DEATH)	// 死亡時処理
			{
				PlayerDead(pPlayer);
			}
		}
		else	// カメラ操作モード
		{
			// ゲーム・チュートリアルなど、配置を持つシーンから取得する
			CProp* pProp = pScene->GetProp();								// オブジェクト配置

			// オブジェクト配置中か
			if (pProp != nullptr && pProp->GetSetMode())
			{
				PropSetting(pProp);

				// 配置モードで使えるカメラの操作だけ表示する
				pDebugProc->PrintDebug("[カメラ] ←→↑↓ 視点を回す / 9・0 近づく・離れる\n");
			}
			else
			{
				// 視点移動
				Control(pKey);

				// カメラ操作モードのときだけ、カメラの操作と状態を表示する
				pDebugProc->PrintDebug("[カメラ] WASD 注視点移動 / SPACE・LCtrl 上下 / ←→↑↓ 視点を回す / LShift・RShift 距離\n");
				pDebugProc->PrintDebug("[カメラ] 角度 X:%f Y:%f  距離:%f\n", m_rot.x, m_rot.y, m_PRDistance);
			}
		}
	}

	//--- カメラの角度を正規化 ---//
	RotCorrection(&m_rot);

	//--- カメラを設定 ---//
	SetCamera();
}

//==================================================================================
// カメラ設定処理
//==================================================================================
void CCamera::SetCamera(void)
{
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	//プロジェクションマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxProjection);

	//プロジェクションマトリックスを作成
	D3DXMatrixPerspectiveFovLH(&m_mtxProjection,
		D3DXToRadian(45.0f),							//視野角
		(float)SCREEN_WIDTH / (float)SCREEN_HEIGHT,		//アスペクト比
		10.0f,											//Z値の最小値
		10000.0f);										//Z値の最大値

	//--- 平面投影を作成 ---//
	/*D3DXMatrixOrthoLH(&m_mtxProjection,
		SCREEN_WIDTH,
		SCREEN_HEIGHT,
		10.0f,
		1000.0f);*/

	//プロジェクションマトリックスの設定
	pDevice->SetTransform(D3DTS_PROJECTION, &m_mtxProjection);

	//ビューマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxView);

	//ビューマトリックスの作成
	D3DXMatrixLookAtLH(&m_mtxView,
		&m_posV,
		&m_posR,
		&m_vecU);

	//ビューマトリックスの設定
	pDevice->SetTransform(D3DTS_VIEW, &m_mtxView);
}

//==================================================================================
// カメラリセット
//==================================================================================
void CCamera::ResetCamera(void)
{
	m_posR = NULL_D3DXVECTOR3;
	m_posRDest = NULL_D3DXVECTOR3;
	m_posV = NULL_D3DXVECTOR3;
	m_posVDest = NULL_D3DXVECTOR3;
	m_rot = D3DXVECTOR3(START_ROTX, 0.0f, 0.0f);
	m_rotDest = NULL_D3DXVECTOR3;
	m_bControl = false;
	m_PRDistance = PR_DISTANCE;
	m_fDriftRot = 0.0f;
	m_fLaunchRot = 0.0f;
	m_fZoomRate = 1.0f;
	ResetLook();
}

//==================================================================================
// プレイヤーが生きている時の処理
//==================================================================================
void CCamera::PlayerAlive(CPlayer* pPlayer)
{
	float fPRotDestY = pPlayer->GetRotDest()->y;		// プレイヤーのY目標角度
	float fPRotY = pPlayer->GetRot()->y;
	D3DXVECTOR3 pPPos = pPlayer->GetPos();				// プレイヤーの位置

	//--- カメラの角度をプレイヤーの角度の逆側にする ---//
	float fRotDiffDest = RotCorrection(fPRotDestY - m_rot.y);		// プレイヤー目標値とカメラの角度差
	float fRotDiff = RotCorrection(fPRotY - m_rot.y);

	// プレイヤーの後ろに回る
	if (fabsf(fRotDiffDest) > D3DX_PI * 0.1f)
	{
		m_rot.y = RotCorrection(fPRotY + D3DX_PI);
	}

	//m_rot.y += (m_rotDest.y - m_rot.y) * 0.9f;

	//--- ドリフト中は進みたい向きより少しだけ大きくドリフト方向へ向ける ---//
	float fDriftRotDest = 0.0f;		// ドリフトしていなければ0へ戻る

	// ドリフト中だけ、カメラの向きを進みたい向きに合わせてずらす
	if (pPlayer->IsDrift() == true)
	{
		// 進みたい向き (目標角度) の後ろからさらにドリフト方向へ回した角度を、今のカメラの角度との差にする
		float fViewDest = fPRotDestY + D3DX_PI + DRIFT_CAM_ROT * (float)pPlayer->GetDriftDir();
		fDriftRotDest = RotCorrection(fViewDest - m_rot.y);
	}

	// 急に振れないよう、少しずつ近づける
	m_fDriftRot += (fDriftRotDest - m_fDriftRot) * DRIFT_CAM_FOLLOW;

	// 飛ばされたときの向きのずれを少しずつ0へ戻し、飛ぶ方向へ回り込む
	m_fLaunchRot += (0.0f - m_fLaunchRot) * LAUNCH_CAM_FOLLOW;

	//--- ドリフトの溜めで寄せ、ドリフト後の加速中は離す ---//
	// 溜め段階ごとに少しずつ寄せ、加速が残っている分だけ離す
	float fZoomDest = 1.0f - DRIFT_ZOOM_STEP * (float)pPlayer->GetDriftStage() + BOOST_ZOOM_OUT * pPlayer->GetBoostRate();

	// 花弁などで飛ばされて飛んでいる間は、着地するまで少し離す
	if (pPlayer->IsLaunchAir() == true)
	{
		fZoomDest += LAUNCH_ZOOM_OUT;
	}

	// 段階が変わったときや、飛んだ・着地したときに画面が跳ねないよう、少しずつ近づける
	m_fZoomRate += (fZoomDest - m_fZoomRate) * ZOOM_FOLLOW;

	// 今の視点・注視点の距離
	float fDistance = m_PRDistance * m_fZoomRate;

	// 実際に見る向き (プレイヤーの後ろに回る判定には使わないよう、m_rotとは分ける)
	// 方向キーで見回している分もここで足す (プレイヤーの向きやドリフトの加速には影響させない)
	float fViewRot = m_rot.y + m_fDriftRot + m_fLaunchRot + m_lookRot.y;

	//--- 注視点をプレイヤーの少し前に設定する ---//
	m_posRDest.x = pPPos.x + sinf(fViewRot) * PLAYER_POSR_DISTANCE;
	m_posRDest.z = pPPos.z + cosf(fViewRot) * PLAYER_POSR_DISTANCE;

	// 高さはプレイヤーの足元に合わせる (高く飛んでも画面から外れないように)
	m_posRDest.y = pPPos.y - pPlayer->GetRadius();

	// 上を見ている分だけ注視点を上げる (下を見ているなら下げる)
	float fPosRDestY = m_posRDest.y + sinf(m_lookRot.x) * PLAYER_POSR_DISTANCE;

	// 注視点の慣性処理
	m_posR.x += (m_posRDest.x - m_posR.x) * 0.9f;
	m_posR.y += (fPosRDestY - m_posR.y) * 0.9f;
	m_posR.z += (m_posRDest.z - m_posR.z) * 0.9f;

	//--- 視点をプレイヤーの後ろ・上に設定する ---//
	// 上を見ているときは視点を下げ、下を見ているときは視点を上げる
	m_posVDest.x = pPPos.x - sinf(fViewRot) * fDistance;
	m_posVDest.z = pPPos.z - cosf(fViewRot) * fDistance;
	m_posVDest.y = pPPos.y + sinf(m_rot.x - m_lookRot.x) * fDistance;

	// 視点慣性
	m_posV.x += (m_posVDest.x - m_posV.x) * 0.9f;
	m_posV.y += (m_posVDest.y - m_posV.y) * 0.9f;
	m_posV.z += (m_posVDest.z - m_posV.z) * 0.9f;
}

//==================================================================================
// 飛ばされたプレイヤーの新しい向きの後ろへ、なめらかに回り込む
//==================================================================================
void CCamera::TurnToLaunch(float fPlayerRot)
{
	// カメラを自分で操作しているとき (配置モード中も) は、勝手に向きを変えない
	if (m_bControl == true)
	{
		return;
	}

	// プレイヤーの後ろから見る角度
	float fRotNew = RotCorrection(fPlayerRot + D3DX_PI);

	// 今見ている向きとの差を覚えておき、画面が急に切り替わらないようにする (近い側から回る)
	m_fLaunchRot = RotCorrection(RotCorrection(m_rot.y + m_fLaunchRot) - fRotNew);
	m_rot.y = fRotNew;
}

//==================================================================================
// 方向キーで見回す (←→で左右、↑↓で上下。離すと正面へ戻る)
//==================================================================================
void CCamera::LookAround(CInputKeyboard* pKey)
{
	D3DXVECTOR2 lookDest = D3DXVECTOR2(0.0f, 0.0f);		// 何も押していなければ正面へ戻る

	// ←で左を見る (両方押したら打ち消し合って正面)
	if (pKey->GetPress(DIK_LEFT))
	{
		lookDest.y -= LOOK_MAX_ROTY;
	}

	// →で右を見る
	if (pKey->GetPress(DIK_RIGHT))
	{
		lookDest.y += LOOK_MAX_ROTY;
	}

	// ↑で上を見る
	if (pKey->GetPress(DIK_UP))
	{
		lookDest.x += LOOK_MAX_ROTX;
	}

	// ↓で下を見る
	if (pKey->GetPress(DIK_DOWN))
	{
		lookDest.x -= LOOK_MAX_ROTX;
	}

	CInputJoypad* pPad = CManager::GetManager()->GetInputJoypad();

	// パッドがあれば、右スティックを倒した分だけ見回す
	if (pPad != nullptr)
	{
		const D3DXVECTOR2 stick = pPad->GetRightStick();		// 右スティックの傾き

		lookDest.y += LOOK_MAX_ROTY * stick.x;
		lookDest.x += LOOK_MAX_ROTX * stick.y;

		// 方向キーと合わせても、見回せる最大の角度を超えないようにする
		lookDest.y = max(-LOOK_MAX_ROTY, min(LOOK_MAX_ROTY, lookDest.y));
		lookDest.x = max(-LOOK_MAX_ROTX, min(LOOK_MAX_ROTX, lookDest.x));
	}

	// 慣性をつけて目標の角度へ動かす (動き出しと止まり際がなめらかになる)
	MoveWithInertia(&m_lookRot.x, &m_lookSpeed.x, lookDest.x, LOOK_ACCEL, LOOK_MAX_SPEED);
	MoveWithInertia(&m_lookRot.y, &m_lookSpeed.y, lookDest.y, LOOK_ACCEL, LOOK_MAX_SPEED);
}

//==================================================================================
// 見回したずれと勢いを解除
//==================================================================================
void CCamera::ResetLook(void)
{
	m_lookRot = D3DXVECTOR2(0.0f, 0.0f);
	m_lookSpeed = D3DXVECTOR2(0.0f, 0.0f);
}

//==================================================================================
// プレイヤーが死んでいる時の処理
//==================================================================================
void CCamera::PlayerDead(CPlayer* pPlayer)
{
	m_posR = pPlayer->GetPos();
}

//==================================================================================
// カメラ操作
//==================================================================================
void CCamera::Control(CInputKeyboard* pKey)
{
	// 注視点を移動させる
	if (pKey->GetPress(DIK_W))
	{
		if (pKey->GetPress(DIK_A))
		{// WA
			m_posR.x += sinf(RotCorrection(m_rot.y + D3DX_PI * -0.25f)) * CONTROL_SPEED;		// CamRot + ↖Rot
			m_posR.z += cosf(RotCorrection(m_rot.y + D3DX_PI * -0.25f)) * CONTROL_SPEED;
			m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI * 0.75f);
		}
		else if (pKey->GetPress(DIK_D))
		{// WD
			m_posR.x += sinf(RotCorrection(m_rot.y + D3DX_PI * 0.25f)) * CONTROL_SPEED;			// CamRot + ↗Rot
			m_posR.z += cosf(RotCorrection(m_rot.y + D3DX_PI * 0.25f)) * CONTROL_SPEED;
			m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI * -0.75f);
		}
		else
		{// W
			m_posR.x += sinf(m_rot.y) * CONTROL_SPEED;											// Only CamRot
			m_posR.z += cosf(m_rot.y) * CONTROL_SPEED;
			m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI);
		}
	}
	else if (pKey->GetPress(DIK_S))
	{
		if (pKey->GetPress(DIK_A))
		{// SA
			m_posR.x += sinf(RotCorrection(m_rot.y + D3DX_PI * -0.75f)) * CONTROL_SPEED;		// CamRot + ↙Rot
			m_posR.z += cosf(RotCorrection(m_rot.y + D3DX_PI * -0.75f)) * CONTROL_SPEED;
			m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI * 0.25f);
		}
		else if (pKey->GetPress(DIK_D))
		{// SD
			m_posR.x += sinf(RotCorrection(m_rot.y + D3DX_PI * 0.75f)) * CONTROL_SPEED;			// CamRot + ↘Rot
			m_posR.z += cosf(RotCorrection(m_rot.y + D3DX_PI * 0.75f)) * CONTROL_SPEED;
			m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI * -0.25f);
		}
		else
		{// S
			m_posR.x -= sinf(m_rot.y) * CONTROL_SPEED;
			m_posR.z -= cosf(m_rot.y) * CONTROL_SPEED;
			m_rotDest.y = RotCorrection(m_rot.y);
		}
	}
	else if (pKey->GetPress(DIK_A))
	{// A
		m_posR.x -= sinf(RotCorrection(m_rot.y + D3DX_PI * 0.5f)) * CONTROL_SPEED;
		m_posR.z -= cosf(RotCorrection(m_rot.y + D3DX_PI * 0.5f)) * CONTROL_SPEED;
		m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI * 0.5f);

	}
	else if (pKey->GetPress(DIK_D))
	{// D
		m_posR.x += sinf(RotCorrection(m_rot.y + D3DX_PI * 0.5f)) * CONTROL_SPEED;
		m_posR.z += cosf(RotCorrection(m_rot.y + D3DX_PI * 0.5f)) * CONTROL_SPEED;
		m_rotDest.y = RotCorrection(m_rot.y + D3DX_PI * -0.5f);
	}

	//--- 視点に注視点を追わせる ---//
	m_posV.x = m_posR.x - cosf(m_rot.x) * sinf(m_rot.y) * m_PRDistance;
	m_posV.z = m_posR.z - cosf(m_rot.x) * cosf(m_rot.y) * m_PRDistance;
	m_posV.y = m_posR.y + sinf(m_rot.x) * m_PRDistance;

	// 視点⇔注視点距離調整
	if (pKey->GetPress(DIK_RSHIFT))
	{
		m_PRDistance += 2.0f;
	}
	if (pKey->GetPress(DIK_LSHIFT))
	{
		m_PRDistance -= 2.0f;
	}

	//--- 注視点の上下 ---//
	if (pKey->GetPress(DIK_SPACE))
	{
		m_posR.y += 5.0f;
	}
	if (pKey->GetPress(DIK_LCONTROL))
	{
		m_posR.y -= 5.0f;
	}

	//--- 視点を回す---//
	if (pKey->GetPress(DIK_RIGHT))
	{
		m_rot.y += 0.01f;
	}
	if (pKey->GetPress(DIK_LEFT))
	{
		m_rot.y -= 0.01f;
	}

	//--- 視点の上下 ---//
	if (pKey->GetPress(DIK_UP) && m_rot.x < MAX_UP_ROTX)
	{
		m_rot.x += 0.1f;
	}

	if (pKey->GetPress(DIK_DOWN) && m_rot.x > 0.0f)
	{
		m_rot.x -= 0.1f;
	}
}

//==================================================================================
// オブジェクト設置中
//==================================================================================
void CCamera::PropSetting(CProp* pProp)
{
	// プレビューの位置に注視点を固定
	m_posR = *pProp->GetPreviewPos();

	// 注視点に視点を追わせる
	D3DXVECTOR3* prepos = pProp->GetPreviewPos();
	m_posV.x = prepos->x - sinf(m_rot.y) * m_fOffset;
	m_posV.z = prepos->z - cosf(m_rot.y) * m_fOffset;
	m_posV.y = prepos->y + sinf(m_rot.x) * m_fOffset * 0.5f;

	CInputKeyboard* pKey = CManager::GetManager()->GetInputKeyboard();

	//--- 視点を回す---//
	if (pKey->GetPress(DIK_RIGHT))
	{
		m_rot.y += 0.01f;
	}
	if (pKey->GetPress(DIK_LEFT))
	{
		m_rot.y -= 0.01f;
	}

	//--- 視点の上下 ---//
	if (pKey->GetPress(DIK_UP) && m_rot.x < 1.5f)
	{
		m_rot.x += 0.1f;
	}

	if (pKey->GetPress(DIK_DOWN) && m_rot.x > -1.5f)
	{
		m_rot.x -= 0.1f;
	}

	// 9キーで注視点へ近づける。
	if (pKey->GetPress(DIK_9))
	{
		m_fOffset -= 10.0f;
	}

	// 0キーで注視点から遠ざける。
	if (pKey->GetPress(DIK_0))
	{
		m_fOffset += 10.0f;
	}
}
