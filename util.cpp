//==================================================================================
//
// ユーティリティ [util.cpp]
// Author : Nagate
//
//==================================================================================
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "util.h"
#include <random>

//==================================================================================
// 角度補正
//==================================================================================
float RotCorrection(float rot)
{
	if (rot >= D3DX_PI)
	{
		rot -= D3DX_PI * 2.0f;
	}
	else if (rot <= -D3DX_PI)
	{
		rot += D3DX_PI * 2.0f;
	}

	return rot;
}

//==================================================================================
// 角度補正(vector3)
//==================================================================================
void RotCorrection(D3DXVECTOR3* rot)
{
	// ±3.14fを超える場合、補正をかける

	//--- X補正 ---//
	if (rot->x > D3DX_PI)
	{
		rot->x -= D3DX_PI * 2.0f;
	}
	else if (rot->x < -D3DX_PI)
	{
		rot->x += D3DX_PI * 2.0f;
	}
	
	//--- Y補正 ---//
	if (rot->y > D3DX_PI)
	{
		rot->y -= D3DX_PI * 2.0f;
	}
	else if (rot->y < -D3DX_PI)
	{
		rot->y += D3DX_PI * 2.0f;
	}

	//--- Z補正 ---//
	if (rot->z > D3DX_PI)
	{
		rot->z -= D3DX_PI * 2.0f;
	}
	else if (rot->z < -D3DX_PI)
	{
		rot->z += D3DX_PI * 2.0f;
	}
}

//==========================================================
//　角度の追従処理
//==========================================================
float RotFollow(float Dest, float Now, float speed)
{
	float Diff = Dest - Now;			// 修正目標と現在値の差

	if (Diff > D3DX_PI)					// Diffで回転の向きを決める
	{
		Diff = Diff - D3DX_PI * 2.0f;

		Now += Diff * speed;

		if (Now > D3DX_PI)
		{
			Now -= D3DX_PI * 2.0f;
		}
		else if (Now < -D3DX_PI)
		{
			Now += D3DX_PI * 2.0f;
		}
	}
	else if (Diff < -D3DX_PI)
	{
		Diff = Diff + D3DX_PI * 2.0f;

		Now += Diff * speed;

		if (Now > D3DX_PI)
		{
			Now -= D3DX_PI * 2.0f;
		}
		else if (Now < -D3DX_PI)
		{
			Now += D3DX_PI * 2.0f;
		}
	}
	else
	{
		Now += (Diff) * speed;
	}

	return Now;
}

//==========================================================
// 三角形の内側か判定
//==========================================================
bool InsideTriangle(const D3DXVECTOR3 pos, const D3DXVECTOR3* pVtx,const bool bLR)
{
	D3DXVECTOR3 vecLine[3];			// 壁
	D3DXVECTOR3 vectoPos[3];		// 壁 to pos
	float aAns[3];

	//--- ポリゴンの内側にいるか ---//
	vecLine[0] = pVtx[1] - pVtx[0];
	vecLine[1] = pVtx[2] - pVtx[1];
	vecLine[2] = pVtx[0] - pVtx[2];

	vectoPos[0] = pos - pVtx[0];
	vectoPos[1] = pos - pVtx[1];
	vectoPos[2] = pos - pVtx[2];

	for (int nCount = 0; nCount < 3; nCount++)
	{
		D3DXVec3Normalize(&vecLine[nCount], &vecLine[nCount]);
		D3DXVec3Normalize(&vectoPos[nCount], &vectoPos[nCount]);
	}

	aAns[0] = CrossProduct2D(vecLine[0], vectoPos[0]);
	aAns[1] = CrossProduct2D(vecLine[1], vectoPos[1]);
	aAns[2] = CrossProduct2D(vecLine[2], vectoPos[2]);

	// 内側にいる
	if (aAns[0] >= 0 && aAns[1] >= 0 && aAns[2] >= 0 && bLR == true)
	{
		return true;
	}
	else if(aAns[0] <= 0 && aAns[1] <= 0 && aAns[2] <= 0 && bLR == false)
	{
		return true;
	}

	return false;
}

//==========================================================
// 外積（2要素）
//==========================================================
float CrossProduct2D(const D3DXVECTOR3 vec2, const D3DXVECTOR3 vec1)
{
	return ((vec2.z * vec1.x) - (vec2.x * vec1.z));
}

//==================================================================================
// ３次元 ２点間のベクトル（正規化あり）
//==================================================================================
D3DXVECTOR3 VectorNormalize(D3DXVECTOR3 A, D3DXVECTOR3 B)
{
	D3DXVECTOR3 vec;
	float size;

	// 求めるベクトル
	vec = D3DXVECTOR3(
		A.x - B.x,
		A.y - B.y,
		A.z - B.z);

	// 大きさ
	size = sqrtf((vec.x * vec.x) +
		(vec.y * vec.y)+
		(vec.z * vec.z));

	// 大きさで割って１にする
	return D3DXVECTOR3(vec.x / size, vec.y / size, vec.z / size);
}

