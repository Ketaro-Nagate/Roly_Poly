//==================================================================================
//
//  ランキングシーン [ranking.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "ranking.h"
#include "tcp_client.h"
#include "score.h"
#include "manager.h"
#include "input.h"
#include "texture.h"
#include "sound.h"

#include <fstream>
#include <algorithm>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define _ONLINE_RANKING	_						// ランキングのオンライン対応
#define IPADDRESS			("127.0.0.1")		// ランキング接続先のIPアドレス
#define PORTNUMBER			(22333)				// ポート番号
#define RANKING_DEMO_TIME	(60 * 4)			// タイトルから放置で来た時、タイトルへ戻るまでのフレーム数(4秒)

//==================================================================================
// コンストラクタ
//==================================================================================
CRanking::CRanking() :CScene(MODE_RANKING)
{
	m_pClient = nullptr;
	m_pBg = nullptr;
	m_pProp = nullptr;
	m_bDemo = false;
	m_nCntDemo = 0;
}

//==================================================================================
// デストラクタ
//==================================================================================
CRanking::~CRanking()
{
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CRanking::Init(CScene::MODE mode)
{
#ifndef _ONLINE_RANKING
	// ランキングクライアント生成
	if (m_pClient == nullptr)
	{
		//--- IPアドレスをローカルに固定 ---//
		const char* pIPAddress = IPADDRESS;

		//--- ポート番号---//
		int nPortNum = PORTNUMBER;

		m_pClient = new CTcpClient;
		m_pClient->Init(pIPAddress, nPortNum);
	}
#endif // !_ONLINE_RANKING
	 
#if 0
	// 背景生成
	if (m_pBg == nullptr)
	{
		// 画面中心に設定
		m_pBg = CObject2D::Create(D3DXVECTOR3(SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f, 0.0f), 1280.0f, 720.0f);

		// テクスチャ割り当て
		m_pBg->BindTexture(CManager::GetManager()->GetTexture()->GetAddress(0));
	}
#endif // 0

	CTexture* pTex = CManager::GetManager()->GetTexture();			// テクスチャへのポインタ
																																	
	// 背景の生成
	if (m_pBg == nullptr)
	{
		m_pBg = CObject2D::Create(D3DXVECTOR3(SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f, 0.0f), SCREEN_WIDTH, SCREEN_HEIGHT);
		m_pBg->BindTexture(pTex->GetAddress(CTexture::TEX_RANK_BG));
		m_pBg->SetColor(D3DXCOLOR(1.0f,1.0f,1.0f,0.5f));
	}

	for (int nCnt = 0; nCnt < 5; nCnt++)
	{
		// 順位表示の生成
		m_vpRank.push_back(CObject2D::Create(
			D3DXVECTOR3(200.0f,
						SCREEN_HEIGHT * 0.3f + nCnt * 100,
						0.0f),
						120.0f,
						120.0f));

		m_vpRank[nCnt]->BindTexture(pTex->GetAddress(CTexture::TEX_RANK_1 + nCnt));

		// 表示スコアの生成
		m_vpScore.push_back(CScore::Create(
			D3DXVECTOR3(SCREEN_WIDTH * 0.4f,				// x座標
						SCREEN_HEIGHT * 0.3f + nCnt * 100,	// y座標
						0.0f),								// z座標
						60.0f,								// 幅
						60.0f,								// 高さ
						5));								// 桁数
	}


	// タイトルで放置されて来たかを受け取る
	m_bDemo = CManager::GetManager()->IsRankingDemo();
	m_nCntDemo = 0;

	// テキストファイルからスコア読み込みと更新(放置で来た時はスコアを登録せず表示だけ)
	WriteRankingData(CManager::GetManager()->GetScore(), !m_bDemo);

	// 最新スコアは使用したら消しておく
	CManager::GetManager()->SetScore(0);

	// サウンドがあれば、ランキングのBGMに切り替える(画面のフェードが明けてから流れる)
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->PlayBGM(CSound::LABEL_BGM_RANKING);
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CRanking::Uninit(void)
{
#ifndef _ONLINE_RANKING
	// クライアント
	if (m_pClient != nullptr)
	{
		// サーバークライアントの終了処理
		m_pClient->Uninit();

		// インスタンス破棄
		delete m_pClient;
		m_pClient = nullptr;
		
	}
#endif // !_ONLINE_RANKING

	m_vpRank.clear();
	m_vpScore.clear();

	// 放置で見せるランキングの合図を戻す(次にゲームから来た時は通常のランキングにする)
	CManager::GetManager()->SetRankingDemo(false);

	// オブジェクトを破棄
	CObject::ReleaseAll();
}

//==================================================================================
// 更新
//==================================================================================
void CRanking::Update(void)
{
	CInputKeyboard* pKey = CManager::GetManager()->GetInputKeyboard();	// キーボード取得

	// Enterでタイトルへ戻る
	if (pKey->GetTrigger(DIK_RETURN))
	{
		// タイトル画面へ切り替える
		CManager::GetManager()->SetMode(CScene::MODE_TITLE);
	}

	// タイトルで放置されて来た時は、一定時間でタイトルへ戻る
	if (m_bDemo == true)
	{
		m_nCntDemo++;

		// 時間が来たらタイトル画面へ切り替える(フェード中は無視される)
		if (m_nCntDemo >= RANKING_DEMO_TIME)
		{
			CManager::GetManager()->SetMode(CScene::MODE_TITLE);
		}
	}
}

//==================================================================================
// 描画
//==================================================================================
void CRanking::Draw(void)
{

}

//==================================================================================
// ランキングデータの書き込み
//==================================================================================
void CRanking::WriteRankingData(int nRankingData, bool bAddScore)
{
	std::vector<int>vFiledata;

	//====== ファイルデータを読み込み ======//
	std::ifstream readfile("data\\TEXT\\Ranking.txt");

	int nData;		// 読み込んだ値を受け取る

	// ファイルから読み込み
	if (readfile.is_open())
	{
		while (readfile >> nData)
		{
			// 値を保存
			vFiledata.push_back(nData);
		}
	}

	// 最新の値もソートに組み込む(表示だけの時は組み込まない)
	if (bAddScore == true)
	{
		vFiledata.push_back(nRankingData);
	}

	// 読み込みファイルを閉じる
	readfile.close();

	//====== ランキング更新処理 ======//
	std::sort(vFiledata.begin(), vFiledata.end(), std::greater<int>());

	//====== データを書き出す ======//
	std::ofstream writefile("data\\TEXT\\Ranking.txt");		// 書き出し用ファイル

	// 最小の値を削除(resize()を覚えよう！)
	if (vFiledata.size() > 5)
	{
		vFiledata.resize(5);
	}

	// ファイルに出力
	if (writefile.is_open())
	{
		int nCntScore = 0;

		for (auto score : vFiledata)
		{
			// 数値 + 改行
			writefile << score << std::endl;

			// 表示枠の数を超えない範囲で、読み込んだ数値を入れる
			if (nCntScore < (int)m_vpScore.size())
			{
				m_vpScore[nCntScore]->AddScore(score);
			}
			nCntScore++;
		}
	}

	// ファイルクローズ
	writefile.close();

}