//==================================================================================
//
//   タイトルの選択メニュークラス [title_menu.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _TITLE_MENU_H_
#define _TITLE_MENU_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CTitleMenu :public CObject
{
public:
	// メニューの項目(上から順に並ぶ)
	typedef enum
	{
		MENU_GAMESTART = 0,	// ゲーム開始
		MENU_TUTORIAL,		// チュートリアル
		MENU_MAX			// 何も決定していない
	}MENU;

	CTitleMenu();
	~CTitleMenu();

	static CTitleMenu* Create(void);
	HRESULT Init(void);
	void Uninit(void);
	void Update(void);		// 選択中ボタンの拡縮アニメ
	void Draw(void);

	MENU UpdateInput(void);	// W/Sで選択、Enterで決定(決定した項目を返す。無ければMENU_MAX)

private:
	void SetVtx(void);					// 選択状態を頂点に反映
	float GetButtonScale(int nMenu);	// ボタンの現在の拡大率

	LPDIRECT3DVERTEXBUFFER9 m_pVtxBuff;		// 頂点バッファ(ボタンの数)
	LPD3DXFONT m_pFont;						// テクスチャが無い間の仮文字表示用
	LPD3DXSPRITE m_pSprite;					// 仮文字を拡縮して描くためのスプライト
	int m_anTexIdx[MENU_MAX];				// ボタンのテクスチャ番号(無ければ-1)
	int m_nSelect;							// 選択中の項目
	int m_nCntAnim;							// 選択中ボタンの拡縮アニメ用カウンター
};

#endif // !_TITLE_MENU_H_
