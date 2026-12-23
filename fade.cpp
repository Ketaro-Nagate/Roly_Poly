//==================================================================================
//
//   フェード処理クラス [fade.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "fade.h"
#include "manager.h"
#include "renderer.h"
#include "sound.h"
#include "game.h"

//**********************************************************************************
// 定数
//**********************************************************************************
namespace
{
	// フェードの色(TYPEの並び順と合わせる)
	const D3DXCOLOR FADE_COLOR[CFade::TYPE_MAX] =
	{
		D3DXCOLOR(0.0f, 0.0f, 0.0f, 1.0f),		// TYPE_BLACK
		D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f),		// TYPE_WHITE
	};
}

//==================================================================================
// コンストラクタ
//==================================================================================
CFade::CFade()
{
	m_pVtxBuff = nullptr;
	m_state = STATE_NONE;
	m_type = TYPE_BLACK;
	m_modeNext = CScene::MODE_TITLE;
	m_bRespawn = false;
	m_fAlpha = 0.0f;
	m_fStep = CalcStep(FADE_DEFAULT_FRAME);
}

//==================================================================================
// デストラクタ
//==================================================================================
CFade::~CFade()
{
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CFade::Init(void)
{
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	// 画面全体を覆うポリゴンを1枚作る
	if (FAILED(pDevice->CreateVertexBuffer(sizeof(VERTEX_2D) * 4,
		D3DUSAGE_WRITEONLY,
		FVF_VERTEX_2D,
		D3DPOOL_MANAGED,
		&m_pVtxBuff,
		NULL)))
	{
		return E_FAIL;
	}

	VERTEX_2D* pVtx;
	m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0);

	pVtx[0].pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	pVtx[1].pos = D3DXVECTOR3((float)SCREEN_WIDTH, 0.0f, 0.0f);
	pVtx[2].pos = D3DXVECTOR3(0.0f, (float)SCREEN_HEIGHT, 0.0f);
	pVtx[3].pos = D3DXVECTOR3((float)SCREEN_WIDTH, (float)SCREEN_HEIGHT, 0.0f);

	for (int nCnt = 0; nCnt < 4; nCnt++)
	{
		pVtx[nCnt].rhw = 1.0f;
		pVtx[nCnt].col = D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.0f);
	}

	pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);

	m_pVtxBuff->Unlock();

	m_state = STATE_NONE;
	m_fAlpha = 0.0f;

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CFade::Uninit(void)
{
	// 頂点バッファがあれば解放する
	if (m_pVtxBuff != nullptr)
	{
		m_pVtxBuff->Release();
		m_pVtxBuff = nullptr;
	}
}

//==================================================================================
// 更新
//==================================================================================
void CFade::Update(void)
{
	switch (m_state)
	{
	case STATE_OUT:
		// だんだん画面を隠す
		m_fAlpha += m_fStep;

		// 完全に隠れたか
		if (m_fAlpha >= 1.0f)
		{
			m_fAlpha = 1.0f;

			// やり直しなら、シーンは作り直さずにスタート地点へ戻す
			if (m_bRespawn == true)
			{
				m_bRespawn = false;

				CScene* pScene = CManager::GetManager()->GetScene();

				// ゲームシーンのときだけ、プレイヤーと敵を最初の状態に戻す
				if (pScene != nullptr && pScene->GetMode() == CScene::MODE_GAME)
				{
					static_cast<CGame*>(pScene)->Respawn();
				}
			}
			else
			{
				// 次のシーンに切り替える
				CManager::GetManager()->ChangeMode(m_modeNext);
			}

			// 画面が隠れている間に済んだので、フェードインへ移る
			m_state = STATE_IN;
		}
		break;

	case STATE_IN:
		// だんだん画面を見せる
		m_fAlpha -= m_fStep;

		// 完全に見えたらフェード終了
		if (m_fAlpha <= 0.0f)
		{
			m_fAlpha = 0.0f;
			m_state = STATE_NONE;

			// 画面が見えきったので、待たせていた次のシーンのBGMを流す
			SetHoldBGM(false);
		}
		break;

	default:
		break;
	}

	// 現在の透明度を頂点カラーに反映
	SetVtxColor();
}

