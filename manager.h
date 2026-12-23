//==================================================================================
//
//  ゲームマネージャー [manager.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _MANAGER_H_
#define _MANAGER_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"
#include "camera.h"
#include "scene.h"
#include "input.h"
#include "fade.h"
#include "pause.h"

// シーン代替読み込み
#include "light.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CRenderer;
class CInputKeyboard;
class CDebugProc;
class CInputMouse;
class CInputJoypad;
class CObject3D;
class CObjectX;
class CObject2D;
class CTexture;
class CSound;

//**********************************************************************************
// マネージャークラス定義
//**********************************************************************************
class CManager
{
public:
	CManager();
	~CManager();

	HRESULT Init(HINSTANCE hInstance, HWND hWnd, BOOL bWindow);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	CRenderer* GetRenderer(void);
	CInputKeyboard* GetInputKeyboard(void);
	static CManager* GetManager(void);
	CInputMouse* GetInputMouse(void);
	CInputJoypad* GetInputJoypad(void);
	CDebugProc* GetDebugProc(void);
	CScene* GetScene(void) { return m_pScene; }
	CCamera* GetCamera(void) { return m_pCamera; }
	CTexture* GetTexture(void) { return m_pTexture; }
	CSound* GetSound(void) { return m_pSound; }
	bool GetPause(void) { return m_bPause; }
	void SetPause(bool bPause);			// ポーズの開閉(音の一時停止・再開も行う)
	CPause* GetPauseMenu(void) { return m_pPause; }

	// ヒットストップ(指定フレームの間、画面を止める。描画と音はそのまま)
	void SetHitStop(int nFrame) { m_nHitStop = nFrame; }
	int GetHitStop(void) { return m_nHitStop; }

	// フェード付きでシーンを切り替える(フェード中に呼ばれても無視)
	void SetMode(CScene::MODE mode, CFade::TYPE fadeType = CFade::TYPE_BLACK, int nFadeFrame = FADE_DEFAULT_FRAME);
	// フェードなしで即座にシーンを切り替える(CFadeが画面を覆いきった時に呼ぶ)
	void ChangeMode(CScene::MODE mode);
	CFade* GetFade(void) { return m_pFade; }
	CScene::MODE GetMode(void);

	void SetScore(int nScore) { m_nScore = nScore; }
	int GetScore(void) { return m_nScore; }

	void SetTimeLimit(int nLimit) { m_nTimeLimit = nLimit; }
	int GetTimeLimit(void) { return m_nTimeLimit; }

	// タイトルで放置されて見せるランキングか(スコアを登録せず、時間でタイトルへ戻る)
	void SetRankingDemo(bool bDemo) { m_bRankingDemo = bDemo; }
	bool IsRankingDemo(void) { return m_bRankingDemo; }

private:
	CRenderer* m_pRenderer;				// レンダラーインスタンスへのポインタ
	CInputKeyboard* m_pInputKeyboard;	// キーボードインスタンスへのポインタ
	CInputMouse* m_pInputMouse;			// マウスインスタンスへのポインタ
	CInputJoypad* m_pInputJoypad;		// ジョイパッドインスタンスへのポインタ
	CDebugProc* m_pDebugProc;			// デバッグ表示
	CCamera* m_pCamera;					// カメラ
	CTexture* m_pTexture;				// テクスチャ管理
	CSound* m_pSound;					// サウンド管理

	CFade* m_pFade;						// シーン遷移フェード
	CScene* m_pScene;					// 現在のシーン

	CPause* m_pPause;					// ポーズメニュー
	bool m_bPause;						// ポーズ中か
	bool m_bInGame;						// リスタート
	int m_nHitStop;						// ヒットストップの残りフレーム数

	int m_nScore;						// ゲームからランキングへの受け渡し用
	int m_nTimeLimit;					// 死んだときの保存用
	bool m_bRankingDemo;				// タイトルで放置されて見せるランキングか
};

#endif // !_MANAGER_H_

