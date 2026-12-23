//==================================================================================
//
//  デバイス入力 [input.cpp]
//  Author : NAGATE
//
//==================================================================================
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "input.h"
#include "DebugProc.h"
#include "manager.h"
#include "renderer.h"

//**********************************************************************************
// 静的メンバ変数宣言
//**********************************************************************************
LPDIRECTINPUT8 CInput::m_pInput = NULL;

//==================================================================
// 基底コンストラクタ
//==================================================================
CInput::CInput()
{
	// m_pInputは全デバイスで共有する静的メンバなので、ここでは初期化しない
	m_pDevice = NULL;
}

//==================================================================
// 基底デストラクタ
//==================================================================
CInput::~CInput()
{

}

//==================================================================
//初期化処理
//==================================================================
HRESULT CInput::Init(HINSTANCE hInstance, HWND hWnd)
{
	// DirectInputオブジェクトは全デバイスで共有するので、まだ無いときだけ生成する
	if (m_pInput == NULL)
	{
		// Directinputオブジェクトの生成(未生成のときだけ)
		if (FAILED(DirectInput8Create(hInstance, DIRECTINPUT_VERSION, IID_IDirectInput8, (void**)&m_pInput, NULL)))
		{
			return E_FAIL;
		}
	}

	return S_OK;
}

//==================================================================
// 入力デバイスの終了処理
//==================================================================
void CInput::Uninit(void)
{
	//入力デバイス(キーボード)の破棄
	if (m_pDevice != NULL)
	{
		m_pDevice->Unacquire();
		m_pDevice->Release();
		m_pDevice = NULL;
	}

	//ダイレクトオブジェクトの破棄
	if (m_pInput != NULL)
	{
		m_pInput->Release();
		m_pInput = NULL;
	}
}

//==================================================================
//キーボードのコンストラクタ
//==================================================================
CInputKeyboard::CInputKeyboard()
{
	memset(&m_aKeyStatePress, 0, sizeof(m_aKeyStatePress));
	memset(&m_aKeyStateTrigger, 0, sizeof(m_aKeyStateTrigger));
}

//==================================================================
//キーボードのデストラクタ
//==================================================================
CInputKeyboard::~CInputKeyboard()
{

}

//==================================================================
//キーボードの初期化処理
//==================================================================
HRESULT CInputKeyboard::Init(HINSTANCE hInstance, HWND hWnd)
{
	// DirectInputの準備に失敗したらキーボードは使えない
	if (FAILED(CInput::Init(hInstance, hWnd)))
	{
		return E_FAIL;
	}

	// 入力デバイスの生成
	if (FAILED(m_pInput->CreateDevice(GUID_SysKeyboard, &m_pDevice, NULL)))
	{
		return E_FAIL;
	}

	// データフォーマットを設定
	if (FAILED(m_pDevice->SetDataFormat(&c_dfDIKeyboard)))
	{
		return E_FAIL;
	}

	// 協調モードを設定
	if (FAILED(m_pDevice->SetCooperativeLevel(hWnd, (DISCL_FOREGROUND | DISCL_NONEXCLUSIVE))))
	{
		return E_FAIL;
	}

	return S_OK;
}

//==================================================================
//キーボードの終了処理
//==================================================================
void CInputKeyboard::Uninit(void)
{
	CInput::Uninit();
}

//==================================================================
//キーボードの更新処理
//==================================================================
void CInputKeyboard::Update(void)
{
	BYTE aKeyState[NUM_KEY_MAX];	//キーボードの入力情報
	int nCntKey;

	// デバイスが無ければ何もしない
	if (m_pDevice == NULL)
	{
		return;
	}

	//入力デバイスからデータを取得
	if (SUCCEEDED(m_pDevice->GetDeviceState(sizeof(aKeyState), &aKeyState[0])))
	{
		for (nCntKey = 0; nCntKey < NUM_KEY_MAX; nCntKey++)
		{
			m_aKeyStateTrigger[nCntKey] = (m_aKeyStatePress[nCntKey] ^ aKeyState[nCntKey]) & aKeyState[nCntKey];	//キーボードのトリガー情報を取得
			m_aKeyStatePress[nCntKey] = aKeyState[nCntKey];	//キーボードのプレス情報を取得
		}
	}
	else
	{
		// 押しっぱなしにならないよう、入力情報をクリア
		memset(&m_aKeyStatePress, 0, sizeof(m_aKeyStatePress));
		memset(&m_aKeyStateTrigger, 0, sizeof(m_aKeyStateTrigger));

		m_pDevice->Acquire();	//キーボードのアクセス権を獲得
	}
}

