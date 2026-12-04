//==================================================================================
//
//  3Dオブジェクト（当たり判定付き）
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "CObject3D_Hit.h"
#include "manager.h"
#include "renderer.h"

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
	// 初期化済みの当たり判定付き3Dオブジェクトを生成する。
	CObject3D_Hit* pObject = new CObject3D_Hit;

	// 初期化に失敗したオブジェクトは登録リストから解放予約する。
	if (pObject->Init(pos, rot, size, pTexture) != S_OK)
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
	// 回転角が全て0度のときに地面と平行になるよう、XZ平面の四角形を作る。
	// 描画面と判定形状を平面として揃えるため、Y方向の厚みは0にする。
	const D3DXVECTOR3 planeSize(size.x, 0.0f, size.z);
	const HRESULT result = CObject3D::Init(pos, planeSize, pTexture, 1.0f);

	// 頂点の生成に成功した場合だけ、描画用の回転を設定する。
	if (result != S_OK)
	{
		return result;
	}

	// X/Y/Z回転を親クラスのワールド行列へ設定する。
	SetRot(rot);
	return S_OK;
}

//==================================================================================
// 終了処理
//==================================================================================
void CObject3D_Hit::Uninit(void)
{
	// 頂点バッファの破棄とオブジェクト管理リストからの解放予約を親クラスに任せる。
	CObject3D::Uninit();
}

//==================================================================================
// 更新処理
//==================================================================================
void CObject3D_Hit::Update(void)
{
	// このクラスでは毎フレーム更新する状態を持たない。
}

//==================================================================================
// 描画処理
//==================================================================================
void CObject3D_Hit::Draw(void)
{
	CManager* pManager = CManager::GetManager();
	CRenderer* pRenderer = pManager->GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();
	const D3DXCOLOR color = GetColor();
	DWORD previousZWrite = TRUE;

	// 半透明の四角形が後ろの物体へ深度を書き込まないようにする。
	if (color.a < 1.0f)
	{
		pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &previousZWrite);
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	}

	// 親クラスのワールド行列で四角形を描画する。
	CObject3D::Draw();

	// 描画前の深度書き込み状態へ戻す。
	if (color.a < 1.0f)
	{
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, previousZWrite);
	}
}

//==================================================================================
// 球と回転付きボックスの交差判定
//==================================================================================
bool CObject3D_Hit::IntersectsSphere(const D3DXVECTOR3 center, const float radius)
{
	// 未初期化のオブジェクトや負の半径では交差判定を行わない。
	if (IsDead() || radius < 0.0f)
	{
		return false;
	}

	const D3DXVECTOR3 objectPos = GetPosition();
	const D3DXVECTOR3 objectRot = GetRotation();
	const D3DXVECTOR3 objectSize = GetSize();

	// 描画と同じYaw/Pitch/Roll回転行列を作り、球の中心をボックスのローカル座標へ戻す。
	D3DXMATRIX rotation;
	D3DXMATRIX inverseRotation;
	D3DXMatrixRotationYawPitchRoll(&rotation, objectRot.y, objectRot.x, objectRot.z);

	// 回転行列は直交行列なので転置行列を逆行列として使う。
	D3DXMatrixTranspose(&inverseRotation, &rotation);

	D3DXVECTOR3 offset = center - objectPos;
	D3DXVECTOR3 localCenter;
	// 回転を逆変換し、判定中心をボックス基準の座標へ変換する。
	D3DXVec3TransformCoord(&localCenter, &offset, &inverseRotation);

	const float halfX = fabsf(objectSize.x) * 0.5f;
	const float halfY = fabsf(objectSize.y) * 0.5f;
	const float halfZ = fabsf(objectSize.z) * 0.5f;

	// ローカルボックス上で球中心に最も近い点を求める。
	const float closestX = (localCenter.x < -halfX) ? -halfX : ((localCenter.x > halfX) ? halfX : localCenter.x);
	const float closestY = (localCenter.y < -halfY) ? -halfY : ((localCenter.y > halfY) ? halfY : localCenter.y);
	const float closestZ = (localCenter.z < -halfZ) ? -halfZ : ((localCenter.z > halfZ) ? halfZ : localCenter.z);

	const float deltaX = localCenter.x - closestX;
	const float deltaY = localCenter.y - closestY;
	const float deltaZ = localCenter.z - closestZ;
	const float distanceSquared = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
	const float radiusSquared = radius * radius;

	// 最短距離が球の半径以下なら、球と回転付きボックスが交差している。
	return distanceSquared <= radiusSquared;
}
