//==================================================================================
//
//   フェード処理クラス[fade.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _FADE_H_
#define _FADE_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "scene.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define FADE_DEFAULT_FRAME	(30)		// フェードにかける標準フレーム数(片道)

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CFade
{
public:
	// フェードの色
	typedef enum
	{
		TYPE_BLACK = 0,		// 黒く遷移
		TYPE_WHITE,			// 白く遷移
		TYPE_MAX
	}TYPE;

	// フェードの状態
	typedef enum
	{
		STATE_NONE = 0,		// 何もしていない
		STATE_OUT,			// フェードアウト中(画面が隠れていく)
		STATE_IN,			// フェードイン中(画面が見えていく)
		STATE_MAX
	}STATE;

	CFade();
	~CFade();

	HRESULT Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	// 次のシーンを指定してフェードを開始する(フェード中なら無視)
	bool Set(CScene::MODE modeNext, TYPE type = TYPE_BLACK, int nFrame = FADE_DEFAULT_FRAME);

	// シーンは切り替えず、画面が隠れたところでゲームのやり直し処理を呼ぶフェードを開始する(フェード中なら無視)
	bool SetRespawn(TYPE type = TYPE_BLACK, int nFrame = FADE_DEFAULT_FRAME);

	// 画面が覆われた状態からフェードインだけ行う(ゲーム起動時など)
	void StartIn(TYPE type = TYPE_BLACK, int nFrame = FADE_DEFAULT_FRAME);

	STATE GetState(void) { return m_state; }
	bool IsFading(void) { return m_state != STATE_NONE; }

private:
	void SetVtxColor(void);				// 現在の色と透明度を頂点に反映
	void SetHoldBGM(bool bHold);		// 次のシーンのBGMを待たせる・待たせていたBGMを流す
	static float CalcStep(int nFrame);	// 1フレームあたりの透明度変化量

	LPDIRECT3DVERTEXBUFFER9 m_pVtxBuff;	// 頂点バッファ
	STATE m_state;						// 現在の状態
	TYPE m_type;						// フェードの色
	CScene::MODE m_modeNext;			// 次のシーン
	bool m_bRespawn;					// シーンを切り替えず、今のシーンのままスタート地点からやり直すか
	float m_fAlpha;						// 現在の透明度(0.0f:透明 ～ 1.0f:不透明)
	float m_fStep;						// 1フレームあたりの透明度変化量
};

#endif // !_FADE_H_
