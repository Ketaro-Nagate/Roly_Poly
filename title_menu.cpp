//==================================================================================
//
//   タイトルの選択メニュークラス [title_menu.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "title_menu.h"
#include "manager.h"
#include "renderer.h"
#include "texture.h"
#include "input.h"
#include "sound.h"

//**********************************************************************************
// 定数
//**********************************************************************************
namespace
{
	const float BUTTON_WIDTH = 360.0f;					// ボタンの幅
	const float BUTTON_HEIGHT = 60.0f;					// ボタンの高さ
	const float BUTTON_TOP = SCREEN_HEIGHT * 0.82f;		// 一番上のボタンの中心Y
	const float BUTTON_SPACE = 76.0f;					// ボタンの間隔(中心から中心)

	const float SELECT_SCALE = 1.1f;					// 選択中のボタンの拡大率(拡縮の中心)
	const float SELECT_PULSE = 0.06f;					// 選択中のボタンの拡縮の幅(±)
	const int SELECT_PULSE_FRAME = 50;					// 拡縮1往復にかかるフレーム数

	const D3DXCOLOR SELECT_COLOR = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);		// 選択中の色
	const D3DXCOLOR UNSELECT_COLOR = D3DXCOLOR(0.5f, 0.5f, 0.5f, 0.8f);	// 選択していない色

	// ボタンのテクスチャ(用意できたらパスを入れる。nullptrの間は仮の文字で表示)
	const char* BUTTON_TEXTURE[CTitleMenu::MENU_MAX] =
	{
		nullptr,		// GAME START 例: "data\\TEXTURE\\title_gamestart.png"
		nullptr,		// TUTORIAL   例: "data\\TEXTURE\\title_tutorial.png"
	};

	// テクスチャが無い間に表示する仮の文字
	const char* BUTTON_TEXT[CTitleMenu::MENU_MAX] =
	{
		"GAME START",
		"TUTORIAL",
	};
}

//==================================================================================
// コンストラクタ
//==================================================================================
CTitleMenu::CTitleMenu() :CObject(PRIORITY_UI)
{
	m_pVtxBuff = nullptr;
	m_pFont = nullptr;
	m_pSprite = nullptr;
	m_nSelect = MENU_GAMESTART;
	m_nCntAnim = 0;

	for (int nCnt = 0; nCnt < MENU_MAX; nCnt++)
	{
		m_anTexIdx[nCnt] = -1;
	}
}

//==================================================================================
// デストラクタ
//==================================================================================
CTitleMenu::~CTitleMenu()
{
}

