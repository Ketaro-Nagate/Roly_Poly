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
#include "sound.h"

//**********************************************************************************
//	マクロ定義
//**********************************************************************************
#define PETAL_CLIMB_MARGIN	(20.0f)		// 足場の端より少し下にいても斜面へ乗れる高さ
#define PETAL_SNAP_DOWN		(20.0f)		// 乗ったまま下り坂を進むとき、足場に吸い付く高さ
#define PETAL_STAND_COS		(0.707f)	// 上方向の真上向きの成分がこれ以上なら立っていられる (cos45度。これより急なら壁に当たる扱い)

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
	m_fPower = PETAL_BOUNCE_POWER;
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
CPetal* CPetal::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName, bool bAuto, float fPower)
{
	// インスタンス生成
	CPetal* pPetal = new CPetal;

	// 初期化
	pPetal->Init(pos, rot, flatSize, slope, pFileName, bAuto, fPower);

	// ポインタをかえす
	return pPetal;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CPetal::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName, bool bAuto, float fPower)
{
	// 形の保存 (マイナスが入っても形が壊れないよう正の値にする)
	m_flatSize = D3DXVECTOR2(fabsf(flatSize.x), fabsf(flatSize.y));
	m_fSlopeWidth = fabsf(slope.x);
	m_fSlopeHeight = slope.y;
	m_bAuto = bAuto;
	m_fPower = fPower;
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
	CInputJoypad* pPad = pManager->GetInputJoypad();

	// 飛ぶボタン(SPACE / パッドのA)を押した瞬間か
	const bool bPush = (pKey != nullptr && pKey->GetTrigger(DIK_SPACE)) || (pPad != nullptr && pPad->GetTrigger(JOYKEY_A));

	// プレイヤーがいなければ判定しない
	if (pPlayer == nullptr)
	{
		m_bRide = false;

		// 表示をしまう
		UpdatePrompt(false);
		return;
	}

	// 花弁の面に当たる判定 (花弁の向きに合わせて判定する)
	bool bOnFlat = false;		// 真ん中の平らな面に当たっているか
	bool bStand = false;		// 立っていられる傾きか (急な傾き・縦置きは壁に当たる扱い)
	bool bHit = PetalCollision(pPlayer->GetPPos(), pPlayer->GetPosDest(), pPlayer->GetRadius(), &bOnFlat, &bStand);

	// SPACEで飛ぶ花弁だけ、バウンドできるところ(立っていられる平らな面)に乗っている間に表示を出す
	UpdatePrompt(m_bAuto == false && bHit && bStand && bOnFlat);

	// 当たっていなければ何もしない
	if (bHit == false)
	{
		return;
	}

	// 立っていられる傾きなら、地面に立っている扱いにする (ドリフトやジャンプ回数のため)
	if (bStand == true)
	{
		pPlayer->SetLanding();
		pPlayer->ResetJumpCount();
	}

	bool bLaunch = false;		// このフレームでプレイヤーを飛ばすか

	// 触れたら飛ぶ花弁は、どの向きに置いてあっても、面に当たった瞬間に飛ばす
	if (m_bAuto == true)
	{
		bLaunch = true;
	}
	// SPACEで飛ぶ花弁は、立っていられる平らな面に乗ってSPACE(パッドはA)を押した瞬間に飛ばす
	else if (bStand == true && bOnFlat == true && bPush == true)
	{
		bLaunch = true;
	}

	// 飛ばすなら、花弁の向いている方向へプレイヤーを飛ばす
	if (bLaunch == true)
	{
		// 花弁の向きから飛ぶ方向を求め、勢いを掛ける
		pPlayer->Bounce(GetLaunchDirection() * m_fPower);

		// サウンドがあれば、花弁でジャンプする音を鳴らす
		CSound* pSound = pManager->GetSound();
		if (pSound != nullptr)
		{
			pSound->Play(CSound::LABEL_SE_PETAL_JUMP);
		}

		m_bRide = false;
	}
}

//==================================================================================
// 花弁の回転マトリックスを求める (モデルの描画と同じ回し方)
//==================================================================================
D3DXMATRIX CPetal::GetRotMatrix(void)
{
	const D3DXVECTOR3 rot = *GetRot();		// 花弁の角度
	D3DXMATRIX mtxRot;						// 花弁の回転マトリックス

	// モデルの描画と同じ順番で回転させる
	D3DXMatrixRotationYawPitchRoll(&mtxRot, rot.y, rot.x, rot.z);
	return mtxRot;
}

