//==================================================================================
//
// 小物配置 [prop.cpp]
// Author : Nagate
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "prop.h"
#include "CObject3D_Hit.h"
#include "manager.h"
#include "renderer.h"
#include "item.h"
#include "wall.h"
#include "field.h"
#include "texture.h"
#include "object_ball.h"
#include "object_cube.h"
#include "petal.h"
#include "petal_line.h"
#include "area_box.h"
#include "player.h"
#include "input.h"
#include "camera.h"
#include "game.h"
#include "item_manager.h"
#include "enemy_manager.h"
#include "enemy_bird.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include "DebugProc.h"
#include "util.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MAX_FILE	32			// 読み込めるファイル名の最大数
#define OCCLUSION_ALPHA		(0.3f)		// カメラとプレイヤーの間にあるモデルの透明度
#define OCCLUSION_FADE		(0.15f)		// 透明度が目標に近づく速さ (1フレーム)
#define OCCLUSION_MARGIN	(10.0f)		// 間にあるかの判定で、モデルの箱を広げる量
#define AREA_HALF_SIZE		(50.0f)		// 削除・選択範囲の半分の大きさ (最初の値)
#define AREA_HALF_SIZE_MIN	(10.0f)		// 選択範囲の半分の大きさの最小
#define AREA_HALF_SIZE_MAX	(10000.0f)	// 選択範囲の半分の大きさの最大
#define AREA_RESIZE_SPEED	(2.0f)		// Q/Eを押している間、1フレームで変わる大きさ
#define AREA_RESIZE_FAST	(20.0f)		// Shift+Q/Eを押している間、1フレームで変わる大きさ
#define AREA_HEIGHT		(100.0f)	// 削除範囲の高さの最初の値
#define AREA_HEIGHT_MIN		(10.0f)		// 削除範囲の高さの最小
#define AREA_HEIGHT_MAX		(10000.0f)	// 削除範囲の高さの最大
#define SELECTED_ALPHA		(0.8f)		// 選択中のモデルの透明度
#define PLACEMENT_FAST_RATE	(4.0f)		// 右Shift中のWASD移動の速さの倍率
#define ITEM_AREA_RADIUS	(40.0f)		// 削除範囲に入っているか調べるときのアイテムの半径
#define ENEMY_AREA_RADIUS	(40.0f)		// 削除範囲に入っているか調べるときの敵の半径
#define ENEMY_SPEED_STEP	(0.5f)		// 敵の速さをA/Dで変える量 (Shift中は ENEMY_SPEED_STEP_FINE)
#define ENEMY_SPEED_STEP_FINE	(0.1f)	// 敵の速さをShift+A/Dで変える量
#define ENEMY_SPEED_DEFAULT	(4.0f)		// 敵の速さの最初の値
#define ENEMY_INTERVAL_STEP	(10)		// 敵の曲がるまでの時間をA/Dで変える量 (フレーム)
#define ENEMY_INTERVAL_STEP_FINE	(1)	// 敵の曲がるまでの時間をShift+A/Dで変える量 (フレーム)
#define ENEMY_INTERVAL_DEFAULT	(120)	// 敵の曲がるまでの時間の最初の値 (フレーム)
#define ENEMY_INTERVAL_MIN	(1)			// 敵の曲がるまでの時間の最小 (0だと割り算できない)
#define PETAL_POWER_STEP	(10.0f)		// 花弁のバウンドの強さをA/Dで変える量 (Shift中は PETAL_POWER_STEP_FINE)
#define PETAL_POWER_STEP_FINE	(1.0f)	// 花弁のバウンドの強さをShift+A/Dで変える量
#define PETAL_POWER_MIN	(0.0f)			// 花弁のバウンドの強さの最小
#define PETAL_LINE_FRAME	(600)		// 花弁の予測線で計算する最大のフレーム数
#define PETAL_LINE_BOTTOM	(-10.0f)	// 花弁の予測線をここまで落ちたら終わりにする (プレイヤーの強制床と同じ高さ)
#define PETAL_ITEM_INTERVAL	(150.0f)	// 花弁の線に並べるアイテムの間隔の最初の値
#define PETAL_ITEM_STEP	(10.0f)		// アイテムの間隔をA/Dで変える量 (Shift中は PETAL_ITEM_STEP_FINE)
#define PETAL_ITEM_STEP_FINE	(1.0f)	// アイテムの間隔をShift+A/Dで変える量
#define PETAL_ITEM_MIN	(30.0f)		// アイテムの間隔の最小 (これより小さくすると0になり、置かない)
#define PETAL_ITEM_NEAR_RATE	(0.7f)	// もう置いた位置と、間隔のこの割合より近いところには置かない

//**********************************************************************************
// 敵のパラメータ設定の項目
//**********************************************************************************
enum ENEMY_SETTING
{
	ENEMY_SETTING_TYPE = 0,		// 動き方
	ENEMY_SETTING_SPEED,		// 速さ
	ENEMY_SETTING_INTERVAL,		// 曲がるまでの時間
	ENEMY_SETTING_MAX
};

//**********************************************************************************
// 花弁のパラメータ設定の項目
//**********************************************************************************
enum PETAL_SETTING
{
	PETAL_SETTING_POWER = 0,	// バウンドの強さ
	PETAL_SETTING_ITEM,			// 線に並べるアイテムの間隔
	PETAL_SETTING_MAX
};

//==================================================================================
// 今の場面のアイテムマネージャーを取得する (ゲーム以外の場面ならnullptr)
//==================================================================================
static CItemManager* GetItemManager(void)
{
	// ゲームシーンのときだけアイテムマネージャーがある
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());
	if (pGame == nullptr) return nullptr;

	return pGame->GetItemManager();
}

//==================================================================================
// 今の場面の敵マネージャーを取得する (ゲーム以外の場面ならnullptr)
//==================================================================================
static CEnemyManager* GetEnemyManager(void)
{
	// ゲームシーンのときだけ敵マネージャーがある
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());
	if (pGame == nullptr) return nullptr;

	return pGame->GetEnemyManager();
}

//==================================================================================
// 敵の動き方の名前 (デバッグ表示用)
//==================================================================================
static const char* GetEnemyTypeName(int nType)
{
	// 動き方ごとに名前を返す
	switch (nType)
	{
	case CEnemyBird::STYPE_UTURN:		return "いったりきたり(UTURN)";
	case CEnemyBird::STYPE_ROTATION:	return "回る(ROTATION)";
	case CEnemyBird::STYPE_BOX:			return "四角に回る(BOX)";
	default:							return "不明";
	}
}

//==================================================================================
// キーで角度を回す (plusKeyでプラス、minusKeyでマイナス)
// snapRotationがfalseなら押している間だけ連続で回し、trueなら押した方向の次の45度位置へスナップさせる。
//==================================================================================
static void RotatePlacementAxis(CInputKeyboard* pKey, bool snapRotation, float& angle, int plusKey, int minusKey)
{
    const bool rotatePlus = snapRotation ? pKey->GetTrigger(plusKey) : pKey->GetPress(plusKey);
    const bool rotateMinus = snapRotation ? pKey->GetTrigger(minusKey) : pKey->GetPress(minusKey);
    const int rotationDirection = (rotatePlus ? 1 : 0) - (rotateMinus ? 1 : 0);

    // 2つのキーが同時または未入力なら角度を変更しない。
    if (rotationDirection == 0) return;

    // Shiftを押していないときは、少しずつ連続で回転させる。
    if (!snapRotation)
    {
        const float rotationSpeed = 0.02f;
        angle += rotationSpeed * rotationDirection;
        return;
    }

    const float snapAngle = 0.25f * D3DX_PI;
    const float fullRotation = 2.0f * D3DX_PI;
    float normalizedAngle = fmodf(angle, fullRotation);

    // 負の角度を同じ向きの正の一周角度へ正規化する。
    if (normalizedAngle < 0.0f)
    {
        normalizedAngle += fullRotation;
    }

    const float snapPosition = normalizedAngle / snapAngle;
    const float nearestSnapPosition = floorf(snapPosition + 0.5f);
    const bool isAlreadySnapped = fabsf(snapPosition - nearestSnapPosition) < 0.0001f;
    float targetSnapPosition = nearestSnapPosition;

    // 刻み上なら一段進め、途中角度なら押した方向の次の刻みへ移動する。
    if (isAlreadySnapped)
    {
        targetSnapPosition += static_cast<float>(rotationDirection);
    }
    else if (rotationDirection > 0)
    {
        targetSnapPosition = ceilf(snapPosition);
    }
    else
    {
        targetSnapPosition = floorf(snapPosition);
    }

    float targetAngle = targetSnapPosition * snapAngle;

    // 結果を一周内へ戻し、角度が大きくなり続けないようにする。
    if (targetAngle >= fullRotation)
    {
        targetAngle -= fullRotation;
    }
    else if (targetAngle < 0.0f)
    {
        targetAngle += fullRotation;
    }

    angle = targetAngle;
}

//==================================================================================
// WASDの入力をカメラの向きに合わせたワールドのXZ方向へ変える
// (Shiftの5.0刻み移動が崩れないよう、カメラの向きは一番近いX軸かZ軸にそろえる)
//==================================================================================
static void ConvertMoveToCamera(int nRight, int nForward, int* pMoveX, int* pMoveZ)
{
	// カメラが取れないときは、今までどおりワールドの向きで動かす
	*pMoveX = nRight;
	*pMoveZ = nForward;

	// カメラを取得
	CCamera* pCamera = CManager::GetManager()->GetCamera();

	// カメラが無ければワールドの向きのまま
	if (pCamera == nullptr)
	{
		return;
	}

	// 視点から注視点への水平な向き
	const D3DXVECTOR3 posV = pCamera->GetPosV();		// 視点
	const D3DXVECTOR3 posR = pCamera->GetPosR();		// 注視点
	const float fFrontX = posR.x - posV.x;				// カメラ前方のX成分
	const float fFrontZ = posR.z - posV.z;				// カメラ前方のZ成分

	// 真上から見下ろしていて向きが決まらないときは、ワールドの向きのまま
	if (fabsf(fFrontX) < 0.0001f && fabsf(fFrontZ) < 0.0001f)
	{
		return;
	}

	int nFrontX = 0;		// 前方をX軸かZ軸にそろえたX成分
	int nFrontZ = 0;		// 前方をX軸かZ軸にそろえたZ成分

	// X成分の方が大きければX軸、そうでなければZ軸を前方にする
	if (fabsf(fFrontX) >= fabsf(fFrontZ))
	{
		nFrontX = (fFrontX >= 0.0f) ? 1 : -1;
	}
	else
	{
		nFrontZ = (fFrontZ >= 0.0f) ? 1 : -1;
	}

	// 右方向は前方をY軸まわりに90度回した向き
	const int nRightX = nFrontZ;		// 右方向のX成分
	const int nRightZ = -nFrontX;		// 右方向のZ成分

	// 入力を前方と右方向に分けてワールドの方向へ変える
	*pMoveX = nRight * nRightX + nForward * nFrontX;
	*pMoveZ = nRight * nRightZ + nForward * nFrontZ;
}

//==================================================================================
// コンストラクタ
//==================================================================================
CProp::CProp()
{
	memset(m_pObjectX, 0, sizeof(m_pObjectX));
	//--- メンバ変数初期化 ---//
	m_nCntModel = 0;
	m_nCountDeath = 0;
	m_bDebugPlacement = false;
	m_bDebugDelete = false;
	m_bDebugSelect = false;
	m_bDebugItem = false;
	m_bDebugEnemy = false;
	m_bEnemySetting = false;
	m_bPetalSetting = false;
	m_fPetalPower = PETAL_BOUNCE_POWER;
	m_nPetalSettingCursor = PETAL_SETTING_POWER;
	m_fPetalItemInterval = PETAL_ITEM_INTERVAL;
	m_pPetalLine = nullptr;
	m_nEnemySettingCursor = ENEMY_SETTING_TYPE;
	m_nEnemyType = CEnemyBird::STYPE_UTURN;
	m_fEnemySpeed = ENEMY_SPEED_DEFAULT;
	m_nEnemyInterval = ENEMY_INTERVAL_DEFAULT;
	m_bGroupSelectionActive = false;
	m_pPlacementPreview = nullptr;
	m_pDeletePreview = nullptr;
	m_fAreaHalfSize = AREA_HALF_SIZE;
	m_fAreaHeight = AREA_HEIGHT;
	m_pDeleteBox = nullptr;
	m_PlacementPos = NULL_D3DXVECTOR3;
	m_PlacementRot = NULL_D3DXVECTOR3;
	m_nPlacementModelIndex = 0;
}

//==================================================================================
// デストラクタ
//==================================================================================
CProp::~CProp()
{
}

//==================================================================================
// 読み込んだプロップ配置データを解除
//==================================================================================
void CProp::Unload(void)
{
    // マップのオブジェクトを解放する前に、半透明にしたモデルを元に戻す
    RestoreDeleteHighlights();
    ReleasePlacementPreview();
    ReleaseDeletePreview();
    HidePetalLine();
    HideDeleteBox();
    m_bDebugPlacement = false;
    m_bDebugDelete = false;
    m_bDebugSelect = false;
    m_bDebugItem = false;
    m_bDebugEnemy = false;
    m_bEnemySetting = false;
    m_bPetalSetting = false;
    m_bGroupSelectionActive = false;
    m_vSelectedCube.clear();
    m_vSelectedBall.clear();
    // オブジェクトのデータを保存する
    WriteSetData();

    // 終了時の実体破棄はオブジェクト管理側が行うため、Prop側の参照だけ外す。
    m_pPlacementPreview = nullptr;
    m_pDeletePreview = nullptr;
    m_pPetalLine = nullptr;
    m_pDeleteBox = nullptr;

    m_vpBall.clear();
    m_vpCube.clear();
    m_vpField.clear();
    m_vpWall.clear();
}

//==================================================================================
// ファイルロード
//==================================================================================
void CProp::Load(const char* cpFilePath)
{
    // 指定されたファイルを開き、PROP_SCRIPT行を見つけたら本体の解析へ渡す。
    // 保存先にも使うので、読み込んだファイルのパスを覚えておく
    m_FilePath = cpFilePath;

    std::ifstream readfile(cpFilePath); // 入力ファイル
    if (!readfile.is_open()) return; // ファイルを開けなければ読み込みを中止

    std::string line; // 現在読み込んでいる1行
    while (std::getline(readfile, line))
    {
        std::istringstream tokens(line); // 開始キーワードを調べる行ストリーム
        std::string token; // 開始キーワード
        if (tokens >> token && token == "PROP_SCRIPT") // スクリプト開始行を見つけたら本体を解析
        {
            LoadProp(readfile);
            return;
        }
    }
}

