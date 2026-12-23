//==================================================================================
//
//  パーティクル [particle.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _PARTICLE_H_
#define _PARTICLE_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"
#include <vector>

using namespace std; // std:: を省略

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CEffect;

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CParticle :public CObject
{
public:
	CParticle();
	~CParticle();

	static CParticle* Create(D3DXVECTOR3* pos, float fWidth, float fHeight, D3DXCOLOR col, D3DXCOLOR colcorrection, int nLife, int texadress = 0);
	HRESULT Init();
	HRESULT Init(D3DXVECTOR3* pos, float fWidth, float fHeight, D3DXCOLOR col, D3DXCOLOR colcorrection, int nLife, int texadress = 0);
	void Uninit();
	void Update();
	void Draw();

	//--- 出し方の設定 (Create後に必要なものだけ呼ぶ) ---//
	void SetEmit(bool bEmit) { m_bEmit = bEmit; }								// 新しく出すか (止めても出ている粒は寿命まで残る)
	bool GetEmit(void) { return m_bEmit; }
	void SetEmitNum(int nNum) { m_nEmitNum = nNum; }							// 1フレームに出す数
	void SetColor(D3DXCOLOR col) { m_col = col; }								// これから出す粒の色
	void SetLifeFrame(int nFrame);												// 粒の寿命 (フレーム単位)
	void SetSpeed(float fSpeed) { m_fSpeed = fSpeed; }							// 飛び散る速さ (各軸 -fSpeed～fSpeed)
	void SetUpOnly(bool bUpOnly) { m_bUpOnly = bUpOnly; }						// 上方向にだけ飛ばすか
	void SetBaseMove(D3DXVECTOR3 move) { m_baseMove = move; }					// 全ての粒に足す移動量 (流れる向き)
	void SetOffset(D3DXVECTOR3 offset) { m_offset = offset; }					// 出す位置のずれ
	void SetGravity(float fGravity) { m_fGravity = fGravity; }					// 粒にかかる重力
	void SetShrink(bool bShrink) { m_bShrink = bShrink; }						// 寿命に合わせて小さくするか
	void SetStretch(float fStretch) { m_fStretch = fStretch; }					// 進む向きに伸ばす割合 (移動量に掛ける、0で伸ばさない)
	void SetRandom(float fRandom) { m_fRandom = fRandom; }						// 速さ・大きさ・寿命のばらつき (0.0～1.0、0で全部同じ)

private:
	void Emit(void);
	static float RandomRange(float fMin, float fMax);

	vector<CEffect*> m_vpEffect;			// 出している粒へのポインタ
	D3DXVECTOR3* m_ppos;					// パーティクルの主の位置へのポインタ
	float m_fWidth;							// 幅
	float m_fHeight;						// 高さ
	D3DXCOLOR m_col;						// 粒の出始めの色
	D3DXCOLOR m_cCorrection;				// 寿命までに変わる色の量
	int m_nEffectlife;						// 粒の寿命 (フレーム)
	int m_nTexIdx;							// テクスチャインデックス
	bool m_bEmit;							// 新しく粒を出すか
	int m_nEmitNum;							// 1フレームに出す数
	float m_fSpeed;							// 飛び散る速さ
	bool m_bUpOnly;							// 上方向にだけ飛ばすか
	D3DXVECTOR3 m_baseMove;					// 全ての粒に足す移動量
	D3DXVECTOR3 m_offset;					// 出す位置のずれ
	float m_fGravity;						// 粒にかかる重力
	bool m_bShrink;							// 寿命に合わせて小さくするか
	float m_fStretch;						// 進む向きに伸ばす割合
	float m_fRandom;						// 速さ・大きさ・寿命のばらつき
};

#endif // !_PARTICLE_H_
