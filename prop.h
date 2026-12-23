//==================================================================================
//
// 小物配置 [prop.h]
// Author : Nagate
//
//==================================================================================
#ifndef _PROP_H_
#define _PROP_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"
#include "objectX.h"
#include "petal.h"
#include <vector>
#include <string>
#include <istream>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MAX_REGIST		64			// 登録できるモデルの最大数
#define MAX_MODEL_SET	512			// モデルの配置上限(Prop内での)

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CObjectX;
class CPetalLine;
class CAreaBox;
class CWall;
class CField;
class CCubeObject;
class CBallObject;
class CPlayer;
class CInputKeyboard;
class CObject3D_Hit;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CProp
{
public:
	// 読み込んだモデルの定義情報
	struct PROP_MODEL_INFO
	{
		enum MODEL_TYPE { MODEL_UNKNOWN, MODEL_BALL, MODEL_CUBE, MODEL_PETAL };	// 種別(不明・球・箱・花弁)
		int index;                 // 読み込み順のモデル番号
		std::string path;          // モデルファイルのパス
		D3DXVECTOR2 size;          // 球の半径、キューブの横幅と縦幅、または花弁の平らな面の半幅と半奥行き
		D3DXVECTOR2 slope;         // 花弁の斜面の横の長さと高さ (花弁以外は使わない)
		bool bAuto;                // 花弁が触れただけで飛ばすか (花弁以外は使わない)
		MODEL_TYPE type;           // モデルの種別
	};
	CProp();
	~CProp();

	void Load(const char* cpFilePath);
	void Unload(void);
	void LoadProp(std::istream& readfile);
	void WriteSetData(void);
	bool DebugPlacement(CPlayer* pPlayer); // デバッグ用のモデル配置を更新
	void UpdateOcclusion(const D3DXVECTOR3& eye, const D3DXVECTOR3& target, bool bEnable); // 視点と対象の間にあるモデルを半透明にする (bEnableがfalseなら全部不透明へ戻す)

	int GetCreateModel(void) { return m_nCntModel; }
	void AddDeath(void) { m_nCountDeath++; }
	int GetDeath(void) { return m_nCountDeath; }
	void ResetDeath(void) { m_nCountDeath = 0; }

	bool GetSetMode(void) { return m_bDebugPlacement; }
	D3DXVECTOR3* GetPreviewPos(void) { return &m_PlacementPos; }

	const std::vector<CCubeObject*>* GetCubes(void) const { return &m_vpCube; }	// 配置した箱オブジェクトの一覧
	const std::vector<CBallObject*>* GetBalls(void) const { return &m_vpBall; }	// 配置した球オブジェクトの一覧

private:
	// 配置中のモード (F2で入る配置の中で切り替える)
	enum PLACE_MODE
	{
		PLACE_NORMAL = 0,	// モデル配置 (1/2)
		PLACE_ITEM,			// アイテム配置 (3)
		PLACE_ENEMY,		// 敵配置 (4)
		PLACE_SELECT,		// 複数選択・グループ変形 (5)
		PLACE_DELETE,		// 範囲削除 (Backspace)
	};
	PLACE_MODE GetPlaceMode(void) const;		// 今のモードを調べる
	bool ChangePlaceMode(PLACE_MODE next, CPlayer* pPlayer);	// 今のモードを片付けて、指定のモードへ移る (配置を続けられなければfalse)
	bool CreateAreaPreview(D3DXCOLOR col);		// 削除・選択で使う範囲ポリゴンを最初の大きさで作る

