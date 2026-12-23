//========================================================================
//
// アイテムの出現管理クラス [item_manager.cpp]
// Author : Nagate
//
//========================================================================

//************************************************************************
// インクルードファイル
//************************************************************************
#include "item_manager.h"
#include "manager.h"
#include "input.h"
#include <assert.h>
#include <algorithm>
#include "util.h"

#include<string>
#include<fstream>
#include<functional>
#include<sstream>
#include <random>
#include <iomanip>

//************************************************************************
// マクロ定義
//************************************************************************
#define AWAVE_LIMIT		(600)			// １ウェーブごとの時間制限
#define CREATE_TIME		(120)			// アイテム生成の待機時間
#define COMBO_FRAME		(90)			// コンボがつながる時間 (前のアイテムを取ってからのフレーム数)
#define COMBO_RATE_MIN	(2)				// スコアに倍率が付き始めるコンボ数
#define COMBO_RATE_STEP	(10)			// 倍率が1段階上がるコンボ数の間隔
#define COMBO_RATE_ADD	(20)			// 1段階ごとに増える倍率 (%、20で0.2倍)

//========================================================================
// コンストラクタ
//========================================================================
CItemManager::CItemManager()
{
	m_bWaveEnable = false;
	m_nTimeLimit = 0;
	m_nCountCreate = 0;
	m_nNumPattern = 0;
	m_nNumItem = 0;
	m_nCombo = 0;
	m_nComboCount = 0;
}

//========================================================================
// デストラクタ
//========================================================================
CItemManager::~CItemManager()
{
}

//========================================================================
// 初期化
//========================================================================
void CItemManager::Init(const char* pFilePath)
{
	// アイテム設置情報読み込み
	LoadFile(pFilePath);

	// 固定配置のアイテムを全部出す
	for (size_t i = 0; i < m_vFixed.size(); i++)
	{
		m_vFixed[i].pItem = CItem::Create(m_vFixed[i].pos, NULL_D3DXVECTOR3, ITEM_MODEL_FILE);
	}
}

//========================================================================
// 終了
//========================================================================
void CItemManager::Uninit(void)
{
	// 配置を保存する (取られたアイテムも、置いた位置は残す)
	SaveFile();

	// アイテムの実体はオブジェクト管理側が破棄するので、参照だけ外す
	m_vpItem.clear();
	m_vFixed.clear();

	// カウンターを０にする
	m_nNumItem = 0;
}

//========================================================================
// 更新
//========================================================================
void CItemManager::Update(void)
{
	// コンボ中なら、最後に取ってからの時間を数える
	if (m_nCombo > 0)
	{
		m_nComboCount++;

		// 時間内に次を取れなかったら、コンボを途切れさせる
		if (m_nComboCount > COMBO_FRAME)
		{
			m_nCombo = 0;
			m_nComboCount = 0;
		}
	}

	// ランダムウェーブを使わないなら、固定配置だけで何もしない
	if (m_bWaveEnable == false)
	{
		return;
	}

	// 生成カウンターの更新
	if (m_vpItem.empty())		// アイテムが生成されているか
	{// 未生成
		m_nTimeLimit = 0;
		m_nCountCreate++;

		// 生成タイミングを待機
		if (m_nCountCreate >= CREATE_TIME)
		{// 待機時間終了
			//--- 配置パターン生成 ---//
			CallPattern(2);
			m_nCountCreate = 0;		// カウントリセット
		}
	}
	else
	{// 生成済
		// 時間制限で消去準備
		if (m_nTimeLimit >= AWAVE_LIMIT)
		{
			for (auto pItem : m_vpItem)
			{
				pItem->SetScalingMode(true);		// サイズの縮小開始
				pItem->SetTimeUp(true);				// 時間切れ告知
			}
		}
		else
		{
			// 時間制限のカウントアップ
			m_nTimeLimit++;
		}

		// 時間制限到達後処理
		if (m_nTimeLimit == AWAVE_LIMIT)
		{
			// アイテムのモデルサイズを確認し、縮小終了なら消去
			for (auto iter = m_vpItem.begin(); iter != m_vpItem.end(); )
			{
				CItem* pItem = *iter;

				if (pItem->GetSize() <= 0.0f)
				{// 消去
					m_nNumItem--;
					pItem->Uninit();

					iter = m_vpItem.erase(iter);
				}
				else
				{// イテレータを進める
					++iter;
				}
			}

		}
	}
}

