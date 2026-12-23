//==================================================================================
//
//  花弁の飛び先の予測線 [petal_line.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _PETAL_LINE_H_
#define _PETAL_LINE_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"
#include <vector>

//**********************************************************************************
// クラス定義
//**********************************************************************************
// 渡された点を順番につないだ帯と、最後の点の足元の円を描く。
// 地形やモデルに隠れても見えるように、いつも手前に描く。
class CPetalLine :public CObject
{
public:
	CPetalLine();
	~CPetalLine();

	static CPetalLine* Create(void);
	HRESULT Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	bool IsTranslucent(void) { return true; }	// 半透明なので、不透明なものを全部描いたあとに描く

	void SetLine(const std::vector<D3DXVECTOR3>& vPoint, const std::vector<D3DXVECTOR3>& vItemPos, bool bLand, float fRadius);	// 線の点・アイテムの位置・着地の円を設定して表示する
	void Hide(void) { m_bShow = false; }		// 線を隠す

private:
	void DrawLine(LPDIRECT3DDEVICE9 pDevice);	// 軌道の帯を描く
	void DrawMark(LPDIRECT3DDEVICE9 pDevice);	// 着地する場所の円を描く
	void DrawItemMark(LPDIRECT3DDEVICE9 pDevice);	// アイテムを置く位置の印を描く

	std::vector<D3DXVECTOR3> m_vItemPos;	// アイテムを置く位置
	std::vector<D3DXVECTOR3> m_vPoint;	// 軌道の点 (プレイヤーの中心が通る位置)
	bool m_bShow;						// 表示するか
	bool m_bLand;						// 最後の点が着地した場所か
	float m_fRadius;					// プレイヤーの半径 (円の大きさと、足元の高さに使う)
};

#endif // !_PETAL_LINE_H_