//==================================================================================
// 生成
//==================================================================================
CTitleMenu* CTitleMenu::Create(void)
{
	// インスタンスを生成
	CTitleMenu* pMenu = new CTitleMenu;

	// 初期化
	pMenu->Init();

	return pMenu;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CTitleMenu::Init(void)
{
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	// ボタンのポリゴンをまとめて作る
	if (FAILED(pDevice->CreateVertexBuffer(sizeof(VERTEX_2D) * 4 * MENU_MAX,
		D3DUSAGE_WRITEONLY,
		FVF_VERTEX_2D,
		D3DPOOL_MANAGED,
		&m_pVtxBuff,
		NULL)))
	{
		return E_FAIL;
	}

	// テクスチャのパスが入っている項目だけ読み込む
	CTexture* pTexture = CManager::GetManager()->GetTexture();
	for (int nCnt = 0; nCnt < MENU_MAX; nCnt++)
	{
		// パスが無い、またはテクスチャ管理が無ければ仮表示のまま
		if (BUTTON_TEXTURE[nCnt] == nullptr || pTexture == nullptr)
		{
			continue;
		}

		// テクスチャを登録して番号を覚える
		m_anTexIdx[nCnt] = pTexture->Register(BUTTON_TEXTURE[nCnt]);
	}

	// 仮の文字表示用のフォントとスプライトを作る(失敗しても文字が出ないだけなので続ける)
	D3DXCreateFont(pDevice, 44, 0, FW_BOLD, 1, FALSE, SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, "Arial", &m_pFont);
	D3DXCreateSprite(pDevice, &m_pSprite);

	m_nSelect = MENU_GAMESTART;
	m_nCntAnim = 0;

	// 頂点の位置・色を設定
	SetVtx();

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CTitleMenu::Uninit(void)
{
	// 頂点バッファがあれば解放する
	if (m_pVtxBuff != nullptr)
	{
		m_pVtxBuff->Release();
		m_pVtxBuff = nullptr;
	}

	// フォントがあれば解放する
	if (m_pFont != nullptr)
	{
		m_pFont->Release();
		m_pFont = nullptr;
	}

	// スプライトがあれば解放する
	if (m_pSprite != nullptr)
	{
		m_pSprite->Release();
		m_pSprite = nullptr;
	}

	// オブジェクトを破棄
	CObject::Release();
}

//==================================================================================
// 更新(選択中ボタンの拡縮アニメ)
//==================================================================================
void CTitleMenu::Update(void)
{
	// 拡縮アニメを進める
	m_nCntAnim = (m_nCntAnim + 1) % SELECT_PULSE_FRAME;

	// 選択状態を見た目に反映
	SetVtx();
}

//==================================================================================
// 入力(決定した項目を返す)
//==================================================================================
CTitleMenu::MENU CTitleMenu::UpdateInput(void)
{
	CInputKeyboard* pKey = CManager::GetManager()->GetInputKeyboard();
	CInputJoypad* pPad = CManager::GetManager()->GetInputJoypad();
	int nSelectOld = m_nSelect;

	// W・パッドの上で上の項目へ(一番上なら一番下へ回り込む)
	if (pKey->GetTrigger(DIK_W) || (pPad != nullptr && pPad->IsMenuUp()))
	{
		m_nSelect = (m_nSelect + MENU_MAX - 1) % MENU_MAX;
	}

	// S・パッドの下で下の項目へ(一番下なら一番上へ回り込む)
	if (pKey->GetTrigger(DIK_S) || (pPad != nullptr && pPad->IsMenuDown()))
	{
		m_nSelect = (m_nSelect + 1) % MENU_MAX;
	}

	// 選択が変わったら、新しいボタンの拡縮を最初から始める
	if (m_nSelect != nSelectOld)
	{
		m_nCntAnim = 0;
		SetVtx();

		// サウンドがあれば、カーソル移動音を鳴らす
		CSound* pSound = CManager::GetManager()->GetSound();
		if (pSound != nullptr)
		{
			pSound->Play(CSound::LABEL_SE_SELECT);
		}
	}

	// Enter・パッドのAで選択中の項目を決定する
	if (pKey->GetTrigger(DIK_RETURN) || (pPad != nullptr && pPad->GetTrigger(JOYKEY_A)))
	{
		return (MENU)m_nSelect;
	}

	return MENU_MAX;
}

//==================================================================================
// 描画
//==================================================================================
void CTitleMenu::Draw(void)
{
	// 頂点バッファが無ければ描けない
	if (m_pVtxBuff == nullptr)
	{
		return;
	}

	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();
	CTexture* pTexture = CManager::GetManager()->GetTexture();

	for (int nCnt = 0; nCnt < MENU_MAX; nCnt++)
	{
		LPDIRECT3DTEXTURE9 pTex = nullptr;

		// テクスチャが登録されていれば取得する
		if (pTexture != nullptr && m_anTexIdx[nCnt] >= 0)
		{
			pTex = pTexture->GetAddress(m_anTexIdx[nCnt]);
		}

		// ボタンのポリゴンを描画(テクスチャが無ければ色だけの板)
		pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_2D));
		pDevice->SetFVF(FVF_VERTEX_2D);
		pDevice->SetTexture(0, pTex);
		pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 4 * nCnt, 2);
		pDevice->SetTexture(0, NULL);

		// テクスチャが無い間は、ボタンと同じ倍率で拡縮させた仮の文字を重ねる
		if (pTex == nullptr && m_pFont != nullptr && m_pSprite != nullptr)
		{
			float fPosY = BUTTON_TOP + BUTTON_SPACE * nCnt;
			RECT rect =
			{
				(LONG)(SCREEN_WIDTH * 0.5f - BUTTON_WIDTH * 0.5f),
				(LONG)(fPosY - BUTTON_HEIGHT * 0.5f),
				(LONG)(SCREEN_WIDTH * 0.5f + BUTTON_WIDTH * 0.5f),
				(LONG)(fPosY + BUTTON_HEIGHT * 0.5f)
			};

			// ボタンの中心を基準に拡縮する行列を作る
			float fScale = GetButtonScale(nCnt);
			D3DXMATRIX mtxScale;
			D3DXVECTOR2 center = D3DXVECTOR2(SCREEN_WIDTH * 0.5f, fPosY);
			D3DXVECTOR2 scale = D3DXVECTOR2(fScale, fScale);
			D3DXMatrixTransformation2D(&mtxScale, &center, 0.0f, &scale, NULL, 0.0f, NULL);

			// 選択中は濃い色、それ以外は灰色で、スプライトに拡縮を設定して文字を描く
			D3DCOLOR col = (nCnt == m_nSelect) ? D3DCOLOR_RGBA(20, 20, 20, 255) : D3DCOLOR_RGBA(60, 60, 60, 255);
			m_pSprite->Begin(D3DXSPRITE_ALPHABLEND);
			m_pSprite->SetTransform(&mtxScale);
			m_pFont->DrawText(m_pSprite, BUTTON_TEXT[nCnt], -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE, col);
			m_pSprite->End();
		}
	}
}

