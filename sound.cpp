//==================================================================================
//
// サウンド管理クラス [sound.cpp]
// Author : KEITARO NAGATE   ST : AKIRA TANAKA
//
//==================================================================================
//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "sound.h"

//**********************************************************************************
// 静的メンバ変数
//**********************************************************************************
// サウンドの情報 (ファイル名、種類、同時に鳴らせる数)
const CSound::SOUNDINFO CSound::m_aSoundInfo[LABEL_MAX] =
{
	{"data/SOUNDS/BGM/Title_000.wav", CATEGORY_BGM, 1},		// タイトルBGM
	{"data/SOUNDS/BGM/Tutorial.wav", CATEGORY_BGM, 1},		// チュートリアルBGM
	{"data/SOUNDS/BGM/Game.wav", CATEGORY_BGM, 1},			// ゲームBGM
	{"data/SOUNDS/BGM/Enemy.wav", CATEGORY_BGM, 1},			// 敵のBGM
	{"data/SOUNDS/BGM/Enemy_catch.wav", CATEGORY_BGM, 1},	// 敵に連れていかれるBGM
	{"data/SOUNDS/BGM/Ranking.wav", CATEGORY_BGM, 1},		// ランキングBGM
	{"data/SOUNDS/SE/Decision_000.wav", CATEGORY_SE, 2},	// 決定音
	{"data/SOUNDS/SE/Select_000.wav", CATEGORY_SE, 4},		// カーソル移動音
	{"data/SOUNDS/SE/Start.wav", CATEGORY_SE, 1},			// ゲーム開始音
	{"data/SOUNDS/SE/Enemy_Hit.wav", CATEGORY_SE, 1},		// 敵に見つかった音
	{"data/SOUNDS/SE/Enemy_Grab.wav", CATEGORY_SE, 1},		// 敵に掴まれた音 (胸ぐらをつかむ)
	{"data/SOUNDS/SE/Drift.wav", CATEGORY_SE, 1},			// ドリフト音 (ループ)
	{"data/SOUNDS/SE/Drift_Boost.wav", CATEGORY_SE, 2},	// ドリフト後の加速音
	{"data/SOUNDS/SE/Petal_Jump.wav", CATEGORY_SE, 2},		// 花弁でジャンプする音
};

//==================================================================================
// コンストラクタ
//==================================================================================
CSound::CSound()
{
	m_pXAudio2 = nullptr;
	m_pMasteringVoice = nullptr;
	m_fMasterVolume = 1.0f;
	m_labelBGM = LABEL_MAX;
	m_labelWaitSE = LABEL_MAX;
	m_labelNextBGM = LABEL_MAX;
	m_bHoldBGM = false;
	m_labelHoldBGM = LABEL_MAX;
	m_bPause = false;
	m_bMute = false;
	m_bInitCOM = false;

	// 種類ごとのサブミックスボイスと音量を用意する
	m_apSubmixVoice.assign(CATEGORY_MAX, nullptr);
	m_aCategoryVolume.assign(CATEGORY_MAX, 1.0f);
}

