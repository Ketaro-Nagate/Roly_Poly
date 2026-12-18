//==================================================================================
//
//   ポーズメニュークラス [pause.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _PAUSE_H_
#define _PAUSE_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CPause
{
public:
	// メニューの項目(上から順に並ぶ)
	typedef enum
	{
		MENU_CONTINUE = 0,	// ゲームに戻る
		MENU_RETRY,			// ゲームシーンをもう一度
		MENU_QUIT,			// タイトルに戻る
		MENU_MAX			// 何も決定していない
	}MENU;

	CPause();
	~CPause();

	HRESULT Init(void);
	void Uninit(void);
	MENU Update(void);		// 決定した項目を返す(決定していなければMENU_MAX)
	void Draw(void);

	void Open(void);		// ポーズを開いた時の初期化(選択をCONTINUEに戻す)

private:
	void SetVtx(void);					// 選択状態を頂点に反映
	float GetButtonScale(int nMenu);	// ボタンの現在の拡大率

	LPDIRECT3DVERTEXBUFFER9 m_pVtxBuff;		// 頂点バッファ(背景1枚 + 見出し1枚 + ボタン)
	LPD3DXFONT m_pFont;						// テクスチャが無い間の仮文字表示用(ボタン)
	LPD3DXFONT m_pFontTitle;				// テクスチャが無い間の仮文字表示用(見出し)
	LPD3DXSPRITE m_pSprite;					// 仮文字を拡縮して描くためのスプライト
	int m_anTexIdx[MENU_MAX];				// ボタンのテクスチャ番号(無ければ-1)
	int m_nTitleTexIdx;						// 見出しのテクスチャ番号(無ければ-1)
	int m_nSelect;							// 選択中の項目
	int m_nCntAnim;							// 選択中ボタンの拡縮アニメ用カウンター
};

#endif // !_PAUSE_H_