//==================================================================================
// ３次元 ベクトルの大きさ
//==================================================================================
float VectorSize(D3DXVECTOR3 vec)
{
	float size = (sqrtf(vec.x * vec.x),
		sqrtf(vec.y * vec.y),
		sqrtf(vec.z * vec.z));

	return size;
}

//==================================================================================
// ３次元 ベクトル正規化
//==================================================================================
D3DXVECTOR3 VectorNormalize(D3DXVECTOR3 vec)
{
	float size = sqrtf((vec.x * vec.x)
		+ (vec.y * vec.y)
		+ (vec.z * vec.z));

	if (size != 0.0f)
	{// ０で割るのを防ぐ
		// 大きさで割って１にする
		return D3DXVECTOR3((vec.x / size), (vec.y / size), (vec.z / size));
	}
	else
	{
		return NULL_D3DXVECTOR3;
	}
}

//==================================================================================
// ベクトルの外積
//==================================================================================
D3DXVECTOR3 CrossProduct(D3DXVECTOR3 vectorA, D3DXVECTOR3 vectorB)
{
	return D3DXVECTOR3(
		vectorA.y * vectorB.z - vectorA.z * vectorB.y,
		vectorA.z * vectorB.x - vectorA.x * vectorB.z,
		vectorA.x * vectorB.y - vectorA.y * vectorB.z
	);
}

//==================================================================================
// ランダムな値を生成
//==================================================================================
D3DXVECTOR3 Random3D(int Min, int Max)
{
	// シードを取得
	std::random_device seed_gen;
	// 疑似乱数エンジンを初期化
	std::mt19937 engine(seed_gen());
	// 生成する分布を定義
	std::uniform_int_distribution<int> dist(Min, Max);

	D3DXVECTOR3 Rand;
	Rand.x = dist(engine);
	Rand.y = dist(engine);
	Rand.z = dist(engine);

	return Rand;
}

//==================================================================================
// 球どうしの交差判定
//==================================================================================
bool IntersectSphere(const D3DXVECTOR3 posA, const float fRadiusA, const D3DXVECTOR3 posB, const float fRadiusB)
{
	const D3DXVECTOR3 diff = posA - posB;		// 中心どうしの差
	const float fRange = fRadiusA + fRadiusB;	// 当たる距離

	// 平方根を使わずに、距離の二乗と当たる距離の二乗で比べる
	return D3DXVec3LengthSq(&diff) <= fRange * fRange;
}

//==================================================================================
// 球を相手の球の外へ押し出す
//==================================================================================
bool PushOutSphere(D3DXVECTOR3* pPos, const float fRadius, const D3DXVECTOR3 center, const float fRadiusTarget)
{
	// 押し出す位置がなければ何もしない
	if (pPos == nullptr)
	{
		return false;
	}

	// 球どうしが離れていれば押し出さない
	if (!IntersectSphere(*pPos, fRadius, center, fRadiusTarget))
	{
		return false;
	}

	D3DXVECTOR3 dir = *pPos - center;					// 相手の中心から押し出す向き
	const float fLength = D3DXVec3Length(&dir);			// 中心どうしの距離

	// 中心が重なって向きが決まらないときは、真上へ押し出す
	if (fLength <= 0.0001f)
	{
		dir = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	}
	else
	{
		dir /= fLength;
	}

	// 相手の表面に接する位置まで押し出す
	*pPos = center + dir * (fRadius + fRadiusTarget);
	return true;
}