//==================================================================================
// マップのモデル情報と配置データ読み込む
//==================================================================================
void CProp::LoadProp(std::istream& readfile)
{
    typedef PROP_MODEL_INFO ModelInfo;                         // モデル情報構造体の短縮名
    CTexture* pTexture = CManager::GetManager()->GetTexture(); // 壁・床のテクスチャ取得元
    std::string line;                                          // 現在読み込んでいる1行
    std::vector<std::string> values; // コメント除去後の項目一覧

    // 1行を項目ごとに分割する。#以降はコメントとして捨て、=記号も解析対象から外す。
    const auto readTokens = [](const std::string& source, std::vector<std::string>& result) // 行を項目に分ける処理
    {
        std::string content = source;                   // コメント除去前の行
        const size_t comment = content.find('#');       // コメント記号の位置

        if (comment != std::string::npos) content.erase(comment); // コメント記号があるか判定

        std::istringstream stream(content);     // 行を空白区切りで読むストリーム
        std::string value;                      // 分割中の項目文字列

        result.clear();

        while (stream >> value) if (value != "=") result.push_back(value); // =以外の文字列を項目として保存
    };

    while (std::getline(readfile, line))
    {
        readTokens(line, values);

        if (values.empty()) continue;           // 空行またはコメント行を読み飛ばす

        const std::string command = values[0];  // 現在行の先頭キーワード

        if (command == "END_SCRIPT") return;

        // モデル番号はNUM_MODELではなく、定義を読み込んだ順番から決める。
        if (command == "NUM_MODEL") continue;

        // SET_BALLFILE / SET_CUBEFILE / SET_PETALFILE: モデル定義を読み、パス・サイズ・種別・登録順番号を保存する。
        const bool ballDefinition = command == "SET_BALLFILE";      // 球モデル定義行かどうか
        const bool cubeDefinition = command == "SET_CUBEFILE";      // キューブモデル定義行かどうか
        const bool petalDefinition = command == "SET_PETALFILE";    // 花弁モデル定義行かどうか

        if (ballDefinition || cubeDefinition || petalDefinition) // 新形式のモデル定義ブロックか判定
        {
            ModelInfo info = {}; // 読み込んだモデル情報
            info.index = static_cast<int>(m_vModelInfo.size());
            info.size = D3DXVECTOR2(0.0f, 0.0f);
            info.slope = D3DXVECTOR2(0.0f, 0.0f);
            info.bAuto = false;
            info.type = ballDefinition ? ModelInfo::MODEL_BALL : cubeDefinition ? ModelInfo::MODEL_CUBE : ModelInfo::MODEL_PETAL;

            // 対応するEND_BALLFILE / END_CUBEFILE / END_PETALFILEまで、モデル定義ブロックを読み進める。
            const std::string endToken = ballDefinition ? "END_BALLFILE" : cubeDefinition ? "END_CUBEFILE" : "END_PETALFILE"; // モデル定義ブロックの終端語

            while (std::getline(readfile, line))
            {
                readTokens(line, values);
                if (values.empty()) continue;           // 空行またはコメント行を読み飛ばす
                if (values[0] == endToken) break;       // モデル定義ブロックの終端か判定

                // MODEL_FILENAME: 登録するモデルファイルのパス。
                if (values[0] == "MODEL_FILENAME" && values.size() >= 2) // モデルファイル名の項目か判定
                    info.path = values[1];

                // SIZE / SEZE: モデル別サイズ。値が1つなら縦横に同じ値を設定する。
                else if ((values[0] == "SIZE" || values[0] == "SEZE") && values.size() >= 2) // モデルサイズの項目か判定
                {
                    info.size.x = static_cast<float>(std::atof(values[1].c_str()));
                    info.size.y = values.size() >= 3 ? static_cast<float>(std::atof(values[2].c_str())) : info.size.x;
                }

                // SLOPE: 花弁の斜面の横の長さと高さ。
                else if (values[0] == "SLOPE" && values.size() >= 3) // 斜面の項目か判定
                {
                    info.slope.x = static_cast<float>(std::atof(values[1].c_str()));
                    info.slope.y = static_cast<float>(std::atof(values[2].c_str()));
                }

                // AUTO: 花弁が触れただけで飛ばすか (1で触れたら飛ぶ、0か書かなければSPACEで飛ぶ)。
                else if (values[0] == "AUTO" && values.size() >= 2) // 触れたら飛ぶかの項目か判定
                {
                    info.bAuto = std::atoi(values[1].c_str()) != 0;
                }
            }
            if (!info.path.empty()) // モデルパスを取得できたか判定
            {
                m_vModelInfo.push_back(info);
            }
            continue;
        }

        // 旧形式のLOAD_MODELFILEも読み込み、旧マップとの互換性を保つ。
        if (command == "MODEL_FILENAME" && values.size() >= 2) // 旧形式のモデルパス項目か判定
        {
            ModelInfo info = {}; // 読み込んだモデル情報
            info.index = static_cast<int>(m_vModelInfo.size());
            info.path = values[1];
            info.size = D3DXVECTOR2(0.0f, 0.0f);
            info.type = ModelInfo::MODEL_UNKNOWN;
            m_vModelInfo.push_back(info);
            continue;
        }

        // SET_BALLOBJECT / SET_BOXOBJECT / SET_WALL / SET_FIELDを判定し、配置ブロックを読み込む。
        const bool isBall = command == "SET_BALLOBJECT";            // 球配置ブロックかどうか
        const bool isCube = command == "SET_BOXOBJECT";             // キューブ配置ブロックかどうか
        const bool isWall = command == "SET_WALL";                  // 壁配置ブロックかどうか
        const bool isField = command == "SET_FIELD";                // 床配置ブロックかどうか
        if (!isBall && !isCube && !isWall && !isField) continue;    // 未対応の配置ブロックなら読み飛ばす

        // 各配置ブロックの終端キーワード。ここまでに読んだ値からオブジェクトを作る。
        const std::string endToken = isBall ? "END_BALLOBJECT" : isCube ? "END_BOXOBJECT" : isWall ? "END_WALLSET" : "END_FIELDSET"; // 配置ブロックの終端語
        // MODELNUMBER/TEXID/POS/ROT/SIZEを一時保持し、ブロックの解析後に生成処理へ渡す。
        int modelIndex = 0;             // 配置するモデル番号
        int textureIndex = 0;           // 壁・床に使うテクスチャ番号
        D3DXVECTOR3 pos(0.0f, 0.0f, 0.0f), rot(0.0f, 0.0f, 0.0f), size3(0.0f, 0.0f, 0.0f); // 配置位置・回転・3次元サイズ
        D3DXVECTOR2 size2(0.0f, 0.0f);  // キューブの横幅と縦幅
        float ballSize = 100.0f;        // 球の半径
        float petalPower = PETAL_BOUNCE_POWER;	// 花弁のバウンドの強さ (書いていなければ初期値)

        while (std::getline(readfile, line))
        {
            readTokens(line, values);

            if (values.empty()) continue; // 空行またはコメント行を読み飛ばす

            if (values[0] == endToken) break;

            // MODELNUMBER: モデル定義の登録順番号
            if (values[0] == "MODELNUMBER" && values.size() >= 2)
            {
                modelIndex = std::atoi(values[1].c_str()); // 配置モデル番号の項目か判定
            }
            // TEXID: 壁・床に貼るテクスチャの番号
            else if (values[0] == "TEXID" && values.size() >= 2)
            {
                textureIndex = std::atoi(values[1].c_str()); // テクスチャ番号の項目か判定
            }

            // POS: オブジェクトのワールド座標X/Y/Z
            else if (values[0] == "POS" && values.size() >= 4) // 配置位置の項目か判定
            {
                pos.x = static_cast<float>(std::atof(values[1].c_str())); 
                pos.y = static_cast<float>(std::atof(values[2].c_str())); 
                pos.z = static_cast<float>(std::atof(values[3].c_str()));
            }
            // ROT: オブジェクトの回転角X/Y/Z
            else if (values[0] == "ROT" && values.size() >= 4) // 配置回転の項目か判定
            {
                rot.x = static_cast<float>(std::atof(values[1].c_str())); 
                rot.y = static_cast<float>(std::atof(values[2].c_str())); 
                rot.z = static_cast<float>(std::atof(values[3].c_str()));
            }

            // POWER: 花弁のバウンドの強さ
            else if (isCube && values[0] == "POWER" && values.size() >= 2)
            {
                petalPower = static_cast<float>(std::atof(values[1].c_str()));
            }

            // 壁・床のサイズ項目
            else if (isCube && values[0] == "SIZE" && values.size() >= 3)
            {
                size2.x = static_cast<float>(std::atof(values[1].c_str()));
                size2.y = static_cast<float>(std::atof(values[2].c_str()));
            }
            else if ((isWall || isField) && values[0] == "SIZE" && values.size() >= 2) // 壁・床のSIZEだけ読み込む。球・キューブ配置側のSIZEは無視する
            {
                size3.x = static_cast<float>(std::atof(values[1].c_str()));

                // 2つ目のサイズ値があるか判定
                if (values.size() >= 3)
                {
                    size3.y = static_cast<float>(std::atof(values[2].c_str()));
                }

                // 3つ目のサイズ値があるか判定
                if (values.size() >= 4)
                {
                    size3.z = static_cast<float>(std::atof(values[3].c_str()));
                }

                size2 = D3DXVECTOR2(size3.x, size3.y); ballSize = size3.x;
            }
        }

        // 球・キューブはMODELNUMBERからモデル情報を引き、登録パスとモデル別サイズで生成する。
        if (isBall || isCube)
        {
            // 配置データのモデル番号が定義範囲内の場合だけ、登録モデルを生成する。
            if (modelIndex < 0 || modelIndex >= static_cast<int>(m_vModelInfo.size())) continue;

            const ModelInfo& info = m_vModelInfo[modelIndex];

            // 新形式はモデル番号から型・パス・サイズを取得して生成する。
            if (info.type != ModelInfo::MODEL_UNKNOWN)
            {
                CreateModelByIndex(modelIndex, pos, rot, petalPower);
            }
            // 旧形式は配置データに記録されたサイズを使って球を生成する。
            else if (isBall)
            {
                CBallObject* pBall = CBallObject::Create(pos, rot, ballSize, info.path.c_str());
                if (pBall == nullptr) continue;

                pBall->SetModelIdx(modelIndex);
                m_vpBall.push_back(pBall);
                ++m_nCntModel;
            }
            // 旧形式は配置データに記録されたサイズを使ってCubeを生成する。
            else
            {
                CCubeObject* pCube = CCubeObject::Create(pos, rot, size2, info.path.c_str());
                if (pCube == nullptr) continue;

                pCube->SetModelIdx(modelIndex);
                m_vpCube.push_back(pCube);
                ++m_nCntModel;
            }
        }
        else if (isWall)
        {
            if (rot.y == 180.0f)
            {
                rot.y = D3DX_PI;          // Y回転180度をラジアンに変換
            }
            else if (rot.y == 90.0f)
            {
                rot.y = D3DX_PI * 0.5f;   // Y回転90度をラジアンに変換
            }
            else if (rot.y == -90.0f)
            {
                rot.y = D3DX_PI * -0.5f;  // Y回転-90度をラジアンに変換
            }

            m_vpWall.push_back(CWall::Create(pos, rot, size3, pTexture->GetAddress(textureIndex)));

            // 壁オブジェクトの生成成功を確認
            if (m_vpWall.back())
            {
                m_vpWall.back()->SetTexIdx(textureIndex);
            }
        }
        else
        {
            // 床は位置・サイズ・テクスチャ番号から生成する。
            m_vpField.push_back(CField::Create(pos, size3, pTexture->GetAddress(textureIndex), 200.0f));

            // 床オブジェクトの生成成功を確認
            if (m_vpField.back())
            {
                m_vpField.back()->SetTexIdx(textureIndex);
            }
        }
    }
}

//==================================================================================
// モデル番号を指定してモデルを生成
//==================================================================================
bool CProp::CreateModelByIndex(int modelIndex, D3DXVECTOR3 pos, D3DXVECTOR3 rot, float fPetalPower)
{
    // モデル番号が登録範囲内にある場合だけ、定義からモデル情報を取得する。
    if (modelIndex < 0 || modelIndex >= static_cast<int>(m_vModelInfo.size())) return false;

    const PROP_MODEL_INFO& info = m_vModelInfo[modelIndex];

    // パスがない登録はモデルとして生成できない。
    if (info.path.empty()) return false;

    // モデル定義に保存されたパス・半径で球を生成し、成功した場合だけ登録する。
    if (info.type == PROP_MODEL_INFO::MODEL_BALL)
    {
        const float radius = info.size.x > 0.0f ? info.size.x : 100.0f;
        CBallObject* pBall = CBallObject::Create(pos, rot, radius, info.path.c_str());
        if (pBall == nullptr) return false;

        pBall->SetModelIdx(modelIndex);
        m_vpBall.push_back(pBall);
        ++m_nCntModel;
        return true;
    }

    // モデル定義に保存されたパス・サイズでCubeを生成し、成功した場合だけ登録する。
    if (info.type == PROP_MODEL_INFO::MODEL_CUBE)
    {
        CCubeObject* pCube = CCubeObject::Create(pos, rot, info.size, info.path.c_str());
        if (pCube == nullptr) return false;

        pCube->SetModelIdx(modelIndex);
        m_vpCube.push_back(pCube);
        ++m_nCntModel;
        return true;
    }

    // 花弁は箱オブジェクトの一覧に入れ、削除・選択・保存・半透明化を箱と同じように扱う。
    if (info.type == PROP_MODEL_INFO::MODEL_PETAL)
    {
        CPetal* pPetal = CPetal::Create(pos, rot, info.size, info.slope, info.path.c_str(), info.bAuto, fPetalPower);
        if (pPetal == nullptr) return false;

        pPetal->SetModelIdx(modelIndex);
        m_vpCube.push_back(pPetal);
        ++m_nCntModel;
        return true;
    }

    return false;
}