//==================================================================================
// 死んだアイテムが自らを消去
//==================================================================================
bool CItemManager::Remove(CItem* DeadItem)
{
	// ウェーブで出したアイテムから自身を検索
	auto iter = std::find(m_vpItem.begin(), m_vpItem.end(), DeadItem);

	// 見つかったら消去
	if (iter != m_vpItem.end())		// end()はコンテナの終端位置を示す！
	{
		m_nNumItem--;					// 総数を減らす
		(*iter)->Uninit();				// ()がないと、iter->Uninit()の返り値のポインタになる
		m_vpItem.erase(iter);			// イテレータから自身を消去
		return true;
	}

	// 固定配置のアイテムから自身を検索
	for (size_t i = 0; i < m_vFixed.size(); i++)
	{
		// 見つかったら、置いた位置は残して実体だけ消す
		if (m_vFixed[i].pItem == DeadItem)
		{
			m_vFixed[i].pItem = nullptr;
			DeadItem->Uninit();
			return true;
		}
	}

	// 管理していないアイテムだった
	return false;
}

//==================================================================================
// アイテムを取ったときにコンボを増やし、倍率を掛けたスコアを返す
//==================================================================================
int CItemManager::AddCombo(int nScore)
{
	// コンボを増やし、次を待つ時間を最初から数え直す
	m_nCombo++;
	m_nComboCount = 0;

	// 倍率 (%)。小数の誤差が出ないように整数で計算する
	int nRate = 100;

	// コンボがつながっていれば倍率を上げる (2～9で1.2倍、10～19で1.4倍、20～29で1.6倍…)
	if (m_nCombo >= COMBO_RATE_MIN)
	{
		nRate += (m_nCombo / COMBO_RATE_STEP + 1) * COMBO_RATE_ADD;
	}

	// 倍率を掛けたスコアを返す
	return nScore * nRate / 100;
}

//==================================================================================
// 固定配置のアイテムを追加する
//==================================================================================
bool CItemManager::AddFixed(D3DXVECTOR3 pos)
{
	// アイテムを生成
	CItem* pItem = CItem::Create(pos, NULL_D3DXVECTOR3, ITEM_MODEL_FILE);

	// 生成できなければ追加しない
	if (pItem == nullptr)
	{
		return false;
	}

	// 置いた位置とアイテムを一覧に登録
	FIXED_INFO info;
	info.pos = pos;
	info.pItem = pItem;
	m_vFixed.push_back(info);
	return true;
}

//==================================================================================
// 固定配置のアイテムを配置から外す
//==================================================================================
void CItemManager::RemoveFixed(int nIdx)
{
	// 範囲外の番号なら何もしない
	if (nIdx < 0 || nIdx >= (int)m_vFixed.size())
	{
		return;
	}

	CItem* pItem = m_vFixed[nIdx].pItem;

	// まだ取られていないアイテムなら、実体も終了させる
	if (pItem != nullptr && !pItem->IsDead())
	{
		pItem->Uninit();
	}

	// 一覧から外す (保存もされなくなる)
	m_vFixed.erase(m_vFixed.begin() + nIdx);
}

//==================================================================================
// アイテムの生成
//==================================================================================
void CItemManager::CallPattern(int nNum)
{
	// パターンが無ければ生成しない
	if (m_nNumPattern <= 0)
	{
		return;
	}

	// 生成パターン数が最大値を超えていないか確認
	if (nNum > m_nNumPattern)
	{// 超えていたら最大値に矯正
		nNum = m_nNumPattern;
	}

	//----- ランダム生成準備 -----//
	// シードを取得
	std::random_device seed_gen;
	// 疑似乱数エンジンを初期化
	std::mt19937 engine(seed_gen());

	// パターン番号を並べてシャッフルし、先頭から使うことで同じパターンを2回選ばないようにする
	vector<int> vnOrder;
	for (int nCnt = 0; nCnt < m_nNumPattern; nCnt++)
	{
		vnOrder.push_back(nCnt);
	}
	std::shuffle(vnOrder.begin(), vnOrder.end(), engine);

	//----- 指定分パターン生成 -----//
	for (int nPattern = 0; nPattern < nNum; nPattern++)
	{
		const int nIdx = vnOrder[nPattern];		// 生成するパターン

		// 指定パターンのアイテムを生成
		for (int nCnt = 0; nCnt < m_vPattern[nIdx].nNumItem; nCnt++)
		{
			m_vpItem.push_back(CItem::Create(m_vPattern[nIdx].vpos[nCnt], NULL_D3DXVECTOR3, ITEM_MODEL_FILE));
			m_nNumItem++;
		}
	}
}

