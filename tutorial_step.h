//==================================================================================
//
// チュートリアルのステップ進行 [tutorial_step.h]
// Author : Nagate
//
//==================================================================================
#ifndef _TUTORIAL_STEP_H_
#define _TUTORIAL_STEP_H_
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CPlayer;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CTutorialStep :public CObject
{
public:
	// クリア条件の種類
	typedef enum
	{
		COND_MOVE = 0,		// 決まった距離だけ動く
		COND_BRAKE,			// ブレーキを決まった時間かける
		COND_DRIFT,			// ドリフトで加速を出す
		COND_BOUNCE,		// 花で跳ねる
		COND_ITEM,			// アイテムを取る
		COND_MAX
	}CONDITION;

	// 1つのステップの中の段階
	typedef enum
	{
		PHASE_EXPLAIN = 0,	// 説明を見せる (まだ条件は数えない)
		PHASE_PLAY,			// 練習中 (条件を満たすまで待つ)
		PHASE_CLEAR,		// クリアの表示 (少し待って次へ)
		PHASE_FINISH,		// 全ステップ終了
		PHASE_MAX
	}PHASE;

	// 1つのステップの情報
	typedef struct
	{
		const char* pTitle;		// 見出し
		const char* pText;		// 操作の説明
		CONDITION condition;	// クリア条件
		float fValue;			// 条件に使う数値 (距離・フレーム数・回数)
	}STEP_INFO;

	CTutorialStep();
	~CTutorialStep();

	static CTutorialStep* Create(void);
	HRESULT Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	bool IsFinish(void) { return m_phase == PHASE_FINISH; }

private:
	void StartStep(void);								// 今のステップを始める (数え始めの値を覚える)
	void StartPlay(CPlayer* pPlayer);					// 練習を始める (花・アイテムを出す)
	float GetProgress(CPlayer* pPlayer);				// 今のステップの進み具合 (0.0～1.0)
	D3DXVECTOR3 GetFrontPos(CPlayer* pPlayer, float fDistance);	// プレイヤーの前の位置
	void DrawString(const char* pText, LPD3DXFONT pFont, RECT rect, D3DXCOLOR col);	// 影付きで文字を描く

	static const STEP_INFO m_aStep[];		// ステップの一覧
	static const int m_nNumStep;			// ステップの数

	LPD3DXFONT m_pFontTitle;		// 見出し用のフォント
	LPD3DXFONT m_pFontText;			// 説明用のフォント

	int m_nStep;					// 今のステップ番号
	PHASE m_phase;					// 今の段階
	int m_nCounter;					// 段階が始まってからのフレーム数

	float m_fMoveDist;				// 練習中に動いた距離
	int m_nBrakeFrame;				// 練習中にブレーキをかけたフレーム数
	D3DXVECTOR3 m_posOld;			// 前のフレームのプレイヤーの位置
	int m_nStartCount;				// ステップを始めたときのプレイヤーの回数 (ドリフト加速・跳ねた・取った)
};

#endif // !_TUTORIAL_STEP_H_