//==================================================================================
// デストラクタ
//==================================================================================
CSound::~CSound()
{

}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CSound::Init(HWND hWnd)
{
	HRESULT hr;

	// COMライブラリの初期化
	hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);

	// COMが使えないとXAudio2を作れないので、失敗したら終了する
	if (FAILED(hr))
	{
		MessageBox(hWnd, "COMライブラリの初期化に失敗！", "警告！", MB_ICONWARNING);
		return E_FAIL;
	}
	m_bInitCOM = true;

	// XAudio2オブジェクトの作成
	hr = XAudio2Create(&m_pXAudio2, 0);

	// XAudio2が無いと音を鳴らせないので、作成に失敗したら後始末して終了する
	if (FAILED(hr))
	{
		MessageBox(hWnd, "XAudio2オブジェクトの作成に失敗！", "警告！", MB_ICONWARNING);
		Uninit();
		return E_FAIL;
	}

	// マスターボイスの生成
	hr = m_pXAudio2->CreateMasteringVoice(&m_pMasteringVoice);

	// 出力先が無いと音を鳴らせないので、生成に失敗したら後始末して終了する
	if (FAILED(hr))
	{
		MessageBox(hWnd, "マスターボイスの生成に失敗！", "警告！", MB_ICONWARNING);
		Uninit();
		return E_FAIL;
	}

	// 全体の音量を反映 (ミュート中は無音)
	ApplyMasterVolume();

	//--- 種類ごとのサブミックスボイスの生成 ---//
	XAUDIO2_VOICE_DETAILS details;

	// サブミックスをマスターと同じチャンネル数・周波数で作るため、マスターの情報を取得
	m_pMasteringVoice->GetVoiceDetails(&details);

	for (int nCntCategory = 0; nCntCategory < CATEGORY_MAX; nCntCategory++)
	{
		// サブミックスボイスの生成
		hr = m_pXAudio2->CreateSubmixVoice(&m_apSubmixVoice[nCntCategory], details.InputChannels, details.InputSampleRate);

		// 種類ごとの出力先が無いと音を鳴らせないので、生成に失敗したら後始末して終了する
		if (FAILED(hr))
		{
			MessageBox(hWnd, "サブミックスボイスの生成に失敗！", "警告！", MB_ICONWARNING);
			Uninit();
			return E_FAIL;
		}

		// 種類ごとの音量を反映
		m_apSubmixVoice[nCntCategory]->SetVolume(m_aCategoryVolume[nCntCategory]);
	}

	//--- サウンドデータの読み込み ---//
	m_aSound.resize(LABEL_MAX);

	for (int nCntSound = 0; nCntSound < LABEL_MAX; nCntSound++)
	{
		// フェード情報の初期化
		m_aSound[nCntSound].nNextVoice = 0;
		m_aSound[nCntSound].fFadeVolume = 1.0f;
		m_aSound[nCntSound].fFadeTarget = 1.0f;
		m_aSound[nCntSound].fFadeStep = 0.0f;

		// 読み込めなかった音は鳴らさないだけにして、ゲームは続ける
		if (FAILED(LoadWave(nCntSound)))
		{
			// 読み込み失敗をデバッグ出力に表示
			OutputDebugString("サウンドの読み込みに失敗：");
			OutputDebugString(m_aSoundInfo[nCntSound].pFilename);
			OutputDebugString("\n");
		}
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CSound::Uninit(void)
{
	// ソースボイスはサブミックスへ音を送っているので、サブミックスより先に破棄する
	for (int nCntSound = 0; nCntSound < (int)m_aSound.size(); nCntSound++)
	{
		// ソースボイスとオーディオデータの破棄
		ReleaseVoice(nCntSound);
	}
	m_aSound.clear();

	for (int nCntCategory = 0; nCntCategory < (int)m_apSubmixVoice.size(); nCntCategory++)
	{
		// サブミックスボイスが生成されていれば破棄する
		if (m_apSubmixVoice[nCntCategory] != nullptr)
		{
			m_apSubmixVoice[nCntCategory]->DestroyVoice();
			m_apSubmixVoice[nCntCategory] = nullptr;
		}
	}

	// マスターボイスが生成されていれば破棄する
	if (m_pMasteringVoice != nullptr)
	{
		m_pMasteringVoice->DestroyVoice();
		m_pMasteringVoice = nullptr;
	}

	// XAudio2オブジェクトが生成されていれば開放する
	if (m_pXAudio2 != nullptr)
	{
		m_pXAudio2->Release();
		m_pXAudio2 = nullptr;
	}

	// 初期化に成功したときだけCOMライブラリを終了する
	if (m_bInitCOM == true)
	{
		CoUninitialize();
		m_bInitCOM = false;
	}

	m_labelBGM = LABEL_MAX;
	m_labelWaitSE = LABEL_MAX;
	m_labelNextBGM = LABEL_MAX;
	m_bHoldBGM = false;
	m_labelHoldBGM = LABEL_MAX;
	m_bPause = false;
}

//==================================================================================
// 更新 (フェード処理、毎フレーム呼ぶ)
//==================================================================================
void CSound::Update(void)
{
	// (BGMは一時停止中も鳴り続けるので、一時停止中もフェードを進める)

	// SEが鳴り終わるのを待っているBGMがあり、SEが鳴り終わったら、そのBGMを流す
	if (m_labelNextBGM != LABEL_MAX && IsPlaying(m_labelWaitSE) == false)
	{
		// 待ちを消してから流す (PlayBGMでも待ちは消える)
		LABEL labelNext = m_labelNextBGM;
		m_labelWaitSE = LABEL_MAX;
		m_labelNextBGM = LABEL_MAX;
		PlayBGM(labelNext);
	}

	for (int nCntSound = 0; nCntSound < (int)m_aSound.size(); nCntSound++)
	{
		SOUNDDATA& sound = m_aSound[nCntSound];

		// フェード中でなければ何もしない
		if (sound.fFadeStep == 0.0f)
		{
			continue;
		}

		float fVolume = sound.fFadeVolume + sound.fFadeStep;

		// 目標の音量を越えたら、目標で止めてフェードを終える
		if ((sound.fFadeStep > 0.0f && fVolume >= sound.fFadeTarget) || (sound.fFadeStep < 0.0f && fVolume <= sound.fFadeTarget))
		{
			fVolume = sound.fFadeTarget;
			sound.fFadeStep = 0.0f;
		}

		// フェード後の音量を反映
		SetFadeVolume(nCntSound, fVolume);

		// フェードアウトし終わった音は鳴らしておく必要が無いので止める
		if (sound.fFadeStep == 0.0f && fVolume <= 0.0f)
		{
			Stop((LABEL)nCntSound);
		}
	}
}

//==================================================================================
// 再生 (BGMは切り替え、SEは鳴っている音を残して重ねて鳴らす)
//==================================================================================
HRESULT CSound::Play(LABEL label)
{
	// 範囲外のラベルは再生できないので何もしない
	if (IsValidLabel(label) == false)
	{
		return E_INVALIDARG;
	}

	// BGMは1曲ずつ鳴らすので、BGMの切り替え処理で再生する
	if (m_aSoundInfo[label].category == CATEGORY_BGM)
	{
		return PlayBGM(label);
	}

	SOUNDDATA& sound = m_aSound[label];

	// 読み込めていない音は再生できないので何もしない
	if (sound.aVoice.empty() == true)
	{
		return E_FAIL;
	}

	//--- 鳴らすボイスを選ぶ ---//
	int nVoice = -1;

	for (int nCntVoice = 0; nCntVoice < (int)sound.aVoice.size(); nCntVoice++)
	{
		// 鳴っていないボイスがあれば、それを使う
		if (IsVoicePlaying(sound.aVoice[nCntVoice]) == false)
		{
			nVoice = nCntVoice;
			break;
		}
	}

	// 全部鳴っていれば、一番前に鳴らしたボイスを上書きする
	if (nVoice < 0)
	{
		nVoice = sound.nNextVoice;
	}
	sound.nNextVoice = (nVoice + 1) % (int)sound.aVoice.size();

	VOICE& voice = sound.aVoice[nVoice];

	// 残っている音を止めて、音量を元に戻す
	StopVoice(voice);
	voice.pSourceVoice->SetVolume(1.0f);

	//--- 再生 ---//
	XAUDIO2_BUFFER buffer;

	// バッファの値設定 (SEはループしない)
	memset(&buffer, 0, sizeof(XAUDIO2_BUFFER));
	buffer.AudioBytes = (UINT32)sound.aAudio.size();
	buffer.pAudioData = sound.aAudio.data();
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = 0;

	// オーディオバッファを登録して再生
	voice.pSourceVoice->SubmitSourceBuffer(&buffer);
	voice.pSourceVoice->Start(0);

	return S_OK;
}

//==================================================================================
// BGMの再生 (nFadeFrameが1以上なら、そのフレーム数でクロスフェードする)
//==================================================================================
HRESULT CSound::PlayBGM(LABEL label, int nFadeFrame)
{
	// 範囲外のラベルは再生できないので何もしない
	if (IsValidLabel(label) == false)
	{
		return E_INVALIDARG;
	}

	// SEはBGMとして鳴らせないので何もしない
	if (m_aSoundInfo[label].category != CATEGORY_BGM)
	{
		return E_INVALIDARG;
	}

	// BGMを待たせている間は流さず、待たせるのをやめたときに流すBGMとして覚えておく
	if (m_bHoldBGM == true)
	{
		// SEの後に流す予定だったBGMより、後から頼まれたこのBGMを優先する
		m_labelWaitSE = LABEL_MAX;
		m_labelNextBGM = LABEL_MAX;
		m_labelHoldBGM = label;
		return S_OK;
	}

	// 同じBGMが鳴っていれば、最初からにせずそのまま流す
	if (label == m_labelBGM && IsPlaying(label) == true)
	{
		return S_OK;
	}

	// 別のBGMを流すので、SEの後に流す予定だったBGMは取り消す
	m_labelWaitSE = LABEL_MAX;
	m_labelNextBGM = LABEL_MAX;

	// 今のBGMをフェードアウトさせる
	FadeOutBGM(nFadeFrame);

	SOUNDDATA& sound = m_aSound[label];

	// 読み込めていない音は再生できないので何もしない
	if (sound.aVoice.empty() == true)
	{
		return E_FAIL;
	}

	VOICE& voice = sound.aVoice[0];

	// フェードアウト中の同じBGMが残っていれば止める
	StopVoice(voice);

	//--- 再生 ---//
	XAUDIO2_BUFFER buffer;

	// バッファの値設定 (BGMは無限ループ)
	memset(&buffer, 0, sizeof(XAUDIO2_BUFFER));
	buffer.AudioBytes = (UINT32)sound.aAudio.size();
	buffer.pAudioData = sound.aAudio.data();
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = XAUDIO2_LOOP_INFINITE;

	// フェードする時間があれば、無音からフェードインする
	if (nFadeFrame > 0)
	{
		// 無音にしてからフェードインを始める
		SetFadeVolume(label, 0.0f);
		StartFade(label, 1.0f, nFadeFrame);
	}
	else
	{
		// フェードせず、最初から元の音量で鳴らす
		sound.fFadeStep = 0.0f;
		SetFadeVolume(label, 1.0f);
	}

	// オーディオバッファを登録して再生
	voice.pSourceVoice->SubmitSourceBuffer(&buffer);
	voice.pSourceVoice->Start(0);

	m_labelBGM = label;

	return S_OK;
}

//==================================================================================
// 再生中のBGMをフェードアウト (nFadeFrameが0以下ならすぐ止める)
//==================================================================================
void CSound::FadeOutBGM(int nFadeFrame)
{
	// BGMを消すので、SEの後に流す予定だったBGMも取り消す (消した後に勝手に流れないようにする)
	m_labelWaitSE = LABEL_MAX;
	m_labelNextBGM = LABEL_MAX;

	// BGMが鳴っていなければ何もしない
	if (m_labelBGM == LABEL_MAX)
	{
		return;
	}

	LABEL label = m_labelBGM;
	m_labelBGM = LABEL_MAX;

	// フェードする時間が無ければ、すぐ止める
	if (nFadeFrame <= 0)
	{
		Stop(label);
		return;
	}

	// 無音までフェードアウトさせる (無音になったらUpdateで止まる)
	StartFade(label, 0.0f, nFadeFrame);
}

//==================================================================================
// BGMを待たせる・待たせるのをやめる (画面のフェード中、次のBGMを流さずに待たせる)
//==================================================================================
void CSound::HoldBGM(bool bHold)
{
	// 待たせ始めるときは、やめるまでに頼まれたBGMを覚えるだけにする
	if (bHold == true)
	{
		m_bHoldBGM = true;
		return;
	}

	m_bHoldBGM = false;

	// 待たせている間に頼まれたBGMがあれば、ここで流す
	if (m_labelHoldBGM != LABEL_MAX)
	{
		LABEL label = m_labelHoldBGM;
		m_labelHoldBGM = LABEL_MAX;
		PlayBGM(label);
	}
}

//==================================================================================
// SEを鳴らし、鳴り終わってからBGMを流す (今のBGMはnFadeOutFrameで消える)
//==================================================================================
HRESULT CSound::PlayBGMAfterSE(LABEL labelSE, LABEL labelBGM, int nFadeOutFrame)
{
	// 範囲外のラベルは再生できないので何もしない
	if (IsValidLabel(labelSE) == false || IsValidLabel(labelBGM) == false)
	{
		return E_INVALIDARG;
	}

	// そのBGMが既に流れている、またはSEの後に流す予定なら、SEを鳴らし直さない
	if ((labelBGM == m_labelBGM && IsPlaying(labelBGM) == true) || labelBGM == m_labelNextBGM)
	{
		return S_OK;
	}

	// 今のBGMをフェードアウトさせて、SEが目立つようにする
	FadeOutBGM(nFadeOutFrame);

	// SEを鳴らせなければ、待たずにすぐBGMを流す
	if (FAILED(Play(labelSE)))
	{
		return PlayBGM(labelBGM);
	}

	// SEが鳴り終わったらUpdateでBGMを流す
	m_labelWaitSE = labelSE;
	m_labelNextBGM = labelBGM;

	return S_OK;
}

//==================================================================================
// SEをループで鳴らす (鳴っていればそのまま続け、消えかけていれば元の音量に戻す)
//==================================================================================
HRESULT CSound::PlayLoop(LABEL label)
{
	// 範囲外のラベルは再生できないので何もしない
	if (IsValidLabel(label) == false)
	{
		return E_INVALIDARG;
	}

	SOUNDDATA& sound = m_aSound[label];

	// 読み込めていない音は再生できないので何もしない
	if (sound.aVoice.empty() == true)
	{
		return E_FAIL;
	}

	// 既に鳴っていれば最初からにせず、フェードアウト中なら元の音量に戻す
	if (IsPlaying(label) == true)
	{
		sound.fFadeStep = 0.0f;
		SetFadeVolume(label, 1.0f);
		return S_OK;
	}

	VOICE& voice = sound.aVoice[0];

	// 残っている音を止めて、元の音量で鳴らす
	StopVoice(voice);
	sound.fFadeStep = 0.0f;
	SetFadeVolume(label, 1.0f);

	//--- 再生 ---//
	XAUDIO2_BUFFER buffer;

	// バッファの値設定 (止めるまで無限ループ)
	memset(&buffer, 0, sizeof(XAUDIO2_BUFFER));
	buffer.AudioBytes = (UINT32)sound.aAudio.size();
	buffer.pAudioData = sound.aAudio.data();
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = XAUDIO2_LOOP_INFINITE;

	// オーディオバッファを登録して再生
	voice.pSourceVoice->SubmitSourceBuffer(&buffer);
	voice.pSourceVoice->Start(0);

	return S_OK;
}

//==================================================================================
// ループしているSEを止める (nFadeFrameが1以上なら、そのフレーム数で消してから止める)
//==================================================================================
void CSound::StopLoop(LABEL label, int nFadeFrame)
{
	// 範囲外のラベル、または鳴っていない音は止めるものが無い
	if (IsValidLabel(label) == false || IsPlaying(label) == false)
	{
		return;
	}

	// フェードする時間が無ければ、すぐ止める
	if (nFadeFrame <= 0)
	{
		Stop(label);
		return;
	}

	// 既に無音へ向かってフェード中なら、そのまま続ける (やり直すと止まるのが遅れる)
	if (m_aSound[label].fFadeStep < 0.0f && m_aSound[label].fFadeTarget <= 0.0f)
	{
		return;
	}

	// 無音までフェードアウトさせる (無音になったらUpdateで止まる)
	StartFade(label, 0.0f, nFadeFrame);
}

//==================================================================================
// 停止 (ラベル指定)
//==================================================================================
void CSound::Stop(LABEL label)
{
	// 範囲外のラベルは止められないので何もしない
	if (IsValidLabel(label) == false)
	{
		return;
	}

	SOUNDDATA& sound = m_aSound[label];

	// 全てのボイスを止める
	for (VOICE& voice : sound.aVoice)
	{
		StopVoice(voice);
	}
	sound.fFadeStep = 0.0f;

	// 止めたのが今のBGMなら、BGMは鳴っていない状態にする
	if (label == m_labelBGM)
	{
		m_labelBGM = LABEL_MAX;
	}
}

//==================================================================================
// 停止 (全て)
//==================================================================================
void CSound::Stop(void)
{
	for (int nCntSound = 0; nCntSound < (int)m_aSound.size(); nCntSound++)
	{
		// サウンドを1つずつ止める
		Stop((LABEL)nCntSound);
	}

	// 全部止めたので、SEの後に流す予定だったBGMと待たせているBGMも取り消す
	m_labelWaitSE = LABEL_MAX;
	m_labelNextBGM = LABEL_MAX;
	m_labelHoldBGM = LABEL_MAX;
}

//==================================================================================
// 再生中か (一時停止中のものも含む)
//==================================================================================
bool CSound::IsPlaying(LABEL label)
{
	// 範囲外のラベルは鳴っていない扱いにする
	if (IsValidLabel(label) == false)
	{
		return false;
	}

	for (const VOICE& voice : m_aSound[label].aVoice)
	{
		// 1つでも鳴っているボイスがあれば再生中
		if (IsVoicePlaying(voice) == true)
		{
			return true;
		}
	}

	return false;
}

//==================================================================================
// 一時停止 (鳴っているSEを、続きから再開できるように止める。BGMは止めずに流し続ける)
//==================================================================================
void CSound::Pause(void)
{
	// 既に一時停止中なら何もしない
	if (m_bPause == true)
	{
		return;
	}

	for (int nCntSound = 0; nCntSound < (int)m_aSound.size(); nCntSound++)
	{
		// BGMはポーズ中も流しておくので止めない
		if (m_aSoundInfo[nCntSound].category == CATEGORY_BGM)
		{
			continue;
		}

		for (VOICE& voice : m_aSound[nCntSound].aVoice)
		{
			// 鳴っているボイスだけ止めて、再開できるように覚えておく
			if (IsVoicePlaying(voice) == true)
			{
				voice.pSourceVoice->Stop(0);
				voice.bPause = true;
			}
		}
	}

	m_bPause = true;
}

//==================================================================================
// 再開 (一時停止で止めた音を続きから鳴らす)
//==================================================================================
void CSound::Resume(void)
{
	// 一時停止中でなければ何もしない
	if (m_bPause == false)
	{
		return;
	}

	for (SOUNDDATA& sound : m_aSound)
	{
		for (VOICE& voice : sound.aVoice)
		{
			// 一時停止で止めたボイスだけ再開する
			if (voice.bPause == true)
			{
				voice.pSourceVoice->Start(0);
				voice.bPause = false;
			}
		}
	}

	m_bPause = false;
}

//==================================================================================
// 一時停止を捨てる (一時停止で止めた音は消し、一時停止中に鳴らした音は残す)
//==================================================================================
void CSound::DiscardPause(void)
{
	// 一時停止中でなければ何もしない
	if (m_bPause == false)
	{
		return;
	}

	for (int nCntSound = 0; nCntSound < (int)m_aSound.size(); nCntSound++)
	{
		SOUNDDATA& sound = m_aSound[nCntSound];
		bool bStop = false;

		for (VOICE& voice : sound.aVoice)
		{
			// 一時停止で止めたボイスだけ消す
			if (voice.bPause == true)
			{
				StopVoice(voice);
				bStop = true;
			}
		}

		// 消した音がもう鳴っていなければ、フェードを終える
		if (bStop == true && IsPlaying((LABEL)nCntSound) == false)
		{
			sound.fFadeStep = 0.0f;

			// 消したのが今のBGMなら、BGMは鳴っていない状態にする
			if (nCntSound == m_labelBGM)
			{
				m_labelBGM = LABEL_MAX;
			}
		}
	}

	// 止めた音の後に流す予定だったBGMも取り消す
	m_labelWaitSE = LABEL_MAX;
	m_labelNextBGM = LABEL_MAX;

	m_bPause = false;
}

//==================================================================================
// 全体の音量設定
//==================================================================================
void CSound::SetMasterVolume(float fVolume)
{
	m_fMasterVolume = ClampVolume(fVolume);

	// マスターボイスがあれば音量を反映 (無ければInitで反映される)
	if (m_pMasteringVoice != nullptr)
	{
		ApplyMasterVolume();
	}
}

//==================================================================================
// ミュートの設定 (ミュート中も音は鳴り続けていて、解除すると続きが聞こえる)
//==================================================================================
void CSound::SetMute(bool bMute)
{
	m_bMute = bMute;

	// マスターボイスに反映 (無ければInitで反映される)
	ApplyMasterVolume();
}

//==================================================================================
// マスターボイスに音量を反映 (ミュート中は無音にする)
//==================================================================================
void CSound::ApplyMasterVolume(void)
{
	// マスターボイスが無ければ反映できない
	if (m_pMasteringVoice == nullptr)
	{
		return;
	}

	// ミュート中は無音、そうでなければ全体の音量にする
	m_pMasteringVoice->SetVolume(m_bMute ? 0.0f : m_fMasterVolume);
}

//==================================================================================
// 種類ごとの音量設定
//==================================================================================
void CSound::SetCategoryVolume(CATEGORY category, float fVolume)
{
	// 範囲外の種類は設定できないので何もしない
	if (category < 0 || category >= CATEGORY_MAX)
	{
		return;
	}

	m_aCategoryVolume[category] = ClampVolume(fVolume);

	// サブミックスボイスがあれば音量を反映 (無ければInitで反映される)
	if (m_apSubmixVoice[category] != nullptr)
	{
		m_apSubmixVoice[category]->SetVolume(m_aCategoryVolume[category]);
	}
}

//==================================================================================
// 種類ごとの音量取得
//==================================================================================
float CSound::GetCategoryVolume(CATEGORY category)
{
	// 範囲外の種類は音量が無いので0を返す
	if (category < 0 || category >= CATEGORY_MAX)
	{
		return 0.0f;
	}

	return m_aCategoryVolume[category];
}

//==================================================================================
// WAVEファイルの読み込みとボイスの生成
//==================================================================================
HRESULT CSound::LoadWave(int nIdx)
{
	HRESULT hr;
	DWORD dwChunkSize = 0;
	DWORD dwChunkPosition = 0;
	DWORD dwFiletype;
	WAVEFORMATEXTENSIBLE wfx;
	SOUNDDATA& sound = m_aSound[nIdx];
	const SOUNDINFO& info = m_aSoundInfo[nIdx];

	// フォーマット情報のクリア
	memset(&wfx, 0, sizeof(WAVEFORMATEXTENSIBLE));

	// サウンドデータファイルを開く
	HANDLE hFile = CreateFile(info.pFilename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

	// ファイルが無ければ読み込めないので終了する
	if (hFile == INVALID_HANDLE_VALUE)
	{
		return HRESULT_FROM_WIN32(GetLastError());
	}

	//--- WAVEファイルのチェック ---//
	hr = CheckChunk(hFile, 'FFIR', &dwChunkSize, &dwChunkPosition);

	// RIFFチャンクが無ければWAVEファイルではないので終了する
	if (hr != S_OK)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// ファイルタイプを読み込む
	hr = ReadChunkData(hFile, &dwFiletype, sizeof(DWORD), dwChunkPosition);

	// ファイルタイプが読めない、またはWAVEでなければ終了する
	if (FAILED(hr) || dwFiletype != 'EVAW')
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	//--- フォーマットチェック ---//
	hr = CheckChunk(hFile, ' tmf', &dwChunkSize, &dwChunkPosition);

	// fmtチャンクが無ければ音の形式が分からないので終了する
	if (hr != S_OK)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// fmtチャンクが構造体より大きいと書き込みがはみ出すので、収まる分だけ読む
	if (dwChunkSize > sizeof(WAVEFORMATEXTENSIBLE))
	{
		dwChunkSize = sizeof(WAVEFORMATEXTENSIBLE);
	}

	// フォーマット情報を読み込む
	hr = ReadChunkData(hFile, &wfx, dwChunkSize, dwChunkPosition);

	// フォーマット情報が読めなければ終了する
	if (FAILED(hr))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	//--- オーディオデータの読み込み ---//
	hr = CheckChunk(hFile, 'atad', &dwChunkSize, &dwChunkPosition);

	// dataチャンクが無い、または空なら鳴らす音が無いので終了する
	if (hr != S_OK || dwChunkSize == 0)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// オーディオデータの領域を確保して読み込む
	sound.aAudio.resize(dwChunkSize);
	hr = ReadChunkData(hFile, sound.aAudio.data(), dwChunkSize, dwChunkPosition);

	// ファイルは読み終わったので閉じる
	CloseHandle(hFile);

	// オーディオデータが読めなければ確保した領域を開放して終了する
	if (FAILED(hr))
	{
		ReleaseVoice(nIdx);
		return E_FAIL;
	}

	//--- ボイスの生成 ---//
	// 種類ごとのサブミックスボイスへ音を送るように設定する
	XAUDIO2_SEND_DESCRIPTOR send = { 0, m_apSubmixVoice[info.category] };
	XAUDIO2_VOICE_SENDS sendList = { 1, &send };

	// 同時に鳴らせる数は最低1つにする
	int nNumVoice = info.nNumVoice;
	if (nNumVoice < 1)
	{
		nNumVoice = 1;
	}

	for (int nCntVoice = 0; nCntVoice < nNumVoice; nCntVoice++)
	{
		VOICE voice;
		voice.pSourceVoice = nullptr;
		voice.bPause = false;

		// ソースボイスの生成
		hr = m_pXAudio2->CreateSourceVoice(&voice.pSourceVoice, &(wfx.Format), 0, XAUDIO2_DEFAULT_FREQ_RATIO, nullptr, &sendList, nullptr);

		// ソースボイスが無いと鳴らせないので、作った分を破棄して終了する
		if (FAILED(hr))
		{
			ReleaseVoice(nIdx);
			return E_FAIL;
		}

		// 作ったボイスを登録
		sound.aVoice.push_back(voice);
	}

	return S_OK;
}

//==================================================================================
// ボイスとオーディオデータの破棄
//==================================================================================
void CSound::ReleaseVoice(int nIdx)
{
	SOUNDDATA& sound = m_aSound[nIdx];

	for (VOICE& voice : sound.aVoice)
	{
		// ソースボイスが生成されていれば、停止して破棄する
		if (voice.pSourceVoice != nullptr)
		{
			voice.pSourceVoice->Stop(0);
			voice.pSourceVoice->DestroyVoice();
			voice.pSourceVoice = nullptr;
		}
	}

	// ボイスとオーディオデータの領域を開放する
	sound.aVoice.clear();
	std::vector<BYTE>().swap(sound.aAudio);
}

//==================================================================================
// ボイス1つを停止 (残っているバッファも消す)
//==================================================================================
void CSound::StopVoice(VOICE& voice)
{
	// ソースボイスが無ければ止めるものが無い
	if (voice.pSourceVoice == nullptr)
	{
		return;
	}

	// 止めて残っているバッファを消す
	voice.pSourceVoice->Stop(0);
	voice.pSourceVoice->FlushSourceBuffers();
	voice.bPause = false;
}

//==================================================================================
// ボイス1つが再生中か (バッファが残っていれば再生中)
//==================================================================================
bool CSound::IsVoicePlaying(const VOICE& voice)
{
	// ソースボイスが無ければ鳴っていない
	if (voice.pSourceVoice == nullptr)
	{
		return false;
	}

	XAUDIO2_VOICE_STATE xa2state;

	// 再生状態を取得
	voice.pSourceVoice->GetState(&xa2state);

	return (xa2state.BuffersQueued != 0);
}

//==================================================================================
// フェード用の音量を設定 (そのサウンドの全ボイスに反映する)
//==================================================================================
void CSound::SetFadeVolume(int nIdx, float fVolume)
{
	SOUNDDATA& sound = m_aSound[nIdx];
	sound.fFadeVolume = ClampVolume(fVolume);

	for (VOICE& voice : sound.aVoice)
	{
		// ソースボイスがあれば音量を反映
		if (voice.pSourceVoice != nullptr)
		{
			voice.pSourceVoice->SetVolume(sound.fFadeVolume);
		}
	}
}

//==================================================================================
// フェード開始 (今の音量からfTargetまで、nFadeFrameかけて変える)
//==================================================================================
void CSound::StartFade(int nIdx, float fTarget, int nFadeFrame)
{
	SOUNDDATA& sound = m_aSound[nIdx];
	sound.fFadeTarget = ClampVolume(fTarget);

	// フェードする時間が無い、または既に目標の音量なら、すぐ目標の音量にする
	if (nFadeFrame <= 0 || sound.fFadeVolume == sound.fFadeTarget)
	{
		sound.fFadeStep = 0.0f;
		SetFadeVolume(nIdx, sound.fFadeTarget);
		return;
	}

	// 1フレームで変える音量を求める
	sound.fFadeStep = (sound.fFadeTarget - sound.fFadeVolume) / (float)nFadeFrame;
}

//==================================================================================
// 使えるラベルか (範囲内で、Initでサウンドを用意済み)
//==================================================================================
bool CSound::IsValidLabel(LABEL label)
{
	return (label >= 0 && label < LABEL_MAX && label < (int)m_aSound.size());
}

//==================================================================================
// 音量を0.0f～1.0fに収める
//==================================================================================
float CSound::ClampVolume(float fVolume)
{
	// 0より小さい音量は無音にする
	if (fVolume < 0.0f)
	{
		return 0.0f;
	}

	// 1より大きい音量は元の大きさにする
	if (fVolume > 1.0f)
	{
		return 1.0f;
	}

	return fVolume;
}

//==================================================================================
// チャンクのチェック (見つかればS_OK、見つからなければS_FALSE)
//==================================================================================
HRESULT CSound::CheckChunk(HANDLE hFile, DWORD format, DWORD* pChunkSize, DWORD* pChunkDataPosition)
{
	DWORD dwRead;
	DWORD dwChunkType;
	DWORD dwChunkDataSize;
	DWORD dwRIFFDataSize = 0;
	DWORD dwFileType;
	DWORD dwOffset = 0;

	// ファイルポインタを先頭に移動できなければ終了する
	if (SetFilePointer(hFile, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
	{
		return HRESULT_FROM_WIN32(GetLastError());
	}

	while (true)
	{
		// チャンクの種類を読み込み、読めなければ終了する
		if (ReadFile(hFile, &dwChunkType, sizeof(DWORD), &dwRead, NULL) == 0)
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		// ファイルの終わりまで来たら、見つからなかったとして終了する
		if (dwRead < sizeof(DWORD))
		{
			return S_FALSE;
		}

		// チャンクのサイズを読み込み、読めなければ終了する
		if (ReadFile(hFile, &dwChunkDataSize, sizeof(DWORD), &dwRead, NULL) == 0 || dwRead < sizeof(DWORD))
		{
			return E_FAIL;
		}

		switch (dwChunkType)
		{
		case 'FFIR':
			// RIFFチャンクは中身のサイズを保存し、ファイルタイプ分だけ進める
			dwRIFFDataSize = dwChunkDataSize;
			dwChunkDataSize = 4;

			// ファイルタイプを読み込み、読めなければ終了する
			if (ReadFile(hFile, &dwFileType, sizeof(DWORD), &dwRead, NULL) == 0)
			{
				return HRESULT_FROM_WIN32(GetLastError());
			}
			break;

		default:
			// 探しているチャンク以外は、データ分だけファイルポインタを進める
			if (SetFilePointer(hFile, dwChunkDataSize, NULL, FILE_CURRENT) == INVALID_SET_FILE_POINTER)
			{
				return HRESULT_FROM_WIN32(GetLastError());
			}
		}

		dwOffset += sizeof(DWORD) * 2;

		// 探しているチャンクなら、サイズと位置を返す
		if (dwChunkType == format)
		{
			*pChunkSize = dwChunkDataSize;
			*pChunkDataPosition = dwOffset;
			return S_OK;
		}

		dwOffset += dwChunkDataSize;

		// RIFFの範囲を読み終えたら、見つからなかったとして終了する
		if (dwOffset >= dwRIFFDataSize + sizeof(DWORD) * 2)
		{
			return S_FALSE;
		}
	}
}

//==================================================================================
// チャンクデータの読み込み
//==================================================================================
HRESULT CSound::ReadChunkData(HANDLE hFile, void* pBuffer, DWORD dwBuffersize, DWORD dwBufferoffset)
{
	DWORD dwRead;

	// ファイルポインタを指定位置まで移動できなければ終了する
	if (SetFilePointer(hFile, dwBufferoffset, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
	{
		return HRESULT_FROM_WIN32(GetLastError());
	}

	// データを読み込めなければ終了する
	if (ReadFile(hFile, pBuffer, dwBuffersize, &dwRead, NULL) == 0)
	{
		return HRESULT_FROM_WIN32(GetLastError());
	}

	// ファイルが途中で終わっていて、指定サイズ分読めなければ失敗にする
	if (dwRead < dwBuffersize)
	{
		return E_FAIL;
	}

	return S_OK;
}
