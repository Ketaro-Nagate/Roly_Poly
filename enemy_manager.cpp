//========================================================================
// 
// エネミーの出現管理クラス [enemy_manager.cpp]
// Author : Nagate
// 
//========================================================================

//************************************************************************
// インクルードファイル
//************************************************************************
#include "enemy_manager.h"
#include "manager.h"
#include "input.h"
#include <assert.h>
#include <algorithm>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include "util.h"
#include "enemy_bird.h"

//========================================================================
// コンストラクタ
//========================================================================
CEnemyManager::CEnemyManager()
{
	m_nNumEnemy = 0;
	m_nMaxEnemy = 0;
	m_nCountDead = 0;
	m_nFrequency = 0;
	m_nCountCreate = 0;
	m_bEdited = false;
}

//========================================================================
// デストラクタ
//========================================================================
CEnemyManager::~CEnemyManager()
{
}

//========================================================================
// エネミーマネージャーの生成
//========================================================================
CEnemyManager* CEnemyManager::Create(int nFrequency, int nMaxEnemy)
{
	// メモリ生成
	CEnemyManager* pEnemyManager = new CEnemyManager;

	// 初期化
	pEnemyManager->Init(nFrequency, nMaxEnemy);

	return pEnemyManager;
}

//========================================================================
// 初期化
//========================================================================
void CEnemyManager::Init(int nFrequency, int nMaxEnemy)
{
	m_nFrequency = nFrequency;		// 生成頻度
	m_nMaxEnemy = nMaxEnemy;		// 最大数

	LoadFile();
}

//========================================================================
// 終了
//========================================================================
void CEnemyManager::Uninit(void)
{
	// 設置モードで追加した配置を保存する
	SaveFile();

	// vectorを全消去
	m_vpEnemy.clear();

	// カウンターを０にする
	m_nNumEnemy = 0;
}

//========================================================================
// 更新
//========================================================================
void CEnemyManager::Update(void)
{
	CManager *pManager = CManager::GetManager();
	CInputKeyboard *pKey = pManager->GetInputKeyboard();

	// 生成カウンターの更新
	m_nCountCreate++;

	// 生成タイミングを待機
	if (m_nFrequency == m_nCountCreate)
	{// 生成
		for (auto it = m_vEnemyInfo.begin(); it != m_vEnemyInfo.end(); ++it)
		{
			// 出した敵を配置情報にも覚えておく (設置モードで消すときに使う)
			it->pEnemy = CEnemyBird::Create(
				it->pos,
				it->rot,
				it->move,
				it->nType,
				it->nInterval,
				GetModelFile());
			m_vpEnemy.push_back(it->pEnemy);
		}
	}
}

//==================================================================================
// 死んだエネミーが自らを消去
//==================================================================================
void CEnemyManager::Remove(CEnemy* DeadEnemy)
{
	// 配置情報が覚えている敵なら、覚えるのをやめる
	for (size_t i = 0; i < m_vEnemyInfo.size(); i++)
	{
		if (m_vEnemyInfo[i].pEnemy == DeadEnemy)
		{
			m_vEnemyInfo[i].pEnemy = nullptr;
		}
	}

	// vectorから自身を検索
	auto iter = std::find(m_vpEnemy.begin(), m_vpEnemy.end(), DeadEnemy);

	// 見つかったら消去
	if (iter != m_vpEnemy.end())		// end()はコンテナの終端位置を示す！
	{
		m_nNumEnemy--;					// 総数を減らす
		(*iter)->Uninit();				// ()がないと、iter->Uninit()の返り値のポインタになる
		m_vpEnemy.erase(iter);			// イテレータから自身を消去
		return;
	}
}

//==================================================================================
// 配置情報を追加する (設置モードから呼ぶ)
//==================================================================================
void CEnemyManager::AddEnemy(ENEMY_INFO info)
{
	// 何体目に追加されたかを登録番号にする (読み込み順の続き)
	info.nIdx = static_cast<int>(m_vEnemyInfo.size());
	info.pEnemy = nullptr;

	// もう敵を出し終わっているなら、この敵だけすぐ出す
	// (まだなら、出すタイミングで一覧からまとめて出る)
	if (m_nCountCreate >= m_nFrequency)
	{
		info.pEnemy = CEnemyBird::Create(
			info.pos,
			info.rot,
			info.move,
			info.nType,
			info.nInterval,
			GetModelFile());
		m_vpEnemy.push_back(info.pEnemy);
	}

	m_vEnemyInfo.push_back(info);

	// 終了時に保存する
	m_bEdited = true;
}

//==================================================================================
// 配置情報を外し、出ている敵も消す (設置モードの削除用)
//==================================================================================
void CEnemyManager::RemoveInfo(int nIdx)
{
	// 範囲外の番号なら何もしない
	if (nIdx < 0 || nIdx >= static_cast<int>(m_vEnemyInfo.size()))
	{
		return;
	}

	CEnemy* pEnemy = m_vEnemyInfo[nIdx].pEnemy;

	// この配置から出ている敵がいれば、一覧から外してモデルごと消す
	if (pEnemy != nullptr)
	{
		auto iter = std::find(m_vpEnemy.begin(), m_vpEnemy.end(), pEnemy);
		if (iter != m_vpEnemy.end())
		{
			m_vpEnemy.erase(iter);
		}

		// まだ消えていなければ終了する
		if (!pEnemy->IsDead())
		{
			pEnemy->UninitAll();
		}
	}

	// 配置情報から外す (保存もされなくなる)
	m_vEnemyInfo.erase(m_vEnemyInfo.begin() + nIdx);

	// 登録番号を読み込み順に振り直す
	for (size_t i = 0; i < m_vEnemyInfo.size(); i++)
	{
		m_vEnemyInfo[i].nIdx = static_cast<int>(i);
	}

	// 終了時に保存する
	m_bEdited = true;
}

