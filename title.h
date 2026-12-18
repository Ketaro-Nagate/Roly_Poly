//==================================================================================
//
// タイトルシーンクラス [title.h]
// Author : Nagate
//
//==================================================================================
#ifndef _TITLE_H_
#define _TITLE_H_
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "manager.h"
#include <memory>
#include "object2D.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CObjectX;
class CLight;
class CTitleMenu;
class CInputKeyboard;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CTitle :public CScene
{
public:
	CTitle();
	~CTitle();

	HRESULT Init(CScene::MODE mode)override;
	void Uninit(void);
	void Update(void);
	void Draw(void);

private:
	void UpdateRun(float fAddAngle);			// プレイヤーを楕円に沿って走らせる
	bool IsAnyKeyPress(CInputKeyboard* pKey);	// 何かキーが押されているか

	static const int NUM_LIGHT_TITLE = 3;		// タイトルで使うライトの数

	CObject2D* m_pLogo;			// タイトルロゴ
	CObjectX* m_pPlayerModel;	// ロゴの下で走り回るプレイヤーのモデル
	float m_fRunAngle;			// 楕円の上のどこにいるか(角度)
	CLight* m_apLight[NUM_LIGHT_TITLE];	// モデルを照らすライト
	CTitleMenu* m_pMenu;		// GAME START / TUTORIALの選択メニュー
	int m_nCntIdle;				// 入力が無い時間(フレーム)
	bool m_bEnd;				// シーン終了

};

#endif // !_TITLE_H_