//==================================================================================
// アイテムの設置情報テキスト読み込み
//==================================================================================
void CItemManager::LoadFile(const char* pFilePath)
{
	std::string line;		// 行データ
	std::string label;		// ラベル
	char equal;				// = テスト

	PATTERN_INFO PatternInfo;		// 一時保存用
	D3DXVECTOR3 pos;
	bool bFixed = false;			// SET_FIXEDの中を読んでいるか

	//====== ファイルデータを読み込み ======//
	std::ifstream readfile(pFilePath);

	// 開けなければ何もしない (保存先も覚えないので、空のファイルで上書きもしない)
	if (!readfile.is_open())
	{
		return;
	}

	// 保存先にも使うので、読み込んだファイルのパスを覚えておく
	m_FilePath = pFilePath;

	// １行ずつ読み込む
	while (std::getline(readfile, line))
	{
		std::istringstream iss(line);

		// 空行などを除外
		if (!(iss >> label))
		{
			continue;
		}

		// 固定配置の読み込み開始
		if (label == "SET_FIXED")
		{
			bFixed = true;
			continue;
		}

		// 固定配置の読み込み終了
		if (label == "END_FIXED")
		{
			bFixed = false;
			continue;
		}

		// アイテムの読み込み開始
		if (label == "SET_PATTERN")
		{// 次の読み込みに備える
			PatternInfo.vpos.clear();
			PatternInfo.nNumItem = 0;
			PatternInfo.nIdx = -1;
			continue;
		}

		// アイテムの生成
		if (label == "END_PATTERNSET")
		{
			// ここでセットパターンを登録する
			m_vPattern.push_back(PatternInfo);
			m_nNumPattern++;
			continue;
		}

		// 項目名と = を読み込む
		if (!(iss >> equal) || equal != '=')
		{
			continue;
		}

		// ランダムウェーブを動かすか
		if (label == "WAVE_ENABLE")
		{
			int nEnable = 0;
			iss >> nEnable;
			m_bWaveEnable = (nEnable != 0);
		}
		else if (label == "POS")
		{// 位置を読み込み
			iss >> pos.x >> pos.y >> pos.z;

			// 固定配置の中なら固定配置に、そうでなければパターンに入れる
			if (bFixed)
			{
				FIXED_INFO info;
				info.pos = pos;
				info.pItem = nullptr;
				m_vFixed.push_back(info);
			}
			else
			{
				PatternInfo.vpos.push_back(pos);		// 値を保存
				PatternInfo.nNumItem++;					// カウント増
			}
		}
		else if (label == "ID")
		{// インデックスを読み込み
			iss >> PatternInfo.nIdx;
		}
	}

	// 読み込みファイルを閉じる
	readfile.close();
}

//==================================================================================
// アイテムの設置情報テキスト書き出し
//==================================================================================
void CItemManager::SaveFile(void)
{
	// ファイルを読み込めていなければ、書き出し先が分からないので何もしない
	if (m_FilePath.empty())
	{
		return;
	}

	// 読み込んだファイルへ書き出す (開けなければ何もしない)
	std::ofstream writefile(m_FilePath);
	if (!writefile.is_open())
	{
		return;
	}

	writefile << std::fixed << std::setprecision(1);

	//--- ヘッダーと設定 ---//
	writefile << "//===================================================================================\n"
			  << "// ItemManager\n"
			  << "//===================================================================================\n\n"
			  << "WAVE_ENABLE = " << (m_bWaveEnable ? 1 : 0) << "\n\n";

	//--- 固定配置 (置いたときの位置) ---//
	writefile << "SET_FIXED\n";
	for (size_t i = 0; i < m_vFixed.size(); i++)
	{
		const D3DXVECTOR3& fixedPos = m_vFixed[i].pos;
		writefile << "POS = " << fixedPos.x << " " << fixedPos.y << " " << fixedPos.z << "\n";
	}
	writefile << "END_FIXED\n\n";

	//--- ランダムウェーブのパターン ---//
	for (size_t i = 0; i < m_vPattern.size(); i++)
	{
		const PATTERN_INFO& pattern = m_vPattern[i];

		writefile << "SET_PATTERN\n";
		for (size_t nCnt = 0; nCnt < pattern.vpos.size(); nCnt++)
		{
			writefile << "POS = " << pattern.vpos[nCnt].x << " " << pattern.vpos[nCnt].y << " " << pattern.vpos[nCnt].z << "\n";
		}
		writefile << "ID = " << pattern.nIdx << "\n"
				  << "END_PATTERNSET\n\n";
	}
}