//==================================================================================
// 配置データの書き出し
//==================================================================================
void CProp::WriteSetData(void)
{
    // 配置ファイルを読み込んでいなければ、書き出し先が分からないので何もしない
    if (m_FilePath.empty()) return;

    // 読み込んだ配置ファイルへ書き出す(開けなければ何もしない)
    std::ofstream writefile(m_FilePath);
    if (!writefile.is_open()) return;

    //--- ヘッダーとモデル定義の書き出し ---//
    writefile << "PROP_SCRIPT\n\n";
    writefile << "NUM_MODEL = " << m_vModelInfo.size() << "\n\n";
    writefile << "LOAD_MODELFILE\n\n";
    writefile << std::fixed << std::setprecision(3);

    //--- 読み込み順のインデックスでモデル定義を保存する ---//
    for (size_t i = 0; i < m_vModelInfo.size(); ++i)
    {
        const PROP_MODEL_INFO& info = m_vModelInfo[i];

        if (info.type == PROP_MODEL_INFO::MODEL_BALL)
        {
            writefile << "SET_BALLFILE\t#[" << info.index << "]\n"
                      << "\tMODEL_FILENAME = " << info.path << "\n"
                      << "\tSIZE = " << info.size.x << "\n"
                      << "END_BALLFILE\n\n";
        }
        else if (info.type == PROP_MODEL_INFO::MODEL_CUBE)
        {
            writefile << "SET_CUBEFILE\t#[" << info.index << "]\n"
                      << "\tMODEL_FILENAME = " << info.path << "\n";

            if (info.size.x == info.size.y)
                writefile << "\tSIZE = " << info.size.x << "\n";
            else
                writefile << "\tSIZE = " << info.size.x << " " << info.size.y << "\n";

            writefile << "END_CUBEFILE\n\n";
        }
        else if (info.type == PROP_MODEL_INFO::MODEL_PETAL)
        {
            // 花弁は平らな面のサイズと、斜面の横の長さ・高さを保存する。
            writefile << "SET_PETALFILE\t#[" << info.index << "]\n"
                      << "\tMODEL_FILENAME = " << info.path << "\n"
                      << "\tSIZE = " << info.size.x << " " << info.size.y << "\n"
                      << "\tSLOPE = " << info.slope.x << " " << info.slope.y << "\n";

            // 触れたら飛ぶ花弁のときだけAUTOを書く
            if (info.bAuto)
                writefile << "\tAUTO = 1\n";

            writefile << "END_PETALFILE\n\n";
        }
        else
        {
            // 旧形式で読み込んだ型不明モデルは、読み込み順を保ってパスを保存する。
            writefile << "MODEL_FILENAME = " << info.path << "\t#[" << info.index << "]\n";
        }
    }

    writefile << "\nEND_MODELFILE\n\nMODEL_SET\n";

    // 球のサイズはモデル定義に保持するため、配置データにはインデックス・位置・回転を保存する。
    for (size_t i = 0; i < m_vpBall.size(); ++i)
    {
        if (m_vpBall[i] == nullptr) continue;

        const D3DXVECTOR3 pos = *m_vpBall[i]->GetPos();
        const D3DXVECTOR3 rot = *m_vpBall[i]->GetRot();
        writefile << "\tSET_BALLOBJECT\t#[" << i << "]\n"
                  << "\t\tMODELNUMBER = " << m_vpBall[i]->GetModelIdx() << "\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tROT = " << rot.x << " " << rot.y << " " << rot.z << "\n"
                  << "\tEND_BALLOBJECT\n\n";
    }

    // Cubeはモデル定義サイズを使い、配置データにも現在のサイズを保存する。
    for (size_t i = 0; i < m_vpCube.size(); ++i)
    {
        if (m_vpCube[i] == nullptr) continue;

        const D3DXVECTOR3 pos = *m_vpCube[i]->GetPos();
        const D3DXVECTOR3 rot = *m_vpCube[i]->GetRot();
        const D3DXVECTOR2 size = m_vpCube[i]->GetSize();
        writefile << "\tSET_BOXOBJECT\t#[" << i << "]\n"
                  << "\t\tMODELNUMBER = " << m_vpCube[i]->GetModelIdx() << "\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tROT = " << rot.x << " " << rot.y << " " << rot.z << "\n"
                  << "\t\tSIZE = " << size.x << " " << size.y << "\n";

        // 花弁のときだけ、バウンドの強さを書く
        const int modelIdx = m_vpCube[i]->GetModelIdx();		// 配置したモデルの番号
        if (modelIdx >= 0 && modelIdx < static_cast<int>(m_vModelInfo.size())
            && m_vModelInfo[modelIdx].type == PROP_MODEL_INFO::MODEL_PETAL)
        {
            writefile << "\t\tPOWER = " << static_cast<CPetal*>(m_vpCube[i])->GetPower() << "\n";
        }

        writefile << "\tEND_BOXOBJECT\n\n";
    }

    //--- 壁と床の配置を保存する ---//
    for (size_t i = 0; i < m_vpWall.size(); ++i)
    {
        if (m_vpWall[i] == nullptr) continue;

        const D3DXVECTOR3 pos = m_vpWall[i]->GetPosition();
        const D3DXVECTOR3 rot = m_vpWall[i]->GetRotation();
        const D3DXVECTOR3 size = m_vpWall[i]->GetSize();
        writefile << "\tSET_WALL\t#[" << i << "]\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tROT = " << rot.x << " " << rot.y << " " << rot.z << "\n"
                  << "\t\tSIZE = " << size.x << " " << size.y << " " << size.z << "\n"
                  << "\t\tTEXID = " << m_vpWall[i]->GetTexIdx() << "\n"
                  << "\tEND_WALLSET\n\n";
    }

    // 床
    for (size_t i = 0; i < m_vpField.size(); ++i)
    {
        if (m_vpField[i] == nullptr) continue;

        const D3DXVECTOR3 pos = m_vpField[i]->GetPosition();
        const D3DXVECTOR3 size = m_vpField[i]->GetSize();
        writefile << "\tSET_FIELD\t#[" << i << "]\n"
                  << "\t\tPOS = " << pos.x << " " << pos.y << " " << pos.z << "\n"
                  << "\t\tSIZE = " << size.x << " " << size.y << " " << size.z << "\n"
                  << "\t\tTEXID = " << m_vpField[i]->GetTexIdx() << "\n"
                  << "\tEND_FIELDSET\n\n";
    }

    writefile << "END_MODELSET\n\nEND_SCRIPT\n";
}

//==================================================================================
// 配置プレビューの破棄
//==================================================================================
void CProp::ReleasePlacementPreview(void)
{
    // プレビューが存在する場合だけ、描画リストからの削除を予約する。
    if (m_pPlacementPreview == nullptr) return;

    // オブジェクト管理側で削除予約済みなら、Uninitを重ねず参照だけ外す。
    if (m_pPlacementPreview->IsDead())
    {
        m_pPlacementPreview = nullptr;
        return;
    }

    // Uninitでモデル資源を解放し、CObject側の削除フラグを立てる。
    // 実際のリスト削除とインスタンス破棄は、次のUpdateAll内のCheckDeadで行われる。
    m_pPlacementPreview->Uninit();
    m_pPlacementPreview = nullptr;
}

//==================================================================================
// オブジェクト配置
//==================================================================================
bool CProp::CreatePlacementPreview(void)
{
    // 選択中のモデル定義が無いときはプレビューを作らない
    if (m_nPlacementModelIndex < 0 || m_nPlacementModelIndex >= static_cast<int>(m_vModelInfo.size())) return false;

    // 選択中のモデルを現在のプレビュー位置・角度で生成する
    m_pPlacementPreview = CObjectX::Create(
        m_PlacementPos,
        m_PlacementRot,
        m_vModelInfo[m_nPlacementModelIndex].path.c_str());

    // モデルの読み込みに失敗したら中断する
    if (m_pPlacementPreview == nullptr) return false;

    // 復元した配置プレビューを半透明にし、保存していた位置・角度に合わせる
    m_pPlacementPreview->SetAlpha(0.45f);
    m_pPlacementPreview->SetPos(m_PlacementPos);
    m_pPlacementPreview->SetRot(m_PlacementRot);
    return true;
}

//==================================================================================
// 削除範囲プレビューの破棄
//==================================================================================
void CProp::ReleaseDeletePreview(void)
{
    // 削除範囲のプレビューが無ければ何もしない
    if (m_pDeletePreview == nullptr) return;

    // オブジェクト側で既に死亡フラグが立っていたら、参照だけ消す
    if (m_pDeletePreview->IsDead())
    {
        m_pDeletePreview = nullptr;
        return;
    }

    // オブジェクトの終了処理で解放し、保持していた参照を消す
    m_pDeletePreview->Uninit();
    m_pDeletePreview = nullptr;
}

//==================================================================================
// 視点(カメラ)と対象(プレイヤー)の間にあるモデルを半透明にする
//==================================================================================
void CProp::UpdateOcclusion(const D3DXVECTOR3& eye, const D3DXVECTOR3& target, bool bEnable)
{
    // 半透明にするかどうか (全体のスイッチとモデルごとの設定の両方がONのときだけ判定する)
    const auto isOccluded = [&](CObjectX* pModel) -> bool
    {
        // 全体のスイッチがOFF、またはプレイヤーが触るモデルは半透明にしない
        if (!bEnable || !pModel->IsOcclusion()) return false;

        // 視点と対象を結ぶ線分に当たっているか
        return pModel->IsHitSegment(eye, target, OCCLUSION_MARGIN);
    };

    // 箱オブジェクトの透明度を、間にあるかどうかで少しずつ変える
    for (size_t i = 0; i < m_vpCube.size(); ++i)
    {
        CCubeObject* pCube = m_vpCube[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pCube == nullptr || pCube->IsDead()) continue;

        // 視点と対象を結ぶ線分に当たっていれば半透明、そうでなければ不透明を目指す
        const float targetAlpha = isOccluded(pCube) ? OCCLUSION_ALPHA : 1.0f;
        float alpha = pCube->GetAlpha() + (targetAlpha - pCube->GetAlpha()) * OCCLUSION_FADE;

        // ほぼ不透明に戻ったら、深度書き込みも戻るよう完全な不透明にする
        if (alpha > 0.99f) alpha = 1.0f;

        // 透明度の反映
        pCube->SetAlpha(alpha);
    }

    // 球オブジェクトも同じように透明度を変える
    for (size_t i = 0; i < m_vpBall.size(); ++i)
    {
        CBallObject* pBall = m_vpBall[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pBall == nullptr || pBall->IsDead()) continue;

        // 視点と対象を結ぶ線分に当たっていれば半透明、そうでなければ不透明を目指す
        const float targetAlpha = isOccluded(pBall) ? OCCLUSION_ALPHA : 1.0f;
        float alpha = pBall->GetAlpha() + (targetAlpha - pBall->GetAlpha()) * OCCLUSION_FADE;

        // ほぼ不透明に戻ったら、深度書き込みも戻るよう完全な不透明にする
        if (alpha > 0.99f) alpha = 1.0f;

        // 透明度の反映
        pBall->SetAlpha(alpha);
    }
}

//==================================================================================
// 削除候補で半透明にしたモデルを元に戻す
//==================================================================================
void CProp::RestoreDeleteHighlights(void)
{
    // 生きている箱オブジェクトを不透明に戻す
    for (size_t i = 0; i < m_vpCube.size(); ++i)
    {
        CCubeObject* pCube = m_vpCube[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pCube == nullptr || pCube->IsDead()) continue;

        pCube->SetAlpha(1.0f);
    }

    // 生きている球オブジェクトを不透明に戻す
    for (size_t i = 0; i < m_vpBall.size(); ++i)
    {
        CBallObject* pBall = m_vpBall[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pBall == nullptr || pBall->IsDead()) continue;

        pBall->SetAlpha(1.0f);
    }

    // 出ている敵を不透明に戻す
    CEnemyManager* pEnemyManager = GetEnemyManager();
    if (pEnemyManager != nullptr)
    {
        const std::vector<CEnemyManager::ENEMY_INFO>* pEnemyInfo = pEnemyManager->GetEnemyInfo();
        for (size_t i = 0; i < pEnemyInfo->size(); ++i)
        {
            CEnemy* pEnemy = (*pEnemyInfo)[i].pEnemy;

            // まだ出ていない敵と、破棄待ちの敵は無視する
            if (pEnemy == nullptr || pEnemy->IsDead()) continue;

            pEnemy->SetAlpha(1.0f);
        }
    }

    // アイテムマネージャーがなければアイテムは無い
    CItemManager* pItemManager = GetItemManager();
    if (pItemManager == nullptr) return;

    // 固定配置のアイテムを不透明に戻す
    const std::vector<CItemManager::FIXED_INFO>* pFixed = pItemManager->GetFixed();
    for (size_t i = 0; i < pFixed->size(); ++i)
    {
        CItem* pItem = (*pFixed)[i].pItem;

        // 取られたアイテムと、破棄待ちのアイテムは無視する
        if (pItem == nullptr || pItem->IsDead()) continue;

        pItem->SetAlpha(1.0f);
    }
}

//==================================================================================
// モデルが削除範囲に入っているか
//==================================================================================
bool CProp::IsInsideDeleteArea(const D3DXVECTOR3& modelPos, float halfWidth, float halfDepth) const
{
    const float allowedX = m_fAreaHalfSize + fabsf(halfWidth);
    const float allowedZ = m_fAreaHalfSize + fabsf(halfDepth);

    return fabsf(modelPos.x - m_PlacementPos.x) <= allowedX &&
        fabsf(modelPos.z - m_PlacementPos.z) <= allowedZ;
}

//==================================================================================
// 高さが削除・選択範囲に入っているか (端がちょうど触れているだけなら入れない)
//==================================================================================
bool CProp::IsInsideDeleteHeight(float fBottom, float fTop) const
{
    return fTop > m_PlacementPos.y && fBottom < m_PlacementPos.y + m_fAreaHeight;
}

//==================================================================================
// 箱オブジェクトの高さが削除・選択範囲に入っているか
//==================================================================================
bool CProp::IsInsideDeleteHeight(CCubeObject* pCube) const
{
    float fBottom = 0.0f;		// モデルの一番下
    float fTop = 0.0f;			// モデルの一番上

    // モデルの傾きも入れた高さで調べる
    pCube->GetRangeY(&fBottom, &fTop);
    return IsInsideDeleteHeight(fBottom, fTop);
}

//==================================================================================
// 削除・選択範囲の高さをR/Fで変えて、範囲の箱を表示する
//==================================================================================
void CProp::UpdateAreaBox(CInputKeyboard* pKey, D3DXCOLOR col)
{
    // R/Fで範囲の高さを増やす・減らす (Shift中は速く変える)
    const bool anyShift = pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT);	// どちらかのShiftが押されているか
    const int heightDir = static_cast<int>(pKey->GetPress(DIK_R)) - static_cast<int>(pKey->GetPress(DIK_F));
    m_fAreaHeight += (anyShift ? AREA_RESIZE_FAST : AREA_RESIZE_SPEED) * heightDir;

    // 高さを最小と最大の間に収める
    if (m_fAreaHeight < AREA_HEIGHT_MIN) m_fAreaHeight = AREA_HEIGHT_MIN;
    if (m_fAreaHeight > AREA_HEIGHT_MAX) m_fAreaHeight = AREA_HEIGHT_MAX;

    CManager::GetManager()->GetDebugProc()->PrintDebug("[範囲] 高さ Y:%.1f ～ %.1f (幅 %.1f)\n",
        m_PlacementPos.y, m_PlacementPos.y + m_fAreaHeight, m_fAreaHalfSize * 2.0f);

    // 破棄されていたら参照を外して作り直せるようにし、箱がなければ作る
    HideDeleteBox();
    if (m_pDeleteBox == nullptr)
    {
        m_pDeleteBox = CAreaBox::Create();
    }

    // 範囲と同じ大きさの箱を、モードの色で出す
    m_pDeleteBox->SetBox(
        D3DXVECTOR3(m_PlacementPos.x - m_fAreaHalfSize, m_PlacementPos.y, m_PlacementPos.z - m_fAreaHalfSize),
        D3DXVECTOR3(m_PlacementPos.x + m_fAreaHalfSize, m_PlacementPos.y + m_fAreaHeight, m_PlacementPos.z + m_fAreaHalfSize),
        col);
}

