//==================================================================================
//
// タイトルシーン [title.cpp]
// Author : Nagate
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "title.h"
#include "camera.h"
#include "texture.h"
#include "manager.h"
#include "input.h"
#include "objectX.h"
#include "light.h"
#include "title_menu.h"
#include "sound.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define TIME_LIMIT_GAME		(120)					// マネージャーの時間制限に設定する値

#define TITLE_LOGO_SCALE	(0.6f)								// ロゴの大きさ(画面サイズに対する倍率)
#define TITLE_LOGO_POS_Y	(SCREEN_HEIGHT * 0.28f)				// ロゴの中心Y

#define TITLE_CAMERA_POSV	D3DXVECTOR3(0.0f, 160.0f, -330.0f)	// タイトルのカメラの視点(少し上から見下ろす)
#define TITLE_CAMERA_POSR	D3DXVECTOR3(0.0f, 60.0f, 0.0f)		// タイトルのカメラの注視点(楕円の中心が画面の下寄りに来る)
#define TITLE_PLAYER_FILE	"data\\MODEL\\player.x"				// プレイヤーのモデル
#define TITLE_PLAYER_RADIUS	(25.0f)								// プレイヤーの半径(転がる見た目の計算用)
#define TITLE_RUN_CENTER	D3DXVECTOR3(0.0f, 0.0f, 0.0f)		// 走り回る楕円の中心
#define TITLE_RUN_RADIUS_X	(110.0f)							// 楕円の横の半径
#define TITLE_RUN_RADIUS_Z	(40.0f)								// 楕円の奥行きの半径
#define TITLE_RUN_SPEED		(0.025f)							// 楕円を1フレームで進む角度

#define TITLE_IDLE_TIME		(60 * 6)							// 入力が無い時、ランキングを見せるまでのフレーム数(6秒)

//==================================================================================
// コンストラクタ
//==================================================================================
CTitle::CTitle():CScene(MODE_TITLE)
{
	m_pLogo = nullptr;
	m_pPlayerModel = nullptr;
	m_fRunAngle = 0.0f;
	m_pMenu = nullptr;
	m_nCntIdle = 0;
	m_bEnd = false;

	for (int nCnt = 0; nCnt < NUM_LIGHT_TITLE; nCnt++)
	{
		m_apLight[nCnt] = nullptr;
	}
}

//==================================================================================
// デストラクタ
//==================================================================================
CTitle::~CTitle()
{

}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CTitle::Init(CScene::MODE mode)
{
	CObject::ReleaseAll();

	// ゲームシーン用の時間・スコアリセット
	CManager::GetManager()->SetScore(0);
	CManager::GetManager()->SetTimeLimit(TIME_LIMIT_GAME);

	// テクスチャへのポインタ取得
	CManager* pManager = CManager::GetManager();
	CTexture* pTexture = CManager::GetManager()->GetTexture();

	// シーンクラスの初期化
	CScene::Init(mode);

	// サウンドがあれば、タイトルのBGMに切り替える(画面のフェードが明けてから流れる)
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->PlayBGM(CSound::LABEL_BGM_TITLE);
	}

	// タイトルロゴを生成
	m_pLogo = CObject2D::Create(D3DXVECTOR3(SCREEN_WIDTH * 0.5f, TITLE_LOGO_POS_Y, 0.0f),
		SCREEN_WIDTH * TITLE_LOGO_SCALE, SCREEN_HEIGHT * TITLE_LOGO_SCALE);			// インスタンス生成
	m_pLogo->BindTexture(pTexture->GetAddress(CTexture::TEX_TITLE));				// テクスチャ割り当て

	//--- ライトの生成(ゲームと同じ向き) ---//
	const D3DXVECTOR3 aLightVec[NUM_LIGHT_TITLE] =
	{
		D3DXVECTOR3(0.2f, 0.8f, 0.4f),
		D3DXVECTOR3(-0.2f, -0.8f, -0.4f),
		D3DXVECTOR3(0.2f, -1.0f, 0.2f),
	};
	for (int nCnt = 0; nCnt < NUM_LIGHT_TITLE; nCnt++)
	{
		// まだライトが無ければ生成して設定する
		if (m_apLight[nCnt] == nullptr)
		{
			m_apLight[nCnt] = new CLight;
			m_apLight[nCnt]->Init(aLightVec[nCnt], nCnt);
		}
	}

	//--- カメラをプレイヤーの正面に固定する ---//
	CCamera* pCamera = pManager->GetCamera();

	// カメラがあれば、視点と注視点を決めて反映する
	if (pCamera != nullptr)
	{
		pCamera->SetPosV(TITLE_CAMERA_POSV);
		pCamera->SetPosR(TITLE_CAMERA_POSR);
		pCamera->SetCamera();
	}

	//--- ロゴの下で走り回るプレイヤーを生成 ---//
	m_fRunAngle = 0.0f;
	m_pPlayerModel = CObjectX::Create(TITLE_RUN_CENTER, NULL_D3DXVECTOR3, TITLE_PLAYER_FILE);

	// 最初の位置と向きを楕円の上に合わせる
	UpdateRun(0.0f);

	//--- ロゴの下にGAME START / TUTORIALの選択メニューを生成 ---//
	m_pMenu = CTitleMenu::Create();

	// 放置時間を数え直し、放置ランキングの合図も戻しておく
	m_nCntIdle = 0;
	pManager->SetRankingDemo(false);

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CTitle::Uninit(void)
{
	// オブジェクトを破棄(ロゴとプレイヤーのモデルもここで消える)
	CObject::ReleaseAll();
	m_pLogo = nullptr;
	m_pPlayerModel = nullptr;
	m_pMenu = nullptr;

	// ライトを破棄
	for (int nCnt = 0; nCnt < NUM_LIGHT_TITLE; nCnt++)
	{
		// 生成済みのライトだけ終了して破棄する
		if (m_apLight[nCnt] != nullptr)
		{
			m_apLight[nCnt]->Uninit();
			delete m_apLight[nCnt];
			m_apLight[nCnt] = nullptr;
		}
	}

	// カメラリセット
	CManager::GetManager()->GetCamera()->ResetCamera();

	//--- テクスチャ破棄 ---//

#ifndef CSCENE_COBJECT
	CObject::Release();
#endif // !CSCENE_COBJECT
}

