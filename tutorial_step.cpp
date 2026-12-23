//==================================================================================
//
// チュートリアルのステップ進行 [tutorial_step.cpp]
// Author : Nagate
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "tutorial_step.h"
#include "manager.h"
#include "renderer.h"
#include "camera.h"
#include "input.h"
#include "sound.h"
#include "player.h"
#include "petal.h"
#include "item.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define EXPLAIN_FRAME		(90)		// 説明だけを見せる時間 (フレーム)
#define CLEAR_FRAME			(60)		// クリアの表示を出しておく時間 (フレーム)
#define SPAWN_DISTANCE		(400.0f)	// プレイヤーの前のどれだけ先に花を出すか
#define ITEM_CIRCLE_CENTER	D3DXVECTOR3(0.0f, 30.0f, 0.0f)	// アイテムを円形に並べる中心 (Yはアイテムの高さ)
#define ITEM_CIRCLE_RADIUS	(400.0f)	// アイテムを並べる円の半径
#define ITEM_CIRCLE_NUM		(8)			// 円に並べるアイテムの数
#define PETAL_MODEL_FILE	"data\\MODEL\\Bound_flower.x"	// 練習用の花のモデル
#define PETAL_FLAT_SIZE		D3DXVECTOR2(80.0f, 60.0f)		// 練習用の花の足場の大きさ (配置ファイルと同じ)
#define PETAL_SLOPE			D3DXVECTOR2(60.0f, 40.0f)		// 練習用の花の斜面の大きさ (配置ファイルと同じ)

#define FONT_TITLE_HEIGHT	(56)		// 見出しの文字の高さ
#define FONT_TEXT_HEIGHT	(32)		// 説明の文字の高さ
#define TEXT_TOP			(90)		// 見出しを出す上の位置
#define SHADOW_OFFSET		(3)			// 文字の影をずらす量

#define COLOR_TITLE			D3DXCOLOR(1.0f, 0.95f, 0.4f, 1.0f)	// 見出しの色
#define COLOR_CLEAR			D3DXCOLOR(0.4f, 1.0f, 0.5f, 1.0f)	// クリアの文字の色
#define COLOR_SHADOW		D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.7f)	// 文字の影の色

//**********************************************************************************
// 静的メンバ変数
//**********************************************************************************
// ステップの一覧 (順番の入れ替え・追加はここだけ直せばよい)
// 操作の説明は、1行目にキー、2行目にパッドを書く
const CTutorialStep::STEP_INFO CTutorialStep::m_aStep[] =
{
	{ "転がってみよう",		"キー： W で前に転がる / A・D で向きを変える\nパッド： RT で前に転がる / 左スティックで向きを変える",	COND_MOVE,		1500.0f },
	{ "ブレーキ",			"キー： SPACE を押し続けるとブレーキ\nパッド： LT か A を押し続けるとブレーキ",	COND_BRAKE,		60.0f },
	{ "ドリフト",			"キー： W + A・D + SPACE でドリフト、離すと加速！\nパッド： RT + 左スティック + LT か A でドリフト、離すと加速！",	COND_DRIFT,		1.0f },
	{ "花で跳ねよう",		"前に出てきた花に乗ってみよう",					COND_BOUNCE,	1.0f },
	{ "アイテムを取ろう",	"円形に並んだアイテムを全部取ろう",				COND_ITEM,		(float)ITEM_CIRCLE_NUM },
};

// ステップの数
const int CTutorialStep::m_nNumStep = sizeof(CTutorialStep::m_aStep) / sizeof(CTutorialStep::m_aStep[0]);

//==================================================================================
// コンストラクタ
//==================================================================================
CTutorialStep::CTutorialStep() :CObject(PRIORITY_UI)
{
	m_pFontTitle = nullptr;
	m_pFontText = nullptr;
	m_nStep = 0;
	m_phase = PHASE_EXPLAIN;
	m_nCounter = 0;
	m_fMoveDist = 0.0f;
	m_nBrakeFrame = 0;
	m_posOld = NULL_D3DXVECTOR3;
	m_nStartCount = 0;
}

//==================================================================================
// デストラクタ
//==================================================================================
CTutorialStep::~CTutorialStep()
{

}

