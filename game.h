//==================================================================================
//
// ゲームモードクラス [game.h]
// Author : Nagate
//
//==================================================================================
#ifndef _GAME_H_
#define _GAME_H_
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "manager.h"
#include <memory>
#include "input.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CCamera;
class CLight;
class CPlayer;
class CObject3D;
class CProp;
class CEnemy;
class CEnemyManager;
class CScore;
class CLife;
class CStartUI;
class CItemManager;
class CBillboard;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CGame :public CScene
{
public:
	typedef enum
	{
		GAMEMODE_PLAY = 0,			// プレイ中
		GAMEMODE_CLEAR,				// クリア
		GAMEMODE_DEFEAT,			// 失敗
		GAMEMODE_MAX
	}GAMEMODE;

	CGame();
	~CGame();

	HRESULT Init(CScene::MODE mode)override;
	void Uninit(void);
	void Update(void);
	void Draw(void);

	CPlayer* GetPlayer(void) override { return m_pPlayer; }
	CLight* GetLight(void) { return m_pLight[0]; }
	CScore* GetScore(void) { return m_pScore; }
	CProp* GetProp(void) override { return m_pProp; }
	CEnemyManager* GetEnemyManager(void) { return m_pEnemyManager; }
	CItemManager* GetItemManager(void) { return m_pItemManager; }
	void EndScene(CScene::MODE nextmode);
	void RequestRespawn(void) { m_bRespawn = true; }	// スタート地点からのやり直しを頼む(暗転してからRespawnが呼ばれる)
	void Respawn(void);					// プレイヤーと敵を最初の状態に戻す(画面が隠れている間にフェードから呼ぶ)
	void FoundPlayer(void);				// 敵に見つかったとき(「！」を出して画面を少し止める)

private:
	CLight* m_pLight[3];				// ライト
	CPlayer* m_pPlayer;					// プレイヤー
	CProp* m_pProp;						// オブジェクト配置
	CScore* m_pScore;					// スコア
	CScore* m_pCombo;					// コンボ数の表示
	CObject2D* m_pComboTex;				// コンボ数の下に出すポリゴン
	bool m_bEnd;						// シーン終了
	bool m_bRespawn;					// スタート地点からのやり直しを頼まれているか
	CScene::MODE m_NextScene;			// 次のシーンモード
	bool m_bPause;						// ポーズ中か
	CItemManager* m_pItemManager;		// アイテムマネージャー
	CObject2D* m_pScoreTex;				// スコアテクスチャ
	CScore* m_pTimer;					// 残り時間
	int m_nCntGame;						// ゲームの時間経過
	bool m_bTimerStop;					// タイマー停止中か(Oキーで切り替え)
	bool m_bOcclusion;					// カメラとプレイヤーの間のモデルを半透明にするか(F4キーで切り替え)
	CEnemyManager* m_pEnemyManager;		// 敵のマネージャ
	CBillboard* m_pFoundMark;			// 見つかったときにプレイヤーの上に出す「！」
	int m_nFoundMarkLife;				// 「！」を出しておく残りフレーム数


};

#endif // !_GAME_H_
