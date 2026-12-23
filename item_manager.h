//==================================================================================
//
// アイテムの出現管理クラス.h [item_manager.h]
// Author : Nagate
//
//==================================================================================
#ifndef _ITEMMANAGER_H_
#define _ITEMMANAGER_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "item.h"
#include <vector>
#include <string>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MAX_ITEM_AWAVE		64			// 1ウェーブに呼べる敵の最大数
#define MAX_WAVE			32			// ウェーブ数の最大数
#define MAX_FILENAME		64			// ファイル名の保存上限
#define ITEM_MANAGER_FILE	"data\\TEXT\\ItemManager.txt"	// アイテム配置ファイル (指定がないとき)

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CItemManager
{
public:
	// アイテムの呼び出しパターン情報構造体
	typedef struct
	{
		vector<D3DXVECTOR3> vpos;		// アイテムの生成位置
		int nNumItem;					// 生成するアイテムの数
		int nIdx;						// パターンのインデックス
	}PATTERN_INFO;

	// 固定配置のアイテム情報構造体
	typedef struct
	{
		D3DXVECTOR3 pos;				// 配置位置 (アイテムは上下に動くので、置いたときの位置を保存に使う)
		CItem* pItem;					// 出ているアイテム (取られたらnullptr)
	}FIXED_INFO;

	CItemManager();
	~CItemManager();

	void Init(const char* pFilePath = ITEM_MANAGER_FILE);
	void Uninit(void);
	void Update(void);
	void CallPattern(int nNum);
	void LoadFile(const char* pFilePath);
	void SaveFile(void);

	const std::vector<CItem *> *GetAllItem(void)const { return &m_vpItem; }
	bool Remove(CItem *DeadItem);		// 管理しているアイテムなら消してtrueを返す

	int AddCombo(int nScore);							// アイテムを取ったときにコンボを増やし、倍率を掛けたスコアを返す
	int GetCombo(void) const { return m_nCombo; }		// 今のコンボ数 (途切れていれば0)

	bool AddFixed(D3DXVECTOR3 pos);										// 固定配置のアイテムを追加する
	void RemoveFixed(int nIdx);											// 固定配置のアイテムを配置から外す
	const std::vector<FIXED_INFO>* GetFixed(void) const { return &m_vFixed; }	// 固定配置の一覧

private:
	std::vector<CItem*> m_vpItem;				// ウェーブで出したアイテムへのポインタ
	std::vector<PATTERN_INFO> m_vPattern;		// アイテムの呼び出しパターン
	std::vector<FIXED_INFO> m_vFixed;			// 固定配置のアイテム
	std::string m_FilePath;						// 読み込んだファイルのパス (保存先にも使う)
	bool m_bWaveEnable;							// ランダムウェーブを動かすか
	int m_nNumPattern;							// パターン数
	int m_nNumItem;								// ウェーブで出ているアイテムの数
	int m_nTimeLimit;							// アイテムが消えるまでの時間制限カウント
	int m_nCountCreate;							// 生成までのカウンター
	int m_nCombo;								// 連続で取ったアイテムの数
	int m_nComboCount;							// 最後に取ってからのフレーム数

};


#endif // !_ITEMMANAGER_H_