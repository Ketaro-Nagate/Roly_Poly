//==================================================================================
//
//  花弁オブジェクト [petal.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "main.h"
#include "petal.h"
#include "manager.h"
#include "scene.h"
#include "player.h"
#include "input.h"
#include "billboard.h"
#include "texture.h"

//**********************************************************************************
//	マクロ定義
//**********************************************************************************
#define PETAL_BOUNCE_POWER	(80.0f)		// バウンドしたときの上向きの移動量
#define PETAL_CLIMB_MARGIN	(20.0f)		// 足場の端より少し下にいても斜面へ乗れる高さ
#define PETAL_SNAP_DOWN		(20.0f)		// 乗ったまま下り坂を進むとき、足場に吸い付く高さ

#define PROMPT_TEXTURE		"data\\TEXTURE\\push_enter.png"	// バウンドできることを知らせる画像
#define PROMPT_SIZE			(100.0f)	// 出きったときの表示の大きさ (幅・高さ)
#define PROMPT_RISE			(50.0f)		// 花の中心から、表示の下の端が上がる高さ
#define PROMPT_APPEAR_FRAME	(18)		// 出てくるまでの時間 (フレーム)
#define PROMPT_HIDE_FRAME	(10)		// しまうまでの時間 (フレーム)
#define PROMPT_OVERSHOOT	(1.70158f)	// 出てきたときに少し大きくなりすぎてから戻る強さ (0で戻りなし)

//==================================================================================
// コンストラクタ
//==================================================================================
CPetal::CPetal()
{
	m_flatSize = D3DXVECTOR2(0.0f, 0.0f);
	m_fSlopeWidth = 0.0f;
	m_fSlopeHeight = 0.0f;
	m_bRide = false;
	m_bAuto = false;
	m_pPrompt = nullptr;
	m_fPromptRate = 0.0f;
}

//==================================================================================
// デストラクタ
//==================================================================================
CPetal::~CPetal()
{
}

//==================================================================================
// 生成
//==================================================================================
CPetal* CPetal::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName, bool bAuto)
{
	// インスタンス生成
	CPetal* pPetal = new CPetal;

	// 初期化
	pPetal->Init(pos, rot, flatSize, slope, pFileName, bAuto);

	// ポインタをかえす
	return pPetal;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CPetal::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName, bool bAuto)
{
	// 形の保存 (マイナスが入っても形が壊れないよう正の値にする)
	m_flatSize = D3DXVECTOR2(fabsf(flatSize.x), fabsf(flatSize.y));
	m_fSlopeWidth = fabsf(slope.x);
	m_fSlopeHeight = slope.y;
	m_bAuto = bAuto;
	m_bRide = false;

	// 箱オブジェクトとして初期化する (サイズは斜面まで含めた足場全体)
	D3DXVECTOR2 footSize = m_flatSize + D3DXVECTOR2(m_fSlopeWidth, m_fSlopeWidth);	// 足場全体の半幅・半奥行き
	CCubeObject::Init(pos, rot, footSize, pFileName);

	// 花弁はプレイヤーが乗るものなので、カメラとの間にあっても半透明にしない
	SetOcclusion(false);

	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CPetal::Uninit(void)
{
	// 表示は花弁の位置に合わせて動かしているので、花弁と一緒に破棄する
	ReleasePrompt();

	CCubeObject::Uninit();
}

//==================================================================================
// 更新処理
//==================================================================================
void CPetal::Update(void)
{
	// プレイヤーとキーボードを取得
	CManager* pManager = CManager::GetManager();
	CScene* pScene = pManager->GetScene();
	CPlayer* pPlayer = pScene->GetPlayer();
	CInputKeyboard* pKey = pManager->GetInputKeyboard();

	// プレイヤーがいなければ判定しない
	if (pPlayer == nullptr)
	{
		m_bRide = false;

		// 表示をしまう
		UpdatePrompt(false);
		return;
	}

	// 上に乗る当たり判定
	bool bOnFlat = false;		// 真ん中の平らな面に乗っているか
	bool bLand = PetalCollision(pPlayer->GetPPos(), pPlayer->GetPosDest(), pPlayer->GetRadius(), &bOnFlat);

	// SPACEで飛ぶ花弁だけ、バウンドできるところ(真ん中の平らな面)に乗っている間に表示を出す
	UpdatePrompt(m_bAuto == false && bLand && bOnFlat);

	// 乗っていなければ何もしない
	if (bLand == false)
	{
		return;
	}

	// 地面に立っている扱いにする (ドリフトやジャンプ回数のため)
	pPlayer->SetLanding();
	pPlayer->ResetJumpCount();

	bool bLaunch = false;		// このフレームでプレイヤーを飛ばすか

	// 触れたら飛ぶ花弁は、斜面でも平らな面でも乗った瞬間に飛ばす
	if (m_bAuto == true)
	{
		bLaunch = true;
	}
	// SPACEで飛ぶ花弁は、真ん中の平らな面に乗ってSPACEを押した瞬間に飛ばす
	else if (bOnFlat == true && pKey != nullptr && pKey->GetTrigger(DIK_SPACE))
	{
		bLaunch = true;
	}

	// 飛ばすなら、花弁の向いている方向へプレイヤーを飛ばす
	if (bLaunch == true)
	{
		// 花弁の向きから飛ぶ方向を求め、勢いを掛ける
		pPlayer->Bounce(GetLaunchDirection() * PETAL_BOUNCE_POWER);
		m_bRide = false;
	}
}

//==================================================================================
// 飛ぶ方向を求める (モデルの上方向。角度0なら真上)
//==================================================================================
D3DXVECTOR3 CPetal::GetLaunchDirection(void)
{
	const D3DXVECTOR3 rot = *GetRot();		// 花弁の角度
	D3DXMATRIX mtxRot;						// 花弁の回転マトリックス
	D3DXVECTOR3 dir;						// 飛ぶ方向
	const D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);	// 回転させる前の上方向

	// モデルの描画と同じ順番で回転させ、モデルの上方向を求める
	D3DXMatrixRotationYawPitchRoll(&mtxRot, rot.y, rot.x, rot.z);
	D3DXVec3TransformNormal(&dir, &up, &mtxRot);

	// 長さを1にそろえる
	D3DXVec3Normalize(&dir, &dir);
	return dir;
}

