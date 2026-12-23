//==================================================================================
//
//   ポーズメニュークラス [pause.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "pause.h"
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
	// ポリゴンの並び(0:背景 1:見出し 2～:ボタン)
	const int POLY_BG = 0;								// 背景
	const int POLY_TITLE = 1;							// 見出し
	const int POLY_BUTTON = 2;							// 一番上のボタン
	const int NUM_POLYGON = POLY_BUTTON + CPause::MENU_MAX;	// ポリゴンの総数

	const D3DXCOLOR BG_COLOR = D3DXCOLOR(0.0f, 0.0f, 0.0f, 0.6f);	// 背景を隠すうす暗い色

	const float TITLE_WIDTH = 640.0f;					// 見出しの幅
	const float TITLE_HEIGHT = 120.0f;					// 見出しの高さ
	const float TITLE_POS_Y = 140.0f;					// 見出しの中心Y

	const float BUTTON_WIDTH = 420.0f;					// ボタンの幅
	const float BUTTON_HEIGHT = 90.0f;					// ボタンの高さ
	const float BUTTON_TOP = 320.0f;					// 一番上のボタンの中心Y
	const float BUTTON_SPACE = 120.0f;					// ボタンの間隔(中心から中心)
	const float SELECT_SCALE = 1.1f;					// 選択中のボタンの拡大率(拡縮の中心)
	const float SELECT_PULSE = 0.06f;					// 選択中のボタンの拡縮の幅(±)
	const int SELECT_PULSE_FRAME = 50;					// 拡縮1往復にかかるフレーム数

	const D3DXCOLOR SELECT_COLOR = D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f);		// 選択中の色
	const D3DXCOLOR UNSELECT_COLOR = D3DXCOLOR(0.5f, 0.5f, 0.5f, 0.8f);	// 選択していない色

	// ボタンのテクスチャ(用意できたらパスを入れる。nullptrの間は仮の文字で表示)
	const char* BUTTON_TEXTURE[CPause::MENU_MAX] =
	{
		nullptr,		// CONTINUE 例: "data\\TEXTURE\\pause_continue.png"
		nullptr,		// RETRY    例: "data\\TEXTURE\\pause_retry.png"
		nullptr,		// QUIT     例: "data\\TEXTURE\\pause_quit.png"
	};

	// 見出しのテクスチャ(用意できたらパスを入れる。nullptrの間は仮の文字で表示)
	const char* TITLE_TEXTURE = nullptr;	// 例: "data\\TEXTURE\\pause_title.png"

	// テクスチャが無い間に表示する仮の文字
	const char* TITLE_TEXT = "PAUSE MENU";
	const char* BUTTON_TEXT[CPause::MENU_MAX] =
	{
		"CONTINUE",
		"RETRY",
		"QUIT",
	};
}

//==================================================================================
// コンストラクタ
//==================================================================================
CPause::CPause()
{
	m_pVtxBuff = nullptr;
	m_pFont = nullptr;
	m_pFontTitle = nullptr;
	m_pSprite = nullptr;
	m_nTitleTexIdx = -1;
	m_nSelect = MENU_CONTINUE;
	m_nCntAnim = 0;

	for (int nCnt = 0; nCnt < MENU_MAX; nCnt++)
	{
		m_anTexIdx[nCnt] = -1;
	}
}

