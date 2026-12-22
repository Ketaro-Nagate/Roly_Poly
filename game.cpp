//==================================================================================
//
// ゲームシーン [game.cpp]
// Author : Nagate
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "game.h"
#include "camera.h"
#include "texture.h"
#include "light.h"
#include "player.h"
#include "prop.h"
#include "score.h"
#include "field.h"
#include "wall.h"
#include "enemy_bird.h"
#include "item_manager.h"
#include "object2D.h"
#include "enemy_manager.h"
#include "DebugProc.h"
#include "CObject3D_Hit.h"
#include "sound.h"
#include "billboard.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define NUM_LIGHT 3
#define FOUND_HITSTOP_FRAME		(30)		// 見つかったときに画面を止めるフレーム数
#define FOUND_MARK_FRAME		(60)		// 画面が動き出してから「！」を出しておくフレーム数
#define FOUND_MARK_SIZE			(60.0f)		// 「！」の大きさ (幅・高さ)
#define FOUND_MARK_HEIGHT		(60.0f)		// 「！」をプレイヤーの位置からどれだけ上に出すか


//==================================================================================
// コンストラクタ
//==================================================================================
CGame::CGame():CScene(MODE_GAME)
{
	m_pPlayer = nullptr;
	m_pProp = nullptr;
	m_pScore = nullptr;
	memset(&m_pLight, 0, sizeof(m_pLight));
	m_bEnd = false;
	m_NextScene = CScene::MODE_GAME;
	m_bPause = false;
	m_pItemManager = nullptr;
	m_pScoreTex = nullptr;
	m_pTimer = nullptr;
	m_nCntGame = 0;
	m_bTimerStop = false;
	m_bOcclusion = true;
	m_pEnemyManager = nullptr;
	m_pFoundMark = nullptr;
	m_nFoundMarkLife = 0;
	m_bFound = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CGame::~CGame()
{

}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CGame::Init(CScene::MODE mode)
{
	CObject::ReleaseAll();

	// テクスチャへのポインタ取得
	CManager* pManager = CManager::GetManager();
	CTexture* pTexture = CManager::GetManager()->GetTexture();

	//--- ライトの生成 ---//
	if (m_pLight[0] == nullptr)
	{
		m_pLight[0] = new CLight;
		m_pLight[0]->Init(D3DXVECTOR3(0.2f, 0.8f, 0.4f), 0);
	}

	// 2つ目のライトがまだ無ければ生成する
	if (m_pLight[1] == nullptr)
	{
		m_pLight[1] = new CLight;
		m_pLight[1]->Init(D3DXVECTOR3(-0.2f, -0.8f, -0.4f), 1);
	}

	// 3つ目のライトがまだ無ければ生成する
	if (m_pLight[2] == nullptr)
	{
		m_pLight[2] = new CLight;
		m_pLight[2]->Init(D3DXVECTOR3(0.2f, -1.0f, 0.2f), 2);
	}

	//--- プロップの生成 ---//
	if (m_pProp == nullptr)
	{
		m_pProp = new CProp;
		m_pProp->Load("data\\TEXT\\MapProp.txt");
	}

	//--- プレイヤーの生成 ---//
	if (m_pPlayer == nullptr)
	{
		m_pPlayer = CPlayer::Create();
	}

	//--- アイテムマネージャーの生成 ---//
	if (m_pItemManager == nullptr)
	{
		m_pItemManager = new CItemManager;
		m_pItemManager->Init();
	}

	//--- スコアUIの生成 ---//
	if (m_pScore == nullptr)
	{
		m_pScore = CScore::Create(D3DXVECTOR3(1080.0f, 50.0f, 0.0f), 20.0f, 20.0f, 5);
		m_pScore->SetColor(D3DXCOLOR(0.73f, 0.52f, 0.04f, 1.0f));
		m_pScore->AddScore(pManager->GetScore());
	}

	//--- 落ち葉のUIの生成 ---//
	if (m_pScoreTex == nullptr)
	{
		m_pScoreTex = CObject2D::Create(D3DXVECTOR3(1000.0f, 40.0f, 0.0f), 70.0f, 70.0f);
		m_pScoreTex->BindTexture(pTexture->GetAddress(CTexture::TEX_FOOD));
	}

	//--- 残り時間の生成 ---//
	if (m_pTimer == nullptr)
	{
		m_pTimer = CScore::Create(D3DXVECTOR3(SCREEN_WIDTH * 0.5f, 50.0f, 0.0f), 40.0f, 40.0f, 2);
		m_pTimer->SetColor(D3DXCOLOR(0.73f, 0.52f, 0.04f, 1.0f));
		m_pTimer->AddScore(pManager->GetTimeLimit());
	}

	//--- エネミーマネージャーの生成 ---//
	if (m_pEnemyManager == nullptr)
	{
		m_pEnemyManager = CEnemyManager::Create(120, 4);
	}

	// サウンドがあれば、ゲームのBGMに切り替える(画面のフェードが明けてから流れる)
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->PlayBGM(CSound::LABEL_BGM_GAME);
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void  CGame::Uninit(void)
{
	// スコアが生成されていれば、マネージャーに今回のスコアを渡す
	if (m_pScore != nullptr)
	{
		CManager::GetManager()->SetScore(m_pScore->GetScore());
	}

	//==================== 破棄 =========================//
	for (int nCntLight = 0; nCntLight < NUM_LIGHT; nCntLight++)
	{
		// ライトが生成されていれば破棄する
		if (m_pLight[nCntLight] != nullptr)
		{
			// ライトの終了
			m_pLight[nCntLight]->Uninit();

			// ライトのインスタンスを破棄
			delete m_pLight[nCntLight];
			m_pLight[nCntLight] = nullptr;
		}
	}

	// プロップが生成されていれば破棄する
	if (m_pProp != nullptr)
	{
		// プロップ破棄
		m_pProp->Unload();

		// インスタンス破棄
		delete m_pProp;
		m_pProp = nullptr;
	}

	// アイテムマネージャーが生成されていれば破棄する
	if (m_pItemManager != nullptr)
	{
		// アイテムマネージャーの終了
		m_pItemManager->Uninit();

		// インスタンス破棄
		delete m_pItemManager;
		m_pItemManager = nullptr;
	}

	// エネミーマネージャーが生成されていれば破棄する
	if (m_pEnemyManager != nullptr)
	{
		// エネミーマネージャーの終了
		m_pEnemyManager->Uninit();

		// インスタンス破棄
		delete m_pEnemyManager;
		m_pEnemyManager = nullptr;
	}

	// オブジェクトを破棄
	CObject::ReleaseAll();

	// 「！」は上でまとめて破棄されたので、持っている参照を消す
	m_pFoundMark = nullptr;
	m_nFoundMarkLife = 0;

	// ヒットストップが残ったまま次のシーンへ行かないよう解除する
	CManager::GetManager()->SetHitStop(0);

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
void CGame::Update(void)
{
	CManager* pManager = CManager::GetManager();
	CInputKeyboard* pKey = pManager->GetInputKeyboard();
	CDebugProc* pDebug = pManager->GetDebugProc();
	CCamera* pDebugCamera = pManager->GetCamera();		// 今のモードを調べるためのカメラ

	//--- 今のモードの名前と、そのモードで使える共通キーを表示する ---//
	// (配置処理より先に出し、モード名が一番上に来るようにする)
	if (m_pProp != nullptr && m_pProp->GetSetMode())
	{
		pDebug->PrintDebug("========== 配置モード (F2で終了) ==========\n");
	}
	else if (pDebugCamera != nullptr && pDebugCamera->IsControl())
	{
		pDebug->PrintDebug("========== カメラ操作モード (F3で戻る) ==========\n");
	}
	else
	{
		pDebug->PrintDebug("========== プレイモード ==========\n");
		pDebug->PrintDebug("F1 表示切替 / F2 配置モード / F3 カメラ操作モード / F4 半透明化 (%s)\n", m_bOcclusion ? "ON" : "OFF");
		pDebug->PrintDebug("P ポーズ / O タイマー停止・再開 (%s)\n", m_bTimerStop ? "停止中" : "動作中");
	}

#ifdef _DEBUG
	// 配置中のEnterは設置に使うため、ゲームシーンの遷移を止める。
	const bool bPlacementMode = m_pProp->DebugPlacement(m_pPlayer);
#else
	const bool bPlacementMode = false;
#endif
	m_pItemManager->Update();

	m_pEnemyManager->Update();

	//--- 見つかったときの「！」 ---//
	// 「！」を出していれば、プレイヤーの上に付いていかせ、時間が来たら消す
	if (m_pFoundMark != nullptr)
	{
		// プレイヤーがいれば、その頭の上へ動かす
		if (m_pPlayer != nullptr)
		{
			m_pFoundMark->SetPosition(m_pPlayer->GetPos() + D3DXVECTOR3(0.0f, FOUND_MARK_HEIGHT, 0.0f));
		}

		// 出しておく時間を減らし、なくなったら「！」を消す
		m_nFoundMarkLife--;
		if (m_nFoundMarkLife <= 0)
		{
			// 「！」の破棄
			m_pFoundMark->Uninit();
			m_pFoundMark = nullptr;
		}
	}

	//--- カメラとプレイヤーの間にあるモデルを半透明にする ---//
	// F4キーで半透明の処理のON/OFFを切り替える (OFFにすると少しずつ不透明へ戻る)
	if (pKey->GetTrigger(DIK_F4))
	{
		m_bOcclusion ^= true;
	}

	// 配置モード中は削除範囲の表示に透明度を使うので、半透明の処理は止める
	if (!bPlacementMode && m_pProp != nullptr && m_pPlayer != nullptr)
	{
		CCamera* pCamera = pManager->GetCamera();

		// カメラがあるときだけ、視点からプレイヤーまでの間を調べる
		if (pCamera != nullptr)
		{
			// 間にあるモデルの透明度を更新
			m_pProp->UpdateOcclusion(pCamera->GetPosV(), m_pPlayer->GetPos(), m_bOcclusion);
		}
	}

	// Oキーでタイマーの停止・再開を切り替える
	if (pKey->GetTrigger(DIK_O))
	{
		m_bTimerStop ^= true;
	}

	// 制限時間タイマー加算
	// 配置プレビュー中とOキーで停止中は、カウントダウンと時間切れによるシーン遷移を止める。
	if (!bPlacementMode && !m_bTimerStop)
	{
		// ゲームの経過フレームを加算
		m_nCntGame++;
		// 60フレーム経過ごとに残り時間を1秒減らす。
		if (m_nCntGame % 60 == 0)
		{
			m_pTimer->AddScore(-1);
		}

		// タイマーが0ならランキング画面への終了処理を開始する。
		if (m_pTimer->GetScore() <= 0)
		{
			EndScene(MODE_RANKING);
		}
	}

	// 配置モード外でEnterを押した場合だけランキングへ移動する。
	if (!bPlacementMode && pKey->GetTrigger(DIK_RETURN))
	{
		m_NextScene = MODE_RANKING;
		pManager->SetMode(m_NextScene);
	}
	// ほかの終了条件で遷移が予約済みなら、保存して次のシーンへ進む。
	else if (!bPlacementMode && m_bEnd == true)
	{
		pManager->SetScore(m_pScore->GetScore());			// 獲得スコアを保存
		pManager->SetTimeLimit(m_pTimer->GetScore());		// 残り制限時間
		pManager->SetMode(m_NextScene);
	}


}

//==================================================================================
// 描画
//==================================================================================
void CGame::Draw(void)
{

}

//==================================================================================
// シーンの終了
//==================================================================================
void CGame::EndScene(CScene::MODE nextmode)
{
	m_bEnd = true;
	m_NextScene = nextmode;
}

//==================================================================================
// 敵に見つかったとき (プレイヤーの上に「！」を出し、画面を少し止める)
//==================================================================================
void CGame::FoundPlayer(void)
{
	// 演出は最初に見つかったときだけにする
	if (m_bFound == true)
	{
		return;
	}
	m_bFound = true;

	// プレイヤーがいれば、その頭の上に「！」を出す
	if (m_pPlayer != nullptr && m_pFoundMark == nullptr)
	{
		D3DXVECTOR3 pos = m_pPlayer->GetPos() + D3DXVECTOR3(0.0f, FOUND_MARK_HEIGHT, 0.0f);

		// 「！」のビルボードを生成し、何よりも手前に通常の半透明合成で描くようにする
		m_pFoundMark = CBillboard::Create(pos, FOUND_MARK_SIZE, FOUND_MARK_SIZE, CTexture::TEX_FOUND);
		m_pFoundMark->SetZTest(false);
		m_pFoundMark->SetAddBlend(false);

		// 画面が止まっている間は数えないので、動き出してからの時間を入れる
		m_nFoundMarkLife = FOUND_MARK_FRAME;
	}

	// 画面をビタッと止める
	CManager::GetManager()->SetHitStop(FOUND_HITSTOP_FRAME);
}