//==================================================================================
// ボタンの現在の拡大率(選択中だけ波のように拡縮する)
//==================================================================================
float CTitleMenu::GetButtonScale(int nMenu)
{
	// 選択していないボタンは等倍
	if (nMenu != m_nSelect)
	{
		return 1.0f;
	}

	float fWave = sinf(DOUBLE_PI * (float)m_nCntAnim / (float)SELECT_PULSE_FRAME);
	return SELECT_SCALE + SELECT_PULSE * fWave;
}

//==================================================================================
// 選択状態を頂点に反映
//==================================================================================
void CTitleMenu::SetVtx(void)
{
	// 頂点バッファが無ければ反映できない
	if (m_pVtxBuff == nullptr)
	{
		return;
	}

	VERTEX_2D* pVtx;
	m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0);

	for (int nMenu = 0; nMenu < MENU_MAX; nMenu++, pVtx += 4)
	{
		float fScale = GetButtonScale(nMenu);
		float fPosY = BUTTON_TOP + BUTTON_SPACE * nMenu;
		float fHalfW = BUTTON_WIDTH * 0.5f * fScale;
		float fHalfH = BUTTON_HEIGHT * 0.5f * fScale;

		// 選択中のボタンだけ明るくする
		D3DXCOLOR col = (nMenu == m_nSelect) ? SELECT_COLOR : UNSELECT_COLOR;

		pVtx[0].pos = D3DXVECTOR3(SCREEN_WIDTH * 0.5f - fHalfW, fPosY - fHalfH, 0.0f);
		pVtx[1].pos = D3DXVECTOR3(SCREEN_WIDTH * 0.5f + fHalfW, fPosY - fHalfH, 0.0f);
		pVtx[2].pos = D3DXVECTOR3(SCREEN_WIDTH * 0.5f - fHalfW, fPosY + fHalfH, 0.0f);
		pVtx[3].pos = D3DXVECTOR3(SCREEN_WIDTH * 0.5f + fHalfW, fPosY + fHalfH, 0.0f);

		for (int nCnt = 0; nCnt < 4; nCnt++)
		{
			pVtx[nCnt].rhw = 1.0f;
			pVtx[nCnt].col = col;
		}

		pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
		pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
		pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
		pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);
	}

	m_pVtxBuff->Unlock();
}