//==================================================================================
// 描画処理
//==================================================================================
void CPetal::Draw(void)
{
	CCubeObject::Draw();
}

//==================================================================================
// 指定位置の足場の高さを求める (足場の外ならfalse)
//==================================================================================
bool CPetal::GetSurfaceHeight(float x, float z, float* pHeight, bool* pOnFlat)
{
	const D3DXVECTOR3 pos = *GetPos();		// 花弁の位置
	const float rotY = GetRot()->y;			// 花弁のY回転
	const float cosY = cosf(rotY);			// Y軸回転角のコサイン
	const float sinY = sinf(rotY);			// Y軸回転角のサイン

	// 花弁の回転に合わせてローカル座標へ変換する (箱の当たり判定と同じ向き)
	const float offsetX = x - pos.x;						// 花弁の中心からのX距離
	const float offsetZ = z - pos.z;						// 花弁の中心からのZ距離
	const float localX = offsetX * cosY - offsetZ * sinY;	// 花弁基準のX座標
	const float localZ = offsetX * sinY + offsetZ * cosY;	// 花弁基準のZ座標

	// 平らな面の端から、どれだけ外へ出ているか
	float outX = fabsf(localX) - m_flatSize.x;		// X方向に平らな面からはみ出した長さ
	float outZ = fabsf(localZ) - m_flatSize.y;		// Z方向に平らな面からはみ出した長さ
	if (outX < 0.0f) outX = 0.0f;
	if (outZ < 0.0f) outZ = 0.0f;
	const float out = (outX > outZ) ? outX : outZ;	// 斜面を下った長さ

	// 斜面よりも外なら足場ではない
	if (out > m_fSlopeWidth)
	{
		return false;
	}

	// 斜面の割合 (平らな面0.0 → 斜面の外側の端1.0)
	float rate = 0.0f;

	// 斜面の幅が0のときは割り算しない (垂直な台として扱う)
	if (m_fSlopeWidth > 0.0f)
	{
		rate = out / m_fSlopeWidth;
	}

	// 平らな面は一番高く、斜面は外側ほど低くする ( ／----＼ の形 )
	*pHeight = pos.y + m_fSlopeHeight * (1.0f - rate);
	*pOnFlat = (out <= 0.0f);
	return true;
}