//==================================================================================
// 更新
//==================================================================================
void CTitle::Update(void)
{
	CManager* pManager = CManager::GetManager();
	CInputKeyboard* pKey = pManager->GetInputKeyboard();

	// プレイヤーを楕円に沿って走らせる
	UpdateRun(TITLE_RUN_SPEED);

	//--- メニューの選択・決定 ---//
	CTitleMenu::MENU decide = CTitleMenu::MENU_MAX;

	// メニューがあれば、W/S・Enterの入力を受け付ける
	if (m_pMenu != nullptr)
	{
		decide = m_pMenu->UpdateInput();
	}

	// 項目を決定したら、開始音を鳴らす(フェード中は切り替えが無視されるので鳴らさない)
	CFade* pFadeDecide = pManager->GetFade();
	if (decide != CTitleMenu::MENU_MAX && (pFadeDecide == nullptr || pFadeDecide->IsFading() == false))
	{
		CSound* pSound = pManager->GetSound();

		// サウンドがあれば鳴らす
		if (pSound != nullptr)
		{
			pSound->Play(CSound::LABEL_SE_START);
		}
	}

	// 決定した項目のシーンへ切り替える(放置のランキングではなく通常の遷移)
	switch (decide)
	{
	case CTitleMenu::MENU_GAMESTART:
		pManager->SetRankingDemo(false);
		pManager->SetMode(MODE_GAME);
		break;

	case CTitleMenu::MENU_TUTORIAL:
		pManager->SetRankingDemo(false);
		pManager->SetMode(MODE_TUTORIAL);
		break;

	default:
		break;
	}

	//--- 放置でランキングを見せる ---//
	CInputJoypad* pPad = pManager->GetInputJoypad();

	// 何かキーが押されているかパッドが操作されていれば、放置時間を数え直す
	if (IsAnyKeyPress(pKey) || (pPad != nullptr && pPad->IsAnyInput()))
	{
		m_nCntIdle = 0;
	}
	else
	{
		m_nCntIdle++;
	}

	// 入力が無いまま一定時間たったら、表示だけのランキングへ切り替える
	if (m_nCntIdle >= TITLE_IDLE_TIME)
	{
		m_nCntIdle = 0;

		// フェード中でなければ、放置で見せるランキングとして切り替える
		CFade* pFade = pManager->GetFade();
		if (pFade == nullptr || pFade->IsFading() == false)
		{
			pManager->SetRankingDemo(true);
			pManager->SetMode(MODE_RANKING);
		}
	}
}

//==================================================================================
// 何かキーが押されているか
//==================================================================================
bool CTitle::IsAnyKeyPress(CInputKeyboard* pKey)
{
	// キーボードが無ければ押されていない扱い
	if (pKey == nullptr)
	{
		return false;
	}

	for (int nKey = 0; nKey < NUM_KEY_MAX; nKey++)
	{
		// 1つでも押されていれば入力あり
		if (pKey->GetPress(nKey))
		{
			return true;
		}
	}

	return false;
}

//==================================================================================
// 描画
//==================================================================================
void CTitle::Draw(void)
{

}

//==================================================================================
// プレイヤーを楕円に沿って走らせる(fAddAngle: 今回進む角度)
//==================================================================================
void CTitle::UpdateRun(float fAddAngle)
{
	// モデルが無ければ動かせない
	if (m_pPlayerModel == nullptr)
	{
		return;
	}

	// 楕円の上を進める(一周したら角度を戻す)
	m_fRunAngle += fAddAngle;
	if (m_fRunAngle > DOUBLE_PI)
	{
		m_fRunAngle -= DOUBLE_PI;
	}

	// 楕円の上の位置を求める
	D3DXVECTOR3 posOld = *m_pPlayerModel->GetPosition();
	D3DXVECTOR3 pos = TITLE_RUN_CENTER;
	pos.x += cosf(m_fRunAngle) * TITLE_RUN_RADIUS_X;
	pos.z += sinf(m_fRunAngle) * TITLE_RUN_RADIUS_Z;
	m_pPlayerModel->SetPos(pos);

	// 進む向き(楕円の接線)を求める
	float fDirX = -sinf(m_fRunAngle) * TITLE_RUN_RADIUS_X;
	float fDirZ = cosf(m_fRunAngle) * TITLE_RUN_RADIUS_Z;

	// 進む向きにモデルを向ける(ゲームのプレイヤーと同じく -sin / -cos が前)
	D3DXVECTOR3* pRot = m_pPlayerModel->GetRotation();
	pRot->y = atan2f(-fDirX, -fDirZ);

	// 進んだ距離の分だけ前に転がす
	D3DXVECTOR3 move = pos - posOld;
	float fDistance = D3DXVec3Length(&move);
	pRot->x -= fDistance / TITLE_PLAYER_RADIUS;

	// 転がる角度が大きくなりすぎないように一周したら戻す
	if (pRot->x < -DOUBLE_PI)
	{
		pRot->x += DOUBLE_PI;
	}
}