//==================================================================================
// 削除・選択範囲の箱を隠す
//==================================================================================
void CProp::HideDeleteBox(void)
{
    // 箱がなければ何もしない
    if (m_pDeleteBox == nullptr) return;

    // 別の処理で破棄されていたら、参照だけ外す
    if (m_pDeleteBox->IsDead())
    {
        m_pDeleteBox = nullptr;
        return;
    }

    m_pDeleteBox->Hide();
}

//==================================================================================
// 選択中のモデルを半透明にする
//==================================================================================
void CProp::ApplySelectedHighlights(void)
{
    // 選択中の箱オブジェクトを半透明にする
    for (size_t i = 0; i < m_vSelectedCube.size(); ++i)
    {
        CCubeObject* pCube = m_vSelectedCube[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pCube == nullptr || pCube->IsDead()) continue;

        // 透明度の反映
        pCube->SetAlpha(SELECTED_ALPHA);
    }

    // 選択中の球オブジェクトを半透明にする
    for (size_t i = 0; i < m_vSelectedBall.size(); ++i)
    {
        CBallObject* pBall = m_vSelectedBall[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pBall == nullptr || pBall->IsDead()) continue;

        // 透明度の反映
        pBall->SetAlpha(SELECTED_ALPHA);
    }
}

//==================================================================================
// 選択範囲の大きさを変えて、ポリゴンを作り直す
//==================================================================================
void CProp::ResizeSelectArea(float fHalfSize)
{
    // 最小と最大の間に収める
    if (fHalfSize < AREA_HALF_SIZE_MIN) fHalfSize = AREA_HALF_SIZE_MIN;
    if (fHalfSize > AREA_HALF_SIZE_MAX) fHalfSize = AREA_HALF_SIZE_MAX;

    // 大きさが変わらないなら作り直さない
    if (fHalfSize == m_fAreaHalfSize) return;

    m_fAreaHalfSize = fHalfSize;

    // 古いポリゴンを破棄して、新しい大きさで作り直す
    ReleaseDeletePreview();
    m_pDeletePreview = CObject3D_Hit::Create(
        m_PlacementPos,
        NULL_D3DXVECTOR3,
        D3DXVECTOR3(m_fAreaHalfSize * 2.0f, 0.0f, m_fAreaHalfSize * 2.0f),
        nullptr);

    // 作れたときは、削除モードなら赤、選択モードなら水色にする
    if (m_pDeletePreview != nullptr)
    {
        const D3DXCOLOR areaColor = m_bDebugDelete
            ? D3DXCOLOR(1.0f, 0.0f, 0.0f, 0.35f)
            : D3DXCOLOR(0.0f, 0.8f, 1.0f, 0.35f);
        m_pDeletePreview->SetColor(areaColor);
    }
}

//==================================================================================
// 削除範囲モードを更新する
//==================================================================================
bool CProp::UpdateDeleteMode(CPlayer* pPlayer, CInputKeyboard* pKey)
{
    // 必要なオブジェクトが無ければ削除モードの更新をしない
    if (pPlayer == nullptr || pKey == nullptr) return false;

    // Show that deletion mode owns the keyboard input and red area polygon.
    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();
    pDebug->PrintDebug("[設置] 削除モード：WASD/Space/Ctrl範囲移動、Q/E範囲縮小・拡大、R/F高さを増やす・減らす(Shiftで速く)、Enter削除\n");

    // 削除範囲をマップ上で水平に動かす (右Shift中は速く動かす)
    const float moveSpeed = pKey->GetPress(DIK_RSHIFT) ? 5.0f * PLACEMENT_FAST_RATE : 5.0f;

    const int inputRight = static_cast<int>(pKey->GetPress(DIK_D)) - static_cast<int>(pKey->GetPress(DIK_A));
    const int inputForward = static_cast<int>(pKey->GetPress(DIK_W)) - static_cast<int>(pKey->GetPress(DIK_S));
    int moveX = 0;		// ワールドのX方向の移動向き
    int moveZ = 0;		// ワールドのZ方向の移動向き

    // WASDをカメラの向きに合わせた方向へ変える
    ConvertMoveToCamera(inputRight, inputForward, &moveX, &moveZ);
    m_PlacementPos.x += moveSpeed * moveX;
    m_PlacementPos.z += moveSpeed * moveZ;

    // Space/Ctrlで削除範囲を上下に動かす
    m_PlacementPos.y += moveSpeed * (static_cast<int>(pKey->GetPress(DIK_SPACE)) - static_cast<int>(pKey->GetPress(DIK_LCONTROL)));

    // Q/Eで削除範囲を縮小・拡大する (Shift中は速く変える)
    const bool anyShift = pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT);
    const int resizeDir = static_cast<int>(pKey->GetPress(DIK_E)) - static_cast<int>(pKey->GetPress(DIK_Q));

    // どちらかだけ押されているときに大きさを変える
    if (resizeDir != 0)
    {
        const float resizeAmount = anyShift ? AREA_RESIZE_FAST : AREA_RESIZE_SPEED;

        // 範囲の大きさを変えて、ポリゴンを作り直す
        ResizeSelectArea(m_fAreaHalfSize + resizeAmount * resizeDir);
    }

    // 範囲の高さを変えて、赤い箱を出す
    UpdateAreaBox(pKey, D3DXCOLOR(1.0f, 0.0f, 0.0f, 1.0f));

    // 赤い選択範囲は回転させず、位置だけ更新する
    if (m_pDeletePreview != nullptr && !m_pDeletePreview->IsDead())
    {
        m_pDeletePreview->SetPos(m_PlacementPos);
    }

    // 削除範囲に重なっているモデルを半透明にする
    for (size_t i = 0; i < m_vpCube.size(); ++i)
    {
        CCubeObject* pCube = m_vpCube[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pCube == nullptr || pCube->IsDead()) continue;

        const D3DXVECTOR3* pPos = pCube->GetPos();

        // 位置を持たない箱オブジェクトは無視する
        if (pPos == nullptr) continue;

        const D3DXVECTOR2 size = pCube->GetSize();
        const bool isOverlapping = IsInsideDeleteArea(*pPos, size.x, size.y) && IsInsideDeleteHeight(pCube);

        pCube->SetAlpha(isOverlapping ? 0.45f : 1.0f);
    }

    // 範囲に重なっている球オブジェクトを半透明にする
    for (size_t i = 0; i < m_vpBall.size(); ++i)
    {
        CBallObject* pBall = m_vpBall[i];

        // 空の要素と、破棄待ちのオブジェクトは無視する
        if (pBall == nullptr || pBall->IsDead()) continue;

        const D3DXVECTOR3* pPos = pBall->GetPos();

        // 位置を持たない球オブジェクトは無視する
        if (pPos == nullptr) continue;

        float radius = 100.0f;
        const int modelIndex = pBall->GetModelIdx();

        // モデル番号が球の定義を指していれば、登録された半径を使う
        if (modelIndex >= 0 && modelIndex < static_cast<int>(m_vModelInfo.size()) &&
            m_vModelInfo[modelIndex].type == PROP_MODEL_INFO::MODEL_BALL)
        {
            radius = m_vModelInfo[modelIndex].size.x;
        }

        const bool isOverlapping = IsInsideDeleteArea(*pPos, radius, radius) && IsInsideDeleteHeight(pPos->y - radius, pPos->y + radius);
        pBall->SetAlpha(isOverlapping ? 0.45f : 1.0f);
    }

    // 範囲に重なっている固定配置のアイテムを半透明にする
    CItemManager* pItemManager = GetItemManager();
    if (pItemManager != nullptr)
    {
        const std::vector<CItemManager::FIXED_INFO>* pFixed = pItemManager->GetFixed();
        for (size_t i = 0; i < pFixed->size(); ++i)
        {
            CItem* pItem = (*pFixed)[i].pItem;

            // 取られたアイテムと、破棄待ちのアイテムは無視する
            if (pItem == nullptr || pItem->IsDead()) continue;

            const bool isOverlapping = IsInsideDeleteArea((*pFixed)[i].pos, ITEM_AREA_RADIUS, ITEM_AREA_RADIUS)
                && IsInsideDeleteHeight((*pFixed)[i].pos.y - ITEM_AREA_RADIUS, (*pFixed)[i].pos.y + ITEM_AREA_RADIUS);
            pItem->SetAlpha(isOverlapping ? 0.45f : 1.0f);
        }
    }

    // 敵が削除範囲に入っているか (置いた位置か、今飛んでいる位置のどちらかが入っていれば対象にする)
    CEnemyManager* pEnemyManager = GetEnemyManager();
    const auto isEnemyInside = [this](const CEnemyManager::ENEMY_INFO& info)
    {
        // 置いた位置が範囲に入っていれば対象
        if (IsInsideDeleteArea(info.pos, ENEMY_AREA_RADIUS, ENEMY_AREA_RADIUS)
            && IsInsideDeleteHeight(info.pos.y - ENEMY_AREA_RADIUS, info.pos.y + ENEMY_AREA_RADIUS)) return true;

        // 出ている敵がいれば、今の位置でも調べる
        if (info.pEnemy != nullptr && !info.pEnemy->IsDead())
        {
            const D3DXVECTOR3 enemyPos = *info.pEnemy->GetPosition();		// 敵の今の位置
            return IsInsideDeleteArea(enemyPos, ENEMY_AREA_RADIUS, ENEMY_AREA_RADIUS)
                && IsInsideDeleteHeight(enemyPos.y - ENEMY_AREA_RADIUS, enemyPos.y + ENEMY_AREA_RADIUS);
        }
        return false;
    };

    // 範囲に重なっている敵を半透明にする
    if (pEnemyManager != nullptr)
    {
        const std::vector<CEnemyManager::ENEMY_INFO>* pEnemyInfo = pEnemyManager->GetEnemyInfo();
        for (size_t i = 0; i < pEnemyInfo->size(); ++i)
        {
            CEnemy* pEnemy = (*pEnemyInfo)[i].pEnemy;

            // まだ出ていない敵と、破棄待ちの敵は無視する
            if (pEnemy == nullptr || pEnemy->IsDead()) continue;

            pEnemy->SetAlpha(isEnemyInside((*pEnemyInfo)[i]) ? 0.45f : 1.0f);
        }
    }

    // Enterで半透明になっている箱オブジェクトをすべて削除する
    if (pKey->GetTrigger(DIK_RETURN))
    {
        for (int i = static_cast<int>(m_vpCube.size()) - 1; i >= 0; --i)
        {
            CCubeObject* pCube = m_vpCube[i];

            // リストに残った空の要素を取り除く
            if (pCube == nullptr)
            {
                m_vpCube.erase(m_vpCube.begin() + i);
                continue;
            }

            // 破棄待ちのオブジェクトは二重解放せずにリストから外す
            if (pCube->IsDead())
            {
                m_vpCube.erase(m_vpCube.begin() + i);
                continue;
            }

            const D3DXVECTOR3* pPos = pCube->GetPos();

            // 位置を持たない箱オブジェクトは消さずにリストに残す
            if (pPos == nullptr) continue;

            const D3DXVECTOR2 size = pCube->GetSize();

            // 削除範囲に重なっている箱オブジェクトを解放する
            if (IsInsideDeleteArea(*pPos, size.x, size.y) && IsInsideDeleteHeight(pCube))
            {
                pCube->Uninit();
                m_vpCube.erase(m_vpCube.begin() + i);

                // 生成したモデルの数をリストの中身と合わせる
                if (m_nCntModel > 0) --m_nCntModel;
            }
        }

        // Enterで半透明になっている球オブジェクトをすべて削除する
        for (int i = static_cast<int>(m_vpBall.size()) - 1; i >= 0; --i)
        {
            CBallObject* pBall = m_vpBall[i];

            // リストに残った空の要素を取り除く
            if (pBall == nullptr)
            {
                m_vpBall.erase(m_vpBall.begin() + i);
                continue;
            }

            // 破棄待ちのオブジェクトは二重解放せずにリストから外す
            if (pBall->IsDead())
            {
                m_vpBall.erase(m_vpBall.begin() + i);
                continue;
            }

            const D3DXVECTOR3* pPos = pBall->GetPos();

            // 位置を持たない球オブジェクトは消さずにリストに残す
            if (pPos == nullptr) continue;

            float radius = 100.0f;
            const int modelIndex = pBall->GetModelIdx();

            // モデル番号が球の定義を指していれば、登録された半径を使う
            if (modelIndex >= 0 && modelIndex < static_cast<int>(m_vModelInfo.size()) &&
                m_vModelInfo[modelIndex].type == PROP_MODEL_INFO::MODEL_BALL)
            {
                radius = m_vModelInfo[modelIndex].size.x;
            }

            // 削除範囲に重なっている球オブジェクトを解放する
            if (IsInsideDeleteArea(*pPos, radius, radius) && IsInsideDeleteHeight(pPos->y - radius, pPos->y + radius))
            {
                pBall->Uninit();
                m_vpBall.erase(m_vpBall.begin() + i);

                // 生成したモデルの数をリストの中身と合わせる
                if (m_nCntModel > 0) --m_nCntModel;
            }
        }

        // Enterで範囲に重なっている固定配置のアイテムを配置から消す
        if (pItemManager != nullptr)
        {
            const std::vector<CItemManager::FIXED_INFO>* pFixed = pItemManager->GetFixed();
            for (int i = static_cast<int>(pFixed->size()) - 1; i >= 0; --i)
            {
                // 削除範囲に入っているアイテムだけ、実体ごと配置から外す (保存もされなくなる)
                if (IsInsideDeleteArea((*pFixed)[i].pos, ITEM_AREA_RADIUS, ITEM_AREA_RADIUS)
                && IsInsideDeleteHeight((*pFixed)[i].pos.y - ITEM_AREA_RADIUS, (*pFixed)[i].pos.y + ITEM_AREA_RADIUS))
                {
                    pItemManager->RemoveFixed(i);
                }
            }
        }

        // Enterで範囲に重なっている敵を配置から消す
        if (pEnemyManager != nullptr)
        {
            const std::vector<CEnemyManager::ENEMY_INFO>* pEnemyInfo = pEnemyManager->GetEnemyInfo();
            for (int i = static_cast<int>(pEnemyInfo->size()) - 1; i >= 0; --i)
            {
                // 削除範囲に入っている敵だけ、モデルごと配置から外す (保存もされなくなる)
                if (isEnemyInside((*pEnemyInfo)[i]))
                {
                    pEnemyManager->RemoveInfo(i);
                }
            }
        }
    }

    return true;
}