//==================================================================================
// 生成
//==================================================================================
CTutorialStep* CTutorialStep::Create(void)
{
	CTutorialStep* pStep = new CTutorialStep;

	// 初期化に失敗したら、自分で終了して使わない
	if (FAILED(pStep->Init()))
	{
		pStep->Uninit();
		return nullptr;
	}

	return pStep;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CTutorialStep::Init(void)
{
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	// 見出し用・説明用のフォントを生成
	D3DXCreateFont(pDevice, FONT_TITLE_HEIGHT, 0, FW_BOLD, 1, FALSE, SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "", &m_pFontTitle);
	D3DXCreateFont(pDevice, FONT_TEXT_HEIGHT, 0, FW_NORMAL, 1, FALSE, SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "", &m_pFontText);

	// フォントが作れなければ文字を出せないので失敗にする
	if (m_pFontTitle == nullptr || m_pFontText == nullptr)
	{
		return E_FAIL;
	}

	// 最初のステップから始める
	m_nStep = 0;
	StartStep();

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CTutorialStep::Uninit(void)
{
	// 見出し用のフォントを生成していれば破棄する
	if (m_pFontTitle != nullptr)
	{
		m_pFontTitle->Release();
		m_pFontTitle = nullptr;
	}

	// 説明用のフォントを生成していれば破棄する
	if (m_pFontText != nullptr)
	{
		m_pFontText->Release();
		m_pFontText = nullptr;
	}

	// オブジェクトを破棄
	CObject::Release();
}

//==================================================================================
// 更新
//==================================================================================
void CTutorialStep::Update(void)
{
	CManager* pManager = CManager::GetManager();
	CPlayer* pPlayer = pManager->GetScene()->GetPlayer();

	// プレイヤーがいなければ進められない
	if (pPlayer == nullptr)
	{
		return;
	}

	m_nCounter++;

	switch (m_phase)
	{
	case PHASE_EXPLAIN:
		// 説明を見せ終わったら練習を始める
		if (m_nCounter >= EXPLAIN_FRAME)
		{
			StartPlay(pPlayer);
		}
		break;

	case PHASE_PLAY:
	{
		const D3DXVECTOR3 pos = pPlayer->GetPos();		// 今のプレイヤーの位置

		// 配置モード・カメラ操作モード中はキーを別の操作に使うので、練習の数には入れない
		if (pPlayer->IsControl() == true)
		{
			// 前のフレームから横方向に動いた距離を足す
			const float fDiffX = pos.x - m_posOld.x;
			const float fDiffZ = pos.z - m_posOld.z;
			m_fMoveDist += sqrtf(fDiffX * fDiffX + fDiffZ * fDiffZ);

			CInputKeyboard* pKey = pManager->GetInputKeyboard();
			CInputJoypad* pPad = pManager->GetInputJoypad();

			// ブレーキのボタン(SPACE / パッドのLT・A)を押しているか
			const bool bBrake = (pKey != nullptr && pKey->GetPress(DIK_SPACE)) ||
				(pPad != nullptr && (pPad->GetPressLT() || pPad->GetPress(JOYKEY_A)));

			// ドリフトせずにブレーキを押していればブレーキ中として数える
			if (bBrake == true && pPlayer->IsDrift() == false)
			{
				m_nBrakeFrame++;
			}
		}

		m_posOld = pos;

		// 条件を満たしたらクリアにする
		if (GetProgress(pPlayer) >= 1.0f)
		{
			m_phase = PHASE_CLEAR;
			m_nCounter = 0;

			// サウンドがあれば、クリアの音を鳴らす
			CSound* pSound = pManager->GetSound();
			if (pSound != nullptr)
			{
				pSound->Play(CSound::LABEL_SE_DECISION);
			}
		}
		break;
	}

	case PHASE_CLEAR:
		// クリアの表示を出し終わったら次のステップへ
		if (m_nCounter >= CLEAR_FRAME)
		{
			m_nStep++;

			// 全部のステップが終わったら終了の表示にする
			if (m_nStep >= m_nNumStep)
			{
				m_phase = PHASE_FINISH;
				m_nCounter = 0;
			}
			else
			{
				StartStep();
			}
		}
		break;

	default:
		break;
	}
}

//==================================================================================
// 描画
//==================================================================================
void CTutorialStep::Draw(void)
{
	char aStr[256];		// 表示する文字列

	RECT rectTitle = { 0, TEXT_TOP, SCREEN_WIDTH, TEXT_TOP + FONT_TITLE_HEIGHT + 10 };
	RECT rectText = { 0, rectTitle.bottom, SCREEN_WIDTH, rectTitle.bottom + FONT_TEXT_HEIGHT + 10 };
	RECT rectSub = { 0, rectText.bottom, SCREEN_WIDTH, rectText.bottom + FONT_TEXT_HEIGHT + 10 };
	RECT rectSkip = { 0, SCREEN_HEIGHT - FONT_TEXT_HEIGHT - 20, SCREEN_WIDTH - 20, SCREEN_HEIGHT };

	// 全部終わったら、終了の表示だけ出す
	if (m_phase == PHASE_FINISH)
	{
		// 終了の見出しと、ゲームへ進む案内を描く
		DrawString("チュートリアル クリア！", m_pFontTitle, rectTitle, COLOR_CLEAR);
		DrawString("Enter / パッドの START でゲームへ", m_pFontText, rectText, WHITE);
		return;
	}

	const STEP_INFO& info = m_aStep[m_nStep];		// 今のステップの情報

	// 説明が2行 (キーとパッド) なら、説明の範囲を広げて進み具合を1行下げる
	if (strchr(info.pText, '\n') != nullptr)
	{
		rectText.bottom += FONT_TEXT_HEIGHT;
		OffsetRect(&rectSub, 0, FONT_TEXT_HEIGHT);
	}

	// 見出し (クリア中は OK! を付ける)
	if (m_phase == PHASE_CLEAR)
	{
		sprintf_s(aStr, "STEP %d/%d  %s  OK!", m_nStep + 1, m_nNumStep, info.pTitle);

		// クリアの色で見出しを描く
		DrawString(aStr, m_pFontTitle, rectTitle, COLOR_CLEAR);
	}
	else
	{
		sprintf_s(aStr, "STEP %d/%d  %s", m_nStep + 1, m_nNumStep, info.pTitle);

		// 見出しの色で見出しを描く
		DrawString(aStr, m_pFontTitle, rectTitle, COLOR_TITLE);
	}

	// 操作の説明を描く
	DrawString(info.pText, m_pFontText, rectText, WHITE);

	// 練習中なら、どれだけ進んだかを出す
	if (m_phase == PHASE_PLAY)
	{
		CPlayer* pPlayer = CManager::GetManager()->GetScene()->GetPlayer();

		// プレイヤーがいれば進み具合を描く
		if (pPlayer != nullptr)
		{
			sprintf_s(aStr, "%d%%", (int)(GetProgress(pPlayer) * 100.0f));
			DrawString(aStr, m_pFontText, rectSub, WHITE);
		}
	}

	// スキップの案内を右下に描く
	if (m_pFontText != nullptr)
	{
		m_pFontText->DrawText(NULL, "Enter / パッドの START でスキップ", -1, &rectSkip, DT_RIGHT | DT_VCENTER, D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.6f));
	}
}

//==================================================================================
// 今のステップを始める
//==================================================================================
void CTutorialStep::StartStep(void)
{
	// 説明の段階から始める
	m_phase = PHASE_EXPLAIN;
	m_nCounter = 0;
}

//==================================================================================
// 練習を始める
//==================================================================================
void CTutorialStep::StartPlay(CPlayer* pPlayer)
{
	const STEP_INFO& info = m_aStep[m_nStep];		// 今のステップの情報

	m_phase = PHASE_PLAY;
	m_nCounter = 0;

	// 数えるものをリセット
	m_fMoveDist = 0.0f;
	m_nBrakeFrame = 0;
	m_posOld = pPlayer->GetPos();
	m_nStartCount = 0;

	switch (info.condition)
	{
	case COND_DRIFT:
		// 今までのドリフト加速の回数を覚えておく
		m_nStartCount = pPlayer->GetDriftBoostCount();
		break;

	case COND_BOUNCE:
	{
		// 今までに跳ねた回数を覚えておく
		m_nStartCount = pPlayer->GetBounceCount();

		// プレイヤーの前の地面に、乗ると跳ねる花を出す
		D3DXVECTOR3 pos = GetFrontPos(pPlayer, SPAWN_DISTANCE);
		pos.y = 0.0f;
		CPetal::Create(pos, NULL_D3DXVECTOR3, PETAL_FLAT_SIZE, PETAL_SLOPE, PETAL_MODEL_FILE, true);
		break;
	}

	case COND_ITEM:
	{
		// 今までに取ったアイテムの数を覚えておく
		m_nStartCount = pPlayer->GetItemCount();

		// 原点を中心に、アイテムを等間隔で円形に並べる
		for (int nCnt = 0; nCnt < ITEM_CIRCLE_NUM; nCnt++)
		{
			// 円の上の位置を求める
			const float fAngle = DOUBLE_PI * (float)nCnt / (float)ITEM_CIRCLE_NUM;
			D3DXVECTOR3 pos = ITEM_CIRCLE_CENTER;
			pos.x += sinf(fAngle) * ITEM_CIRCLE_RADIUS;
			pos.z += cosf(fAngle) * ITEM_CIRCLE_RADIUS;

			// アイテムを生成
			CItem::Create(pos, NULL_D3DXVECTOR3, ITEM_MODEL_FILE);
		}
		break;
	}

	default:
		break;
	}
}

//==================================================================================
// 今のステップの進み具合 (0.0～1.0)
//==================================================================================
float CTutorialStep::GetProgress(CPlayer* pPlayer)
{
	const STEP_INFO& info = m_aStep[m_nStep];		// 今のステップの情報
	float fNow = 0.0f;								// 今の値

	// 条件の種類ごとに今の値を求める
	switch (info.condition)
	{
	case COND_MOVE:		fNow = m_fMoveDist;												break;
	case COND_BRAKE:	fNow = (float)m_nBrakeFrame;									break;
	case COND_DRIFT:	fNow = (float)(pPlayer->GetDriftBoostCount() - m_nStartCount);	break;
	case COND_BOUNCE:	fNow = (float)(pPlayer->GetBounceCount() - m_nStartCount);		break;
	case COND_ITEM:		fNow = (float)(pPlayer->GetItemCount() - m_nStartCount);		break;
	default:																			break;
	}

	// 目標の値が0以下なら、すぐクリアにする
	if (info.fValue <= 0.0f)
	{
		return 1.0f;
	}

	float fRate = fNow / info.fValue;

	// 1.0を超えないようにする
	if (fRate > 1.0f)
	{
		fRate = 1.0f;
	}

	return fRate;
}

//==================================================================================
// プレイヤーの前の位置 (カメラの見ている方向へ指定の距離だけ進めた位置)
//==================================================================================
D3DXVECTOR3 CTutorialStep::GetFrontPos(CPlayer* pPlayer, float fDistance)
{
	const D3DXVECTOR3 pos = pPlayer->GetPos();		// プレイヤーの位置
	CCamera* pCamera = CManager::GetManager()->GetCamera();

	// カメラが無ければ、そのままプレイヤーの位置にする
	if (pCamera == nullptr)
	{
		return pos;
	}

	// 視点から注視点への横方向の向きを求める (画面の奥 = プレイヤーから見た前)
	D3DXVECTOR3 dir = pCamera->GetPosR() - pCamera->GetPosV();
	dir.y = 0.0f;

	// 真上から見ていて向きが取れなければ、そのままプレイヤーの位置にする
	if (D3DXVec3LengthSq(&dir) < 0.0001f)
	{
		return pos;
	}

	// 長さ1にして、指定の距離だけ前へ進める
	D3DXVec3Normalize(&dir, &dir);
	return pos + dir * fDistance;
}

//==================================================================================
// 影付きで文字を描く (真ん中揃え)
//==================================================================================
void CTutorialStep::DrawString(const char* pText, LPD3DXFONT pFont, RECT rect, D3DXCOLOR col)
{
	// フォントが無ければ描けない
	if (pFont == nullptr)
	{
		return;
	}

	RECT rectShadow = rect;		// 影を描く範囲

	// 少しずらした位置に影を描く
	OffsetRect(&rectShadow, SHADOW_OFFSET, SHADOW_OFFSET);
	pFont->DrawText(NULL, pText, -1, &rectShadow, DT_CENTER | DT_VCENTER, COLOR_SHADOW);

	// 本体の文字を描く
	pFont->DrawText(NULL, pText, -1, &rect, DT_CENTER | DT_VCENTER, col);
}