//==================================================================================
// デストラクタ
//==================================================================================
CPause::~CPause()
{
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CPause::Init(void)
{
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();

	// 背景とボタンのポリゴンをまとめて作る
	if (FAILED(pDevice->CreateVertexBuffer(sizeof(VERTEX_2D) * 4 * NUM_POLYGON,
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

	// 見出しのテクスチャのパスがあれば読み込む
	if (TITLE_TEXTURE != nullptr && pTexture != nullptr)
	{
		// テクスチャを登録して番号を覚える
		m_nTitleTexIdx = pTexture->Register(TITLE_TEXTURE);
	}

	// 仮の文字表示用フォントを作る(失敗しても文字が出ないだけなので続ける)
	D3DXCreateFont(pDevice, 56, 0, FW_BOLD, 1, FALSE, SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, "Arial", &m_pFont);
	D3DXCreateFont(pDevice, 96, 0, FW_HEAVY, 1, FALSE, SHIFTJIS_CHARSET,
		OUT_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, "Arial", &m_pFontTitle);

	// 仮の文字を拡縮して描くためのスプライトを作る
	D3DXCreateSprite(pDevice, &m_pSprite);

	m_nSelect = MENU_CONTINUE;

	// 頂点の位置・色を設定
	SetVtx();

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CPause::Uninit(void)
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

	// 見出し用フォントがあれば解放する
	if (m_pFontTitle != nullptr)
	{
		m_pFontTitle->Release();
		m_pFontTitle = nullptr;
	}

	// テクスチャ本体はテクスチャ管理が解放するので、番号だけ忘れる
	for (int nCnt = 0; nCnt < MENU_MAX; nCnt++)
	{
		m_anTexIdx[nCnt] = -1;
	}
	m_nTitleTexIdx = -1;
}

//==================================================================================
// 更新(決定した項目を返す)
//==================================================================================
CPause::MENU CPause::Update(void)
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

	CSound* pSound = CManager::GetManager()->GetSound();

	// 選択が変わったら、新しいボタンの拡縮を最初から始める
	if (m_nSelect != nSelectOld)
	{
		m_nCntAnim = 0;

		// サウンドがあれば、カーソル移動音を鳴らす
		if (pSound != nullptr)
		{
			pSound->Play(CSound::LABEL_SE_SELECT);
		}
	}
	else
	{
		m_nCntAnim = (m_nCntAnim + 1) % SELECT_PULSE_FRAME;
	}

	// 選択状態を見た目に反映
	SetVtx();

	// Enter・パッドのAで選択中の項目を決定する
	if (pKey->GetTrigger(DIK_RETURN) || (pPad != nullptr && pPad->GetTrigger(JOYKEY_A)))
	{
		// サウンドがあれば、決定音を鳴らす
		if (pSound != nullptr)
		{
			pSound->Play(CSound::LABEL_SE_DECISION);
		}

		return (MENU)m_nSelect;
	}

	return MENU_MAX;
}

//==================================================================================
// 描画
//==================================================================================
void CPause::Draw(void)
{
	// 頂点バッファが無ければ描けない
	if (m_pVtxBuff == nullptr)
	{
		return;
	}

	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();
	CTexture* pTexture = CManager::GetManager()->GetTexture();

	// ゲーム画面より手前に出すため、Zテストを一時的に切る
	DWORD dwZEnable, dwAlphaBlend;
	pDevice->GetRenderState(D3DRS_ZENABLE, &dwZEnable);
	pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlphaBlend);
	pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

	// 頂点バッファと頂点フォーマットを設定
	pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_2D));
	pDevice->SetFVF(FVF_VERTEX_2D);

	// うす暗い背景を描く
	pDevice->SetTexture(0, NULL);
	pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 4 * POLY_BG, 2);

	// 見出しのテクスチャが登録されていれば取得する
	LPDIRECT3DTEXTURE9 pTitleTex = nullptr;
	if (pTexture != nullptr && m_nTitleTexIdx >= 0)
	{
		pTitleTex = pTexture->GetAddress(m_nTitleTexIdx);
	}

	// 見出しはテクスチャがあればポリゴンで、無ければ仮の文字で描く
	if (pTitleTex != nullptr)
	{
		// 見出しのポリゴンを描画
		pDevice->SetTexture(0, pTitleTex);
		pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 4 * POLY_TITLE, 2);
	}
	else if (m_pFontTitle != nullptr)
	{
		RECT rect =
		{
			(LONG)(SCREEN_WIDTH * 0.5f - TITLE_WIDTH * 0.5f),
			(LONG)(TITLE_POS_Y - TITLE_HEIGHT * 0.5f),
			(LONG)(SCREEN_WIDTH * 0.5f + TITLE_WIDTH * 0.5f),
			(LONG)(TITLE_POS_Y + TITLE_HEIGHT * 0.5f)
		};

		// 見出しの文字を白で描く
		m_pFontTitle->DrawText(NULL, TITLE_TEXT, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE, D3DCOLOR_RGBA(255, 255, 255, 255));

		// DrawTextで変わった頂点設定を戻す
		pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_2D));
		pDevice->SetFVF(FVF_VERTEX_2D);
	}

	// ボタンを描く
	for (int nCnt = 0; nCnt < MENU_MAX; nCnt++)
	{
		LPDIRECT3DTEXTURE9 pTex = nullptr;

		// テクスチャが登録されていれば取得する
		if (pTexture != nullptr && m_anTexIdx[nCnt] >= 0)
		{
			pTex = pTexture->GetAddress(m_anTexIdx[nCnt]);
		}

		// ボタンのポリゴンを描画(テクスチャが無ければ色だけの板)
		pDevice->SetTexture(0, pTex);
		pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 4 * (POLY_BUTTON + nCnt), 2);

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

			// スプライトの描画でZテストの設定が戻るので、もう一度切る
			pDevice->SetRenderState(D3DRS_ZENABLE, FALSE);

			// DrawTextで変わった頂点設定を戻す
			pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_2D));
			pDevice->SetFVF(FVF_VERTEX_2D);
		}
	}

	// 描画設定を元に戻す
	pDevice->SetTexture(0, NULL);
	pDevice->SetRenderState(D3DRS_ZENABLE, dwZEnable);
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlphaBlend);
}

