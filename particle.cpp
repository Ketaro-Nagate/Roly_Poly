//==================================================================================
//
//  パーティクル [particle.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "particle.h"
#include "effect.h"
#include <random>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define DEFAULT_EMIT_NUM	(2)			// 1フレームに出す数の初期値
#define DEFAULT_SPEED		(3.0f)		// 飛び散る速さの初期値

//==================================================================================
// コンストラクタ
//==================================================================================
CParticle::CParticle()
{
	m_cCorrection = WHITE;
	m_col = WHITE;
	m_fHeight = 0.0f;
	m_fWidth = 0.0f;
	m_nEffectlife = 1;
	m_nTexIdx = 0;
	m_ppos = nullptr;
	m_bEmit = true;
	m_nEmitNum = DEFAULT_EMIT_NUM;
	m_fSpeed = DEFAULT_SPEED;
	m_bUpOnly = true;
	m_baseMove = NULL_D3DXVECTOR3;
	m_offset = NULL_D3DXVECTOR3;
	m_fGravity = 0.0f;
	m_bShrink = false;
	m_fStretch = 0.0f;
	m_fRandom = 0.0f;
}

//==================================================================================
// デストラクタ
//==================================================================================
CParticle::~CParticle()
{
}


//==================================================================================
// 生成処理
//==================================================================================
CParticle* CParticle::Create(D3DXVECTOR3* pos, float fWidth, float fHeight, D3DXCOLOR col, D3DXCOLOR colcorrection, int nLife, int texadress)
{
	// インスタンス生成
	CParticle* pParticle = new CParticle;

	// 初期化
	pParticle->Init(pos, fWidth, fHeight, col, colcorrection, nLife, texadress);

	// ポインタを返す
	return pParticle;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CParticle::Init()
{
	return S_OK;
}


//==================================================================================
// 初期化( Overlord )
//==================================================================================
HRESULT CParticle::Init(D3DXVECTOR3* pos, float fWidth, float fHeight, D3DXCOLOR col, D3DXCOLOR colcorrection, int nLife, int texadress)
{
	// パーティクルの持ち主の位置を持つ
	m_ppos = pos;

	// サイズ保存
	m_fWidth = fWidth;
	m_fHeight = fHeight;

	// 色、色の補正量を保存
	m_col = col;
	m_cCorrection = colcorrection;

	// 寿命 (秒からフレームに変換)
	SetLifeFrame(nLife * 60);

	// テクスチャインデックス
	m_nTexIdx = texadress;

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CParticle::Uninit()
{
	// 全ての粒を終了する
	for (auto pEffect : m_vpEffect)
	{
		// 粒が残っていれば終了させる
		if (pEffect != nullptr)
		{
			// 粒の終了処理
			pEffect->Uninit();
		}
	}

	// 終了させた粒は参照しないように全て外す
	m_vpEffect.clear();

	// 持ち主の位置も参照しないようにする
	m_ppos = nullptr;

	// 自身の消去
	CObject::Release();
}

//==================================================================================
// 更新
//==================================================================================
void CParticle::Update()
{
	// 終了済みなら、持ち主も消えている可能性があるので何もしない
	if (IsDead() == true || m_ppos == nullptr)
	{
		return;
	}

	// 出す設定のときだけ新しい粒を出す
	if (m_bEmit == true)
	{
		// 粒の生成
		Emit();
	}

	// 1フレームで変わる色と大きさを求める
	D3DXCOLOR colStep = m_cCorrection / (float)m_nEffectlife;
	float fWidthStep = m_fWidth / (float)m_nEffectlife;
	float fHeightStep = m_fHeight / (float)m_nEffectlife;

	// 全ての粒の更新を行う
	for (auto it = m_vpEffect.begin(); it != m_vpEffect.end(); )
	{
		CEffect* pEffect = *it;

		// 寿命が尽きた粒は終了させて外す
		if (pEffect->GetDead())
		{
			// 粒の終了処理
			pEffect->Uninit();
			it = m_vpEffect.erase(it);
			continue;
		}

		// 色を寿命に合わせて変えて、頂点に反映する
		D3DXCOLOR col = *pEffect->GetColor() - colStep;
		pEffect->SetColor(col);

		// 小さくする設定なら、寿命に合わせて縮める
		if (m_bShrink == true)
		{
			D3DXVECTOR2 size = pEffect->GetSize();
			size.x -= fWidthStep;
			size.y -= fHeightStep;

			// 幅が0を下回ると裏返るので0で止める
			if (size.x < 0.0f)
			{
				size.x = 0.0f;
			}

			// 高さも0を下回ると裏返るので0で止める
			if (size.y < 0.0f)
			{
				size.y = 0.0f;
			}

			// 縮めた大きさを反映
			pEffect->SetSize(size.x, size.y);
		}

		// 重力で落とす
		pEffect->GetMove()->y -= m_fGravity;

		// 今の進む向きに合わせて伸ばす (割合が0なら伸びない)
		pEffect->SetStretch(*pEffect->GetMove() * m_fStretch);

		++it;
	}
}

//==================================================================================
// 描画
//==================================================================================
void CParticle::Draw()
{

}

//==================================================================================
// 粒の寿命設定 (フレーム単位)
//==================================================================================
void CParticle::SetLifeFrame(int nFrame)
{
	// 寿命で割り算するので、最低1フレームにする
	if (nFrame < 1)
	{
		nFrame = 1;
	}

	m_nEffectlife = nFrame;
}

//==================================================================================
// 粒を出す
//==================================================================================
void CParticle::Emit(void)
{
	D3DXVECTOR3 pos = *m_ppos + m_offset;

	for (int nCnt = 0; nCnt < m_nEmitNum; nCnt++)
	{
		// 飛び散る向きをランダムに決める
		D3DXVECTOR3 move;
		move.x = RandomRange(-m_fSpeed, m_fSpeed);
		move.y = RandomRange(-m_fSpeed, m_fSpeed);
		move.z = RandomRange(-m_fSpeed, m_fSpeed);

		// 上にだけ飛ばす設定なら、下向きを上向きにする
		if (m_bUpOnly == true && move.y < 0.0f)
		{
			move.y *= -1.0f;
		}

		// 粒ごとに速さ・大きさ・寿命をばらつかせる (ばらつきが0なら全部1.0倍)
		move *= RandomRange(1.0f - m_fRandom, 1.0f);
		const float fSizeRate = RandomRange(1.0f - m_fRandom, 1.0f);
		int nLife = (int)((float)m_nEffectlife * RandomRange(1.0f - m_fRandom, 1.0f));

		// 寿命が0にならないよう、最低1フレームにする
		if (nLife < 1)
		{
			nLife = 1;
		}

		// 全体の流れを足す
		move += m_baseMove;

		// 粒を生成して管理に加える
		CEffect* pEffect = CEffect::Create(pos, move, m_fWidth * fSizeRate, m_fHeight * fSizeRate, m_col, nLife, m_nTexIdx);

		// 出た瞬間から進む向きに伸ばしておく
		pEffect->SetStretch(move * m_fStretch);
		m_vpEffect.emplace_back(pEffect);
	}
}

//==================================================================================
// 範囲内のランダムな値
//==================================================================================
float CParticle::RandomRange(float fMin, float fMax)
{
	// 乱数生成器は毎回作ると重いので、最初の1回だけシードを決めて使い回す
	static std::mt19937 engine(std::random_device{}());

	// 範囲が逆なら作れないので最小値を返す
	if (fMax <= fMin)
	{
		return fMin;
	}

	// 一様な実数の乱数を作る
	std::uniform_real_distribution<float> dist(fMin, fMax);
	return dist(engine);
}