	void ReleasePlacementPreview(void);			// 配置プレビューの破棄
	bool CreatePlacementPreview(void);			// 配置プレビューの生成
	void ReleaseDeletePreview(void);			// 削除範囲プレビューの破棄
	bool CreateItemPreview(void);				// アイテム配置プレビューの生成
	void MovePlacementPos(CInputKeyboard* pKey);	// WASD/Space/Ctrlで配置位置を動かす
	bool UpdateItemMode(CInputKeyboard* pKey);	// アイテム配置モードを更新する
	bool CreateEnemyPreview(void);				// 敵配置プレビュー(鳥のモデルと警告範囲)の生成
	bool UpdateEnemyMode(CInputKeyboard* pKey);	// 敵配置モードを更新する
	void UpdateEnemySetting(CInputKeyboard* pKey);	// 敵のパラメータ設定(Enterの後)を更新する
	void SyncEnemyPreview(void);				// 敵配置プレビューを今の位置・向き・速さに合わせる
	void UpdatePetalSetting(CInputKeyboard* pKey, CPlayer* pPlayer);	// 花弁のパラメータ設定(Enterの後)を更新する
	void CalcPetalItemPos(const std::vector<D3DXVECTOR3>& vPoint);	// 予測線の上に、一定間隔でアイテムを置く位置を求める
	void UpdatePetalLine(CPlayer* pPlayer);		// 花弁の飛び先を計算して、予測線を表示する
	void HidePetalLine(void);					// 花弁の飛び先の予測線を隠す
	void RestoreDeleteHighlights(void);			// 半透明にしたモデルを元に戻す
	bool UpdateDeleteMode(CPlayer* pPlayer, CInputKeyboard* pKey); // 削除範囲モードを更新する
	bool UpdateSelectMode(CInputKeyboard* pKey); // 選択範囲とグループ変形を更新する
	void ApplySelectedHighlights(void);			// 選択中のモデルを半透明にする
	void ResizeSelectArea(float fHalfSize);		// 選択範囲の大きさを変えて、ポリゴンを作り直す
	bool IsInsideDeleteArea(const D3DXVECTOR3& modelPos, float halfWidth, float halfDepth) const;	// 削除範囲に入っているか
	bool IsInsideDeleteHeight(float fBottom, float fTop) const;	// 高さが削除・選択範囲に入っているか
	bool IsInsideDeleteHeight(CCubeObject* pCube) const;		// 箱オブジェクトの高さが削除・選択範囲に入っているか
	void UpdateAreaBox(CInputKeyboard* pKey, D3DXCOLOR col);	// 削除・選択範囲の高さをR/Fで変えて、範囲の箱を表示する
	void HideDeleteBox(void);					// 削除・選択範囲の箱を隠す
	bool CreateModelByIndex(int modelIndex, D3DXVECTOR3 pos, D3DXVECTOR3 rot, float fPetalPower = PETAL_BOUNCE_POWER);	// モデル番号を指定して生成 (花弁はバウンドの強さも指定)

	CObjectX* m_pObjectX[MAX_MODEL_SET];			// 生成されたモデルへのポインタ
	int m_nCntModel;								// 生成されたモデルのカウント
	int m_nCountDeath;								// 死んだアイテムを数える

	std::vector<CWall*> m_vpWall;					// 生成した壁へのポインタ
	std::vector<CField*>m_vpField;					// 床へのポインタ
	std::vector<CCubeObject*>m_vpCube;				// 箱オブジェクトへのポインタ
	std::vector<CBallObject*>m_vpBall;				// 球オブジェクトへのポインタ
	std::vector<PROP_MODEL_INFO> m_vModelInfo;	// 読み込んだモデルの定義

	bool m_bDebugDelete; // 削除範囲モード
	bool m_bDebugSelect; // 選択範囲モード
	bool m_bDebugItem; // アイテム配置モード
	bool m_bDebugEnemy; // 敵配置モード
	bool m_bEnemySetting; // 敵のパラメータ設定中か (Enterで位置を決めた後)
	int m_nEnemySettingCursor; // パラメータ設定で選んでいる項目
	int m_nEnemyType; // 置く敵の動き方 (CEnemyBird::SERCH_TYPE)
	float m_fEnemySpeed; // 置く敵の速さ (MOVEのX)
	int m_nEnemyInterval; // 置く敵の曲がるまでの時間 (INTERVAL、フレーム)
	bool m_bPetalSetting; // 花弁のバウンドの強さを設定中か (Enterで位置を決めた後)
	float m_fPetalPower; // 置く花弁のバウンドの強さ (次に置くときも同じ値から始める)
	int m_nPetalSettingCursor; // 花弁のパラメータ設定で選んでいる項目
	float m_fPetalItemInterval; // 線に並べるアイテムの間隔 (0なら置かない)
	std::vector<D3DXVECTOR3> m_vPetalItemPos; // 線に並べるアイテムの位置
	CPetalLine* m_pPetalLine; // 置く花弁の飛び先の予測線
	bool m_bGroupSelectionActive; // グループ変形モード
	CObject3D_Hit* m_pDeletePreview; // 削除と選択で共有する範囲ポリゴン
	float m_fAreaHalfSize; // 削除と選択の範囲の半分の大きさ
	float m_fAreaHeight; // 削除と選択の範囲の高さ (範囲の下の端は m_PlacementPos.y)
	CAreaBox* m_pDeleteBox; // 削除と選択の範囲を見せる箱
	std::vector<CCubeObject*> m_vSelectedCube; // 選択中の立方体モデル
	std::vector<CBallObject*> m_vSelectedBall; // 選択中の球モデル
	bool m_bDebugPlacement;					// 配置モード中か
	CObjectX* m_pPlacementPreview;			// 半透明の配置プレビュー
	D3DXVECTOR3 m_PlacementPos;				// プレビュー位置
	D3DXVECTOR3 m_PlacementRot;				// プレビュー回転角
	int m_nPlacementModelIndex;				// 選択中の登録モデル番号
	std::string m_FilePath;					// 読み込んだ配置ファイルのパス (保存先にも使う)
};

#endif // !_PROP_H_
