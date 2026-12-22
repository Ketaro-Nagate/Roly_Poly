//==================================================================================
//
//  レンダリング処理 [renderer.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "renderer.h"
#include "object2D.h"
#include "DebugProc.h"
#include "manager.h"
#include "scene.h"
#include "player.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define BLUR_NUM		(6)			// 加速中のぼかしで、拡大して重ねる画面の枚数 (多いほどなめらかだが重い)
#define BLUR_ZOOM		(0.025f)	// 加速が最大のとき、重ねる画面を1枚ごとに拡大する割合 (大きいほど強く流れる)
#define BLUR_ALPHA		(0.9f)		// ぼかしの濃さ (1.0で重ねた画面を均等に混ぜる)
#define BLUR_INNER		(0.35f)		// 画面の中心の、ぼかさない範囲の大きさ (画面に対する割合)
#define BLUR_MIN_RATE	(0.01f)		// これより弱いぼかしは描かない

//**********************************************************************************
//グローバル変数
//**********************************************************************************

//==================================================================================
// コンストラクタ
//==================================================================================
CRenderer::CRenderer()
{
	m_pD3D = NULL;
	m_pD3DDevice = NULL;
	m_pTextureMT = NULL;
	m_pRenderMT = NULL;
	m_pZBuffMT = NULL;
	m_bGameStop = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CRenderer::~CRenderer()
{

}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CRenderer::Init(HWND hWnd, BOOL bWindow)
{
	D3DDISPLAYMODE d3ddm;			//ディスプレイモード
	D3DPRESENT_PARAMETERS d3dpp;	//プレゼンテーションパラメータ

	//Direct3Dオブジェクト
	m_pD3D = Direct3DCreate9(D3D_SDK_VERSION);
	if (m_pD3D == NULL)
	{
		return E_FAIL;
	}

	//現在のディスプレイモードを取得
	if (FAILED(m_pD3D->GetAdapterDisplayMode(D3DADAPTER_DEFAULT, &d3ddm)))
	{
		return E_FAIL;
	}
	//デバイスのプレゼンテーションパラメータの設定
	ZeroMemory(&d3dpp, sizeof(d3dpp));							//パラメータのゼロクリア
	d3dpp.BackBufferWidth = SCREEN_WIDTH;						//ゲーム画面サイズ(幅)
	d3dpp.BackBufferHeight = SCREEN_HEIGHT;						//ゲーム画面サイズ(高さ)
	d3dpp.BackBufferFormat = d3ddm.Format;						//バックバッファの形式
	d3dpp.BackBufferCount = 1;									//バックバッファの数
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;					//ダブルバッファの切り替え(映像信号に同期)
	d3dpp.EnableAutoDepthStencil = TRUE;						//デプスバッファとステンシルバッファを作成
	d3dpp.AutoDepthStencilFormat = D3DFMT_D16;					//デプスバッファとして16bitを使う
	d3dpp.Windowed = bWindow;									//ウィンドモード
	d3dpp.FullScreen_RefreshRateInHz = D3DPRESENT_RATE_DEFAULT;	//リフレッシュレート
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;	//インターバル

	//Direct3Dデバイスの生成(まずはハードウェアで頂点処理)
	if (FAILED(m_pD3D->CreateDevice(
		D3DADAPTER_DEFAULT,
		D3DDEVTYPE_HAL,
		hWnd,
		D3DCREATE_HARDWARE_VERTEXPROCESSING,
		&d3dpp,
		&m_pD3DDevice)))
	{// 失敗したらソフトウェアで頂点処理して再試行
		if (FAILED(m_pD3D->CreateDevice(
			D3DADAPTER_DEFAULT,
			D3DDEVTYPE_HAL,
			hWnd,
			D3DCREATE_SOFTWARE_VERTEXPROCESSING,
			&d3dpp,
			&m_pD3DDevice)))
		{// それでも失敗したらリファレンスデバイスで再試行
			if (FAILED(m_pD3D->CreateDevice(
				D3DADAPTER_DEFAULT,
				D3DDEVTYPE_REF,
				hWnd,
				D3DCREATE_SOFTWARE_VERTEXPROCESSING,
				&d3dpp,
				&m_pD3DDevice)))
			{
				return E_FAIL;
			}
		}

	}

	//レンダーステートの設定
	m_pD3DDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
	m_pD3DDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	m_pD3DDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	m_pD3DDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

	//サンプラーステートの設定
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

	//テクスチャステージステートの設定
	m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_CURRENT);

	LPDIRECT3DSURFACE9 pRenderDef, pZBuffDef;

	// レンダリングターゲット用テクスチャの設定
	m_pD3DDevice->CreateTexture(
		SCREEN_WIDTH,
		SCREEN_HEIGHT,
		1,
		D3DUSAGE_RENDERTARGET,
		D3DFMT_A8R8G8B8,
		D3DPOOL_DEFAULT,
		&m_pTextureMT,
		NULL);

	// テクスチャレンダリング用インターフェースの作成
	m_pTextureMT->GetSurfaceLevel(0, &m_pRenderMT);

	// テクスチャレンダリング用Zバッファ生成
	m_pD3DDevice->CreateDepthStencilSurface(
		SCREEN_WIDTH,
		SCREEN_HEIGHT,
		D3DFMT_D16,
		D3DMULTISAMPLE_NONE,
		0,
		true,
		&m_pZBuffMT,
		NULL);

	// レンダリングターゲット取得
	m_pD3DDevice->GetRenderTarget(0, &pRenderDef);

	// Zバッファ取得
	m_pD3DDevice->GetDepthStencilSurface(&pZBuffDef);

	// レンダリングテクスチャを生成したテクスチャに設定
	m_pD3DDevice->SetRenderTarget(0, m_pRenderMT);

	// ZBuffを生成したバッファに設定
	m_pD3DDevice->SetDepthStencilSurface(m_pZBuffMT);

	// レンダリングターゲット用テクスチャをクリア
	m_pD3DDevice->Clear(0, NULL, (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER), D3DCOLOR_RGBA(0, 0, 0, 0), 1.0f, 0);

	// レンダリングテクスチャを元に戻す
	m_pD3DDevice->SetRenderTarget(0, pRenderDef);

	// ZBuffを元に戻す
	m_pD3DDevice->SetDepthStencilSurface(pZBuffDef);

	// GetRenderTarget で取得したCOM参照を返す
	if (pRenderDef != NULL)
	{
		pRenderDef->Release();
	}

	// GetDepthStencilSurface で取得したCOM参照を返す
	if (pZBuffDef != NULL)
	{
		pZBuffDef->Release();
	}

	// テクスチャレンダリング用ビューポートの設定
	m_viewportMT.X = 0;
	m_viewportMT.Y = 0;
	m_viewportMT.Width = SCREEN_WIDTH;
	m_viewportMT.Height = SCREEN_HEIGHT;
	m_viewportMT.MinZ = 0.0f;
	m_viewportMT.MaxZ = 1.0f;

	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CRenderer::Uninit(void)
{
	// 全オブジェクトの終了処理(デバイスが有効な間に行う)
	CObject::ReleaseAll();

	// テクスチャレンダリング用のZバッファを破棄
	if (m_pZBuffMT != NULL)
	{
		m_pZBuffMT->Release();
		m_pZBuffMT = NULL;
	}

	// テクスチャレンダリング用のレンダリングターゲットを破棄
	if (m_pRenderMT != NULL)
	{
		m_pRenderMT->Release();
		m_pRenderMT = NULL;
	}

	// テクスチャレンダリング用のテクスチャを破棄
	if (m_pTextureMT != NULL)
	{
		m_pTextureMT->Release();
		m_pTextureMT = NULL;
	}

	//Direct3Dデバイスの破棄
	if (m_pD3DDevice != NULL)
	{
		m_pD3DDevice->Release();
		m_pD3DDevice = NULL;
	}

	//3Dオブジェクトの破棄
	if (m_pD3D != NULL)
	{
		m_pD3D->Release();
		m_pD3D = NULL;
	}
}

//==================================================================================
// 更新処理
//==================================================================================
void CRenderer::Update(void)
{
	// オブジェクトの更新
	CObject::UpdateAll();
}

//==================================================================================
// 描画処理
//==================================================================================
void CRenderer::Draw(void)
{
	//画面クリア(バックバッファとＺバッファのクリア)
	m_pD3DDevice->Clear(0, NULL, (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER), D3DCOLOR_RGBA(173, 216, 230, 255), 1.0f, 0);
		CManager* pManager = CManager::GetManager();
		CDebugProc* pDebugProc = pManager->GetDebugProc();
		LPDIRECT3DDEVICE9 pDevice = GetDevice();

	//描画開始
	if (SUCCEEDED(m_pD3DDevice->BeginScene()))
	{//描画開始が成功

		//--- レンダリングテクスチャ ---//
		LPDIRECT3DSURFACE9 pRenderDef, pZBuffDef;
		D3DVIEWPORT9 viewportDef;
		D3DXMATRIX mtxViewDef, mtxProjectionDef;
		CCamera* pCamera = pManager->GetCamera();

		pDevice->GetRenderTarget(0, &pRenderDef);
		pDevice->GetDepthStencilSurface(&pZBuffDef);
		pDevice->GetViewport(&viewportDef);
		pDevice->GetTransform(D3DTS_VIEW, &mtxViewDef);
		pDevice->GetTransform(D3DTS_PROJECTION, &mtxProjectionDef);

		ChangeTarget(
			pCamera->GetPosV(),
			pCamera->GetPosR(),
			pCamera->GetVecU());

		pDevice->Clear(0, NULL, (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER), D3DCOLOR_RGBA(0, 0, 0, 0), 1.0f, 0);

		// レンダリングテクスチャを元に戻す
		pDevice->SetRenderTarget(0, pRenderDef);

		// ZBuffを元に戻す
		pDevice->SetDepthStencilSurface(pZBuffDef);

		// ビューポートを元に戻す
		pDevice->SetViewport(&viewportDef);

	// GetRenderTarget で取得したCOM参照を返す
	if (pRenderDef != nullptr)
	{
		pRenderDef->Release();
	}

	// GetDepthStencilSurface で取得したCOM参照を返す
	if (pZBuffDef != nullptr)
	{
		pZBuffDef->Release();
	}

		// ドリフト後の加速中の、画面の周りのぼかしの強さ
		float fBlur = GetSpeedBlurRate();

		// ぼかすときは、3Dを一度テクスチャに描いてから、拡大して重ねて画面に描く (描く先が作れていなければぼかさない)
		if (fBlur > BLUR_MIN_RATE && m_pTextureMT != NULL && m_pRenderMT != NULL && m_pZBuffMT != NULL)
		{
			// 3Dをぼかして描く
			DrawSpeedBlur(fBlur);

			// UIはぼかさないよう、ぼかした画面の上に描く
			CObject::DrawAll(false, true);
		}
		else
		{
			// ポリゴン描画
			CObject::DrawAll();
		}

		// ポーズ中ならポーズメニューを描画(フェードより下に重ねる)
		if (pManager->GetPause() == true && pManager->GetPauseMenu() != nullptr)
		{
			pManager->GetPauseMenu()->Draw();
		}

		// フェード描画(ゲーム画面の上に重ねる)
		if (pManager->GetFade() != nullptr)
		{
			pManager->GetFade()->Draw();
		}

		// デバック表示描画(フェード中でも見えるように最後に描く)
		pDebugProc->Draw();

		//描画終了
		m_pD3DDevice->EndScene();
	}

	//バックバッファとフロントバッファの入れ替え
	m_pD3DDevice->Present(NULL, NULL, NULL, NULL);
}

//==================================================================================
// デバイスの取得
//==================================================================================
LPDIRECT3DDEVICE9 CRenderer::GetDevice(void)
{
	return m_pD3DDevice;
}

//==================================================================================
// レンダリングターゲットの設定
//==================================================================================
void CRenderer::ChangeTarget(D3DXVECTOR3 posV, D3DXVECTOR3 posR, D3DXVECTOR3 vecU)
{
	CManager* pManager = CManager::GetManager();
	CCamera* pCamera = pManager->GetCamera();
	D3DXMATRIX mtxview, mtxProjection;
	float fAspect;

	// レンダリングターゲットを生成したテクスチャに設定
	m_pD3DDevice->SetRenderTarget(0, m_pRenderMT);

	m_pD3DDevice->SetDepthStencilSurface(m_pZBuffMT);

	m_pD3DDevice->SetViewport(&m_viewportMT);

	//ビューマトリックスの初期化
	D3DXMatrixIdentity(&mtxview);

	D3DXVECTOR3 LposV = pCamera->GetPosV();
	D3DXVECTOR3 LposR = pCamera->GetPosR();
	D3DXVECTOR3 LvecU = pCamera->GetVecU();

	//ビューマトリックスの作成
	D3DXMatrixLookAtLH(&mtxview,
		&LposV,
		&LposR,
		&LvecU);

	//ビューマトリックスの設定
	m_pD3DDevice->SetTransform(D3DTS_VIEW, &mtxview);

	//プロジェクションマトリックスの初期化
	D3DXMatrixIdentity(&mtxProjection);

	//プロジェクションマトリックスを作成
	fAspect = (float)m_viewportMT.Width / (float)m_viewportMT.Height;
	D3DXMatrixPerspectiveFovLH(&mtxProjection,
		D3DXToRadian(45.0f),							//視野角
		fAspect,										//アスペクト比
		10.0f,											//Z値の最小値
		10000.0f);										//Z値の最大値

	//プロジェクションマトリックスの設定
	m_pD3DDevice->SetTransform(D3DTS_PROJECTION, &mtxProjection);
}

//==================================================================================
// ゲームの更新停止
//==================================================================================
void CRenderer::GameStop(void)
{
	m_bGameStop ^= true;
}

//==================================================================================
// 加速中のぼかしに使う頂点を設定 (fX, fY:画面の角の向き(-1か1) / fScale:画面に対する大きさ / fZoom:画面の拡大率)
//==================================================================================
static void SetBlurVertex(VERTEX_2D* pVtx, float fX, float fY, float fScale, float fZoom, int nAlpha)
{
	// 画面の中心から角の向きへ、大きさの分だけ離した位置 (ピクセルの中心に合わせて0.5ずらす)
	pVtx->pos.x = (float)SCREEN_WIDTH * 0.5f * (1.0f + fX * fScale) - 0.5f;
	pVtx->pos.y = (float)SCREEN_HEIGHT * 0.5f * (1.0f + fY * fScale) - 0.5f;
	pVtx->pos.z = 0.0f;
	pVtx->rhw = 1.0f;

	// 色は変えず、濃さだけ決める
	pVtx->col = D3DCOLOR_RGBA(255, 255, 255, nAlpha);

	// 拡大率の分だけ中心寄りの場所を貼ると、画面が中心から外へ引き伸ばされる
	pVtx->tex.x = 0.5f + 0.5f * fX * fScale / fZoom;
	pVtx->tex.y = 0.5f + 0.5f * fY * fScale / fZoom;
}

//==================================================================================
// ドリフト後の加速中の、画面のぼかしの強さ (プレイヤーがいなければ0)
//==================================================================================
float CRenderer::GetSpeedBlurRate(void)
{
	CScene* pScene = CManager::GetManager()->GetScene();

	// シーンが無ければぼかさない
	if (pScene == nullptr)
	{
		return 0.0f;
	}

	CPlayer* pPlayer = pScene->GetPlayer();

	// プレイヤーがいないシーン (タイトルなど) ではぼかさない
	if (pPlayer == nullptr)
	{
		return 0.0f;
	}

	// 加速が残っている割合をそのままぼかしの強さにする
	return pPlayer->GetBoostRate();
}

//==================================================================================
// 3Dを、画面の周りがぼやけるように描く (中心から外へ拡大した画面を何枚か重ねる)
//==================================================================================
void CRenderer::DrawSpeedBlur(float fRate)
{
	LPDIRECT3DSURFACE9 pRenderDef = NULL, pZBuffDef = NULL;
	D3DVIEWPORT9 viewportDef;

	//--- 3Dをテクスチャに描く ---//
	// 今の描く先 (画面) を覚えておく
	m_pD3DDevice->GetRenderTarget(0, &pRenderDef);
	m_pD3DDevice->GetDepthStencilSurface(&pZBuffDef);
	m_pD3DDevice->GetViewport(&viewportDef);

	// 描く先をテクスチャにして、画面と同じ空の色で消す
	m_pD3DDevice->SetRenderTarget(0, m_pRenderMT);
	m_pD3DDevice->SetDepthStencilSurface(m_pZBuffMT);
	m_pD3DDevice->SetViewport(&m_viewportMT);
	m_pD3DDevice->Clear(0, NULL, (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER), D3DCOLOR_RGBA(173, 216, 230, 255), 1.0f, 0);

	// 3Dだけ描く (UIは後で、ぼかさずに描く)
	CObject::DrawAll(true, false);

	// 描く先を画面に戻す
	m_pD3DDevice->SetRenderTarget(0, pRenderDef);
	m_pD3DDevice->SetDepthStencilSurface(pZBuffDef);
	m_pD3DDevice->SetViewport(&viewportDef);

	// GetRenderTarget で取得したCOM参照を返す
	if (pRenderDef != NULL)
	{
		pRenderDef->Release();
	}

	// GetDepthStencilSurface で取得したCOM参照を返す
	if (pZBuffDef != NULL)
	{
		pZBuffDef->Release();
	}

	//--- テクスチャを画面に貼る ---//
	// 変える設定を、後で戻せるように覚えておく
	DWORD dwZEnable, dwAlphaBlend, dwCullMode, dwAlphaOp, dwAddressU, dwAddressV;
	m_pD3DDevice->GetRenderState(D3DRS_ZENABLE, &dwZEnable);
	m_pD3DDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &dwAlphaBlend);
	m_pD3DDevice->GetRenderState(D3DRS_CULLMODE, &dwCullMode);
	m_pD3DDevice->GetTextureStageState(0, D3DTSS_ALPHAOP, &dwAlphaOp);
	m_pD3DDevice->GetSamplerState(0, D3DSAMP_ADDRESSU, &dwAddressU);
	m_pD3DDevice->GetSamplerState(0, D3DSAMP_ADDRESSV, &dwAddressV);

	// 奥行きは使わず、裏表も気にせず描く。濃さは頂点の色だけで決め、画面の端は反対側を貼らないよう止める
	m_pD3DDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	m_pD3DDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

	// 3Dを描いたテクスチャを、2Dの頂点で貼る
	m_pD3DDevice->SetTexture(0, m_pTextureMT);
	m_pD3DDevice->SetFVF(FVF_VERTEX_2D);

	// 元の画面をそのまま描く (透けないよう、混ぜずに上書きする)
	VERTEX_2D aBase[4];
	SetBlurVertex(&aBase[0], -1.0f, -1.0f, 1.0f, 1.0f, 255);
	SetBlurVertex(&aBase[1], 1.0f, -1.0f, 1.0f, 1.0f, 255);
	SetBlurVertex(&aBase[2], -1.0f, 1.0f, 1.0f, 1.0f, 255);
	SetBlurVertex(&aBase[3], 1.0f, 1.0f, 1.0f, 1.0f, 255);
	m_pD3DDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	m_pD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, aBase, sizeof(VERTEX_2D));

	// 拡大した画面を、中心を空けた枠の形で重ねる (中心は透明、外側ほど濃くして、周りだけぼかす)
	m_pD3DDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);

	for (int nCnt = 1; nCnt <= BLUR_NUM; nCnt++)
	{
		// 後に重ねるほど大きく拡大する
		float fZoom = 1.0f + BLUR_ZOOM * fRate * (float)nCnt;

		// n枚目を 1/(n+1) の濃さで重ねると、重ねた全部がほぼ同じ割合で混ざる
		int nAlpha = (int)(255.0f * BLUR_ALPHA * fRate / (float)(nCnt + 1));

		// 外側の角と内側の角を交互に並べ、左上→右上→右下→左下→左上と一周させる
		VERTEX_2D aRing[10];
		const float aCornerX[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
		const float aCornerY[4] = { -1.0f, -1.0f, 1.0f, 1.0f };

		for (int nCorner = 0; nCorner < 5; nCorner++)
		{
			int nIdx = nCorner % 4;		// 最後は最初の角に戻る

			SetBlurVertex(&aRing[nCorner * 2], aCornerX[nIdx], aCornerY[nIdx], 1.0f, fZoom, nAlpha);			// 外側 (濃い)
			SetBlurVertex(&aRing[nCorner * 2 + 1], aCornerX[nIdx], aCornerY[nIdx], BLUR_INNER, fZoom, 0);		// 内側 (透明)
		}

		// 枠を描く
		m_pD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 8, aRing, sizeof(VERTEX_2D));
	}

	// テクスチャを外して、変えた設定を元に戻す
	m_pD3DDevice->SetTexture(0, NULL);
	m_pD3DDevice->SetRenderState(D3DRS_ZENABLE, dwZEnable);
	m_pD3DDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, dwAlphaBlend);
	m_pD3DDevice->SetRenderState(D3DRS_CULLMODE, dwCullMode);
	m_pD3DDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, dwAlphaOp);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, dwAddressU);
	m_pD3DDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, dwAddressV);
}