//==================================================================
//キーボードのプレス情報を取得
//==================================================================
bool CInputKeyboard::GetPress(int nKey)
{
	// 範囲外のキー番号は押されていない扱いにする
	if (nKey < 0 || nKey >= NUM_KEY_MAX)
	{
		return false;
	}

	return(m_aKeyStatePress[nKey] & 0x80) ? true : false;
}

//==================================================================
//キーボードのトリガー情報を取得
//==================================================================
bool CInputKeyboard::GetTrigger(int nKey)
{
	// 範囲外のキー番号は押されていない扱いにする
	if (nKey < 0 || nKey >= NUM_KEY_MAX)
	{
		return false;
	}

	return(m_aKeyStateTrigger[nKey] & 0x80) ? true : false;
}

//==================================================================
// マウスのコンストラクタ
//==================================================================
CInputMouse::CInputMouse()
{
	memset(&m_MouseState, 0, sizeof(DIMOUSESTATE2));
	memset(&m_Press, 0, sizeof(m_Press));
	memset(&m_Trigger, 0, sizeof(m_Trigger));
	m_ScrPos = { 0, 0 };
	m_WinPos = { 0, 0 };
	m_hWnd = NULL;
}

//==================================================================
// マウスのデストラクタ
//==================================================================
CInputMouse::~CInputMouse()
{

}

//==================================================================
// マウスの初期化処理
//==================================================================
HRESULT CInputMouse::Init(HINSTANCE hInstance, HWND hWnd)
{
	// DirectInputの準備に失敗したらマウスは使えない
	if (FAILED(CInput::Init(hInstance, hWnd)))
	{
		return E_FAIL;
	}

	m_hWnd = hWnd;

	// 入力デバイスの生成
	if (FAILED(m_pInput->CreateDevice(GUID_SysMouse, &m_pDevice, NULL)))
	{
		return E_FAIL;
	}

	// データフォーマットを設定
	if (FAILED(m_pDevice->SetDataFormat(&c_dfDIMouse2)))
	{
		return E_FAIL;
	}

	// 協調モードを設定
	if (FAILED(m_pDevice->SetCooperativeLevel(hWnd, (DISCL_FOREGROUND | DISCL_NONEXCLUSIVE))))
	{
		return E_FAIL;
	}

	return S_OK;
}

//==================================================================
// マウスの終了処理
//==================================================================
void CInputMouse::Uninit(void)
{
	CInput::Uninit();
}

//==================================================================
// マウスの更新処理
//==================================================================
void CInputMouse::Update(void)
{
	DIMOUSESTATE2 MouseState;	// マウスの入力情報

	// デバイスが無ければ何もしない
	if (m_pDevice == NULL)
	{
		return;
	}

	//入力デバイスからデータを取得
	if (SUCCEEDED(m_pDevice->GetDeviceState(sizeof(DIMOUSESTATE2), &MouseState)))
	{
		// マウスの入力情報を受け取る
		m_MouseState = MouseState;

		//--- マウスのボタン情報を受け取る ---//
		for (int nCount = 0; nCount < NUM_MOUSE_BUTTON; nCount++)
		{
			// マウスボタンのトリガー情報を取得
			m_Trigger[nCount] = (m_Press[nCount] ^ MouseState.rgbButtons[nCount]) & MouseState.rgbButtons[nCount];

			// マウスのプレス情報を取得
			m_Press[nCount] = MouseState.rgbButtons[nCount];
		}
	}
	else
	{
		// 押しっぱなしにならないよう、入力情報をクリア
		memset(&m_MouseState, 0, sizeof(m_MouseState));
		memset(&m_Press, 0, sizeof(m_Press));
		memset(&m_Trigger, 0, sizeof(m_Trigger));

		m_pDevice->Acquire();	// マウスのアクセス権を獲得
	}

	// カーソルの位置情報を取得
	GetCursorPos(&m_ScrPos);

	GetCursorPos(&m_WinPos);

	ScreenToClient(m_hWnd, &m_WinPos);

	CManager* pManager = CManager::GetManager();

	CDebugProc* pDebugProc = pManager->GetDebugProc();

	/*pDebugProc->PrintDebug("%d\n",m_Press[0]);
	pDebugProc->PrintDebug("SCR POS : X %d, Y %d\n", m_ScrPos.x, m_ScrPos.y);
	pDebugProc->PrintDebug("WIN POS : X %d, Y %d\n", m_WinPos.x, m_WinPos.y);*/
}

//==================================================================
// マウスのクリック(プレス)
//==================================================================
bool CInputMouse::GetPress(MOUSEKEY Key)
{
	return(m_Press[Key] & 0x80) ? true : false;
}

//==================================================================
// マウスのクリック(トリガー)
//==================================================================
bool CInputMouse::GetTrigger(MOUSEKEY Key)
{
	return(m_Trigger[Key] & 0x80) ? true : false;
}