//==================================================================================
// アイテム配置プレビューの生成
//==================================================================================
bool CProp::CreateItemPreview(void)
{
    // アイテムのモデルを今のプレビュー位置に生成する
    m_pPlacementPreview = CObjectX::Create(m_PlacementPos, NULL_D3DXVECTOR3, ITEM_MODEL_FILE);

    // モデルの読み込みに失敗したら中断する
    if (m_pPlacementPreview == nullptr) return false;

    // プレビューは半透明にする
    m_pPlacementPreview->SetAlpha(0.45f);
    return true;
}

//==================================================================================
// WASD/Space/Ctrlで配置位置を動かす
// (左Shift中は5.0刻み、右Shift中は速く、WASDはカメラの向き基準)
//==================================================================================
void CProp::MovePlacementPos(CInputKeyboard* pKey)
{
    const bool snapMove = pKey->GetPress(DIK_LSHIFT);		// 左Shiftで5.0刻みに移動
    const bool fastMove = !snapMove && pKey->GetPress(DIK_RSHIFT);		// 右Shiftで速く移動
    const float moveSpeed = fastMove ? 5.0f * PLACEMENT_FAST_RATE : 5.0f;	// このフレームの移動量
    const float moveStep = 5.0f;
    const bool moveForward = snapMove ? pKey->GetTrigger(DIK_W) : pKey->GetPress(DIK_W);
    const bool moveBackward = snapMove ? pKey->GetTrigger(DIK_S) : pKey->GetPress(DIK_S);
    const bool moveLeft = snapMove ? pKey->GetTrigger(DIK_A) : pKey->GetPress(DIK_A);
    const bool moveRight = snapMove ? pKey->GetTrigger(DIK_D) : pKey->GetPress(DIK_D);
    const bool moveUp = snapMove ? pKey->GetTrigger(DIK_SPACE) : pKey->GetPress(DIK_SPACE);
    const bool moveDown = snapMove ? pKey->GetTrigger(DIK_LCONTROL) : pKey->GetPress(DIK_LCONTROL);

    // Shift中は各軸を移動方向の次の5.0刻みへ進め、通常時は押している間だけ連続移動する。
    const auto moveAxis = [snapMove, moveSpeed, moveStep](float& position, int direction)
    {
        // 反対方向の入力が同時に押された軸は移動させない。
        if (direction == 0) return;

        // Shift中は押した方向にある次の5.0刻みへ位置を揃える。
        if (snapMove)
        {
            const float stepIndex = position / moveStep;
            position = (direction > 0 ? floorf(stepIndex) + 1.0f : ceilf(stepIndex) - 1.0f) * moveStep;
        }
        // Shiftを押していない間は従来どおり毎フレーム移動する。
        else
        {
            position += moveSpeed * direction;
        }
    };

    int placeMoveX = 0;		// ワールドのX方向の移動向き
    int placeMoveZ = 0;		// ワールドのZ方向の移動向き

    // WASDをカメラの向きに合わせた方向へ変える
    ConvertMoveToCamera(static_cast<int>(moveRight) - static_cast<int>(moveLeft),
        static_cast<int>(moveForward) - static_cast<int>(moveBackward), &placeMoveX, &placeMoveZ);

    moveAxis(m_PlacementPos.x, placeMoveX);
    moveAxis(m_PlacementPos.y, static_cast<int>(moveUp) - static_cast<int>(moveDown));
    moveAxis(m_PlacementPos.z, placeMoveZ);
}

//==================================================================================
// アイテム配置モードを更新する
//==================================================================================
bool CProp::UpdateItemMode(CInputKeyboard* pKey)
{
    // キーボード入力を取得できない場合は中断する
    if (pKey == nullptr) return false;

    // 操作説明を表示
    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();
    // アイテムマネージャーがなければ置けない
    CItemManager* pItemManager = GetItemManager();
    if (pItemManager == nullptr) return false;

    pDebug->PrintDebug("[設置] アイテム配置モード：配置数=%d、WASD/Space/Ctrl移動、Enter配置\n", static_cast<int>(pItemManager->GetFixed()->size()));

    // 配置位置を動かす
    MovePlacementPos(pKey);

    // プレビューを配置位置に合わせる
    if (m_pPlacementPreview != nullptr && !m_pPlacementPreview->IsDead())
    {
        m_pPlacementPreview->SetPos(m_PlacementPos);
    }

    // Enterでプレビューの位置にアイテムを置く
    if (pKey->GetTrigger(DIK_RETURN))
    {
        pItemManager->AddFixed(m_PlacementPos);
    }

    pDebug->PrintDebug("[プレビュー] POS X:%.1f Y:%.1f Z:%.1f\n", m_PlacementPos.x, m_PlacementPos.y, m_PlacementPos.z);
    return true;
}

//==================================================================================
// 敵配置プレビューの生成 (空の高さの鳥のモデルと、地面の警告範囲)
//==================================================================================
bool CProp::CreateEnemyPreview(void)
{
    // 敵マネージャーがなければ、モデルのファイルが分からないので作らない
    CEnemyManager* pEnemyManager = GetEnemyManager();
    if (pEnemyManager == nullptr) return false;

    // 鳥のモデルを空の高さに生成する
    m_pPlacementPreview = CObjectX::Create(
        D3DXVECTOR3(m_PlacementPos.x, m_PlacementPos.y + BIRD_HEIGHT, m_PlacementPos.z),
        m_PlacementRot,
        pEnemyManager->GetModelFile());

    // モデルの読み込みに失敗したら中断する
    if (m_pPlacementPreview == nullptr) return false;

    // 本物の鳥と同じ大きさにして、半透明にする
    m_pPlacementPreview->SetScale(D3DXVECTOR3(BIRD_MODEL_SCALE, BIRD_MODEL_SCALE, BIRD_MODEL_SCALE));
    m_pPlacementPreview->SwitchScaling(true);
    m_pPlacementPreview->SetAlpha(0.45f);

    // 地面に警告範囲と同じ大きさのポリゴンを出す (前の範囲が残っていたら消してから)
    ReleaseDeletePreview();
    m_pDeletePreview = CObject3D_Hit::Create(
        m_PlacementPos,
        NULL_D3DXVECTOR3,
        D3DXVECTOR3(POLYGON_SIZE, 0.0f, POLYGON_SIZE),
        nullptr);

    // 範囲が作れなくても鳥のプレビューだけで置けるので、作れたときだけ色を付ける
    if (m_pDeletePreview != nullptr)
    {
        m_pDeletePreview->SetColor(D3DXCOLOR(1.0f, 0.5f, 0.0f, 0.35f));
    }

    SyncEnemyPreview();
    return true;
}

//==================================================================================
// 敵配置プレビューを今の位置・向き・速さに合わせる
//==================================================================================
void CProp::SyncEnemyPreview(void)
{
    // 鳥のモデルを空の高さに合わせる
    if (m_pPlacementPreview != nullptr && !m_pPlacementPreview->IsDead())
    {
        m_pPlacementPreview->SetPos(D3DXVECTOR3(m_PlacementPos.x, m_PlacementPos.y + BIRD_HEIGHT, m_PlacementPos.z));

        // 本物の鳥と同じく、速さがマイナスなら頭が進む方を向くよう半周回す
        D3DXVECTOR3 rot = D3DXVECTOR3(0.0f, m_PlacementRot.y, 0.0f);
        if (m_fEnemySpeed < 0.0f)
        {
            rot.y = RotCorrection(rot.y + D3DX_PI);
        }
        m_pPlacementPreview->SetRot(rot);
    }

    // 警告範囲を地面の位置に合わせる (パラメータ設定中は黄色にして分かるようにする)
    if (m_pDeletePreview != nullptr && !m_pDeletePreview->IsDead())
    {
        m_pDeletePreview->SetPos(m_PlacementPos);
        m_pDeletePreview->SetColor(m_bEnemySetting ? D3DXCOLOR(1.0f, 1.0f, 0.0f, 0.45f) : D3DXCOLOR(1.0f, 0.5f, 0.0f, 0.35f));
    }
}

//==================================================================================
// 敵配置モードを更新する
// (位置と向きを決めてEnterを押すと、パラメータ設定に移る)
//==================================================================================
bool CProp::UpdateEnemyMode(CInputKeyboard* pKey)
{
    // キーボード入力を取得できない場合は中断する
    if (pKey == nullptr) return false;

    // 敵マネージャーがなければ置けない
    CEnemyManager* pEnemyManager = GetEnemyManager();
    if (pEnemyManager == nullptr) return false;

    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();

    // パラメータ設定中は、そちらだけ更新する
    if (m_bEnemySetting)
    {
        UpdateEnemySetting(pKey);
    }
    else
    {
        // 操作説明を表示
        pDebug->PrintDebug("[設置] 敵配置モード：WASD/Space/Ctrl移動、R/F Y軸回転、4 動き方の切り替え、Enter パラメータ設定へ\n");

        // 4で動き方を順番に切り替える
        if (pKey->GetTrigger(DIK_4))
        {
            m_nEnemyType = (m_nEnemyType + 1) % CEnemyBird::STYPE_MAX;
        }

        // 配置位置を動かす
        MovePlacementPos(pKey);

        // R/FでY軸だけ回す (Shift中は45度ずつ)
        const bool snapRotation = (pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT));
        RotatePlacementAxis(pKey, snapRotation, m_PlacementRot.y, DIK_R, DIK_F);
        m_PlacementRot.y = RotCorrection(m_PlacementRot.y);

        // Enterで位置と向きを決めて、パラメータ設定へ移る
        if (pKey->GetTrigger(DIK_RETURN))
        {
            m_bEnemySetting = true;
            m_nEnemySettingCursor = ENEMY_SETTING_TYPE;
        }
    }

    // プレビューを今の位置・向き・速さに合わせる
    SyncEnemyPreview();

    pDebug->PrintDebug("[敵] 配置数=%d 動き方:%s 速さ:%.1f 曲がるまでの時間:%dフレーム\n",
        static_cast<int>(pEnemyManager->GetEnemyInfo()->size()), GetEnemyTypeName(m_nEnemyType), m_fEnemySpeed, m_nEnemyInterval);
    pDebug->PrintDebug("[プレビュー] POS X:%.1f Y:%.1f Z:%.1f  ROT Y:%.3f\n",
        m_PlacementPos.x, m_PlacementPos.y, m_PlacementPos.z, m_PlacementRot.y);
    return true;
}

//==================================================================================
// 敵のパラメータ設定を更新する
// W/Sで項目を選び、A/Dで値を変える (Shift中は細かく)。Enterで置き、Qで位置決めに戻る
//==================================================================================
void CProp::UpdateEnemySetting(CInputKeyboard* pKey)
{
    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();

    // W/Sで項目を選ぶ (端まで行ったら反対側へ回る)
    if (pKey->GetTrigger(DIK_W))
    {
        m_nEnemySettingCursor = (m_nEnemySettingCursor + ENEMY_SETTING_MAX - 1) % ENEMY_SETTING_MAX;
    }
    else if (pKey->GetTrigger(DIK_S))
    {
        m_nEnemySettingCursor = (m_nEnemySettingCursor + 1) % ENEMY_SETTING_MAX;
    }

    // A/Dで選んでいる項目の値を変える
    const int nDir = static_cast<int>(pKey->GetTrigger(DIK_D)) - static_cast<int>(pKey->GetTrigger(DIK_A));
    const bool bFine = pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT);	// Shift中は細かく変える

    // 入力があったときだけ値を変える
    if (nDir != 0)
    {
        switch (m_nEnemySettingCursor)
        {
        case ENEMY_SETTING_TYPE:
            // 動き方を順番に切り替える
            m_nEnemyType = (m_nEnemyType + CEnemyBird::STYPE_MAX + nDir) % CEnemyBird::STYPE_MAX;
            break;

        case ENEMY_SETTING_SPEED:
            // 速さを変える (マイナスにすると後ろ向きに進む・逆回りになる)
            m_fEnemySpeed += (bFine ? ENEMY_SPEED_STEP_FINE : ENEMY_SPEED_STEP) * nDir;

            // 小数の誤差がたまらないよう、0.1刻みにそろえる
            m_fEnemySpeed = floorf(m_fEnemySpeed * 10.0f + 0.5f) / 10.0f;
            break;

        case ENEMY_SETTING_INTERVAL:
            // 曲がるまでの時間を変える (0以下にはしない)
            m_nEnemyInterval += (bFine ? ENEMY_INTERVAL_STEP_FINE : ENEMY_INTERVAL_STEP) * nDir;

            // 最小より小さくなったら最小にする
            if (m_nEnemyInterval < ENEMY_INTERVAL_MIN)
            {
                m_nEnemyInterval = ENEMY_INTERVAL_MIN;
            }
            break;

        default:
            break;
        }
    }

    // 項目と今の値を表示する (選んでいる項目に > を付ける)
    pDebug->PrintDebug("[設置] 敵のパラメータ設定：W/S 項目選択、A/D 値の変更(Shiftで細かく)、Enter 配置、Q 位置決めに戻る\n");
    pDebug->PrintDebug("%s 動き方           : %s\n", (m_nEnemySettingCursor == ENEMY_SETTING_TYPE) ? ">" : " ", GetEnemyTypeName(m_nEnemyType));
    pDebug->PrintDebug("%s 速さ             : %.1f\n", (m_nEnemySettingCursor == ENEMY_SETTING_SPEED) ? ">" : " ", m_fEnemySpeed);
    pDebug->PrintDebug("%s 曲がるまでの時間 : %dフレーム%s\n", (m_nEnemySettingCursor == ENEMY_SETTING_INTERVAL) ? ">" : " ", m_nEnemyInterval,
        (m_nEnemyType == CEnemyBird::STYPE_ROTATION) ? " (回る動きでは使わない)" : "");

    // Qで置かずに位置決めへ戻る
    if (pKey->GetTrigger(DIK_Q))
    {
        m_bEnemySetting = false;
        return;
    }

    // Enterで今のパラメータの敵を置き、続けて次の位置を決められるようにする
    if (pKey->GetTrigger(DIK_RETURN))
    {
        CEnemyManager* pEnemyManager = GetEnemyManager();

        // 敵マネージャーがあるときだけ置く
        if (pEnemyManager != nullptr)
        {
            CEnemyManager::ENEMY_INFO info;
            info.pos = m_PlacementPos;
            info.rot = D3DXVECTOR3(0.0f, m_PlacementRot.y, 0.0f);
            info.move = D3DXVECTOR2(m_fEnemySpeed, 0.0f);
            info.nType = m_nEnemyType;
            info.nInterval = m_nEnemyInterval;
            info.nIdx = 0;		// 登録番号はマネージャー側で読み込み順の続きにする
            pEnemyManager->AddEnemy(info);
        }

        m_bEnemySetting = false;
    }
}

