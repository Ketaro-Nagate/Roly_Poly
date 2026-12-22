//==================================================================================
//
//  レンダリング処理 [renderer.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _RENDERER_H_
#define _RENDERER_H_

#include "main.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CRenderer
{
public:
	CRenderer();
	~CRenderer();

	HRESULT Init(HWND hWnd, BOOL bWindow);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	LPDIRECT3DDEVICE9 GetDevice(void);

	void ChangeTarget(D3DXVECTOR3 posV, D3DXVECTOR3 posR, D3DXVECTOR3 vecU);
	LPDIRECT3DTEXTURE9 GetTextureMT(void) { return m_pTextureMT; }

	void GameStop(void);

	float GetSpeedBlurRate(void);			// ドリフト後の加速中の、画面のぼかしの強さ
	void DrawSpeedBlur(float fRate);		// 3Dを、画面の周りがぼやけるように描く

private:
	LPDIRECT3D9	m_pD3D ;					//Direct3Dオブジェクトへのポインタ
	LPDIRECT3DDEVICE9 m_pD3DDevice;			//Direct3Dデバイスへのポインタ

	LPDIRECT3DTEXTURE9 m_pTextureMT;		// レンダリングターゲット用テクスチャ
	LPDIRECT3DSURFACE9 m_pRenderMT;			// テクスチャレンダリング用インターフェース
	LPDIRECT3DSURFACE9 m_pZBuffMT;			// テクスチャレンダリング用バッファ
	D3DVIEWPORT9 m_viewportMT;				// テクスチャレンダリング用ビューポート

	bool m_bGameStop;							// ゲームを更新中か
};

#endif // !_RENDERER_H_
