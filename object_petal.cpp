//==================================================================================
//
//  花弁オブジェクト (乗ってSPACEでバウンドする) [object_petal.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
//	インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object_petal.h"
#include "manager.h"
#include "scene.h"
#include "player.h"
#include "input.h"

//**********************************************************************************
//	マクロ定義
//**********************************************************************************
#define PETAL_BOUNCE_POWER	(80.0f)		// バウンドしたときの上向きの移動量
#define PETAL_CLIMB_MARGIN	(20.0f)		// 足場の端より少し下にいても斜面へ乗れる高さ
#define PETAL_SNAP_DOWN		(20.0f)		// 乗ったまま下り坂を進むとき、足場に吸い付く高さ

//==================================================================================
// コンストラクタ
//==================================================================================
CPetalObject::CPetalObject()
{
	m_flatSize = D3DXVECTOR2(0.0f, 0.0f);
	m_fSlopeWidth = 0.0f;
	m_fSlopeHeight = 0.0f;
	m_bRide = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CPetalObject::~CPetalObject()
{
}

//==================================================================================
// 生成
//==================================================================================
CPetalObject* CPetalObject::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName)
{
	// インスタンス生成
	CPetalObject* pPetal = new CPetalObject;

	// 初期化
	pPetal->Init(pos, rot, flatSize, slope, pFileName);

	// ポインタをかえす
	return pPetal;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CPetalObject::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName)
{
	// 形の保存 (マイナスが入っても形が壊れないよう正の値にする)
	m_flatSize = D3DXVECTOR2(fabsf(flatSize.x), fabsf(flatSize.y));
	m_fSlopeWidth = fabsf(slope.x);
	m_fSlopeHeight = slope.y;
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
void CPetalObject::Uninit(void)
{
	CCubeObject::Uninit();
}

//==================================================================================
// 更新処理
//==================================================================================
void CPetalObject::Update(void)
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
		return;
	}

	// 上に乗る当たり判定
	bool bOnFlat = false;		// 真ん中の平らな面に乗っているか
	bool bLand = PetalCollision(pPlayer->GetPPos(), pPlayer->GetPosDest(), pPlayer->GetRadius(), &bOnFlat);

	// 乗っていなければ何もしない
	if (bLand == false)
	{
		return;
	}

	// 地面に立っている扱いにする (ドリフトやジャンプ回数のため)
	pPlayer->SetLanding();
	pPlayer->ResetJumpCount();

	// 真ん中の平らな面に乗ってSPACEを押した瞬間なら、上にバウンドさせる
	if (bOnFlat == true && pKey != nullptr && pKey->GetTrigger(DIK_SPACE))
	{
		// プレイヤーを上に飛ばす
		pPlayer->Bounce(PETAL_BOUNCE_POWER);
		m_bRide = false;
	}
}

//==================================================================================
// 描画処理
//==================================================================================
void CPetalObject::Draw(void)
{
	CCubeObject::Draw();
}

//==================================================================================
// 指定位置の足場の高さを求める (足場の外ならfalse)
//==================================================================================
bool CPetalObject::GetSurfaceHeight(float x, float z, float* pHeight, bool* pOnFlat)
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
// 上に乗る当たり判定 (乗ったらtrue)
//==================================================================================
bool CPetalObject::PetalCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRadius, bool* pOnFlat)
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
