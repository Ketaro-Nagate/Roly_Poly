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
#include <vector>

//**********************************************************************************
// クラス定義
//**********************************************************************************
class CSound
{
public:
	// サウンド一覧
	typedef enum
	{
		LABEL_BGM_TITLE = 0,	// タイトルBGM
		LABEL_BGM_TUTORIAL,		// チュートリアルBGM
		LABEL_BGM_GAME,			// ゲームBGM
		LABEL_BGM_ENEMY,		// 敵のBGM
		LABEL_BGM_ENEMY_CATCH,	// 敵に連れていかれるBGM
		LABEL_BGM_RANKING,		// ランキングBGM
		LABEL_SE_DECISION,		// 決定音
		LABEL_SE_SELECT,		// カーソル移動音
		LABEL_SE_START,			// ゲーム開始音
		LABEL_SE_ENEMY_HIT,		// 敵に見つかった音
		LABEL_SE_ENEMY_GRAB,	// 敵に掴まれた音
		LABEL_SE_DRIFT,			// ドリフト音 (ループ)
		LABEL_SE_DRIFT_BOOST,	// ドリフト後の加速音
		LABEL_SE_PETAL_JUMP,	// 花弁でジャンプする音
		LABEL_MAX
	}LABEL;

	// サウンドの種類 (種類ごとに音量を変えられる)
	typedef enum
	{
		CATEGORY_BGM = 0,		// BGM (ループ再生・1つずつ鳴る)
		CATEGORY_SE,			// SE (1回再生・重ねて鳴る)
		CATEGORY_MAX
	}CATEGORY;

	CSound();
	~CSound();

	HRESULT Init(HWND hWnd);
	void Uninit(void);
	void Update(void);

	//--- 再生・停止 ---//
	HRESULT Play(LABEL label);
	HRESULT PlayBGM(LABEL label, int nFadeFrame = 0);
	void FadeOutBGM(int nFadeFrame);
	void HoldBGM(bool bHold);
	HRESULT PlayBGMAfterSE(LABEL labelSE, LABEL labelBGM, int nFadeOutFrame = 0);
	HRESULT PlayLoop(LABEL label);
	void StopLoop(LABEL label, int nFadeFrame = 0);
	void Stop(LABEL label);
	void Stop(void);
	bool IsPlaying(LABEL label);

	//--- 一時停止・再開 ---//
	void Pause(void);
	void Resume(void);
	void DiscardPause(void);
	bool IsPause(void) { return m_bPause; }

	//--- 音量 (0.0f～1.0f) ---//
	void SetMasterVolume(float fVolume);
	float GetMasterVolume(void) { return m_fMasterVolume; }

	//--- ミュート ---//
	void SetMute(bool bMute);
	bool IsMute(void) { return m_bMute; }
	void SetCategoryVolume(CATEGORY category, float fVolume);
	float GetCategoryVolume(CATEGORY category);

private:
	// サウンドの設定
	typedef struct
	{
		const char* pFilename;	// ファイル名
		CATEGORY category;		// 種類
		int nNumVoice;			// 同時に鳴らせる数
	}SOUNDINFO;

	// 再生用のボイス1つ分
	typedef struct
	{
		IXAudio2SourceVoice* pSourceVoice;	// ソースボイス
		bool bPause;						// 一時停止で止めたか
	}VOICE;

	// 読み込んだサウンド1つ分
	typedef struct
	{
		std::vector<BYTE> aAudio;			// オーディオデータ
		std::vector<VOICE> aVoice;			// 再生用ボイス (SEは重ね鳴らし用に複数)
		int nNextVoice;						// 空きが無いときに次に上書きするボイス
		float fFadeVolume;					// フェード中の音量
		float fFadeTarget;					// フェードの目標音量
		float fFadeStep;					// 1フレームのフェード量 (0でフェードなし)
	}SOUNDDATA;

	HRESULT LoadWave(int nIdx);
	void ReleaseVoice(int nIdx);
	void StopVoice(VOICE& voice);
	bool IsVoicePlaying(const VOICE& voice);
	void SetFadeVolume(int nIdx, float fVolume);
	void StartFade(int nIdx, float fTarget, int nFadeFrame);
	bool IsValidLabel(LABEL label);
	void ApplyMasterVolume(void);
	static float ClampVolume(float fVolume);
	static HRESULT CheckChunk(HANDLE hFile, DWORD format, DWORD* pChunkSize, DWORD* pChunkDataPosition);
	static HRESULT ReadChunkData(HANDLE hFile, void* pBuffer, DWORD dwBuffersize, DWORD dwBufferoffset);

	static const SOUNDINFO m_aSoundInfo[LABEL_MAX];		// 各サウンドのファイル名と設定

	IXAudio2* m_pXAudio2;									// XAudio2オブジェクトへのインターフェイス
	IXAudio2MasteringVoice* m_pMasteringVoice;				// マスターボイス
	std::vector<IXAudio2SubmixVoice*> m_apSubmixVoice;		// 種類ごとのサブミックスボイス (音量調整用)
	std::vector<SOUNDDATA> m_aSound;						// 読み込んだサウンド
	std::vector<float> m_aCategoryVolume;					// 種類ごとの音量
	float m_fMasterVolume;									// 全体の音量
	LABEL m_labelBGM;										// 再生中のBGM (無ければLABEL_MAX)
	LABEL m_labelWaitSE;									// 鳴り終わるのを待っているSE (無ければLABEL_MAX)
	LABEL m_labelNextBGM;									// SEが鳴り終わったら流すBGM (無ければLABEL_MAX)
	bool m_bHoldBGM;										// BGMを流さずに待たせているか (画面のフェード中)
	LABEL m_labelHoldBGM;									// 待たせているBGM (無ければLABEL_MAX)
	bool m_bPause;											// 一時停止中か
	bool m_bMute;											// ミュート中か
	bool m_bInitCOM;										// COMライブラリを初期化できたか
};

#endif // !_SOUND_H_
