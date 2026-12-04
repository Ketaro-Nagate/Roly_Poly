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
		enum MODEL_TYPE { MODEL_UNKNOWN, MODEL_BALL, MODEL_CUBE };	// 種別(不明・球・箱)
		int index;                 // 読み込み順のモデル番号
		std::string path;          // モデルファイルのパス
		D3DXVECTOR2 size;          // 球の半径、またはキューブの横幅と縦幅
		MODEL_TYPE type;           // モデルの種別
	};
	CProp();
	~CProp();

	void Load(const char* cpFilePath);
	void Unload(void);
	void LoadProp(std::istream& readfile);
	void WriteSetData(void);
	bool DebugPlacement(CPlayer* pPlayer); // デバッグ用のモデル配置を更新

	int GetCreateModel(void) { return m_nCntModel; }
	void AddDeath(void) { m_nCountDeath++; }
	int GetDeath(void) { return m_nCountDeath; }
	void ResetDeath(void) { m_nCountDeath = 0; }

	bool GetSetMode(void) { return m_bDebugPlacement; }
	D3DXVECTOR3* GetPreviewPos(void) { return &m_PlacementPos; }
	const std::vector<CCubeObject*>& GetCubeList(void) const { return m_vpCube; }	// 配置した箱オブジェクトの一覧

private:
	void ReleasePlacementPreview(void);			// 配置プレビューの破棄
	bool CreatePlacementPreview(void);			// 配置プレビューの生成
	void ReleaseDeletePreview(void);			// 削除範囲プレビューの破棄
	void RestoreDeleteHighlights(void);			// 半透明にしたモデルを元に戻す
	bool UpdateDeleteMode(CPlayer* pPlayer, CInputKeyboard* pKey);	// 範囲削除モードの更新
	bool IsCubeInDeleteArea(CCubeObject* pCube) const;	// 箱モデルが削除範囲に重なっているか
	bool IsBallInDeleteArea(CBallObject* pBall) const;	// 球モデルが削除範囲に重なっているか
	bool CreateModelByIndex(int modelIndex, D3DXVECTOR3 pos, D3DXVECTOR3 rot);	// モデル番号を指定して生成

	CObjectX* m_pObjectX[MAX_MODEL_SET];			// 生成されたモデルへのポインタ
	int m_nCntModel;								// 生成されたモデルのカウント
	int m_nCountDeath;								// 死んだアイテムを数える

	std::vector<CWall*> m_vpWall;					// 生成した壁へのポインタ
	std::vector<CField*>m_vpField;					// 床へのポインタ
	std::vector<CCubeObject*>m_vpCube;				// 箱オブジェクトへのポインタ
	std::vector<CBallObject*>m_vpBall;				// 球オブジェクトへのポインタ
	std::vector<PROP_MODEL_INFO> m_vModelInfo;	// 読み込んだモデルの定義

	bool m_bDebugDelete;						// 範囲削除モード中か
	CObject3D_Hit* m_pDeletePreview;		// 半透明の赤い削除範囲
	bool m_bDebugPlacement;					// 配置モード中か
	CObjectX* m_pPlacementPreview;			// 半透明の配置プレビュー
	D3DXVECTOR3 m_PlacementPos;				// プレビュー位置
	D3DXVECTOR3 m_PlacementRot;				// プレビュー回転角
	int m_nPlacementModelIndex;				// 選択中の登録モデル番号
};

#endif // !_PROP_H_
