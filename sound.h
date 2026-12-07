//==================================================================================
//
// サウンド管理クラス [sound.h]
// Author : KEITARO NAGATE   ST : AKIRA TANAKA
//
//==================================================================================
#ifndef _SOUND_H_
#define _SOUND_H_

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CSound
{
public:
	// サウンド一覧
	typedef enum
	{
		LABEL_BGM000 = 0,		// BGM0
		LABEL_BGM001,			// BGM1
		LABEL_BGM002,			// BGM2
		LABEL_SE_SHOT,			// 弾発射音
		LABEL_SE_HIT,			// ヒット音
		LABEL_SE_EXPLOSION,		// 爆発音
		LABEL_SE_SHOT_1,		// Player弾発射音
		LABEL_SE_HIT_1,			// 弾ヒット音
		LABEL_SE_SELECT,		// 選択
		LABEL_MAX
	}LABEL;

	CSound();
	~CSound();

	HRESULT Init(HWND hWnd);
	void Uninit(void);
	HRESULT Play(LABEL label);
	void Stop(LABEL label);
	void Stop(void);

private:
	// サウンド情報
	typedef struct
	{
		const char* pFilename;	// ファイル名
		int nCntLoop;			// ループカウント(-1で無限ループ)
	}SOUNDINFO;

	HRESULT LoadWave(int nIdx);
	static HRESULT CheckChunk(HANDLE hFile, DWORD format, DWORD* pChunkSize, DWORD* pChunkDataPosition);
	static HRESULT ReadChunkData(HANDLE hFile, void* pBuffer, DWORD dwBuffersize, DWORD dwBufferoffset);

	static const SOUNDINFO m_aSoundInfo[LABEL_MAX];		// 各サウンドのファイル名とループ設定

	IXAudio2* m_pXAudio2;								// XAudio2オブジェクトへのインターフェイス
	IXAudio2MasteringVoice* m_pMasteringVoice;			// マスターボイス
	IXAudio2SourceVoice* m_apSourceVoice[LABEL_MAX];	// ソースボイス
	BYTE* m_apDataAudio[LABEL_MAX];						// オーディオデータ
	DWORD m_aSizeAudio[LABEL_MAX];						// オーディオデータサイズ
	bool m_bInitCOM;									// COMライブラリを初期化できたか
};

#endif // !_SOUND_H_
