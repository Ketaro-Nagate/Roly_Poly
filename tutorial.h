//==================================================================================
//
// チュートリアルシーン [tutorial.h]
// Author : Nagate
//
//==================================================================================
#ifndef _TUTORIAL_H_
#define _TUTORIAL_H_
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "manager.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CLight;
class CPlayer;
class CProp;
class CTutorialStep;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CTutorial :public CScene
{
public:
	CTutorial();
	~CTutorial();

	HRESULT Init(CScene::MODE mode)override;
	void Uninit(void);
	void Update(void);
	void Draw(void);

	CPlayer* GetPlayer(void) override { return m_pPlayer; }
	CProp* GetProp(void) override { return m_pProp; }

private:
	static const int NUM_LIGHT = 3;		// ライトの数

	CLight* m_pLight[NUM_LIGHT];		// ライト
	CPlayer* m_pPlayer;					// プレイヤー
	CProp* m_pProp;						// オブジェクト配置 (床もここで生成)
	CTutorialStep* m_pStep;				// ステップの進行 (実体はオブジェクト管理側で破棄される)
	bool m_bOcclusion;					// カメラとプレイヤーの間のモデルを半透明にするか(F4キーで切り替え)

};

#endif // !_TUTORIAL_H_