//==================================================================================
// 上に乗る当たり判定
//==================================================================================
bool CPetal::PetalCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRadius, bool* pOnFlat)
{
	float surface = 0.0f;		// 今の位置の足場の高さ
	bool bOnFlat = false;		// 今の位置が平らな面か
	*pOnFlat = false;

	// 足場の外にいるなら乗っていない
	if (GetSurfaceHeight(pos->x, pos->z, &surface, &bOnFlat) == false)
	{
		m_bRide = false;
		return false;
	}

	// 前の位置の足場の高さ (足場の外にいたなら、花弁の一番低いところ)
	float surfaceOld = GetPos()->y;		// 前の位置の足場の高さ
	bool bOldFlat = false;				// 前の位置が平らな面か (使わない)
	GetSurfaceHeight(posold.x, posold.z, &surfaceOld, &bOldFlat);

	const float bottom = pos->y - fRadius;			// プレイヤーの一番下
	const float bottomOld = posold.y - fRadius;		// 前のフレームのプレイヤーの一番下
	bool bLand = false;								// 足場に乗せるか

	// 前は足場より上にいて、今は足場にめり込んでいるなら乗せる (斜面を登るときもここ)
	if (bottom <= surface && bottomOld >= surfaceOld - PETAL_CLIMB_MARGIN)
	{
		bLand = true;
	}
	// 前のフレームも乗っていて、少しだけ浮いたなら吸い付かせる (下り坂で浮かないように)
	else if (m_bRide == true && bottom > surface && bottom <= surface + PETAL_SNAP_DOWN)
	{
		bLand = true;
	}

	// 乗せないなら終わり
	if (bLand == false)
	{
		m_bRide = false;
		return false;
	}

	// 足場の上に立たせる
	pos->y = surface + fRadius;
	m_bRide = true;
	*pOnFlat = bOnFlat;
	return true;
}

//==================================================================================
// バウンドできることを知らせる表示の更新
// 花の中心から、下から上へ伸びながら大きくなって出てくる。しまうときは逆に戻る。
//==================================================================================
void CPetal::UpdatePrompt(bool bShow)
{
	// 出すときは少しずつ出し、しまうときは少しずつしまう
	if (bShow == true)
	{
		m_fPromptRate += 1.0f / (float)PROMPT_APPEAR_FRAME;
	}
	else
	{
		m_fPromptRate -= 1.0f / (float)PROMPT_HIDE_FRAME;
	}

	// 0.0～1.0の間に収める
	if (m_fPromptRate > 1.0f) m_fPromptRate = 1.0f;
	if (m_fPromptRate < 0.0f) m_fPromptRate = 0.0f;

	// しまいきったら表示を消す
	if (m_fPromptRate <= 0.0f)
	{
		ReleasePrompt();
		return;
	}

	// 別の処理で破棄されていたら参照を外す (作り直せるように)
	if (m_pPrompt != nullptr && m_pPrompt->IsDead())
	{
		m_pPrompt = nullptr;
	}

	// 出し始めなら表示を作る
	if (m_pPrompt == nullptr)
	{
		// 画像を読み込み (読み込み済みなら同じ番号が返る)
		CTexture* pTexture = CManager::GetManager()->GetTexture();
		int nTexIdx = pTexture->Register(PROMPT_TEXTURE);	// 画像の番号

		// 大きさ0で花の中心に作る
		m_pPrompt = CBillboard::Create(*GetPos(), 0.0f, 0.0f, nTexIdx);

		// 作れなかったら表示しない
		if (m_pPrompt == nullptr)
		{
			return;
		}

		// 花の中から出てくるように見せるため、Zテストを使って花に隠れるようにする。
		// 黒い枠が透けないよう、加算合成ではなく通常の半透明合成で描く。
		m_pPrompt->SetZTest(true);
		m_pPrompt->SetAlphaTest(true);
		m_pPrompt->SetAddBlend(false);
	}

	// 上への出具合 (はじめ速く、最後はゆっくり止まる)
	const float rate = m_fPromptRate;						// 出具合
	const float inv = 1.0f - rate;							// 残りの割合
	const float riseRate = 1.0f - inv * inv * inv;			// 上がる割合

	// 大きさの割合 (少し大きくなりすぎてから戻り、ぽんっと出てくるように見せる)
	const float back = PROMPT_OVERSHOOT;					// 大きくなりすぎる強さ
	const float scaleRate = 1.0f + (back + 1.0f) * (rate - 1.0f) * (rate - 1.0f) * (rate - 1.0f) + back * (rate - 1.0f) * (rate - 1.0f);	// 大きさの割合

	// 表示の下の端を、花の平らな面の中心から上へ上げていく
	D3DXVECTOR3 pos = *GetPos();							// 表示の位置 (下の端の中心)
	pos.y += m_fSlopeHeight + PROMPT_RISE * riseRate;

	// 位置・大きさ・透明度を反映する
	m_pPrompt->SetPosition(pos);
	m_pPrompt->SetSize(PROMPT_SIZE * scaleRate, PROMPT_SIZE * scaleRate);
	m_pPrompt->SetColor(D3DXCOLOR(1.0f, 1.0f, 1.0f, rate));
}

//==================================================================================
// バウンドできることを知らせる表示の破棄
//==================================================================================
void CPetal::ReleasePrompt(void)
{
	// 表示がなければ何もしない
	if (m_pPrompt == nullptr)
	{
		return;
	}

	// まだ破棄されていなければ破棄する (破棄済みなら参照を外すだけ)
	if (m_pPrompt->IsDead() == false)
	{
		m_pPrompt->Uninit();
	}

	m_pPrompt = nullptr;
}
