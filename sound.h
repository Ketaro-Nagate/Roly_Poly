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
#include <string>
#include <vector>

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define SE_VOICE_NUM		(4)		// 1つの効果音を同時に重ねて鳴らせる数

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CSound
{
public:
	// 音の種類
	typedef enum
	{
		CATEGORY_BGM = 0,		// BGM (ループ再生)
		CATEGORY_SE,			// 効果音 (1回再生)
		CATEGORY_MAX
	}CATEGORY;

	CSound();
	~CSound();

	HRESULT Init(HWND hWnd);
	void Uninit(void);
	void Update(void);

	int Register(const char* pFileName, CATEGORY category);

	HRESULT PlayBGM(int nIdx, int nFadeFrame = 0);
	void StopBGM(int nFadeFrame = 0);
	int GetCurrentBGM(void) { return m_nCurrentBGM; }

	HRESULT PlaySE(int nIdx);
	void StopSE(void);

	void StopAll(void);
	void Pause(void);
	void Resume(void);
	bool IsPause(void) { return m_bPause; }

	void SetVolume(CATEGORY category, float fVolume);
	float GetVolume(CATEGORY category);

private:
	// フェードの状態
	typedef enum
	{
		FADE_NONE = 0,		// フェードしていない
		FADE_IN,			// だんだん大きくする
		FADE_OUT,			// だんだん小さくして止める
		FADE_MAX
	}FADE;

	// 1つの音の情報
	typedef struct
	{
		std::string fileName;						// ファイル名
		CATEGORY category;							// 音の種類
		WAVEFORMATEXTENSIBLE wfx;					// 音の形式
		std::vector<BYTE> data;						// オーディオデータ
		std::vector<IXAudio2SourceVoice*> apVoice;	// ソースボイス (BGMは1つ、効果音はSE_VOICE_NUM個)
		int nNextVoice;								// 効果音で次に使うボイスの番号
	}SOUNDDATA;

	HRESULT LoadWave(SOUNDDATA* pSound);
	HRESULT CreateVoices(SOUNDDATA* pSound);
	void ReleaseVoices(SOUNDDATA* pSound);
	HRESULT StartVoice(IXAudio2SourceVoice* pVoice, const SOUNDDATA* pSound);
	void StopVoice(IXAudio2SourceVoice* pVoice);
	void StopCurrentBGM(void);
	bool IsValidIndex(int nIdx);
	static HRESULT CheckChunk(HANDLE hFile, DWORD format, DWORD* pChunkSize, DWORD* pChunkDataPosition);
	static HRESULT ReadChunkData(HANDLE hFile, void* pBuffer, DWORD dwBuffersize, DWORD dwBufferoffset);

	IXAudio2* m_pXAudio2;									// XAudio2オブジェクトへのインターフェイス
	IXAudio2MasteringVoice* m_pMasteringVoice;				// マスターボイス
	IXAudio2SubmixVoice* m_apSubmixVoice[CATEGORY_MAX];		// 種類ごとの音量をまとめるサブミックスボイス
	float m_afVolume[CATEGORY_MAX];							// 種類ごとの音量
	std::vector<SOUNDDATA> m_vSound;						// 登録した音の一覧
	bool m_bInitCOM;										// COMライブラリを初期化できたか
	bool m_bPause;											// ポーズ中か

	int m_nCurrentBGM;			// 再生中のBGMの番号 (-1で無し)
	FADE m_fade;				// BGMのフェード状態
	int m_nFadeFrame;			// フェードにかけるフレーム数
	int m_nFadeCount;			// フェードの経過フレーム数
};

#endif // !_SOUND_H_
