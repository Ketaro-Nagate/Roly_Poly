//==================================================================================
//
// 小物配置 [prop.h]
// Author : Nagate
//
//==================================================================================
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
	struct PROP_MODEL_INFO
	{
		enum MODEL_TYPE { MODEL_UNKNOWN, MODEL_BALL, MODEL_CUBE };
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

private:
	void ReleasePlacementPreview(void);
	bool CreatePlacementPreview(void);
	void ReleaseDeletePreview(void);
	void RestoreDeleteHighlights(void);
	bool UpdateDeleteMode(CPlayer* pPlayer, CInputKeyboard* pKey);
	bool IsInsideDeleteArea(const D3DXVECTOR3& modelPos, float halfWidth, float halfDepth) const;
	bool CreateModelByIndex(int modelIndex, D3DXVECTOR3 pos, D3DXVECTOR3 rot);
	CObjectX* m_pObjectX[MAX_MODEL_SET];			// 生成されたモデルへのポインタ
	int m_nCntModel;								// 生成されたモデルのカウント
	int m_nCountDeath;								// 死んだアイテムを数える

	std::vector<CWall*> m_vpWall;					// 生成した壁へのポインタ
	std::vector<CField*>m_vpField;					// 床へのポインタ
	std::vector<CCubeObject*>m_vpCube;				// 箱オブジェクトへのポインタ
	std::vector<CBallObject*>m_vpBall;				// 球オブジェクトへのポインタ
	std::vector<PROP_MODEL_INFO> m_vModelInfo;

	bool m_bDebugDelete; // deletion mode state
	CObject3D_Hit* m_pDeletePreview; // red translucent deletion area
	bool m_bDebugPlacement;					// 配置モード中か
	CObjectX* m_pPlacementPreview;			// 半透明の配置プレビュー
	D3DXVECTOR3 m_PlacementPos;				// プレビュー位置
	D3DXVECTOR3 m_PlacementRot;				// プレビュー回転角
	int m_nPlacementModelIndex;				// 選択中の登録モデル番号
};
