//==================================================================================
//
//  ゲームマネージャー [manager.cpp]
//  Author : NAGATE
//
//==================================================================================
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "manager.h"
#include "renderer.h"
#include "DebugProc.h"
#include "object2D.h"
#include "object3D.h"
#include "texture.h"
#include "scene.h"
#include "sound.h"

#include "player.h"
#include "prop.h"
#include "field.h"
#include "wall.h"
#include "item.h"
#include "score.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define NUM_LIGHT		3		// ライトの数
#define TIME_LIMIT		90		// 制限時間

//==================================================================================
// コンストラクタ
//==================================================================================
CManager::CManager()
{
	m_pRenderer = nullptr;
	m_pInputKeyboard = nullptr;
	m_bInGame = false;
	m_bPause = false;
	m_nHitStop = 0;
	m_pDebugProc = nullptr;
	m_pInputMouse = nullptr;
	m_pInputJoypad = nullptr;
	m_pCamera = nullptr;
	m_pScene = nullptr;
	m_pTexture = nullptr;
	m_pSound = nullptr;
	m_pFade = nullptr;
	m_pPause = nullptr;

	m_nScore = 0;
	m_nTimeLimit = 0;
	m_bRankingDemo = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CManager::~CManager()
{

}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CManager::Init(HINSTANCE hInstance, HWND hWnd, BOOL bWindow)
{
	CObject::ReleaseAll();

	//--- レンダラーインスタンス生成・初期化 ---//
	if (m_pRenderer == nullptr)
	{
		// レンダラーを生成
		m_pRenderer = new CRenderer;

		// 描画デバイスが無いと以降の処理ができないので、初期化に失敗したら終了する
		if (FAILED(m_pRenderer->Init(hWnd, bWindow)))
		{
			return E_FAIL;
		}
	}

	//--- テクスチャの読み込み ---//
	if (m_pTexture == nullptr)
	{
		m_pTexture = CTexture::GetInstance();
		m_pTexture->Register("data\\TEXTURE\\0_effect000.jpg");			// エフェクト
		m_pTexture->Register("data\\TEXTURE\\wall004.png");				// 壁
		m_pTexture->Register("data\\TEXTURE\\field_001.png");			// 床
		m_pTexture->Register("data\\TEXTURE\\warning_001.png");			// 敵の警告表示
		m_pTexture->Register("data\\TEXTURE\\title.png");				// タイトルロゴ
		m_pTexture->Register("data\\TEXTURE\\under.png");				// 地面
		m_pTexture->Register("data\\TEXTURE\\food.png");				// 取得アイテム
		m_pTexture->Register("data\\TEXTURE\\ranking_1_000.png");		// 順位表示_1
		m_pTexture->Register("data\\TEXTURE\\ranking_2_000.png");		// 順位表示_2
		m_pTexture->Register("data\\TEXTURE\\ranking_3_000.png");		// 順位表示_3
		m_pTexture->Register("data\\TEXTURE\\ranking_4_000.png");		// 順位表示_4
		m_pTexture->Register("data\\TEXTURE\\ranking_5_000.png");		// 順位表示_5
		m_pTexture->Register("data\\TEXTURE\\bg.png");					// ランキング背景
		m_pTexture->Register("data\\TEXTURE\\number001.png");
		m_pTexture->Register("data\\TEXTURE\\FindUI.png");				// 敵に見つかったときの「！」
		m_pTexture->Register("data\\TEXTURE\\spark.png");				// 火花
		m_pTexture->Register("data\\TEXTURE\\RANKING.png");				// "RANKING"の文字
		m_pTexture->Register("data\\TEXTURE\\COMBO!.png");				// "COMBO!"の文字
	}

	//--- サウンドインスタンス生成・初期化 ---//
	if (m_pSound == nullptr)
	{
		// サウンドを生成
		m_pSound = new CSound;

		// 音が鳴らなくてもゲームは遊べるので、初期化に失敗したらサウンドだけ破棄して続ける
		if (FAILED(m_pSound->Init(hWnd)))
		{
			delete m_pSound;
			m_pSound = nullptr;
		}
	}

	//--- キーボードインスタンス生成・初期化 ---//
	if (m_pInputKeyboard == nullptr)
	{
		// キーボード入力を生成
		m_pInputKeyboard = new CInputKeyboard;

		// キーボードが使えないと操作できないので、初期化に失敗したら終了する
		if (FAILED(m_pInputKeyboard->Init(hInstance, hWnd)))
		{
			return E_FAIL;
		}
	}

	//--- マウスインスタンス生成・初期化 ---//
	if (m_pInputMouse == nullptr)
	{
		// マウス入力を生成
		m_pInputMouse = new CInputMouse;

		// マウスが使えないと操作できないので、初期化に失敗したら終了する
		if (FAILED(m_pInputMouse->Init(hInstance, hWnd)))
		{
			return E_FAIL;
		}
	}

	//--- ジョイパッドインスタンス生成・初期化 ---//
	if (m_pInputJoypad == nullptr)
	{
		// ジョイパッド入力を生成
		m_pInputJoypad = new CInputJoypad;

		// ジョイパッドの初期化(未接続でもキーボードで遊べるので失敗扱いにはしない)
		m_pInputJoypad->Init(hInstance, hWnd);
	}

	//--- デバッグ表示 ---//
	if (m_pDebugProc == nullptr)
	{
		m_pDebugProc = new CDebugProc;
		m_pDebugProc->Init();
	}

	//--- カメラの生成 ---//
	if (m_pCamera == nullptr)
	{
		m_pCamera = new CCamera;
		m_pCamera->Init();
	}

	//--- ポーズメニューの生成 ---//
	// まだポーズメニューが無ければ生成する(テクスチャ管理の後に作る)
	if (m_pPause == nullptr)
	{
		// ポーズメニューを生成
		m_pPause = new CPause;

		// メニューが無くてもゲームは遊べるので、初期化に失敗したらメニューだけ破棄して続ける
		if (FAILED(m_pPause->Init()))
		{
			m_pPause->Uninit();
			delete m_pPause;
			m_pPause = nullptr;
		}
	}

	//--- フェードの生成 ---//
	// まだフェードが無ければ生成する
	if (m_pFade == nullptr)
	{
		// フェードを生成
		m_pFade = new CFade;

		// フェードが無くても遷移はできるので、初期化に失敗したらフェードだけ破棄して続ける
		if (FAILED(m_pFade->Init()))
		{
			m_pFade->Uninit();
			delete m_pFade;
			m_pFade = nullptr;
		}
	}

	// フェードがあれば、起動直後は黒からフェードインさせる
	if (m_pFade != nullptr)
	{
		m_pFade->StartIn(CFade::TYPE_BLACK);
	}

	//--- シーンを生成 ---//
	if (m_pScene == nullptr)
	{
		m_pScene = CScene::Create(CScene::MODE_TITLE);
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CManager::Uninit(void)
{
	// シーンと所有物を先に終了し、描画デバイスが有効な間にリソースを解放する。
	if (m_pScene != nullptr)
	{
		m_pScene->Uninit();
		delete m_pScene;
		m_pScene = nullptr;
	}

	// シーン終了後に、鳴っている音を止めてサウンドを破棄する
	if (m_pSound != nullptr)
	{
		// サウンドの終了
		m_pSound->Uninit();

		// サウンドのインスタンスを破棄
		delete m_pSound;
		m_pSound = nullptr;
	}

	// ポーズメニューの頂点バッファとフォントは描画デバイスが有効な間に解放する
	if (m_pPause != nullptr)
	{
		// ポーズメニューの終了
		m_pPause->Uninit();

		// ポーズメニューのインスタンスを破棄
		delete m_pPause;
		m_pPause = nullptr;
	}

	// フェードの頂点バッファは描画デバイスが有効な間に解放する
	if (m_pFade != nullptr)
	{
		// フェードの終了
		m_pFade->Uninit();

		// フェードのインスタンスを破棄
		delete m_pFade;
		m_pFade = nullptr;
	}

	// シーン終了後に残った管理対象だけを解放する。
	CObject::ReleaseAll();
	//CObject::CheckDead();
	if (m_pRenderer != nullptr)
	{
		// レンダラーの終了
		m_pRenderer->Uninit();

#ifndef CSCENE_COBJECT			// オブジェクトが破棄してくれる
#else							// マネージャーで消す
		// レンダラーのインスタンスを破棄
		delete m_pRenderer;
		m_pRenderer = nullptr;
#endif // !CSCENE_COBJECT
	}

	if (m_pInputKeyboard != nullptr)
	{
		// キーボードの終了
		m_pInputKeyboard->Uninit();

		// キーボードのインスタンスを破棄
		delete m_pInputKeyboard;
		m_pInputKeyboard = nullptr;
	}

	if (m_pInputMouse != nullptr)
	{
		// マウスの終了
		m_pInputMouse->Uninit();

		// マウスのインスタンスを破棄
		delete m_pInputMouse;
		m_pInputMouse = nullptr;
	}

	if (m_pInputJoypad != nullptr)
	{
		// ジョイパッドの終了
		m_pInputJoypad->Uninit();

		// ジョイパッドのインスタンスを破棄
		delete m_pInputJoypad;
		m_pInputJoypad = nullptr;
	}

	if (m_pDebugProc != nullptr)
	{
		// デバッグ表示の終了
		m_pDebugProc->Uninit();

		// デバッグ表示のインスタンスを破棄
		delete m_pDebugProc;
		m_pDebugProc = nullptr;
	}

	if (m_pCamera != nullptr)
	{
		// カメラの終了
		m_pCamera->Uninit();

		// カメラのインスタンスを破棄
		delete m_pCamera;
		m_pCamera = nullptr;
	}

	if (m_pTexture != nullptr)
	{
		// テクスチャの破棄
		m_pTexture->Unload();
		delete m_pTexture;
		m_pTexture = nullptr;
	}
}

//==================================================================================
// 更新
//==================================================================================
void CManager::Update(void)
{
	//--- デバイス類更新 ---//
	m_pInputKeyboard->Update();
	m_pInputMouse->Update();
	m_pInputJoypad->Update();

	// パッドの値をデバッグ表示に出す(入力の確認用)
	m_pInputJoypad->PrintState(m_pDebugProc);

	// フェード中か(フェード中はポーズの開閉・メニュー操作を受け付けない)
	bool bFading = (m_pFade != nullptr && m_pFade->IsFading());

	//--- ポーズの開閉・メニュー操作 ---//
	const bool bPauseOld = m_bPause;		// このフレームの最初にポーズ中だったか

	// ゲーム中にP・パッドのSTARTを押したらポーズを開閉する
	if (!bFading && GetMode() == CScene::MODE_GAME && (m_pInputKeyboard->GetTrigger(DIK_P) || m_pInputJoypad->GetTrigger(JOYKEY_START)))
	{
		SetPause(!m_bPause);
	}
	// ポーズ中ならメニューを操作する(開いたフレームは決定させない)
	else if (!bFading && m_bPause == true && m_pPause != nullptr)
	{
		// 決定した項目に合わせて処理する
		switch (m_pPause->Update())
		{
		case CPause::MENU_CONTINUE:
			// ポーズを閉じてゲームに戻る
			SetPause(false);
			break;

		case CPause::MENU_RETRY:
			// ポーズのままフェードし、画面が隠れたらゲームを作り直す
			SetMode(CScene::MODE_GAME);
			break;

		case CPause::MENU_QUIT:
			// ポーズのままフェードし、画面が隠れたらタイトルへ
			SetMode(CScene::MODE_TITLE);
			break;

		default:
			break;
		}
	}

	// ヒットストップ中なら、残りフレームを減らすだけで更新は止める (描画はそのまま続くので画面が止まって見える)
	if (m_bPause == false && m_nHitStop > 0)
	{
		m_nHitStop--;
	}
	// ポーズ中でなければ、カメラ・描画オブジェクト・シーンを更新する
	// (ポーズを閉じたフレームは、決定のボタンがゲームの操作にもならないように更新しない)
	else if (m_bPause == false && bPauseOld == false)
	{
		// カメラは、動いた後のプレイヤーを追うように描画オブジェクトの後で更新する (先だと1フレーム遅れ、速く飛んだとき画面から外れる)
		m_pRenderer->Update();
		m_pCamera->Update();

		// シーンが空なら更新しない
		if (m_pScene != nullptr)
		{
			m_pScene->Update();
		}
	}

	// フェードがあれば進める(画面が覆われた時点でここからシーンが切り替わる)
	if (m_pFade != nullptr)
	{
		m_pFade->Update();
	}

	// デバック表示の切り替え
	if (m_pInputKeyboard->GetTrigger(DIK_F1))
	{
		m_pDebugProc->SwitchDebugProc();
	}

	// Mキーでゲームの音のミュートを切り替える
	if (m_pSound != nullptr && m_pInputKeyboard->GetTrigger(DIK_M))
	{
		m_pSound->SetMute(!m_pSound->IsMute());
	}

	// サウンドがあれば、BGMのフェードを進める
	if (m_pSound != nullptr)
	{
		m_pSound->Update();
	}


}

//==================================================================================
// 描画
//==================================================================================
void CManager::Draw(void)
{
	m_pRenderer->Draw();

	//if(m_pScene != nullptr)
		//m_pScene->Draw();
}

//==================================================================================
// レンダラー取得
//==================================================================================
CRenderer* CManager::GetRenderer(void)
{
	return m_pRenderer;
}

//==================================================================================
// キーボード取得
//==================================================================================
CInputKeyboard* CManager::GetInputKeyboard(void)
{
	return m_pInputKeyboard;
}

//==================================================================================
// マウス取得
//==================================================================================
CInputMouse* CManager::GetInputMouse(void)
{
	return m_pInputMouse;
}

//==================================================================================
// ジョイパッド取得
//==================================================================================
CInputJoypad* CManager::GetInputJoypad(void)
{
	return m_pInputJoypad;
}

//==================================================================================
// マネージャー取得
//==================================================================================
CManager* CManager::GetManager(void)
{
	static CManager manager;

	return &manager;
}

//==================================================================================
// デバッグ表示取得
//==================================================================================
CDebugProc* CManager::GetDebugProc(void)
{
	return m_pDebugProc;
}

//==================================================================================
// モードセット
//==================================================================================
void CManager::SetMode(CScene::MODE mode, CFade::TYPE fadeType, int nFadeFrame)
{
	// フェードが無ければ即座に切り替える
	if (m_pFade == nullptr)
	{
		ChangeMode(mode);
		return;
	}

	// フェードを開始する(フェード中に呼ばれた場合は無視される)
	m_pFade->Set(mode, fadeType, nFadeFrame);
}

//==================================================================================
// モード切り替え(フェードなしで即座に)
//==================================================================================
void CManager::ChangeMode(CScene::MODE mode)
{
	// ポーズ中に遷移した場合(RETRY・QUIT)は、前のシーンの音を止めてポーズを解除する
	if (m_bPause == true)
	{
		// サウンドがあれば、一時停止で止めた音だけ捨てて一時停止状態を戻す(決定音は鳴らしたままにする)
		if (m_pSound != nullptr)
		{
			m_pSound->DiscardPause();
		}

		m_bPause = false;
	}

	// 現在のモードの破棄
	if (m_pScene != nullptr)
	{
		m_pScene->Uninit();

		delete m_pScene;

		m_pScene = nullptr;
	}

	// すべてのオブジェクトの破棄
	CObject::ReleaseAll();

	// 新しいモードの生成
	m_pScene = CScene::Create(mode);

}

//==================================================================================
// ポーズの開閉
//==================================================================================
void CManager::SetPause(bool bPause)
{
	// 状態が変わらないなら何もしない
	if (m_bPause == bPause)
	{
		return;
	}

	m_bPause = bPause;

	// 開いた時は、メニューの選択をCONTINUEに戻す
	if (m_bPause == true && m_pPause != nullptr)
	{
		m_pPause->Open();
	}

	// サウンドがあれば、ポーズに合わせて音を一時停止・再開する
	if (m_pSound != nullptr)
	{
		// ポーズ中なら止め、解除なら続きから鳴らす
		if (m_bPause == true)
		{
			m_pSound->Pause();
		}
		else
		{
			m_pSound->Resume();
		}
	}
}

//==================================================================================
// 現在のモードを取得
//==================================================================================
CScene::MODE CManager::GetMode(void)
{
	// シーンが無ければ無効値を返す
	if (m_pScene == nullptr)
	{
		return CScene::MODE_MAX;
	}

	return m_pScene->GetMode();
}