//==================================================================================
// 描画
//==================================================================================
void CFade::Draw(void)
{
	// 透明なら描く必要はない
	if (m_pVtxBuff == nullptr || m_fAlpha <= 0.0f)
	{
		return;
	}

	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	// 何よりも手前に出すため、Zテストを一時的に切る
	DWORD dwZEnable, dwAlphaBlend;
	pDevice->GetRenderState(D3DRS_ZENABLE, &dwZEnable);
	pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlphaBlend);
	pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

	// テクスチャなしで画面全体のポリゴンを描く
	pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_2D));
	pDevice->SetFVF(FVF_VERTEX_2D);
	pDevice->SetTexture(0, NULL);
	pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);

	// 描画設定を元に戻す
	pDevice->SetRenderState(D3DRS_ZENABLE, dwZEnable);
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlphaBlend);
}

//==================================================================================
// フェード開始(次のシーンへ)
//==================================================================================
bool CFade::Set(CScene::MODE modeNext, TYPE type, int nFrame)
{
	// フェード中に重ねて呼ばれても無視する(Enter連打対策)
	if (m_state != STATE_NONE)
	{
		return false;
	}

	m_state = STATE_OUT;
	m_type = type;
	m_modeNext = modeNext;
	m_fAlpha = 0.0f;
	m_fStep = CalcStep(nFrame);

	SetVtxColor();

	// サウンドがあれば、画面が隠れきるのに合わせて今のBGMを消す
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->FadeOutBGM(nFrame);
	}

	// 次のシーンのBGMは、フェードが明けるまで待たせる
	SetHoldBGM(true);

	return true;
}

//==================================================================================
// フェード開始(シーンはそのままで、スタート地点からやり直す)
//==================================================================================
bool CFade::SetRespawn(TYPE type, int nFrame)
{
	// 今のシーンのままフェードを始める (フェード中なら無視される)
	if (Set(CScene::MODE_GAME, type, nFrame) == false)
	{
		return false;
	}

	// 画面が隠れたときに、シーンの切り替えではなくやり直しをさせる
	m_bRespawn = true;

	return true;
}

//==================================================================================
// フェードインだけ開始する
//==================================================================================
void CFade::StartIn(TYPE type, int nFrame)
{
	m_state = STATE_IN;
	m_type = type;
	m_fAlpha = 1.0f;
	m_fStep = CalcStep(nFrame);

	SetVtxColor();

	// 次のシーンのBGMは、フェードが明けるまで待たせる
	SetHoldBGM(true);
}

//==================================================================================
// 現在の色と透明度を頂点に反映
//==================================================================================
void CFade::SetVtxColor(void)
{
	// 頂点バッファが無ければ反映できない
	if (m_pVtxBuff == nullptr)
	{
		return;
	}

	D3DXCOLOR col = FADE_COLOR[m_type];
	col.a = m_fAlpha;

	VERTEX_2D* pVtx;
	m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0);

	for (int nCnt = 0; nCnt < 4; nCnt++)
	{
		pVtx[nCnt].col = col;
	}

	m_pVtxBuff->Unlock();
}

//==================================================================================
// 次のシーンのBGMを待たせる・待たせていたBGMを流す (サウンドが無ければ何もしない)
//==================================================================================
void CFade::SetHoldBGM(bool bHold)
{
	CSound* pSound = CManager::GetManager()->GetSound();

	// サウンドが無ければ待たせるものも無い
	if (pSound == nullptr)
	{
		return;
	}

	// BGMを待たせる・待たせていたBGMを流す
	pSound->HoldBGM(bHold);
}

//==================================================================================
// 1フレームあたりの透明度変化量
//==================================================================================
float CFade::CalcStep(int nFrame)
{
	// 0以下を渡されたら1フレームで切り替える
	if (nFrame <= 0)
	{
		return 1.0f;
	}

	return 1.0f / (float)nFrame;
}