//==================================================================
// ジョイパッドのコンストラクタ
//==================================================================
CInputJoypad::CInputJoypad()
{
	memset(&m_State, 0, sizeof(m_State));
	m_wTrigger = 0;
	m_bConnected = false;
	m_nRetryCount = 0;
	m_nMenuDir = 0;
	m_nMenuTrigger = 0;
	m_nLastTrigger = -1;
	m_nTriggerCount = 0;
}

//==================================================================
// ジョイパッドのデストラクタ
//==================================================================
CInputJoypad::~CInputJoypad()
{

}

//==================================================================
// ジョイパッドの初期化処理
//==================================================================
HRESULT CInputJoypad::Init(HINSTANCE /*hInstance*/, HWND /*hWnd*/)
{
	// 入力情報をクリア
	memset(&m_State, 0, sizeof(m_State));
	m_wTrigger = 0;
	m_bConnected = false;
	m_nRetryCount = 0;

	// XInputを有効にする
	XInputEnable(TRUE);

	return S_OK;
}

//==================================================================
// ジョイパッドの終了処理
//==================================================================
void CInputJoypad::Uninit(void)
{
	// XInputを無効にする(DirectInputは使っていないので基底の終了処理は呼ばない)
	XInputEnable(FALSE);
}

//==================================================================
// ジョイパッドの更新処理
//==================================================================
void CInputJoypad::Update(void)
{
	// 未接続のパッドの確認は重いので、一定間隔でだけ確認する
	if (m_nRetryCount > 0)
	{
		m_nRetryCount--;
		return;
	}

	XINPUT_STATE State;		// パッドの入力情報
	memset(&State, 0, sizeof(State));

	// パッドの状態を取得できたら入力情報を更新する
	if (XInputGetState(0, &State) == ERROR_SUCCESS)
	{
		// 前のフレームで押されていなかったボタンだけをトリガー情報にする
		m_wTrigger = (m_State.Gamepad.wButtons ^ State.Gamepad.wButtons) & State.Gamepad.wButtons;

		// トリガーは1フレームで消えて読めないので、確認用に最後のボタンと回数を残す
		for (int nCnt = 0; nCnt < JOYKEY_MAX; nCnt++)
		{
			// このフレームで押されたボタンだけ数える
			if (m_wTrigger & (0x01 << nCnt))
			{
				m_nLastTrigger = nCnt;
				m_nTriggerCount++;
			}
		}

		// ボタンのプレス情報とスティック情報を保存
		m_State = State;
		m_bConnected = true;

		// メニュー用に、左スティックを倒した瞬間を調べる
		UpdateMenuStick();
	}
	else
	{
		// 抜けたときに押しっぱなしにならないよう、入力情報をクリア
		memset(&m_State, 0, sizeof(m_State));
		m_wTrigger = 0;
		m_nMenuDir = 0;
		m_nMenuTrigger = 0;
		m_bConnected = false;

		// 次に接続を確認するまでの間隔を設定
		m_nRetryCount = JOYPAD_RETRY_FRAME;
	}
}

//==================================================================
// ジョイパッドのプレス情報を取得
//==================================================================
bool CInputJoypad::GetPress(JOYKEY Key)
{
	// 範囲外のボタン番号は押されていない扱いにする
	if (Key < 0 || Key >= JOYKEY_MAX)
	{
		return false;
	}

	return (m_State.Gamepad.wButtons & (0x01 << Key)) ? true : false;
}

//==================================================================
// ジョイパッドのトリガー情報を取得
//==================================================================
bool CInputJoypad::GetTrigger(JOYKEY Key)
{
	// 範囲外のボタン番号は押されていない扱いにする
	if (Key < 0 || Key >= JOYKEY_MAX)
	{
		return false;
	}

	return (m_wTrigger & (0x01 << Key)) ? true : false;
}

//==================================================================
// ジョイパッドの値をデバッグ表示に出す(確認用)
//==================================================================
void CInputJoypad::PrintState(CDebugProc* pDebugProc)
{
	// デバッグ表示が無ければ何もしない
	if (pDebugProc == nullptr)
	{
		return;
	}

	// 未接続なら、そのことだけ表示する
	if (m_bConnected == false)
	{
		pDebugProc->PrintDebug("[パッド] 未接続\n");
		return;
	}

	// ボタンの表示名(JOYKEYの並びと同じ順番)
	static const char* const apName[JOYKEY_MAX] =
	{
		"↑", "↓", "←", "→", "START", "BACK", "L3", "R3",
		"LB", "RB", "-", "-", "A", "B", "X", "Y"
	};

	char aPress[128] = {};		// 押しているボタンの一覧

	// 押しているボタンの名前を並べる
	for (int nCnt = 0; nCnt < JOYKEY_MAX; nCnt++)
	{
		// 押しているボタンだけ追加する
		if (GetPress((JOYKEY)nCnt) == true)
		{
			strcat_s(aPress, apName[nCnt]);
			strcat_s(aPress, " ");
		}
	}

	const XINPUT_GAMEPAD& Pad = m_State.Gamepad;		// パッドの値

	// ボタン・スティック・LT/RTの値を表示(スティックとLT/RTは補正前の値)
	pDebugProc->PrintDebug("[パッド] 押下: %s\n", aPress);
	pDebugProc->PrintDebug("[パッド] 最後に押した瞬間: %s (計 %d 回)\n", (m_nLastTrigger >= 0) ? apName[m_nLastTrigger] : "なし", m_nTriggerCount);
	pDebugProc->PrintDebug("[パッド] 左 X:%6d Y:%6d / 右 X:%6d Y:%6d / LT:%3d RT:%3d\n",
		(int)Pad.sThumbLX, (int)Pad.sThumbLY, (int)Pad.sThumbRX, (int)Pad.sThumbRY, (int)Pad.bLeftTrigger, (int)Pad.bRightTrigger);
}

