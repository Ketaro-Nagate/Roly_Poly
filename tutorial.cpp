//==================================================================================
//
// チュートリアルシーン [tutorial.cpp]
// Author : Nagate
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "tutorial.h"
#include "camera.h"
#include "light.h"
#include "player.h"
#include "prop.h"
#include "input.h"
#include "DebugProc.h"
#include "sound.h"
#include "tutorial_step.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define TUTORIAL_PROP_FILE	"data\\TEXT\\TutorialProp.txt"	// チュートリアル用の配置ファイル

//==================================================================================
// コンストラクタ
//==================================================================================
CTutorial::CTutorial() :CScene(MODE_TUTORIAL)
{
	memset(&m_pLight, 0, sizeof(m_pLight));
	m_pPlayer = nullptr;
	m_pProp = nullptr;
	m_pStep = nullptr;
	m_bOcclusion = true;
}

//==================================================================================
// デストラクタ
//==================================================================================
CTutorial::~CTutorial()
{

}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CTutorial::Init(CScene::MODE mode)
{
	// 前のシーンのオブジェクトを全て破棄
	CObject::ReleaseAll();

	// シーンのモードを保存
	CScene::Init(mode);

	// サウンドがあれば、チュートリアルのBGMに切り替える(画面のフェードが明けてから流れる)
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->PlayBGM(CSound::LABEL_BGM_TUTORIAL);
	}

	//--- ライトの生成 ---//
	const D3DXVECTOR3 aLightDir[NUM_LIGHT] =
	{
		D3DXVECTOR3(0.2f, 0.8f, 0.4f),
		D3DXVECTOR3(-0.2f, -0.8f, -0.4f),
		D3DXVECTOR3(0.2f, -1.0f, 0.2f),
	};

	for (int nCntLight = 0; nCntLight < NUM_LIGHT; nCntLight++)
	{
		// ライトがまだ無ければ生成する
		if (m_pLight[nCntLight] == nullptr)
		{
			// ライトを生成して向きを設定
			m_pLight[nCntLight] = new CLight;
			m_pLight[nCntLight]->Init(aLightDir[nCntLight], nCntLight);
		}
	}

	//--- プロップ(床・配置モデル)の生成 ---//
	if (m_pProp == nullptr)
	{
		// チュートリアル用の配置ファイルを読み込む
		m_pProp = new CProp;
		m_pProp->Load(TUTORIAL_PROP_FILE);
	}

	//--- プレイヤーの生成 ---//
	if (m_pPlayer == nullptr)
	{
		// プレイヤーを生成
		m_pPlayer = CPlayer::Create(NULL_D3DXVECTOR3,NULL_D3DXVECTOR3);
	}

	//--- ステップの進行の生成 ---//
	if (m_pStep == nullptr)
	{
		// 説明・クリア条件の確認・表示をまとめて行う
		m_pStep = CTutorialStep::Create();
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CTutorial::Uninit(void)
{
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
		// プロップ破棄 (配置データはチュートリアル用のファイルへ保存される)
		m_pProp->Unload();

		// インスタンス破棄
		delete m_pProp;
		m_pProp = nullptr;
	}

	// プレイヤーの実体はオブジェクト管理側で破棄されるので、参照だけ外す
	m_pPlayer = nullptr;

	// ステップの進行の実体もオブジェクト管理側で破棄されるので、参照だけ外す
	m_pStep = nullptr;

	// オブジェクトを破棄
	CObject::ReleaseAll();

	// カメラリセット
	CManager::GetManager()->GetCamera()->ResetCamera();

#ifndef CSCENE_COBJECT
	CObject::Release();
#endif // !CSCENE_COBJECT
}

//==================================================================================
// 更新
//==================================================================================
void CTutorial::Update(void)
{
	CManager* pManager = CManager::GetManager();
	CInputKeyboard* pKey = pManager->GetInputKeyboard();
	CInputJoypad* pPad = pManager->GetInputJoypad();
	CDebugProc* pDebug = pManager->GetDebugProc();
	CCamera* pCamera = pManager->GetCamera();

	//--- 今のモードの名前を表示する ---//
	// 配置モード中か
	if (m_pProp != nullptr && m_pProp->GetSetMode())
	{
		pDebug->PrintDebug("========== [チュートリアル] 配置モード (F2で終了) ==========\n");
	}
	// カメラ操作モード中か
	else if (pCamera != nullptr && pCamera->IsControl())
	{
		pDebug->PrintDebug("========== [チュートリアル] カメラ操作モード (F3で戻る) ==========\n");
	}
	else
	{
		pDebug->PrintDebug("========== [チュートリアル] プレイモード ==========\n");
		pDebug->PrintDebug("F1 表示切替 / F2 配置モード / F3 カメラ操作モード / F4 半透明化 (%s)\n", m_bOcclusion ? "ON" : "OFF");
		pDebug->PrintDebug("Enter・パッドのSTART ゲームへ (チュートリアルの途中でもスキップできる)\n");
	}

#ifdef _DEBUG
	// 配置中のEnterは設置に使うため、シーンの遷移を止める
	const bool bPlacementMode = (m_pProp != nullptr) ? m_pProp->DebugPlacement(m_pPlayer) : false;
#else
	const bool bPlacementMode = false;
#endif

	//--- カメラとプレイヤーの間にあるモデルを半透明にする ---//
	// F4キーで半透明の処理のON/OFFを切り替える
	if (pKey->GetTrigger(DIK_F4))
	{
		m_bOcclusion ^= true;
	}

	// 配置モード中は削除範囲の表示に透明度を使うので、半透明の処理は止める
	if (!bPlacementMode && m_pProp != nullptr && m_pPlayer != nullptr && pCamera != nullptr)
	{
		// 視点からプレイヤーまでの間にあるモデルの透明度を更新
		m_pProp->UpdateOcclusion(pCamera->GetPosV(), m_pPlayer->GetPos(), m_bOcclusion);
	}

	// 配置モード外でEnter(パッドはSTART。Aはブレーキに使う)を押したらゲームへ進む
	if (!bPlacementMode && (pKey->GetTrigger(DIK_RETURN) || (pPad != nullptr && pPad->GetTrigger(JOYKEY_START))))
	{
		pManager->SetMode(MODE_GAME);
	}
}

//==================================================================================
// 描画
//==================================================================================
void CTutorial::Draw(void)
{

}
