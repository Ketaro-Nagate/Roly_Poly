//==================================================================================
//
//  花弁オブジェクト (乗ってSPACEでバウンドする) [petal.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _PETAL_H_
#define _PETAL_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object_cube.h"

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CBillboard;

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define PETAL_BOUNCE_POWER	(80.0f)		// バウンドの強さの初期値 (設置で強さを決めなかったときに使う)

//**********************************************************************************
// クラス定義
//**********************************************************************************
// 横から見ると ／----＼ の形の当たり判定をもつ。モデルの回転(X・Y・Z)に合わせて判定も回る。
// 配置・削除・選択・保存は箱オブジェクトと同じ仕組みを使うため、CCubeObjectを継承する。
// 箱としてのサイズ(GetSize)は、斜面まで含めた足場全体の半幅・半奥行きになる。
class CPetal :public CCubeObject
{
public:
	CPetal();
	~CPetal();

	static CPetal* Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName, bool bAuto = false, float fPower = PETAL_BOUNCE_POWER);
	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 flatSize, D3DXVECTOR2 slope, const char* pFileName, bool bAuto = false, float fPower = PETAL_BOUNCE_POWER);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	void SetPower(float fPower) { m_fPower = fPower; }	// バウンドの強さを設定
	float GetPower(void) const { return m_fPower; }		// バウンドの強さを取得

	bool PetalCollision(D3DXVECTOR3* pos, D3DXVECTOR3 posold, float fRadius, bool* pOnFlat, bool* pStand);	// 花弁の面に当たる判定 (花弁の向きに合わせて判定する)

private:
	bool GetSurfaceHeight(float x, float z, float* pHeight, bool* pOnFlat);	// 花弁から見た位置での足場の高さを求める
	void UpdatePrompt(bool bShow);		// バウンドできることを知らせる表示の更新
	void ReleasePrompt(void);			// バウンドできることを知らせる表示の破棄
	D3DXVECTOR3 GetLaunchDirection(void);	// 飛ぶ方向を求める (モデルの上方向)
	D3DXMATRIX GetRotMatrix(void);		// 花弁の回転マトリックスを求める

	CBillboard* m_pPrompt;		// バウンドできることを知らせる表示 (SPACEの画像)
	float m_fPromptRate;		// 表示の出具合 (0.0 しまっている → 1.0 出きっている)

	D3DXVECTOR2 m_flatSize;		// 真ん中の平らな面の半幅X・半奥行きZ
	float m_fSlopeWidth;		// 斜面の横の長さ
	float m_fSlopeHeight;		// 斜面の高さ (平らな面の高さ)
	bool m_bRide;				// 前のフレームでプレイヤーが乗っていたか
	bool m_bAuto;				// 触れたら飛ぶか (falseなら真ん中でSPACEを押したら飛ぶ)
	float m_fPower;				// バウンドの強さ (飛ぶときの勢い。設置するときに花弁ごとに決める)
};

#endif // !_PETAL_H_