//==================================================================================
// 敵の設置情報テキスト書き出し (設置モードで追加したときだけ)
//==================================================================================
void CEnemyManager::SaveFile(void)
{
	// 配置を変えていなければ、元のファイルをそのまま残す
	if (m_bEdited == false)
	{
		return;
	}

	// 配置ファイルへ書き出す (開けなければ何もしない)
	std::ofstream writefile(ENEMY_MANAGER_FILE);
	if (!writefile.is_open())
	{
		return;
	}

	writefile << std::fixed << std::setprecision(3);

	//--- ヘッダーとモデルファイル ---//
	writefile << "//===================================================================================\n"
			  << "// EnemyManager\n"
			  << "// TYPE : 0 = UTURN / 1 = ROTATION / 2 = BOX\n"
			  << "// INTERVAL : frames until turning (UTURN / BOX)\n"
			  << "//===================================================================================\n\n"
			  << "FILENAME = " << GetModelFile() << "\n\n";

	//--- 配置情報 ---//
	for (size_t i = 0; i < m_vEnemyInfo.size(); i++)
	{
		const ENEMY_INFO& info = m_vEnemyInfo[i];

		writefile << "SET_ENEMY\n"
				  << "POS = " << info.pos.x << " " << info.pos.y << " " << info.pos.z << "\n"
				  << "ROT = " << info.rot.x << " " << info.rot.y << " " << info.rot.z << "\n"
				  << "MOVE = " << info.move.x << " " << info.move.y << "\n"
				  << "TYPE = " << info.nType << "\n"
				  << "INTERVAL = " << info.nInterval << "\n"
				  << "END_ENEMYSET\n\n";
	}

	// 保存したので、次に呼ばれても書き直さない
	m_bEdited = false;
}

//==================================================================================
// 出ている敵を全部、配置した場所に戻して探索からやり直させる
//==================================================================================
void CEnemyManager::ResetEnemy(void)
{
	for (size_t i = 0; i < m_vEnemyInfo.size(); i++)
	{
		const ENEMY_INFO& info = m_vEnemyInfo[i];

		// この配置から敵が出ていて、まだ消えていなければ戻す
		if (info.pEnemy != nullptr && !info.pEnemy->IsDead())
		{
			info.pEnemy->ResetSearch(info.pos, info.rot, info.move);
		}
	}
}

//==================================================================================
// 敵の生成量を調整
//==================================================================================
void CEnemyManager::SetLevel(int nFrequency, int nMaxEnemy)
{
	m_nFrequency = nFrequency;		// 生成頻度
	m_nMaxEnemy = nMaxEnemy;		// 最大数
}

//==================================================================================
// 敵の設置情報テキスト読み込み
//==================================================================================
void CEnemyManager::LoadFile(void)
{
	std::string line;		// 行データ
	std::string label;		// ラベル
	char equal;				// = テスト

	ENEMY_INFO EnemyInfo;		// 一時保存用
	char acFileName[128] = "data\\MODEL\\Bird.x";

	//====== ファイルデータを読み込み ======//
	std::ifstream readfile(ENEMY_MANAGER_FILE);

	if (readfile.is_open() == false)
	{
		return;
	}

	// ファイルから読み込み
	if (readfile.is_open())
	{
		if (readfile.eof())
		{
			// すでにファイル終端の状態
			int n = 0;
		}

		// １行ずつ読み込む
		while (std::getline(readfile, line))
		{
			std::istringstream iss(line);

			// 空行などを除外
			if (!(iss >> label))
			{
				continue;
			}

			// アイテムの読み込み開始
			if (label == "SET_ENEMY")
			{// 次の読み込みに備える
				EnemyInfo.pos = NULL_D3DXVECTOR3;
				EnemyInfo.rot = NULL_D3DXVECTOR3;
				EnemyInfo.move = D3DXVECTOR2(0.0f, 0.0f);
				EnemyInfo.nType = 0;
				EnemyInfo.nInterval = 0;
				EnemyInfo.pEnemy = nullptr;
				continue;
			}

			// アイテムの生成
			if (label == "END_ENEMYSET")
			{
				// 何体目に読み込まれたかを登録番号にする (0から順番)
				EnemyInfo.nIdx = static_cast<int>(m_vEnemyInfo.size());

				// ここでセットパターンを登録する
				m_vEnemyInfo.push_back(EnemyInfo);
				continue;
			}

			// 項目名と = を読み込む
			if (!(iss >> equal) || equal != '=')
			{
				continue;
			}

			if (label == "FILENAME")
			{// ファイル名を読み込み
				iss >> m_sFileName;
			}

			if (label == "POS")
			{// 位置を読み込み
				iss >> EnemyInfo.pos.x >> EnemyInfo.pos.y >> EnemyInfo.pos.z;
			}
			else if (label == "ROT")
			{// 位置を読み込み
				iss >> EnemyInfo.rot.x >> EnemyInfo.rot.y >> EnemyInfo.rot.z;
			}
			else if (label == "MOVE")
			{// 位置を読み込み
				iss >> EnemyInfo.move.x >> EnemyInfo.move.y;
			}
			else if (label == "TYPE")
			{// 位置を読み込み
				iss >> EnemyInfo.nType;
			}
			else if (label == "INTERVAL")
			{// 位置を読み込み
				iss >> EnemyInfo.nInterval;
			}
		}
	}

	// 読み込みファイルを閉じる
	readfile.close();
}