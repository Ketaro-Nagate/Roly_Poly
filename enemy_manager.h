//==================================================================================
// 
// エネミーの出現管理クラス.h [enemy_manager.h]
// Author : Nagate
// 
//==================================================================================
#ifndef _ENEMYMANAGER_H_
#define _ENEMYMANAGER_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "enemy.h"
#include <vector>
#include <string>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MAX_ENEMY_AWAVE		64			// 1ウェーブに呼べる敵の最大数
#define MAX_WAVE			32			// ウェーブ数の最大数
#define MAX_FILENAME		64			// ファイル名の保存上限
#define ENEMY_MANAGER_FILE	"data\\TEXT\\EnemyManager.txt"	// 敵の配置ファイル
#define ENEMY_MODEL_FILE	"data\\MODEL\\Bird.x"			// 敵のモデル (ファイルに指定がないとき)

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CEnemyManager
{
public:
	// 敵生成情報構造体
	typedef struct
	{
		D3DXVECTOR3 pos;		// 位置
		D3DXVECTOR3 rot;		// 角度
		D3DXVECTOR2 move;		// 移動量.x / 上昇量.y
		int nType;				// 動作タイプ
		int nInterval;			// 探知動作のターンインターバル
		int nIdx;				// 登録番号
		CEnemy* pEnemy;			// この配置から出ている敵 (まだ出していなければnullptr)
	}ENEMY_INFO;

	CEnemyManager();
	~CEnemyManager();

	static CEnemyManager* Create(int nFrequency, int nMaxEnemy);
	void Init(int nFrequency, int nMaxEnemy);
	void Uninit(void);
	void Update(void);
	void SetLevel(int nFrequency, int nMaxEnemy);
	void ResetEnemy(void);					// 出ている敵を全部、配置した場所に戻して探索からやり直させる
	void LoadFile(void);
	void SaveFile(void);

	const std::vector<CEnemy *> *GetAllEnemy(void)const { return &m_vpEnemy; }
	void Remove(CEnemy *DeadEnemy);

	const std::vector<ENEMY_INFO>* GetEnemyInfo(void) const { return &m_vEnemyInfo; }	// 配置情報の一覧
	void AddEnemy(ENEMY_INFO info);
	void RemoveInfo(int nIdx);				// 配置情報を外し、出ている敵も消す (設置モードの削除用)			// 配置情報を追加する (もう敵を出した後なら、すぐ生成する)
	const char* GetModelFile(void) const { return m_sFileName.empty() ? ENEMY_MODEL_FILE : m_sFileName.c_str(); }	// 敵のモデルファイル

private:
	std::vector<CEnemy*> m_vpEnemy;				// エネミーへのポインタ
	std::vector<ENEMY_INFO> m_vEnemyInfo;		// エネミーへのポインタ
	int m_nNumEnemy;							// 敵の数
	int m_nCountDead;							// 死んだ敵の数
	int m_nMaxEnemy;							// 呼び出す最大数
	int m_nCountCreate;							// 生成までのカウンター
	int m_nFrequency;							// 呼び出す頻度

	std::string m_sFileName;			// 読み込んだファイル名
	bool m_bEdited;						// 設置モードで配置を追加したか (追加したときだけ保存する)

};


#endif // !_ENEMYMANAGER_H_