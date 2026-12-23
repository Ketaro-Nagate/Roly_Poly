//==================================================================================
//
//  デバイス入力 [input.h]
//  Author : NAGATE
//
//==================================================================================
#ifndef _INPUT_H_
#define _INPUT_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define NUM_KEY_MAX			256		// キーの最大数
#define NUM_MOUSE_BUTTON	8		// マウスボタンの最大数
#define JOYPAD_RETRY_FRAME	60		// パッド未接続のとき、接続を確認し直す間隔(フレーム)
#define JOYPAD_STICK_MAX	32767	// スティックをいっぱいに倒したときの値
#define JOYPAD_STICK_DIGITAL	(0.3f)	// これ以上倒したら、キーを押したのと同じ扱いにする割合
#define JOYPAD_MENU_ON		(0.5f)	// メニューで、これ以上倒したら1項目動かす割合
#define JOYPAD_MENU_OFF		(0.3f)	// メニューで、これより戻したら次の入力を受け付ける割合
#define JOYPAD_TRIGGER_ON	30		// LT・RTの値(0～255)がこれを超えたら、押している扱いにする
#define JOYPAD_DEADZONE		1000	// スティックの値がこれに満たないときは0にする

//**********************************************************************************
// 列挙型定義
//**********************************************************************************
typedef enum
{
	JOYKEY_UP = 0,		//[0] 十字キー（↑）
	JOYKEY_DOWN,		//[1] 十字キー（↓）
	JOYKEY_LEFT,		//[2] 十字キー（←）
	JOYKEY_RIGHT,		//[3] 十字キー（→）
	JOYKEY_START,		//[4] スタートボタン
	JOYKEY_BACK,		//[5] Backボタン
	JOYKEY_LTHUMB,		//[6] 左スティック押し込み
	JOYKEY_RTHUMB,		//[7] 右スティック押し込み
	JOYKEY_LSHOULDER,	//[8] LBボタン
	JOYKEY_RSHOULDER,	//[9] RBボタン
	DUMMY1,
	DUMMY2,
	JOYKEY_A,			//[12]Aボタン
	JOYKEY_B,			//[13]Bボタン
	JOYKEY_X,			//[14]Xボタン
	JOYKEY_Y,			//[15]Yボタン
	JOYKEY_MAX			//
}JOYKEY;

typedef enum
{
	MC_LEFT = 0,
	MC_RIGHT,
	MC_MAX
}MOUSEKEY;

//**********************************************************************************
// 前方宣言
//**********************************************************************************
class CDebugProc;

//**********************************************************************************
// クラス定義
//**********************************************************************************
//*** デバイス入力基底クラス ***//
class CInput
{
public:
	CInput();
	virtual ~CInput();

	virtual HRESULT Init(HINSTANCE hInstance, HWND hWnd);
	virtual void Uninit(void);
	virtual void Update(void) = 0;

protected:
	static LPDIRECTINPUT8 m_pInput;			//Directinputオブジェクトへのポインタ
	LPDIRECTINPUTDEVICE8 m_pDevice;			//入力デバイス(キーボード)へのポインタ
};

//*** キーボードクラス定義 ***//
class CInputKeyboard:public CInput
{
public:
	CInputKeyboard();
	~CInputKeyboard();

	HRESULT Init(HINSTANCE hInstance, HWND hWnd);
	void Uninit(void);
	void Update(void);
	bool GetPress(int Key);
	bool GetTrigger(int Key);

private:
	BYTE m_aKeyStatePress[NUM_KEY_MAX];		// キーボードへのプレス入力情報
	BYTE m_aKeyStateTrigger[NUM_KEY_MAX];	// キーボードへのトリガー入力情報

};

//*** マウスクラス定義 ***//
class CInputMouse :public CInput
{
public:
	CInputMouse();
	~CInputMouse();

	HRESULT Init(HINSTANCE hInstance, HWND hWnd);
	void Uninit(void);
	void Update(void);
	bool GetPress(MOUSEKEY Key);
	bool GetTrigger(MOUSEKEY Key);
	POINT GetScreenPos(void) { return m_ScrPos; }
	POINT GetWindowPos(void) { return m_WinPos; }

private:
	DIMOUSESTATE2 m_MouseState;				// マウスの情報
	BYTE m_Press[NUM_MOUSE_BUTTON];			// マウスのプレス情報
	BYTE m_Trigger[NUM_MOUSE_BUTTON];		// マウスのトリガー情報
	POINT m_ScrPos;							// スクリーン (デスクトップ)上のマウスカーソルの位置
	POINT m_WinPos;							// ウィンドウ上の位置
	HWND m_hWnd;							// ウィンドウ情報

};

//*** ジョイパッドクラス定義 ***//
// XInputを使うので、基底クラスのDirectInput(m_pInput / m_pDevice)は使わない
class CInputJoypad :public CInput
{
public:
	CInputJoypad();
	~CInputJoypad();

	HRESULT Init(HINSTANCE hInstance, HWND hWnd);
	void Uninit(void);
	void Update(void);
	bool GetPress(JOYKEY Key);
	bool GetTrigger(JOYKEY Key);
	const XINPUT_STATE* GetStick(void) { return &m_State; }
	static SHORT CutDeadZone(SHORT sValue);		// スティックの小さい値をはじく
	D3DXVECTOR2 GetLeftStick(void);				// 左スティックの傾き(-1.0～1.0、右と上が+)
	D3DXVECTOR2 GetRightStick(void);			// 右スティックの傾き(-1.0～1.0、右と上が+)
	bool GetPressLT(void) { return m_State.Gamepad.bLeftTrigger > JOYPAD_TRIGGER_ON; }		// LTを押しているか
	bool GetPressRT(void) { return m_State.Gamepad.bRightTrigger > JOYPAD_TRIGGER_ON; }		// RTを押しているか
	bool IsMenuUp(void);						// メニューで上の項目へ動かす入力があったか
	bool IsMenuDown(void);						// メニューで下の項目へ動かす入力があったか
	bool IsAnyInput(void);						// 何か操作されているか
	bool IsConnected(void) { return m_bConnected; }
	void PrintState(CDebugProc* pDebugProc);	// 入力の値をデバッグ表示に出す(確認用)

private:
	static float StickRate(SHORT sValue);		// スティックの値を-1.0～1.0にする
	void UpdateMenuStick(void);					// メニュー用に、左スティックを倒した瞬間を調べる

	XINPUT_STATE m_State;					// パッドの入力情報(ボタンのプレス・スティック)
	WORD m_wTrigger;						// ボタンのトリガー情報
	bool m_bConnected;						// パッドが接続されているか
	int m_nRetryCount;						// 次に接続を確認するまでの残りフレーム数
	int m_nMenuDir;							// メニュー用の左スティックの向き(1:上 0:なし -1:下)
	int m_nMenuTrigger;						// このフレームで倒した向き(1:上 0:なし -1:下)
	int m_nLastTrigger;						// 最後にトリガーになったボタン(確認用、-1で無し)
	int m_nTriggerCount;					// トリガーになった回数(確認用)

};

#endif