//==================================================================================
// 回転付きのXZ矩形から円を押し出す量を求める
// 矩形はY軸回転のみ（D3DXMatrixRotationY と同じ向き）、大きさは中心から辺までの距離
// pLink を渡すと、隣の物体に隠れている角では角ではなく面として押し出す
//==================================================================================
bool PushCircleOutOfRectXZ(const D3DXVECTOR3 rectPos, const float fRotY, const float fHalfX, const float fHalfZ,
	const D3DXVECTOR3 circlePos, const float fRadius, D3DXVECTOR3* pPush, const RECT_CORNER_LINK* pLink)
{
	const float halfX = (fHalfX < 0.0f) ? -fHalfX : fHalfX;		// 矩形の中心からX方向の端までの距離
	const float halfZ = (fHalfZ < 0.0f) ? -fHalfZ : fHalfZ;		// 矩形の中心からZ方向の端までの距離
	const float cosY = cosf(fRotY);								// Y軸回転角のコサイン
	const float sinY = sinf(fRotY);								// Y軸回転角のサイン

	//--- 円の中心位置を、矩形の回転に合わせてローカル座標へ変換する ---//
	const float offsetX = circlePos.x - rectPos.x;				// 矩形の中心から円の中心までのX距離
	const float offsetZ = circlePos.z - rectPos.z;				// 矩形の中心から円の中心までのZ距離
	const float localX = offsetX * cosY - offsetZ * sinY;		// 矩形基準に変換した円の中心のX座標
	const float localZ = offsetX * sinY + offsetZ * cosY;		// 矩形基準に変換した円の中心のZ座標

	// ローカル座標上の矩形を回転なしとして、円の中心に最も近い点を求める
	float closestX = localX;						// 円の中心に最も近い点のX座標
	float closestZ = localZ;						// 円の中心に最も近い点のZ座標
	if (closestX < -halfX) closestX = -halfX;
	if (closestX > halfX) closestX = halfX;
	if (closestZ < -halfZ) closestZ = -halfZ;
	if (closestZ > halfZ) closestZ = halfZ;

	const float dx = localX - closestX;				// 最近点から円の中心までのX距離
	const float dz = localZ - closestZ;				// 最近点から円の中心までのZ距離
	const float distSq = dx * dx + dz * dz;			// 最近点との距離の二乗
	const float rangeSq = fRadius * fRadius;		// 円の半径の二乗

	// 最近点が半径より遠ければ重なっていない
	if (distSq > rangeSq)
	{
		return false;
	}

	// 押し出し量が要らなければ、重なったことだけ返す
	if (pPush == nullptr)
	{
		return true;
	}

	float correctionX = 0.0f;						// X方向の押し出し量
	float correctionZ = 0.0f;						// Z方向の押し出し量

	// 円の中心が矩形の外にあるときは、最近点から離す
	if (distSq > 0.0001f)
	{
		bool bFaceX = false;		// X面だけで押し出すか
		bool bFaceZ = false;		// Z面だけで押し出すか

		// 角の外側にいるときは、その角が隣の物体に隠れていないか調べる
		// 並べたブロックのつなぎ目の角で押し戻されると、進む向きと逆に押されて引っかかるため
		if (pLink != nullptr && dx != 0.0f && dz != 0.0f)
		{
			const int nCorner = (dx > 0.0f ? 1 : 0) + (dz > 0.0f ? 2 : 0);	// 当たっている角の番号

			// X方向の先だけふさがっていればZ面、Z方向の先だけふさがっていればX面が見えている
			bFaceZ = pLink->abAlongX[nCorner] && !pLink->abAlongZ[nCorner];
			bFaceX = pLink->abAlongZ[nCorner] && !pLink->abAlongX[nCorner];
		}

		// 隠れた角では、見えている面の向きにだけ半径ぶん離す
		if (bFaceZ)
		{
			correctionZ = (dz > 0.0f ? 1.0f : -1.0f) * (fRadius - fabsf(dz));
		}
		else if (bFaceX)
		{
			correctionX = (dx > 0.0f ? 1.0f : -1.0f) * (fRadius - fabsf(dx));
		}
		// それ以外（面や本当の角）は、最近点から半径ぶん離す
		else
		{
			const float dist = sqrtf(distSq);			// 円の中心と矩形の最近点との距離
			const float penetration = fRadius - dist;	// 矩形にめり込んでいる距離
			correctionX = dx / dist * penetration;
			correctionZ = dz / dist * penetration;
		}
	}
	else
	{
		// 円の中心が矩形内にあるため、最も近い辺の外側へ押し出す量を求める
		const float dLeft = localX + halfX;			// 左辺までの距離
		const float dRight = halfX - localX;		// 右辺までの距離
		const float dFront = localZ + halfZ;		// 手前辺までの距離
		const float dBack = halfZ - localZ;			// 奥辺までの距離
		float minDist = dLeft;						// 最も近い辺までの距離
		int direction = 0;							// 押し出す辺（0:左、1:右、2:手前、3:奥）

		if (dRight < minDist) { minDist = dRight; direction = 1; }
		if (dFront < minDist) { minDist = dFront; direction = 2; }
		if (dBack < minDist) { direction = 3; }

		switch (direction)
		{
		case 0: correctionX = -halfX - fRadius - localX; break;
		case 1: correctionX = halfX + fRadius - localX; break;
		case 2: correctionZ = -halfZ - fRadius - localZ; break;
		case 3: correctionZ = halfZ + fRadius - localZ; break;
		}
	}

	// ローカル座標で求めた押し出し量を、矩形の回転に合わせてワールド座標へ戻す
	*pPush = D3DXVECTOR3(
		correctionX * cosY + correctionZ * sinY,
		0.0f,
		-correctionX * sinY + correctionZ * cosY);
	return true;
}