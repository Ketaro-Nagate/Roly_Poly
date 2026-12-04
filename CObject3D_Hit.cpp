//==================================================================================
//
//  当たり判定付き3Dオブジェクト [CObject3D_Hit.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "CObject3D_Hit.h"
#include "manager.h"
#include "renderer.h"

//**********************************************************************************
// プロトタイプ宣言
//**********************************************************************************
static float ClampHalf(const float fValue, const float fHalf);

//==================================================================================
// コンストラクタ
//==================================================================================
CObject3D_Hit::CObject3D_Hit()
{
}

//==================================================================================
// デストラクタ
//==================================================================================
CObject3D_Hit::~CObject3D_Hit()
{
}

//==================================================================================
// 生成
//==================================================================================
CObject3D_Hit* CObject3D_Hit::Create(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot, const D3DXVECTOR3 size, const LPDIRECT3DTEXTURE9 pTexture)
{
	// 当たり判定付き3Dオブジェクトを生成する
	CObject3D_Hit* pObject = new CObject3D_Hit;

	// 初期化に失敗したオブジェクトは登録リストから解放予約する
	if (FAILED(pObject->Init(pos, rot, size, pTexture)))
	{
		pObject->Uninit();
		return nullptr;
	}

	return pObject;
}

//==================================================================================
// 初期化処理
//==================================================================================
HRESULT CObject3D_Hit::Init(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot, const D3DXVECTOR3 size, const LPDIRECT3DTEXTURE9 pTexture)
{
	// 回転角が全て0度のときに地面と平行になるよう、XZ平面の四角形を作る
	// 描画面と判定形状を平面として揃えるため、Y方向の厚みは0にする
	const D3DXVECTOR3 sizePlane(size.x, 0.0f, size.z);
	const HRESULT hr = CObject3D::Init(pos, sizePlane, pTexture, 1.0f);

	// 頂点の生成に失敗したら、回転を設定せずに終了する
	if (FAILED(hr))
	{
		return hr;
	}

	// X/Y/Z回転を親クラスのワールド行列へ設定する
	SetRot(rot);

	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CObject3D_Hit::Uninit(void)
{
	// 頂点バッファの破棄とオブジェクト管理リストからの解放予約を親クラスに任せる
	CObject3D::Uninit();
}

//==================================================================================
// 更新処理
//==================================================================================
void CObject3D_Hit::Update(void)
{
	// このクラスでは毎フレーム更新する状態を持たない
}

//==================================================================================
// 描画処理
//==================================================================================
void CObject3D_Hit::Draw(void)
{
	LPDIRECT3DDEVICE9 pDevice = CManager::GetManager()->GetRenderer()->GetDevice();	// デバイスへのポインタ
	const bool bTranslucent = (GetColor().a < 1.0f);									// 半透明か
	DWORD dwZWriteOld = TRUE;															// 描画前の深度書き込み状態

	// 半透明の四角形が後ろの物体へ深度を書き込まないようにする
	if (bTranslucent)
	{
		pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &dwZWriteOld);
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	}

	// 親クラスのワールド行列で四角形を描画する
	CObject3D::Draw();

	// 深度書き込みを止めていたら、描画前の状態へ戻す
	if (bTranslucent)
	{
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, dwZWriteOld);
	}
}

//==================================================================================
// 球と回転付きボックスの交差判定
//==================================================================================
bool CObject3D_Hit::IntersectsSphere(const D3DXVECTOR3 center, const float fRadius)
{
	// 破棄予約済みのオブジェクトや負の半径では交差判定を行わない
	if (IsDead() || fRadius < 0.0f)
	{
		return false;
	}

	const D3DXVECTOR3 pos = GetPosition();		// ボックスの中心
	const D3DXVECTOR3 rot = GetRotation();		// ボックスの回転
	const D3DXVECTOR3 size = GetSize();			// ボックスの大きさ

	// 描画と同じYaw/Pitch/Roll回転行列を作る
	D3DXMATRIX mtxRot;
	D3DXMATRIX mtxRotInv;
	D3DXMatrixRotationYawPitchRoll(&mtxRot, rot.y, rot.x, rot.z);

	// 回転行列は直交行列なので、転置行列を逆行列として使う
	D3DXMatrixTranspose(&mtxRotInv, &mtxRot);

	// 回転を逆変換し、球の中心をボックス基準のローカル座標へ変換する
	const D3DXVECTOR3 offset = center - pos;
	D3DXVECTOR3 centerLocal;
	D3DXVec3TransformCoord(&centerLocal, &offset, &mtxRotInv);

	// ローカルボックス上で球の中心に最も近い点を求める
	const D3DXVECTOR3 closest(
		ClampHalf(centerLocal.x, fabsf(size.x) * 0.5f),
		ClampHalf(centerLocal.y, fabsf(size.y) * 0.5f),
		ClampHalf(centerLocal.z, fabsf(size.z) * 0.5f));

	// 最短距離が球の半径以下なら、球と回転付きボックスが交差している
	const D3DXVECTOR3 diff = centerLocal - closest;
	return D3DXVec3LengthSq(&diff) <= fRadius * fRadius;
}

//==================================================================================
// 値を -fHalf ～ fHalf の範囲に収める
//==================================================================================
static float ClampHalf(const float fValue, const float fHalf)
{
	// 範囲の下限より小さければ下限にする
	if (fValue < -fHalf)
	{
		return -fHalf;
	}

	// 範囲の上限より大きければ上限にする
	if (fValue > fHalf)
	{
		return fHalf;
	}

	return fValue;
}
