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
	m_sizeHit = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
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
	// 描画は厚み0の板にするが、判定には指定された厚みを残しておく
	const D3DXVECTOR3 sizePlane(size.x, 0.0f, size.z);
	m_sizeHit = size;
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
bool CObject3D_Hit::IntersectsSphere(const D3DXVECTOR3 center, const float fRadius, D3DXVECTOR3* pPush)
{
	// 破棄予約済みのオブジェクトや負の半径では交差判定を行わない
	if (IsDead() || fRadius < 0.0f)
	{
		return false;
	}

	const D3DXVECTOR3 pos = GetPosition();		// ボックスの中心
	const D3DXVECTOR3 rot = GetRotation();		// ボックスの回転
	const D3DXVECTOR3 size = m_sizeHit;			// ボックスの大きさ（判定用の厚みを含む）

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

	const D3DXVECTOR3 diff = centerLocal - closest;		// 最近接点から球の中心までの差
	const float fDistSq = D3DXVec3LengthSq(&diff);		// 最近接点との距離の二乗

	// 最短距離が球の半径より遠ければ、球と回転付きボックスは交差していない
	if (fDistSq > fRadius * fRadius)
	{
		return false;
	}

	// 押し出し量が要らなければ、交差したことだけ返す
	if (pPush == nullptr)
	{
		return true;
	}

	D3DXVECTOR3 pushLocal(0.0f, 0.0f, 0.0f);	// ローカル座標での押し出し量

	// 中心が箱の外にあるときは、最近接点から半径ぶん離す
	if (fDistSq > 0.000001f)
	{
		const float fDist = sqrtf(fDistSq);
		pushLocal = diff * ((fRadius - fDist) / fDist);
	}
	// 中心が箱の中にあるときは、いちばん浅い面の外へ出す
	else
	{
		const float fDepthX = fabsf(size.x) * 0.5f - fabsf(centerLocal.x);	// X面までの深さ
		const float fDepthY = fabsf(size.y) * 0.5f - fabsf(centerLocal.y);	// Y面までの深さ
		const float fDepthZ = fabsf(size.z) * 0.5f - fabsf(centerLocal.z);	// Z面までの深さ

		// 最も浅い軸を選び、中心がいる側の面の外へ半径ぶん出す
		if (fDepthX <= fDepthY && fDepthX <= fDepthZ)
		{
			pushLocal.x = (centerLocal.x >= 0.0f ? 1.0f : -1.0f) * (fDepthX + fRadius);
		}
		else if (fDepthY <= fDepthZ)
		{
			pushLocal.y = (centerLocal.y >= 0.0f ? 1.0f : -1.0f) * (fDepthY + fRadius);
		}
		else
		{
			pushLocal.z = (centerLocal.z >= 0.0f ? 1.0f : -1.0f) * (fDepthZ + fRadius);
		}
	}

	// 回転を元に戻して、ワールドの向きの押し出し量にする（位置は足さないので Normal を使う）
	D3DXVec3TransformNormal(pPush, &pushLocal, &mtxRot);
	return true;
}

//==================================================================================
// XZ平面上で、回転付き矩形どうしの交差判定（分離軸判定）
// 相手の矩形は中心から辺までの距離とY回転で指定する。自分のX/Z回転は無視する
//==================================================================================
bool CObject3D_Hit::IntersectsRectXZ(const D3DXVECTOR3 center, const float fHalfX, const float fHalfZ, const float fRotY)
{
	// 破棄予約済みのオブジェクトでは交差判定を行わない
	if (IsDead())
	{
		return false;
	}

	const D3DXVECTOR3 pos = GetPosition();		// 自分の中心
	const float fRotSelf = GetRotation().y;		// 自分のY回転

	// 両方の矩形のローカルX軸・Z軸を、D3DXMatrixRotationY と同じ向きで求める
	const D3DXVECTOR2 aAxis[4] =
	{
		D3DXVECTOR2(cosf(fRotSelf), -sinf(fRotSelf)),	// 自分のX軸
		D3DXVECTOR2(sinf(fRotSelf), cosf(fRotSelf)),	// 自分のZ軸
		D3DXVECTOR2(cosf(fRotY), -sinf(fRotY)),			// 相手のX軸
		D3DXVECTOR2(sinf(fRotY), cosf(fRotY)),			// 相手のZ軸
	};

	const float fHalfSelfX = fabsf(m_sizeHit.x) * 0.5f;			// 自分の半幅
	const float fHalfSelfZ = fabsf(m_sizeHit.z) * 0.5f;			// 自分の半奥行き
	const float fHalfOtherX = fabsf(fHalfX);					// 相手の半幅
	const float fHalfOtherZ = fabsf(fHalfZ);					// 相手の半奥行き
	const D3DXVECTOR2 diff(center.x - pos.x, center.z - pos.z);	// 中心どうしの差

	// 4本の軸それぞれに投影して、離れている軸がないか調べる
	for (int nCnt = 0; nCnt < 4; nCnt++)
	{
		const D3DXVECTOR2& axis = aAxis[nCnt];

		// 軸に投影したときの、それぞれの矩形の半分の長さ
		const float fRadSelf = fHalfSelfX * fabsf(D3DXVec2Dot(&aAxis[0], &axis)) + fHalfSelfZ * fabsf(D3DXVec2Dot(&aAxis[1], &axis));
		const float fRadOther = fHalfOtherX * fabsf(D3DXVec2Dot(&aAxis[2], &axis)) + fHalfOtherZ * fabsf(D3DXVec2Dot(&aAxis[3], &axis));

		// 中心間の距離が半分の長さの合計より大きければ、この軸で離れている
		if (fabsf(D3DXVec2Dot(&diff, &axis)) > fRadSelf + fRadOther)
		{
			return false;
		}
	}

	// どの軸でも離れていなければ重なっている
	return true;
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
