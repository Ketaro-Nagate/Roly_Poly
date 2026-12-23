//==================================================================================
//
//   ランキング[ranking.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _RANKING_H_
#define _RANKING_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include<vector>
#include "scene.h"
#include "object2D.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CTcpClient;
class CScore;
class CProp;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CRanking : public CScene
{
public:
	CRanking();
	~CRanking();

	HRESULT Init(CScene::MODE mode);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	void WriteRankingData(int nRankingData, bool bAddScore = true);	// bAddScore=falseなら表示だけ

private:
	void UpdateNewRecord(void);			// ランキング入りした今回のスコアの点滅

	CTcpClient* m_pClient;				// ランキングサーバーのクライアント
	CObject2D* m_pBg;					// 背景テクスチャ
	CProp* m_pProp;						// 背景になるオブジェクト配置
	std::vector<CScore*>m_vpScore;		// 表示スコア
	std::vector<CObject2D*>m_vpRank;	// スコア横順位表示
	bool m_bDemo;						// タイトルで放置されて来たか
	int m_nCntDemo;						// 放置で来た時、タイトルへ戻るまでのカウンター
	int m_nNewRank;						// 今回のスコアが入った順位の番号(0が1位、-1ならランク外)
	int m_nCntBlink;					// 点滅用のカウンター
	
};

#endif // !_RANKING_H_