//==================================================================================
// 花弁のパラメータ設定を更新する
// W/Sで項目を選び、A/Dで値を変える (Shift中は細かく)。Enterで花弁とアイテムを置き、Qで位置決めに戻る
//==================================================================================
void CProp::UpdatePetalSetting(CInputKeyboard* pKey, CPlayer* pPlayer)
{
    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();

    // W/Sで項目を選ぶ (端まで行ったら反対側へ回る)
    if (pKey->GetTrigger(DIK_W))
    {
        m_nPetalSettingCursor = (m_nPetalSettingCursor + PETAL_SETTING_MAX - 1) % PETAL_SETTING_MAX;
    }
    else if (pKey->GetTrigger(DIK_S))
    {
        m_nPetalSettingCursor = (m_nPetalSettingCursor + 1) % PETAL_SETTING_MAX;
    }

    // A/Dで選んでいる項目の値を変える
    const int nDir = static_cast<int>(pKey->GetTrigger(DIK_D)) - static_cast<int>(pKey->GetTrigger(DIK_A));
    const bool bFine = pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT);	// Shift中は細かく変える

    // 入力があったときだけ値を変える
    if (nDir != 0)
    {
        switch (m_nPetalSettingCursor)
        {
        case PETAL_SETTING_POWER:
            // バウンドの強さを変える
            m_fPetalPower += (bFine ? PETAL_POWER_STEP_FINE : PETAL_POWER_STEP) * nDir;

            // 小数の誤差がたまらないよう、0.1刻みにそろえる
            m_fPetalPower = floorf(m_fPetalPower * 10.0f + 0.5f) / 10.0f;

            // 最小より小さくなったら最小にする
            if (m_fPetalPower < PETAL_POWER_MIN)
            {
                m_fPetalPower = PETAL_POWER_MIN;
            }
            break;

        case PETAL_SETTING_ITEM:
            // アイテムの間隔を変える
            m_fPetalItemInterval += (bFine ? PETAL_ITEM_STEP_FINE : PETAL_ITEM_STEP) * nDir;

            // 最小より小さいとき、増やしたなら最小に、減らしたなら0 (置かない) にする
            if (m_fPetalItemInterval < PETAL_ITEM_MIN)
            {
                m_fPetalItemInterval = (nDir > 0) ? PETAL_ITEM_MIN : 0.0f;
            }
            break;

        default:
            break;
        }
    }

    // 変えた値で、予測線とアイテムを置く位置を計算し直す
    UpdatePetalLine(pPlayer);

    // 項目と今の値を表示する (選んでいる項目に > を付ける)
    pDebug->PrintDebug("[設置] 花弁のパラメータ設定：W/S 項目選択、A/D 値の変更(Shiftで細かく)、Enter 配置、Q 位置決めに戻る\n");
    pDebug->PrintDebug("%s バウンドの強さ : %.1f (初期値 %.1f)\n", (m_nPetalSettingCursor == PETAL_SETTING_POWER) ? ">" : " ", m_fPetalPower, PETAL_BOUNCE_POWER);
    pDebug->PrintDebug("%s アイテムの間隔 : %.1f%s\n", (m_nPetalSettingCursor == PETAL_SETTING_ITEM) ? ">" : " ", m_fPetalItemInterval,
        (m_fPetalItemInterval > 0.0f) ? "" : " (置かない)");
    pDebug->PrintDebug("[プレビュー] POS X:%.1f Y:%.1f Z:%.1f  ROT X:%.3f Y:%.3f Z:%.3f\n",
        m_PlacementPos.x, m_PlacementPos.y, m_PlacementPos.z, m_PlacementRot.x, m_PlacementRot.y, m_PlacementRot.z);

    // Qで置かずに位置決めへ戻る
    if (pKey->GetTrigger(DIK_Q))
    {
        m_bPetalSetting = false;
        return;
    }

    // Enterで今の強さの花弁を置き、続けて次の位置を決められるようにする (値は次も同じものから始める)
    if (pKey->GetTrigger(DIK_RETURN))
    {
        CItemManager* pItemManager = GetItemManager();		// アイテムの配置先

        // 花弁を置けて、アイテムマネージャーもあるときだけ、線の上にアイテムを並べる
        if (CreateModelByIndex(m_nPlacementModelIndex, m_PlacementPos, m_PlacementRot, m_fPetalPower) && pItemManager != nullptr)
        {
            for (size_t i = 0; i < m_vPetalItemPos.size(); ++i)
            {
                pItemManager->AddFixed(m_vPetalItemPos[i]);
            }
        }

        m_bPetalSetting = false;
    }
}

//==================================================================================
// 予測線の上に、一定間隔でアイテムを置く位置を求める
//==================================================================================
void CProp::CalcPetalItemPos(const std::vector<D3DXVECTOR3>& vPoint)
{
    // 前に求めた位置を消す
    m_vPetalItemPos.clear();

    // 間隔が0なら置かない
    if (m_fPetalItemInterval <= 0.0f) return;

    // 置いた位置どうしの近さの限界 (真上に飛ぶ花弁で、上りと下りのアイテムが重ならないように)
    const float fNear = m_fPetalItemInterval * PETAL_ITEM_NEAR_RATE;
    float fRest = m_fPetalItemInterval;		// 次のアイテムまでの残りの長さ (花弁から1つ分離れたところから始める)

    // 線を端から順番にたどる
    for (size_t i = 1; i < vPoint.size(); ++i)
    {
        const D3DXVECTOR3 vec = vPoint[i] - vPoint[i - 1];		// この区間の向きと長さ
        const float fLength = D3DXVec3Length(&vec);				// この区間の長さ
        float fDist = fRest;									// 区間の始まりから次のアイテムまでの長さ

        // この区間の中に入るだけ置く
        for (; fDist <= fLength; fDist += m_fPetalItemInterval)
        {
            // fDistは0より大きいので、ここに来るときfLengthが0になることはない
            const D3DXVECTOR3 itemPos = vPoint[i - 1] + vec * (fDist / fLength);		// アイテムを置く位置
            bool bNear = false;		// もう置いた位置に近すぎるか

            // もう置いた位置と近すぎないか調べる
            for (size_t nCnt = 0; nCnt < m_vPetalItemPos.size() && !bNear; ++nCnt)
            {
                const D3DXVECTOR3 diff = itemPos - m_vPetalItemPos[nCnt];		// 置いた位置からの差
                bNear = (D3DXVec3Length(&diff) < fNear);
            }

            // 近すぎなければ置く位置に加える
            if (!bNear) m_vPetalItemPos.push_back(itemPos);
        }

        // 余った長さを次の区間へ引き継ぐ
        fRest = fDist - fLength;
    }
}

//==================================================================================
// 花弁の飛び先の予測線を隠す
//==================================================================================
void CProp::HidePetalLine(void)
{
    // 線がなければ何もしない
    if (m_pPetalLine == nullptr) return;

    // 別の処理で破棄されていたら、参照だけ外す
    if (m_pPetalLine->IsDead())
    {
        m_pPetalLine = nullptr;
        return;
    }

    m_pPetalLine->Hide();
}

//==================================================================================
// 花弁の飛び先を計算して、予測線を表示する
// (止まっているプレイヤーが、平らな面の真ん中から飛んだときの動き)
//==================================================================================
void CProp::UpdatePetalLine(CPlayer* pPlayer)
{
    // 前のフレームのアイテムの位置を残さない
    m_vPetalItemPos.clear();

    // プレイヤーがいなければ、大きさが分からないので出さない
    if (pPlayer == nullptr) return;

    const PROP_MODEL_INFO& info = m_vModelInfo[m_nPlacementModelIndex];		// 選んでいる花弁の定義
    const float fRadius = pPlayer->GetRadius();								// プレイヤーの半径

    // 花弁の上方向を求める (実際に飛ぶ方向と同じ求め方)
    D3DXMATRIX mtxRot;							// 花弁の回転
    D3DXVECTOR3 dir(0.0f, 1.0f, 0.0f);			// 飛ぶ方向
    D3DXMatrixRotationYawPitchRoll(&mtxRot, m_PlacementRot.y, m_PlacementRot.x, m_PlacementRot.z);
    D3DXVec3TransformNormal(&dir, &dir, &mtxRot);
    D3DXVec3Normalize(&dir, &dir);

    // 平らな面の真ん中にいるプレイヤーの中心から始める
    D3DXVECTOR3 pos = m_PlacementPos + dir * (info.slope.y + fRadius);		// 計算中の位置
    float fMoveY = dir.y * m_fPetalPower;									// 縦の勢い
    D3DXVECTOR3 launch = D3DXVECTOR3(dir.x, 0.0f, dir.z) * m_fPetalPower;	// 横の勢い
    bool bLanding = false;													// 前のフレームで着地していたか
    std::vector<D3DXVECTOR3> vPoint(1, pos);								// 線の点

    //--- 着地して横の勢いがなくなるまで、1フレームずつ進める ---//
    for (int nCnt = 0; nCnt < PETAL_LINE_FRAME; nCnt++)
    {
        const D3DXVECTOR3 posOld = pos;		// 動かす前の位置

        // プレイヤーと同じ動きで1フレーム進める
        CPlayer::StepLaunch(&pos, &fMoveY, &launch, bLanding);
        bLanding = false;

        // 箱に当たったら押し戻す (上に乗ったら着地)
        for (size_t i = 0; i < m_vpCube.size(); ++i)
        {
            CCubeObject* pCube = m_vpCube[i];		// 調べる箱

            // 破棄済みは飛ばす。花弁は箱の判定を使わないので、ほかの花弁も飛ばす
            if (pCube == nullptr || pCube->IsDead() || dynamic_cast<CPetal*>(pCube) != nullptr) continue;

            bool bCubeLand = false;		// 箱の上に乗ったか
            pCube->CubeCollision(&pos, posOld, fRadius, fRadius, &bCubeLand);
            if (bCubeLand) bLanding = true;
        }

        // 球に当たったら押し戻す
        for (size_t i = 0; i < m_vpBall.size(); ++i)
        {
            // 破棄済みは飛ばす
            if (m_vpBall[i] == nullptr || m_vpBall[i]->IsDead()) continue;

            m_vpBall[i]->BallCollision(&pos, fRadius);
        }

        // 床に乗ったら着地
        for (size_t i = 0; i < m_vpField.size(); ++i)
        {
            // 破棄済みは飛ばす
            if (m_vpField[i] == nullptr || m_vpField[i]->IsDead()) continue;

            if (m_vpField[i]->Collision(&pos, posOld, fRadius)) bLanding = true;
        }

        vPoint.push_back(pos);

        // 着地して横の勢いもなくなったら終わり
        if (bLanding && launch == NULL_D3DXVECTOR3) break;

        // 床のないところへ落ちたら、そこで終わり
        if (pos.y <= PETAL_LINE_BOTTOM) break;
    }

    // 破棄されていたら参照を外して作り直し、初めてなら作る
    HidePetalLine();
    if (m_pPetalLine == nullptr)
    {
        m_pPetalLine = CPetalLine::Create();
    }

    // 線の上に並べるアイテムの位置を求める
    CalcPetalItemPos(vPoint);

    // 計算した点で、線とアイテムの印を表示する
    m_pPetalLine->SetLine(vPoint, m_vPetalItemPos, bLanding, fRadius);

    // 飛ぶ距離を表示する
    const D3DXVECTOR3 diff = vPoint.back() - vPoint.front();		// 飛び始めから終わりまで
    CManager::GetManager()->GetDebugProc()->PrintDebug("[予測線] 横の飛距離:%.1f  到着点 X:%.1f Y:%.1f Z:%.1f%s  アイテム:%d個\n",
        sqrtf(diff.x * diff.x + diff.z * diff.z), pos.x, pos.y, pos.z, bLanding ? "" : " (着地する場所なし)", static_cast<int>(m_vPetalItemPos.size()));
}