//==================================================================================
// ポーズを開いた時の初期化
//==================================================================================
void CPause::Open(void)
{
	// 毎回CONTINUEが選ばれた状態から始める
	m_nSelect = MENU_CONTINUE;
	m_nCntAnim = 0;

	// 選択状態を見た目に反映
	SetVtx();
}

//==================================================================================
// ボタンの現在の拡大率(選択中だけ波のように拡縮する)
//==================================================================================
float CPause::GetButtonScale(int nMenu)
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
void CPause::SetVtx(void)
{
	// 頂点バッファが無ければ反映できない
	if (m_pVtxBuff == nullptr)
	{
		return;
	}

	VERTEX_2D* pVtx;
	m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0);

	for (int nPoly = 0; nPoly < NUM_POLYGON; nPoly++, pVtx += 4)
	{
		float fLeft, fTop, fRight, fBottom;
		D3DXCOLOR col;

		// 背景は画面全体、見出しは上の中央、それ以外はボタン
		if (nPoly == POLY_BG)
		{
			fLeft = 0.0f;
			fTop = 0.0f;
			fRight = (float)SCREEN_WIDTH;
			fBottom = (float)SCREEN_HEIGHT;
			col = BG_COLOR;
		}
		else if (nPoly == POLY_TITLE)
		{
			fLeft = SCREEN_WIDTH * 0.5f - TITLE_WIDTH * 0.5f;
			fRight = SCREEN_WIDTH * 0.5f + TITLE_WIDTH * 0.5f;
			fTop = TITLE_POS_Y - TITLE_HEIGHT * 0.5f;
			fBottom = TITLE_POS_Y + TITLE_HEIGHT * 0.5f;
			col = SELECT_COLOR;
		}
		else
		{
			int nMenu = nPoly - POLY_BUTTON;
			float fScale = GetButtonScale(nMenu);

			// 選択中のボタンだけ明るくする
			if (nMenu == m_nSelect)
			{
				col = SELECT_COLOR;
			}
			else
			{
				col = UNSELECT_COLOR;
			}

			float fPosY = BUTTON_TOP + BUTTON_SPACE * nMenu;
			float fHalfW = BUTTON_WIDTH * 0.5f * fScale;
			float fHalfH = BUTTON_HEIGHT * 0.5f * fScale;

			fLeft = SCREEN_WIDTH * 0.5f - fHalfW;
			fRight = SCREEN_WIDTH * 0.5f + fHalfW;
			fTop = fPosY - fHalfH;
			fBottom = fPosY + fHalfH;
		}

		pVtx[0].pos = D3DXVECTOR3(fLeft, fTop, 0.0f);
		pVtx[1].pos = D3DXVECTOR3(fRight, fTop, 0.0f);
		pVtx[2].pos = D3DXVECTOR3(fLeft, fBottom, 0.0f);
		pVtx[3].pos = D3DXVECTOR3(fRight, fBottom, 0.0f);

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