//==================================================================================
// 飛ぶ方向を求める (モデルの上方向。角度0なら真上)
//==================================================================================
D3DXVECTOR3 CPetal::GetLaunchDirection(void)
{
	const D3DXMATRIX mtxRot = GetRotMatrix();	// 花弁の回転マトリックス
	const D3DXVECTOR3 up(0.0f, 1.0f, 0.0f);	// 回転させる前の上方向
	D3DXVECTOR3 dir;						// 飛ぶ方向

	// 回転させる前の上方向を回して、モデルの上方向を求める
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
// 花弁から見た位置での足場の高さを求める (足場の外ならfalse)
// x, z は花弁から見た位置。高さも花弁の中心からの高さ (花弁の上方向が+)
//==================================================================================
bool CPetal::GetSurfaceHeight(float x, float z, float* pHeight, bool* pOnFlat)
{
	// 平らな面の端から、どれだけ外へ出ているか
	float outX = fabsf(x) - m_flatSize.x;		// X方向に平らな面からはみ出した長さ
	float outZ = fabsf(z) - m_flatSize.y;		// Z方向に平らな面からはみ出した長さ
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
	*pHeight = m_fSlopeHeight * (1.0f - rate);
	*pOnFlat = (out <= 0.0f);
	return true;
}

//==================================================================================
// 花弁の面に当たる判定 (当たったらtrue)
// プレイヤーの位置を花弁から見た向きに直してから、花弁を水平に置いたときと同じ判定をし、
// めり込んだ分を花弁の上方向へ押し戻す。どんな角度に回して置いても見た目どおりに当たる。
//==================================================================================
bool CPetal::PetalCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRadius, bool* pOnFlat, bool* pStand)
{
	*pOnFlat = false;
	*pStand = false;

	// 花弁の回転と、その逆回転 (回転だけのマトリックスなので、転置が逆回転になる)
	const D3DXMATRIX mtxRot = GetRotMatrix();		// 花弁の回転
	D3DXMATRIX mtxInv;								// 花弁の逆回転
	D3DXMatrixTranspose(&mtxInv, &mtxRot);

	// 花弁の上方向 (押し戻す向き・飛ぶ向き)
	const D3DXVECTOR3 up = GetLaunchDirection();

	// 上方向がどれだけ真上を向いているかで、立っていられる傾きかを決める
	const bool bStand = (up.y >= PETAL_STAND_COS);

	// 今と前のフレームのプレイヤーの位置を、花弁から見た位置に直す
	const D3DXVECTOR3 offset = *pos - *GetPos();		// 花弁の中心から今の位置まで
	const D3DXVECTOR3 offsetOld = posold - *GetPos();	// 花弁の中心から前の位置まで
	D3DXVECTOR3 local;		// 花弁から見た今の位置
	D3DXVECTOR3 localOld;	// 花弁から見た前の位置
	D3DXVec3TransformNormal(&local, &offset, &mtxInv);
	D3DXVec3TransformNormal(&localOld, &offsetOld, &mtxInv);

	float surface = 0.0f;		// 今の位置の足場の高さ
	bool bOnFlat = false;		// 今の位置が平らな面か

	// 足場の外にいるなら当たっていない
	if (GetSurfaceHeight(local.x, local.z, &surface, &bOnFlat) == false)
	{
		m_bRide = false;
		return false;
	}

	// 前の位置の足場の高さ (足場の外にいたなら、花弁の一番低いところ)
	float surfaceOld = 0.0f;		// 前の位置の足場の高さ
	bool bOldFlat = false;			// 前の位置が平らな面か (使わない)
	GetSurfaceHeight(localOld.x, localOld.z, &surfaceOld, &bOldFlat);

	const float bottom = local.y - fRadius;			// プレイヤーの、花弁に一番近いところ
	const float bottomOld = localOld.y - fRadius;	// 前のフレームのプレイヤーの、花弁に一番近いところ
	bool bHit = false;								// 当たったか

	// 前は面より手前にいて、今は面にめり込んでいるなら当たり (斜面を登るときもここ)
	if (bottom <= surface && bottomOld >= surfaceOld - PETAL_CLIMB_MARGIN)
	{
		bHit = true;
	}
	// 立っていられる傾きで、前のフレームも乗っていて少しだけ浮いたなら吸い付かせる (下り坂で浮かないように)
	// (急な傾きや縦置きで吸い付かせると、壁に張り付いてしまうので行わない)
	else if (bStand == true && m_bRide == true && bottom > surface && bottom <= surface + PETAL_SNAP_DOWN)
	{
		bHit = true;
	}

	// 当たっていないなら終わり
	if (bHit == false)
	{
		m_bRide = false;
		return false;
	}

	// めり込んだ分だけ、花弁の上方向へ押し戻す
	*pos += up * ((surface + fRadius) - local.y);

	m_bRide = true;
	*pOnFlat = bOnFlat;
	*pStand = bStand;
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
	D3DXVECTOR3 pos = *GetPos() + GetLaunchDirection() * m_fSlopeHeight;	// 表示の位置 (下の端の中心。平らな面の中心から始める)
	pos.y += PROMPT_RISE * riseRate;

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