//==================================================================================
// 複数選択範囲とグループ変形モードを更新する
//==================================================================================
bool CProp::UpdateSelectMode(CInputKeyboard* pKey)
{
    // キーボード入力を取得できない場合は選択処理を中断する。
    if (pKey == nullptr) return false;

    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();
    const int selectedModelCount = static_cast<int>(m_vSelectedCube.size() + m_vSelectedBall.size());
    // Display the current editing mode and how many models are selected.
    if (m_bGroupSelectionActive)
    {
        pDebug->PrintDebug("[設置] グループ変形モード：選択数=%d、WASD/Space/Ctrl移動、R/F回転、5で複数選択へ戻る\n", selectedModelCount);
    }
    else
    {
        pDebug->PrintDebug("[設置] 複数選択モード：選択数=%d、WASD/Space/Ctrl範囲移動、Q/E範囲縮小・拡大、R/F高さを増やす・減らす(Shiftで速く)、Enter追加・解除、6で変形（選択中は半透明）\n", selectedModelCount);
    }

    const bool anyShift = pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT);	// どちらかのShiftが押されているか (回転・拡縮用)
    const bool snapMove = pKey->GetPress(DIK_LSHIFT);		// 左Shiftで1回押すごとに移動
    const bool fastMove = !snapMove && pKey->GetPress(DIK_RSHIFT);		// 右Shiftで速く移動
    const float moveSpeed = fastMove ? 5.0f * PLACEMENT_FAST_RATE : 5.0f;	// このフレームの移動量

    // グループ確定前は選択ポリゴンを動かし、重なったモデルを調べる。
    if (!m_bGroupSelectionActive)
    {
        const bool moveForward = snapMove ? pKey->GetTrigger(DIK_W) : pKey->GetPress(DIK_W);
        const bool moveBackward = snapMove ? pKey->GetTrigger(DIK_S) : pKey->GetPress(DIK_S);
        const bool moveLeft = snapMove ? pKey->GetTrigger(DIK_A) : pKey->GetPress(DIK_A);
        const bool moveRight = snapMove ? pKey->GetTrigger(DIK_D) : pKey->GetPress(DIK_D);
        int moveX = 0;		// ワールドのX方向の移動向き
        int moveZ = 0;		// ワールドのZ方向の移動向き

        // WASDをカメラの向きに合わせた方向へ変える
        ConvertMoveToCamera(static_cast<int>(moveRight) - static_cast<int>(moveLeft),
            static_cast<int>(moveForward) - static_cast<int>(moveBackward), &moveX, &moveZ);

        // 選択範囲をワールド座標上で移動する。
        m_PlacementPos.x += moveSpeed * moveX;
        m_PlacementPos.z += moveSpeed * moveZ;

        // Space/Ctrlで選択範囲を上下に動かす
        const bool moveUp = snapMove ? pKey->GetTrigger(DIK_SPACE) : pKey->GetPress(DIK_SPACE);
        const bool moveDown = snapMove ? pKey->GetTrigger(DIK_LCONTROL) : pKey->GetPress(DIK_LCONTROL);
        m_PlacementPos.y += moveSpeed * (static_cast<int>(moveUp) - static_cast<int>(moveDown));

        // Q/Eで選択範囲を縮小・拡大する (Shift中は速く変える)
        const bool shrinkArea = pKey->GetPress(DIK_Q);
        const bool growArea = pKey->GetPress(DIK_E);
        const int resizeDir = static_cast<int>(growArea) - static_cast<int>(shrinkArea);

        // どちらかだけ押されているときに大きさを変える
        if (resizeDir != 0)
        {
            const float resizeAmount = anyShift ? AREA_RESIZE_FAST : AREA_RESIZE_SPEED;

            // 範囲の大きさを変えて、ポリゴンを作り直す
            ResizeSelectArea(m_fAreaHalfSize + resizeAmount * resizeDir);
        }

        // 範囲の高さを変えて、水色の箱を出す
        UpdateAreaBox(pKey, D3DXCOLOR(0.0f, 0.8f, 1.0f, 1.0f));

        // 選択ポリゴンを現在の選択位置に合わせる。
        if (m_pDeletePreview != nullptr && !m_pDeletePreview->IsDead())
        {
            m_pDeletePreview->SetPos(m_PlacementPos);
        }

        // 現在の範囲を調べる前に、前フレームのハイライトを戻す。
        RestoreDeleteHighlights();

        const bool selectNow = pKey->GetTrigger(DIK_RETURN);
        for (size_t i = 0; i < m_vpCube.size(); ++i)
        {
            CCubeObject* pCube = m_vpCube[i];

            // 空の要素や破棄済みのモデルは対象から外す。
            if (pCube == nullptr || pCube->IsDead()) continue;

            const D3DXVECTOR3* pPos = pCube->GetPos();

            // 位置を取得できないモデルは対象から外す。
            if (pPos == nullptr) continue;

            const D3DXVECTOR2 size = pCube->GetSize();
            // 選択ポリゴンと重ならないモデルは対象から外す。
            if (!IsInsideDeleteArea(*pPos, size.x, size.y) || !IsInsideDeleteHeight(pCube)) continue;

            // Enterが押されたとき、重なっている立方体モデルを選択リストへ登録する。
            const std::vector<CCubeObject*>::iterator selectedCube = std::find(m_vSelectedCube.begin(), m_vSelectedCube.end(), pCube);

            // Enter toggles this overlapping cube in the selected set.
            if (selectNow)
            {
                // Remove the cube if it was already selected.
                if (selectedCube != m_vSelectedCube.end())
                {
                    m_vSelectedCube.erase(selectedCube);
                }
                // Add the cube when it was not selected yet.
                else
                {
                    m_vSelectedCube.push_back(pCube);
                }
            }
        }

        for (size_t i = 0; i < m_vpBall.size(); ++i)
        {
            CBallObject* pBall = m_vpBall[i];

            // 空の要素や破棄済みのモデルは対象から外す。
            if (pBall == nullptr || pBall->IsDead()) continue;

            const D3DXVECTOR3* pPos = pBall->GetPos();

            // 位置を取得できないモデルは対象から外す。
            if (pPos == nullptr) continue;

            float radius = 100.0f;
            const int modelIndex = pBall->GetModelIdx();

            // 登録情報が有効な場合はモデル定義の半径を使う。
            if (modelIndex >= 0 && modelIndex < static_cast<int>(m_vModelInfo.size()) &&
                m_vModelInfo[modelIndex].type == PROP_MODEL_INFO::MODEL_BALL)
            {
                radius = m_vModelInfo[modelIndex].size.x;
            }

            // 選択ポリゴンと重ならない球モデルは対象から外す。
            if (!IsInsideDeleteArea(*pPos, radius, radius) || !IsInsideDeleteHeight(pPos->y - radius, pPos->y + radius)) continue;

            // Enterが押されたとき、重なっている球モデルを選択リストへ登録する。
            const std::vector<CBallObject*>::iterator selectedBall = std::find(m_vSelectedBall.begin(), m_vSelectedBall.end(), pBall);

            // Enter toggles this overlapping ball in the selected set.
            if (selectNow)
            {
                // Remove the ball if it was already selected.
                if (selectedBall != m_vSelectedBall.end())
                {
                    m_vSelectedBall.erase(selectedBall);
                }
                // Add the ball when it was not selected yet.
                else
                {
                    m_vSelectedBall.push_back(pBall);
                }
            }
        }

        // 選択中のモデルを半透明にする
        ApplySelectedHighlights();

        return true;
    }

    // 選択モデル間の間隔を保ったまま、まとめて移動する。
    const bool moveForward = snapMove ? pKey->GetTrigger(DIK_W) : pKey->GetPress(DIK_W);
    const bool moveBackward = snapMove ? pKey->GetTrigger(DIK_S) : pKey->GetPress(DIK_S);
    const bool moveLeft = snapMove ? pKey->GetTrigger(DIK_A) : pKey->GetPress(DIK_A);
    const bool moveRight = snapMove ? pKey->GetTrigger(DIK_D) : pKey->GetPress(DIK_D);
    const bool moveUp = snapMove ? pKey->GetTrigger(DIK_SPACE) : pKey->GetPress(DIK_SPACE);
    const bool moveDown = snapMove ? pKey->GetTrigger(DIK_LCONTROL) : pKey->GetPress(DIK_LCONTROL);
    int groupMoveX = 0;		// ワールドのX方向の移動向き
    int groupMoveZ = 0;		// ワールドのZ方向の移動向き

    // WASDをカメラの向きに合わせた方向へ変える
    ConvertMoveToCamera(static_cast<int>(moveRight) - static_cast<int>(moveLeft),
        static_cast<int>(moveForward) - static_cast<int>(moveBackward), &groupMoveX, &groupMoveZ);
    const D3DXVECTOR3 moveDelta(
        moveSpeed * groupMoveX,
        moveSpeed * (static_cast<int>(moveUp) - static_cast<int>(moveDown)),
        moveSpeed * groupMoveZ);

    for (size_t i = 0; i < m_vSelectedCube.size();)
    {
        CCubeObject* pCube = m_vSelectedCube[i];

        // 別処理で破棄されたモデルを選択リストから外す。
        if (pCube == nullptr || pCube->IsDead())
        {
            m_vSelectedCube.erase(m_vSelectedCube.begin() + i);
            continue;
        }

        D3DXVECTOR3* pPos = pCube->GetPos();
        // 有効な位置を持つモデルへ、このフレームの一括移動量を加える。
        if (pPos != nullptr)
        {
            *pPos += moveDelta;
            pCube->SetPos(*pPos);
        }

        ++i;
    }

    for (size_t i = 0; i < m_vSelectedBall.size();)
    {
        CBallObject* pBall = m_vSelectedBall[i];

        // 別処理で破棄されたモデルを選択リストから外す。
        if (pBall == nullptr || pBall->IsDead())
        {
            m_vSelectedBall.erase(m_vSelectedBall.begin() + i);
            continue;
        }

        D3DXVECTOR3* pPos = pBall->GetPos();
        // 有効な位置を持つモデルへ、このフレームの一括移動量を加える。
        if (pPos != nullptr)
        {
            *pPos += moveDelta;
            pBall->SetPos(*pPos);
        }

        ++i;
    }

    // 選択中のモデルがすべて破棄されたらグループ変形を終了する。
    if (m_vSelectedCube.empty() && m_vSelectedBall.empty())
    {
        m_bGroupSelectionActive = false;
        RestoreDeleteHighlights();
        return true;
    }

    // 変形中も選択中のモデルを半透明にしておく
    ApplySelectedHighlights();

    D3DXVECTOR3 groupCenter = NULL_D3DXVECTOR3;
    int modelCount = 0;

    // 移動後の選択グループの中心位置を求める。
    for (size_t i = 0; i < m_vSelectedCube.size(); ++i)
    {
        D3DXVECTOR3* pPos = m_vSelectedCube[i]->GetPos();
        // 位置を取得できない選択モデルは中心位置の計算から外す。
        if (pPos == nullptr) continue;
        groupCenter += *pPos;
        ++modelCount;
    }
    for (size_t i = 0; i < m_vSelectedBall.size(); ++i)
    {
        D3DXVECTOR3* pPos = m_vSelectedBall[i]->GetPos();
        // 位置を取得できない選択モデルは中心位置の計算から外す。
        if (pPos == nullptr) continue;
        groupCenter += *pPos;
        ++modelCount;
    }

    // 有効なモデルがない場合はゼロ除算を避ける。
    if (modelCount == 0) return true;

    groupCenter /= static_cast<float>(modelCount);
    m_PlacementPos = groupCenter;

    const bool rotateLeft = anyShift ? pKey->GetTrigger(DIK_F) : pKey->GetPress(DIK_F);
    const bool rotateRight = anyShift ? pKey->GetTrigger(DIK_R) : pKey->GetPress(DIK_R);
    float rotationDelta = 0.0f;

    // Shift中は45度ずつ回し、それ以外は連続回転する。
    if (anyShift)
    {
        rotationDelta = 0.25f * D3DX_PI * (static_cast<int>(rotateRight) - static_cast<int>(rotateLeft));
    }
    else
    {
        rotationDelta = 0.02f * (static_cast<int>(rotateRight) - static_cast<int>(rotateLeft));
    }

    // 回転キーが押されていない場合は回転計算を省略する。
    if (rotationDelta != 0.0f)
    {
        const float cosAngle = cosf(rotationDelta);
        const float sinAngle = sinf(rotationDelta);

        // 選択した立方体モデルをグループ中心の周りで回転する。
        for (size_t i = 0; i < m_vSelectedCube.size(); ++i)
        {
            CCubeObject* pCube = m_vSelectedCube[i];
            D3DXVECTOR3* pPos = pCube->GetPos();
            D3DXVECTOR3* pRot = pCube->GetRot();
            // 位置または回転を取得できないモデルは変形しない。
            if (pPos == nullptr || pRot == nullptr) continue;

            const float offsetX = pPos->x - groupCenter.x;
            const float offsetZ = pPos->z - groupCenter.z;
            pPos->x = groupCenter.x + offsetX * cosAngle + offsetZ * sinAngle;
            pPos->z = groupCenter.z - offsetX * sinAngle + offsetZ * cosAngle;
            pRot->y += rotationDelta;

            // 回転角度を正規化してから描画側の変換へ反映する。
            RotCorrection(pRot);
            pCube->SetPos(*pPos);
            // 当たり判定側の値を基底クラスの描画用変換へ同期する。
            pCube->SetRot(*pRot);
        }

        // 選択した球モデルをグループ中心の周りで回転する。
        for (size_t i = 0; i < m_vSelectedBall.size(); ++i)
        {
            CBallObject* pBall = m_vSelectedBall[i];
            D3DXVECTOR3* pPos = pBall->GetPos();
            D3DXVECTOR3* pRot = pBall->GetRot();
            // 位置または回転を取得できないモデルは変形しない。
            if (pPos == nullptr || pRot == nullptr) continue;

            const float offsetX = pPos->x - groupCenter.x;
            const float offsetZ = pPos->z - groupCenter.z;
            pPos->x = groupCenter.x + offsetX * cosAngle + offsetZ * sinAngle;
            pPos->z = groupCenter.z - offsetX * sinAngle + offsetZ * cosAngle;
            pRot->y += rotationDelta;

            // 回転角度を正規化してから描画側の変換へ反映する。
            RotCorrection(pRot);
            pBall->SetPos(*pPos);
            // 当たり判定側の値を基底クラスの描画用変換へ同期する。
            pBall->SetRot(*pRot);
        }
    }

    // ポリゴンを移動後のグループ中心に合わせる。
    if (m_pDeletePreview != nullptr && !m_pDeletePreview->IsDead())
    {
        m_pDeletePreview->SetPos(m_PlacementPos);
    }

    return true;
}

//==================================================================================
// 今の配置中のモードを調べる
//==================================================================================
CProp::PLACE_MODE CProp::GetPlaceMode(void) const
{
    // 立っているフラグからモードを決める
    if (m_bDebugItem) return PLACE_ITEM;
    if (m_bDebugEnemy) return PLACE_ENEMY;
    if (m_bDebugSelect) return PLACE_SELECT;
    if (m_bDebugDelete) return PLACE_DELETE;
    return PLACE_NORMAL;
}

//==================================================================================
// 削除・選択で使う範囲ポリゴンを最初の大きさで作る
//==================================================================================
bool CProp::CreateAreaPreview(D3DXCOLOR col)
{
    // 範囲は地面の高さに置き、回転はしない
    m_PlacementPos.y = 0.0f;
    m_PlacementRot = NULL_D3DXVECTOR3;

    // 前の範囲が残っていたら消してから、最初の大きさで作る
    ReleaseDeletePreview();
    m_fAreaHalfSize = AREA_HALF_SIZE;
    m_pDeletePreview = CObject3D_Hit::Create(
        m_PlacementPos,
        NULL_D3DXVECTOR3,
        D3DXVECTOR3(m_fAreaHalfSize * 2.0f, 0.0f, m_fAreaHalfSize * 2.0f),
        nullptr);

    // 作れなかったら失敗
    if (m_pDeletePreview == nullptr) return false;

    // モードに合わせた色で半透明に表示する
    m_pDeletePreview->SetColor(col);
    return true;
}

