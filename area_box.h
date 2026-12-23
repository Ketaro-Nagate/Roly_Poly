//==================================================================================
//
//  範囲を見せる箱 (削除・複数選択の範囲) [area_box.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _AREA_BOX_H_
#define _AREA_BOX_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "object.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
// 半透明の面と、いつも手前に見える枠線で箱を描く。回転はしない。
class CAreaBox :public CObject
{
public:
	CAreaBox();
	~CAreaBox();

	static CAreaBox* Create(void);
	HRESULT Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	bool IsTranslucent(void) { return true; }	// 半透明なので、不透明なものを全部描いたあとに描く

	void SetBox(D3DXVECTOR3 min, D3DXVECTOR3 max, D3DXCOLOR col) { m_min = min; m_max = max; m_col = col; m_bShow = true; }	// 箱の範囲と色を設定して表示する
	void Hide(void) { m_bShow = false; }		// 箱を隠す

private:
	D3DXVECTOR3 m_min;		// 箱の最小の位置
	D3DXVECTOR3 m_max;		// 箱の最大の位置
	D3DXCOLOR m_col;		// 箱の色 (透明度は面と枠線で決まっている)
	bool m_bShow;			// 表示するか
};

#endif // !_AREA_BOX_H_