//==================================================================
// スティックの小さい値をはじく(±JOYPAD_DEADZONEに満たない値は0にする)
//==================================================================
SHORT CInputJoypad::CutDeadZone(SHORT sValue)
{
	// 傾きが小さいときは、倒していない扱いにする
	if (sValue > -JOYPAD_DEADZONE && sValue < JOYPAD_DEADZONE)
	{
		return 0;
	}

	return sValue;
}

//==================================================================
// スティックの値を-1.0～1.0にする(小さい値は0にする)
//==================================================================
float CInputJoypad::StickRate(SHORT sValue)
{
	float fRate = (float)CutDeadZone(sValue) / JOYPAD_STICK_MAX;

	// マイナス側は-32768まであるので、-1.0を超えないようにする
	if (fRate < -1.0f)
	{
		fRate = -1.0f;
	}

	return fRate;
}

//==================================================================
// 左スティックの傾きを取得
//==================================================================
D3DXVECTOR2 CInputJoypad::GetLeftStick(void)
{
	return D3DXVECTOR2(StickRate(m_State.Gamepad.sThumbLX), StickRate(m_State.Gamepad.sThumbLY));
}

//==================================================================
// 右スティックの傾きを取得
//==================================================================
D3DXVECTOR2 CInputJoypad::GetRightStick(void)
{
	return D3DXVECTOR2(StickRate(m_State.Gamepad.sThumbRX), StickRate(m_State.Gamepad.sThumbRY));
}

//==================================================================
// メニュー用に、左スティックを倒した瞬間を調べる
//==================================================================
void CInputJoypad::UpdateMenuStick(void)
{
	const float fStickY = GetLeftStick().y;		// 左スティックの上下の傾き
	int nDir = m_nMenuDir;						// 今回の向き(中間の傾きなら前の向きのまま)

	// 大きく上に倒したら上向きにする
	if (fStickY >= JOYPAD_MENU_ON)
	{
		nDir = 1;
	}
	// 大きく下に倒したら下向きにする
	else if (fStickY <= -JOYPAD_MENU_ON)
	{
		nDir = -1;
	}
	// 真ん中近くまで戻したら、向きなしにする
	else if (fabsf(fStickY) < JOYPAD_MENU_OFF)
	{
		nDir = 0;
	}

	// 向きが変わったフレームだけ、倒した瞬間として伝える
	m_nMenuTrigger = (nDir != m_nMenuDir) ? nDir : 0;
	m_nMenuDir = nDir;
}

//==================================================================
// メニューで上の項目へ動かす入力があったか(十字キー・左スティック)
//==================================================================
bool CInputJoypad::IsMenuUp(void)
{
	return GetTrigger(JOYKEY_UP) || m_nMenuTrigger == 1;
}

//==================================================================
// メニューで下の項目へ動かす入力があったか(十字キー・左スティック)
//==================================================================
bool CInputJoypad::IsMenuDown(void)
{
	return GetTrigger(JOYKEY_DOWN) || m_nMenuTrigger == -1;
}

//==================================================================
// 何か操作されているか
//==================================================================
bool CInputJoypad::IsAnyInput(void)
{
	// ボタンかLT・RTが1つでも押されていれば操作あり
	if (m_State.Gamepad.wButtons != 0 || GetPressLT() == true || GetPressRT() == true)
	{
		return true;
	}

	const D3DXVECTOR2 left = GetLeftStick();		// 左スティックの傾き
	const D3DXVECTOR2 right = GetRightStick();		// 右スティックの傾き

	// どちらかのスティックを倒していれば操作あり(手を離したときの小さなずれは数えない)
	return D3DXVec2Length(&left) >= JOYPAD_STICK_DIGITAL || D3DXVec2Length(&right) >= JOYPAD_STICK_DIGITAL;
}