//==================================================================================
// 今のモードを片付けて、指定のモードへ移る (配置を続けられなければfalse)
//==================================================================================
bool CProp::ChangePlaceMode(PLACE_MODE next, CPlayer* pPlayer)
{
    const PLACE_MODE current = GetPlaceMode();		// 今のモード

    // 花弁のバウンドの強さを設定中だったら、やめる
    m_bPetalSetting = false;

    //--- 今のモードを片付ける ---//
    switch (current)
    {
    case PLACE_ITEM:
        // アイテムのプレビューを消す
        m_bDebugItem = false;
        ReleasePlacementPreview();
        break;

    case PLACE_ENEMY:
        // 鳥のプレビューと警告範囲を消し、設定中だったらやめる
        m_bDebugEnemy = false;
        m_bEnemySetting = false;
        ReleasePlacementPreview();
        ReleaseDeletePreview();
        break;

    case PLACE_SELECT:
        // 選択を解除し、半透明にしたモデルと範囲ポリゴンを元に戻す
        m_bDebugSelect = false;
        m_bGroupSelectionActive = false;
        m_vSelectedCube.clear();
        m_vSelectedBall.clear();
        RestoreDeleteHighlights();
        ReleaseDeletePreview();

        // 選択範囲を上げていても、次のモードは地面の高さから始める
        m_PlacementPos.y = 0.0f;
        break;

    case PLACE_DELETE:
        // 半透明にしたモデルと範囲ポリゴンを元に戻す
        m_bDebugDelete = false;
        ReleaseDeletePreview();
        RestoreDeleteHighlights();

        // 削除範囲を上げていても、次のモードは地面の高さから始める
        m_PlacementPos.y = 0.0f;
        break;

    default:
        // モデルのプレビューを消す
        ReleasePlacementPreview();
        break;
    }

    //--- 次のモードに入る ---//
    bool bEnter = false;		// 次のモードに入れたか

    switch (next)
    {
    case PLACE_ITEM:
        // アイテムマネージャーがある場面だけ、アイテムのプレビューを作る
        if (GetItemManager() != nullptr && CreateItemPreview())
        {
            m_bDebugItem = true;
            bEnter = true;
        }
        break;

    case PLACE_ENEMY:
        // 敵マネージャーがある場面だけ、鳥のプレビューを作る (位置決めから始める)
        m_bEnemySetting = false;
        if (CreateEnemyPreview())
        {
            m_bDebugEnemy = true;
            bEnter = true;
        }
        else
        {
            // 途中まで作ったプレビューがあれば消す
            ReleasePlacementPreview();
            ReleaseDeletePreview();
        }
        break;

    case PLACE_SELECT:
        // 水色の範囲を作り、選択を空から始める
        if (CreateAreaPreview(D3DXCOLOR(0.0f, 0.8f, 1.0f, 0.35f)))
        {
            m_bDebugSelect = true;
            m_bGroupSelectionActive = false;
            m_vSelectedCube.clear();
            m_vSelectedBall.clear();
            bEnter = true;
        }
        break;

    case PLACE_DELETE:
        // 赤い範囲を作る
        if (CreateAreaPreview(D3DXCOLOR(1.0f, 0.0f, 0.0f, 0.35f)))
        {
            m_bDebugDelete = true;
            bEnter = true;
        }
        break;

    default:
        break;
    }

    // 配置モードへ戻るとき、またはほかのモードに入れなかったときは、モデル配置のプレビューを作る
    if (bEnter == false)
    {
        // プレビューも作れなければ、配置を安全に終える
        if (!CreatePlacementPreview())
        {
            m_bDebugPlacement = false;
            CManager::GetManager()->GetCamera()->SwitchControl(false);
            pPlayer->SwitchControl(true);
            return false;
        }
    }

    return true;
}

//==================================================================================
// デバッグ配置プレビューと操作を更新する
//==================================================================================
bool CProp::DebugPlacement(CPlayer* pPlayer)
{
#ifdef _DEBUG
    // デバッグ表示を取得
    CDebugProc* pDebug = CManager::GetManager()->GetDebugProc();

    // Playerが存在しない場合は、配置モードの更新を行わない。
    if (pPlayer == nullptr) return false;

    // キーボード入力を取得する
    CInputKeyboard* pKey = CManager::GetManager()->GetInputKeyboard();

    // キーボード入力を取得できない場合は、このフレームの処理を中断する。
    if (pKey == nullptr) return false;

    // 予測線はいったん隠し、花弁を置いている間だけ下で出し直す
    HidePetalLine();

    // 範囲の箱もいったん隠し、削除・複数選択で範囲を動かしている間だけ出し直す
    HideDeleteBox();

    // F2を押したときだけ、配置モードの開始と終了を切り替える。
    if (pKey->GetTrigger(DIK_F2))
    {
        // 配置開始時は登録モデルの有無を確認し、プレビューをプレイヤー位置に置く。
        if (!m_bDebugPlacement)
        {
            // 登録モデルがなければ、配置モードを開始できない。
            if (m_vModelInfo.empty()) return false;

            // プレイヤーの横の位置から始め、高さは地面(0.0)から始める
            m_PlacementPos = pPlayer->GetPos();
            m_PlacementPos.y = 0.0f;
            m_PlacementRot = NULL_D3DXVECTOR3;

            // 初回だけプレビュー用モデルを作成する。
            if (m_pPlacementPreview == nullptr)
            {
                m_pPlacementPreview = CObjectX::Create(
                    m_PlacementPos,
                    m_PlacementRot,
                    m_vModelInfo[m_nPlacementModelIndex].path.c_str());

                // モデル生成に失敗した場合は配置を開始しない。
                if (m_pPlacementPreview == nullptr) return false;
            }

            // 半透明プレビューを表示してプレイヤー操作を止める
            m_pPlacementPreview->SetAlpha(0.45f);
            m_pPlacementPreview->SetPos(m_PlacementPos);
            m_pPlacementPreview->SetRot(m_PlacementRot);
            m_bDebugPlacement = true;
            CManager::GetManager()->GetCamera()->SwitchControl(true);
            pPlayer->SwitchControl(false);
        }
        // 配置終了時はプレビューを隠し、プレイヤー操作を戻す。
        else
        {
            m_bDebugPlacement = false;
            m_bDebugDelete = false;
            m_bDebugSelect = false;
            m_bDebugItem = false;
            m_bDebugEnemy = false;
            m_bEnemySetting = false;
            m_bPetalSetting = false;
            m_bGroupSelectionActive = false;
            m_vSelectedCube.clear();
            m_vSelectedBall.clear();
            RestoreDeleteHighlights();
            ReleaseDeletePreview();

            // プレビューを破棄してプレイヤー操作を戻す。
            ReleasePlacementPreview();
            CManager::GetManager()->GetCamera()->SwitchControl(false);
            pPlayer->SwitchControl(true);
        }
    }

    // 配置モード外では、配置用のキー入力を処理しない。
    if (!m_bDebugPlacement) return false;

    //--- 1/2/3/4/5/Backspaceで、今いるモードから直接ほかのモードへ移る ---//
    // 今いるモードのキーをもう一度押したときは、配置モードへ戻る
    // (ただし4は、敵配置中に押すと動き方の切り替えになる)
    const PLACE_MODE currentMode = GetPlaceMode();		// 今のモード
    PLACE_MODE nextMode = currentMode;					// 移り先のモード

    // 3でアイテム配置へ (アイテム配置中なら配置へ戻る)
    if (pKey->GetTrigger(DIK_3))
    {
        nextMode = (currentMode == PLACE_ITEM) ? PLACE_NORMAL : PLACE_ITEM;
    }
    // 4で敵配置へ (敵配置中の4は、UpdateEnemyModeで動き方の切り替えに使う)
    else if (currentMode != PLACE_ENEMY && pKey->GetTrigger(DIK_4))
    {
        nextMode = PLACE_ENEMY;
    }
    // Backspaceで削除へ (削除中なら配置へ戻る)
    else if (pKey->GetTrigger(DIK_BACK))
    {
        nextMode = (currentMode == PLACE_DELETE) ? PLACE_NORMAL : PLACE_DELETE;
    }
    // 5で複数選択へ (複数選択中なら配置へ戻る)
    else if (pKey->GetTrigger(DIK_5))
    {
        // グループ変形中は、選んだモデルを残したまま複数選択へ戻るだけにする
        if (currentMode == PLACE_SELECT && m_bGroupSelectionActive)
        {
            m_bGroupSelectionActive = false;

            // 範囲ポリゴンを複数選択の水色に戻す
            if (m_pDeletePreview != nullptr && !m_pDeletePreview->IsDead())
            {
                m_pDeletePreview->SetColor(D3DXCOLOR(0.0f, 0.8f, 1.0f, 0.35f));
            }
        }
        else
        {
            nextMode = (currentMode == PLACE_SELECT) ? PLACE_NORMAL : PLACE_SELECT;
        }
    }
    // 配置以外のモード中に1/2を押したら、配置へ戻る (モデルの切り替えは配置に戻ってから)
    else if (currentMode != PLACE_NORMAL && (pKey->GetTrigger(DIK_1) || pKey->GetTrigger(DIK_2)))
    {
        nextMode = PLACE_NORMAL;
    }

    // モードが変わるなら、今のモードを片付けて移る
    if (nextMode != currentMode)
    {
        // 移れなかったら配置を終える。移れたら、同じキーで別の操作をしないようこのフレームは終わる
        return ChangePlaceMode(nextMode, pPlayer);
    }

    // どのモードでも使える、モードを移るキーを表示する
    pDebug->PrintDebug("[モード] 1/2 配置 / 3 アイテム配置 / 4 敵配置 / 5 複数選択 / Backspace 削除 (今のモードのキーで配置へ戻る)\n");

    // 敵配置モード中は、敵の配置だけ行う
    if (m_bDebugEnemy) return UpdateEnemyMode(pKey);

    // アイテム配置モード中は、アイテムの配置だけ行う
    if (m_bDebugItem) return UpdateItemMode(pKey);

    // Key 6 starts group transformation after at least one model was selected.
    if (m_bDebugSelect && !m_bGroupSelectionActive && pKey->GetTrigger(DIK_6))
    {
        // 選択済みモデルが1つ以上ある場合に変形モードへ切り替える。
        if (!m_vSelectedCube.empty() || !m_vSelectedBall.empty())
        {
            m_bGroupSelectionActive = true;
        }
    }

    // Update the active selection or transform mode before placement controls.
    if (m_bDebugSelect) return UpdateSelectMode(pKey);
    // Update deletion overlap and remove all models under the red polygon.
    if (m_bDebugDelete) return UpdateDeleteMode(pPlayer, pKey);
    // 削除範囲と重なったモデルを確認して削除する。
    // 1で前のモデル、2で次のモデルを選択する。
    // 花弁のバウンドの強さを設定中は、そちらだけ更新する
    if (m_bPetalSetting)
    {
        UpdatePetalSetting(pKey, pPlayer);
        return true;
    }

    // Display the active mode while the regular placement controls are in use.
    pDebug->PrintDebug("[設置] 配置モード：1/2モデル選択、R/F Y軸回転、T/G X軸回転、Y/H Z軸回転\n");
    const bool previousModel = pKey->GetTrigger(DIK_1);
    const bool nextModel = pKey->GetTrigger(DIK_2);

    // 選択キーが押され、複数モデルが登録されている場合にプレビューを差し替える。
    if ((previousModel || nextModel) && m_vModelInfo.size() > 1)
    {
        // 登録モデル数を使って選択番号を循環させる
        const int modelCount = static_cast<int>(m_vModelInfo.size());

        // 1は前、2は次のモデルになるよう選択番号を更新する
        m_nPlacementModelIndex = (m_nPlacementModelIndex + (previousModel ? modelCount - 1 : 1)) % modelCount;

        // 古いプレビューを削除待ちにし、選択中モデルのプレビューを生成する。
        ReleasePlacementPreview();

        m_pPlacementPreview = CObjectX::Create(
            m_PlacementPos,
            m_PlacementRot,
            m_vModelInfo[m_nPlacementModelIndex].path.c_str());

        // プレビュー生成に失敗した場合はモードを終了してプレイヤー操作を戻す。
        if (m_pPlacementPreview == nullptr)
        {
            m_bDebugPlacement = false;
            pPlayer->SwitchControl(true);
            return false;
        }

        // 新しいプレビューを半透明で表示する
        m_pPlacementPreview->SetAlpha(0.45f);
    }

    // WASD/Space/Ctrlで配置位置を動かす
    MovePlacementPos(pKey);

    // R/F でY軸、T/G でX軸、Y/H でZ軸を回す (上の段のキーでプラス、下の段のキーでマイナス)。
    // Shiftを押していないときは押している間だけ連続で回し、Shift中は押した方向の次の45度位置へスナップさせる。
    const bool snapRotation = (pKey->GetPress(DIK_LSHIFT) || pKey->GetPress(DIK_RSHIFT));

    // 3軸それぞれを回転させる
    RotatePlacementAxis(pKey, snapRotation, m_PlacementRot.y, DIK_R, DIK_F);
    RotatePlacementAxis(pKey, snapRotation, m_PlacementRot.x, DIK_T, DIK_G);
    RotatePlacementAxis(pKey, snapRotation, m_PlacementRot.z, DIK_Y, DIK_H);

    // 計算した位置と角度をプレビューへ反映する。
    // Keep every preview rotation component in the project-standard angle range.
    RotCorrection(&m_PlacementRot);

    m_pPlacementPreview->SetPos(m_PlacementPos);
    m_pPlacementPreview->SetRot(m_PlacementRot);

    // Enterを押したとき、選択中モデルを対応するProp vectorへ登録する。
    // Enterで現在のモデル番号を渡し、定義済みの型・パス・サイズで生成する。
    // (花弁は、置く前にバウンドの強さの設定へ移る)
    const bool bPetal = (m_vModelInfo[m_nPlacementModelIndex].type == PROP_MODEL_INFO::MODEL_PETAL);	// 選んでいるのが花弁か
    if (pKey->GetTrigger(DIK_RETURN))
    {
        // 花弁なら、位置と向きを決めてバウンドの強さの設定へ移る
        if (bPetal)
        {
            m_bPetalSetting = true;
            m_nPetalSettingCursor = PETAL_SETTING_POWER;
        }
        // 花弁以外は、そのまま置く
        else
        {
            CreateModelByIndex(m_nPlacementModelIndex, m_PlacementPos, m_PlacementRot);
        }
    }
    pDebug->PrintDebug("[プレビュー] POS X:%.1f Y:%.1f Z:%.1f  ROT X:%.3f Y:%.3f Z:%.3f\n",
        m_PlacementPos.x, m_PlacementPos.y, m_PlacementPos.z, m_PlacementRot.x, m_PlacementRot.y, m_PlacementRot.z);

    // 花弁を選んでいるときは、Enterで強さの設定へ移ることと、今の強さを出す
    if (bPetal)
    {
        pDebug->PrintDebug("[花弁] バウンドの強さ:%.1f  アイテムの間隔:%.1f (Enter でパラメータ設定へ)\n", m_fPetalPower, m_fPetalItemInterval);

        // 今の位置・向き・強さで予測線を出す
        UpdatePetalLine(pPlayer);
    }

    return true;
#else
    (void)pPlayer;
    return false;
#endif
}
