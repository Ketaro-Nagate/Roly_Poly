//==================================================================================
//
// カメラ [camera.h]
// Author : Nagate
//
//==================================================================================
#ifndef _CAMERA_H_
#define _CAMERA_H_

//==================================================
//
//	ファイルインクルード
//
//==================================================
#include "main.h"

//==================================================
//	前方宣言
//==================================================
class CInputKeyboard;
class CPlayer;
class CProp;

//==================================================
//	クラス定義
//==================================================
class CCamera
{
public:
	typedef enum //カメラの操作タイプ
	{
		CONTROL_TYPE_NORMAL = 0,	// 通常
		CONTROL_TYPE_LOCK,			// ターゲットロック
		CONTROL_TYPE_MAX

	}CONTROL_TYPE;

	CCamera();
	~CCamera();

	void Init(void);
	void Uninit(void);
	void Update(void);
	void SetCamera(void);
	void Control(CInputKeyboard* pKey);
	D3DXVECTOR3 GetRot(void) { return m_rot; }
	D3DXVECTOR3 GetPosV(void) { return m_posV; }
	D3DXVECTOR3 GetPosR(void) { return m_posR; }
	void SetPosV(const D3DXVECTOR3 posV) { m_posV = posV; m_posVDest = posV; }	// 視点を直接決める(プレイヤーのいないシーン用)
	void SetPosR(const D3DXVECTOR3 posR) { m_posR = posR; m_posRDest = posR; }	// 注視点を直接決める(プレイヤーのいないシーン用)
	D3DXVECTOR3 GetVecU(void) { return m_vecU; }
	float GetTargetRot(void) { return m_fPTRot; }
	void SwitchControl(bool bControl) { m_bControl = bControl; }
	bool IsControl(void) { return m_bControl; }		// カメラを自分で操作するモードか (配置モード中もtrue)
	void PlayerAlive(CPlayer* pPlayer);
	void PlayerDead(CPlayer* pPlayer);
	void ResetCamera(void);
	void PropSetting(CProp* pProp);
	float GetViewRot(void) { return m_rot.y + m_fDriftRot + m_fLaunchRot; }		// 実際に見ている向き (ドリフト・飛ばされたときのずれも含む)
	void ResetDriftRot(void) { m_fDriftRot = 0.0f; m_fLaunchRot = 0.0f; }		// ドリフト・飛ばされたときのずれを解除
	void TurnToLaunch(float fPlayerRot);			// 飛ばされたプレイヤーの新しい向きの後ろへ、なめらかに回り込む
	void LookAround(CInputKeyboard* pKey);			// 方向キーで見回す (離すと正面へ戻る)
	void ResetLook(void);							// 見回したずれと勢いを解除

private:
	D3DXVECTOR3 m_posV;			// 視点
	D3DXVECTOR3 m_posR;			// 注視点
	D3DXVECTOR3 m_vecU;			// 上方向ベクトル
	D3DXMATRIX m_mtxProjection;	// プロジェクションマトリックス
	D3DXMATRIX m_mtxView;		// ビューマトリックス
	D3DXVECTOR3 m_rot;			// 角度
	float m_PRDistance;			// 対象物との距離
	float m_fPTRot;				// ターゲット視点時に使用するPlayer->Targetの角度

	D3DXVECTOR3 m_posVDest;		// 目的の視点
	D3DXVECTOR3 m_posRDest;		// 目的の注視点
	D3DXVECTOR3 m_rotDest;		// 目的の角度
	float m_fOffset;			// 対象と注視点の差
	float m_fDriftRot;		// ドリフト中にドリフト方向へ向ける角度
	float m_fLaunchRot;		// 飛ばされて向きが変わったとき、前に見ていた向きとの差 (0へ戻しながら回り込む)
	float m_fZoomRate;		// 視点・注視点の距離に掛ける割合 (ドリフトの溜めで小さく、加速中は大きく)
	D3DXVECTOR2 m_lookRot;		// 方向キーで見回している角度 (x:上下 / y:左右)
	D3DXVECTOR2 m_lookSpeed;	// 見回す角度が1フレームに動く量 (慣性に使う)

	bool m_bControl;			// カメラの操作モードに切り替え
};

#endif // !_CAMERA_H_
