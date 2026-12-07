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

//==================================================================================
// コンストラクタ
//==================================================================================
CSound::CSound()
{
	m_pXAudio2 = nullptr;
	m_pMasteringVoice = nullptr;
	m_bInitCOM = false;
	m_bPause = false;

	for (int nCntCategory = 0; nCntCategory < CATEGORY_MAX; nCntCategory++)
	{
		m_apSubmixVoice[nCntCategory] = nullptr;
		m_afVolume[nCntCategory] = 1.0f;
	}

	m_nCurrentBGM = -1;
	m_fade = FADE_NONE;
	m_nFadeFrame = 0;
	m_nFadeCount = 0;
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

	//--- 種類ごとのサブミックスボイスを生成 ---//
	XAUDIO2_VOICE_DETAILS details;		// マスターボイスのチャンネル数とサンプルレート
	m_pMasteringVoice->GetVoiceDetails(&details);

	for (int nCntCategory = 0; nCntCategory < CATEGORY_MAX; nCntCategory++)
	{
		// マスターボイスと同じ形式でサブミックスボイスを生成
		hr = m_pXAudio2->CreateSubmixVoice(&m_apSubmixVoice[nCntCategory], details.InputChannels, details.InputSampleRate);

		// 音量をまとめる先が無いと鳴らせないので、生成に失敗したら後始末して終了する
		if (FAILED(hr))
		{
			MessageBox(hWnd, "サブミックスボイスの生成に失敗！", "警告！", MB_ICONWARNING);
			m_apSubmixVoice[nCntCategory] = nullptr;
			Uninit();
			return E_FAIL;
		}

		// 種類ごとの音量を反映
		m_apSubmixVoice[nCntCategory]->SetVolume(m_afVolume[nCntCategory]);
	}

	return S_OK;
}

//==================================================================================
// 終了
//==================================================================================
void CSound::Uninit(void)
{
	// 登録した音のボイスを全て破棄する (データはvectorと一緒に消える)
	for (auto& sound : m_vSound)
	{
		ReleaseVoices(&sound);
	}
	m_vSound.clear();
	m_nCurrentBGM = -1;
	m_fade = FADE_NONE;

	for (int nCntCategory = 0; nCntCategory < CATEGORY_MAX; nCntCategory++)
	{
		// サブミックスボイスが生成されていれば破棄する (ソースボイスより後に消す)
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
}

//==================================================================================
// 更新 (BGMのフェード処理)
//==================================================================================
void CSound::Update(void)
{
	// ポーズ中やフェードしていないときは何もしない
	if (m_bPause == true || m_fade == FADE_NONE)
	{
		return;
	}

	// 再生中のBGMが無ければフェードを終える
	if (IsValidIndex(m_nCurrentBGM) == false || m_vSound[m_nCurrentBGM].apVoice.empty())
	{
		m_fade = FADE_NONE;
		return;
	}

	IXAudio2SourceVoice* pVoice = m_vSound[m_nCurrentBGM].apVoice[0];	// 再生中のBGMのボイス

	// 経過フレームを進めて、フェードの進み具合(0.0～1.0)を求める
	m_nFadeCount++;
	float fRate = (float)m_nFadeCount / (float)m_nFadeFrame;

	// 最後まで進んだら1.0で止める
	if (fRate > 1.0f)
	{
		fRate = 1.0f;
	}

	// フェードインなら大きく、フェードアウトなら小さくしていく
	if (m_fade == FADE_IN)
	{
		pVoice->SetVolume(fRate);
	}
	else
	{
		pVoice->SetVolume(1.0f - fRate);
	}

	// フェードが終わったら状態を戻す
	if (fRate >= 1.0f)
	{
		// フェードアウトが終わったらBGMを止める
		if (m_fade == FADE_OUT)
		{
			StopCurrentBGM();
		}
		m_fade = FADE_NONE;
	}
}

//==================================================================================
// 音の登録 (登録した番号を返す。読み込み済みならその番号を返す)
//==================================================================================
int CSound::Register(const char* pFileName, CATEGORY category)
{
	// ファイル名が無い、または種類が範囲外なら登録できない
	if (pFileName == nullptr || category < 0 || category >= CATEGORY_MAX)
	{
		return -1;
	}

	//--- 読み込み済みか確認 ---//
	for (int nCntSound = 0; nCntSound < (int)m_vSound.size(); nCntSound++)
	{
		// 同じファイルが登録済みなら、その番号を返す
		if (m_vSound[nCntSound].fileName == pFileName)
		{
			return nCntSound;
		}
	}

	//--- 新規で登録 ---//
	SOUNDDATA sound;
	sound.fileName = pFileName;
	sound.category = category;
	memset(&sound.wfx, 0, sizeof(WAVEFORMATEXTENSIBLE));
	sound.nNextVoice = 0;

	// 読み込みとボイスの生成。失敗しても枠は確保し、その音だけ鳴らさない
	if (FAILED(LoadWave(&sound)) || FAILED(CreateVoices(&sound)))
	{
		// 読み込み失敗をデバッグ出力に表示
		OutputDebugString("サウンドの読み込みに失敗：");
		OutputDebugString(pFileName);
		OutputDebugString("\n");

		// 作りかけのボイスとデータを捨てる
		ReleaseVoices(&sound);
		sound.data.clear();
	}

	// 一覧に追加して番号を返す
	m_vSound.push_back(std::move(sound));
	return (int)m_vSound.size() - 1;
}

//==================================================================================
// BGMの再生 (前のBGMは止める。nFadeFrameが1以上ならフェードイン)
//==================================================================================
HRESULT CSound::PlayBGM(int nIdx, int nFadeFrame)
{
	// 番号が無効なら再生できない
	if (IsValidIndex(nIdx) == false)
	{
		return E_FAIL;
	}

	SOUNDDATA* pSound = &m_vSound[nIdx];		// 再生する音

	// BGMとして登録されていない、または読み込めていない音は再生できない
	if (pSound->category != CATEGORY_BGM || pSound->apVoice.empty())
	{
		return E_FAIL;
	}

	// 同じBGMがフェードアウト中でなく流れていれば、そのまま流し続ける
	if (nIdx == m_nCurrentBGM && m_fade != FADE_OUT)
	{
		return S_OK;
	}

	// 前のBGMを止める
	StopCurrentBGM();

	IXAudio2SourceVoice* pVoice = pSound->apVoice[0];		// BGMのボイス

	// フェードインするなら音量0から、しないなら最大音量で始める
	if (nFadeFrame > 0)
	{
		pVoice->SetVolume(0.0f);
		m_fade = FADE_IN;
		m_nFadeFrame = nFadeFrame;
		m_nFadeCount = 0;
	}
	else
	{
		pVoice->SetVolume(1.0f);
		m_fade = FADE_NONE;
	}

	// 再生中のBGMとして覚える
	m_nCurrentBGM = nIdx;

	// 最初から再生 (ポーズ中なら再開したときに鳴る)
	return StartVoice(pVoice, pSound);
}

//==================================================================================
// BGMの停止 (nFadeFrameが1以上ならフェードアウトしてから止める)
//==================================================================================
void CSound::StopBGM(int nFadeFrame)
{
	// BGMが流れていなければ何もしない
	if (IsValidIndex(m_nCurrentBGM) == false)
	{
		return;
	}

	// フェードアウトしないなら、すぐ止める
	if (nFadeFrame <= 0)
	{
		StopCurrentBGM();
		m_fade = FADE_NONE;
		return;
	}

	// フェードアウトを始める (止めるのはUpdateで行う)
	m_fade = FADE_OUT;
	m_nFadeFrame = nFadeFrame;
	m_nFadeCount = 0;
}

//==================================================================================
// 効果音の再生 (同じ音をSE_VOICE_NUM個まで重ねて鳴らせる)
//==================================================================================
HRESULT CSound::PlaySE(int nIdx)
{
	// 番号が無効なら再生できない
	if (IsValidIndex(nIdx) == false)
	{
		return E_FAIL;
	}

	SOUNDDATA* pSound = &m_vSound[nIdx];		// 再生する音

	// 効果音として登録されていない、または読み込めていない音は再生できない
	if (pSound->category != CATEGORY_SE || pSound->apVoice.empty())
	{
		return E_FAIL;
	}

	// 順番にボイスを使い回す。全部鳴っていれば、一番古いものから鳴らし直す
	IXAudio2SourceVoice* pVoice = pSound->apVoice[pSound->nNextVoice];
	pSound->nNextVoice = (pSound->nNextVoice + 1) % (int)pSound->apVoice.size();

	// 最初から再生
	return StartVoice(pVoice, pSound);
}

//==================================================================================
// 効果音を全て停止
//==================================================================================
void CSound::StopSE(void)
{
	for (auto& sound : m_vSound)
	{
		// BGMは止めない
		if (sound.category != CATEGORY_SE)
		{
			continue;
		}

		// 効果音のボイスを全て止める
		for (auto pVoice : sound.apVoice)
		{
			StopVoice(pVoice);
		}
	}
}

//==================================================================================
// 全ての音を停止
//==================================================================================
void CSound::StopAll(void)
{
	// BGMをすぐ止めてから、効果音も止める
	StopBGM(0);
	StopSE();
}

//==================================================================================
// ポーズ (鳴っている位置を保ったまま止める)
//==================================================================================
void CSound::Pause(void)
{
	// すでにポーズ中なら何もしない
	if (m_bPause == true)
	{
		return;
	}

	// 全てのボイスを一時停止 (バッファは消さないので、再開すると続きから鳴る)
	for (auto& sound : m_vSound)
	{
		for (auto pVoice : sound.apVoice)
		{
			pVoice->Stop(0);
		}
	}

	m_bPause = true;
}

//==================================================================================
// ポーズ解除 (止めた位置から再開)
//==================================================================================
void CSound::Resume(void)
{
	// ポーズ中でなければ何もしない
	if (m_bPause == false)
	{
		return;
	}

	for (auto& sound : m_vSound)
	{
		for (auto pVoice : sound.apVoice)
		{
			XAUDIO2_VOICE_STATE state;
			pVoice->GetState(&state);

			// 鳴っている途中だったボイスだけ再開する
			if (state.BuffersQueued != 0)
			{
				pVoice->Start(0);
			}
		}
	}

	m_bPause = false;
}

//==================================================================================
// 種類ごとの音量設定 (0.0～1.0)
//==================================================================================
void CSound::SetVolume(CATEGORY category, float fVolume)
{
	// 種類が範囲外なら何もしない
	if (category < 0 || category >= CATEGORY_MAX)
	{
		return;
	}

	// 0.0～1.0の範囲に収める
	if (fVolume < 0.0f)
	{
		fVolume = 0.0f;
	}
	else if (fVolume > 1.0f)
	{
		fVolume = 1.0f;
	}

	m_afVolume[category] = fVolume;

	// サブミックスボイスがあれば音量を反映する
	if (m_apSubmixVoice[category] != nullptr)
	{
		m_apSubmixVoice[category]->SetVolume(fVolume);
	}
}

//==================================================================================
// 種類ごとの音量取得
//==================================================================================
float CSound::GetVolume(CATEGORY category)
{
	// 種類が範囲外なら0を返す
	if (category < 0 || category >= CATEGORY_MAX)
	{
		return 0.0f;
	}

	return m_afVolume[category];
}

//==================================================================================
// 番号が登録済みの音を指しているか
//==================================================================================
bool CSound::IsValidIndex(int nIdx)
{
	return nIdx >= 0 && nIdx < (int)m_vSound.size();
}

//==================================================================================
// 再生中のBGMを止める
//==================================================================================
void CSound::StopCurrentBGM(void)
{
	// 再生中のBGMがあれば止める
	if (IsValidIndex(m_nCurrentBGM) == true && m_vSound[m_nCurrentBGM].apVoice.empty() == false)
	{
		StopVoice(m_vSound[m_nCurrentBGM].apVoice[0]);
	}

	m_nCurrentBGM = -1;
}

//==================================================================================
// ボイスを最初から再生
//==================================================================================
HRESULT CSound::StartVoice(IXAudio2SourceVoice* pVoice, const SOUNDDATA* pSound)
{
	XAUDIO2_BUFFER buffer;

	// バッファの値設定 (BGMはループ、効果音は1回)
	memset(&buffer, 0, sizeof(XAUDIO2_BUFFER));
	buffer.AudioBytes = (UINT32)pSound->data.size();
	buffer.pAudioData = pSound->data.data();
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = (pSound->category == CATEGORY_BGM) ? XAUDIO2_LOOP_INFINITE : 0;

	// 鳴っている途中なら止めて、残っているバッファを消す
	StopVoice(pVoice);

	// オーディオバッファを登録
	HRESULT hr = pVoice->SubmitSourceBuffer(&buffer);

	// 登録できなければ鳴らせないので終了する
	if (FAILED(hr))
	{
		return hr;
	}

	// ポーズ中は鳴らさず、再開したときに鳴らす
	if (m_bPause == true)
	{
		return S_OK;
	}

	// 再生
	return pVoice->Start(0);
}

//==================================================================================
// ボイスを止めてバッファを消す
//==================================================================================
void CSound::StopVoice(IXAudio2SourceVoice* pVoice)
{
	// ボイスが無ければ何もしない
	if (pVoice == nullptr)
	{
		return;
	}

	XAUDIO2_VOICE_STATE state;
	pVoice->GetState(&state);

	// 再生中なら、止めて残っているバッファを消す
	if (state.BuffersQueued != 0)
	{
		pVoice->Stop(0);
		pVoice->FlushSourceBuffers();
	}
}

//==================================================================================
// ボイスの生成 (BGMは1つ、効果音はSE_VOICE_NUM個)
//==================================================================================
HRESULT CSound::CreateVoices(SOUNDDATA* pSound)
{
	// XAudio2が無いとボイスを作れない
	if (m_pXAudio2 == nullptr)
	{
		return E_FAIL;
	}

	// 種類ごとのサブミックスボイスへ出力する設定
	XAUDIO2_SEND_DESCRIPTOR send = { 0, m_apSubmixVoice[pSound->category] };
	XAUDIO2_VOICE_SENDS sendList = { 1, &send };

	int nNumVoice = (pSound->category == CATEGORY_BGM) ? 1 : SE_VOICE_NUM;		// 作るボイスの数

	for (int nCntVoice = 0; nCntVoice < nNumVoice; nCntVoice++)
	{
		IXAudio2SourceVoice* pVoice = nullptr;

		// ソースボイスの生成
		HRESULT hr = m_pXAudio2->CreateSourceVoice(&pVoice, &(pSound->wfx.Format), 0, XAUDIO2_DEFAULT_FREQ_RATIO, NULL, &sendList, NULL);

		// 生成できなければ終了する (作った分は呼び出し元で破棄する)
		if (FAILED(hr))
		{
			return hr;
		}

		pSound->apVoice.push_back(pVoice);
	}

	return S_OK;
}

//==================================================================================
// ボイスの破棄
//==================================================================================
void CSound::ReleaseVoices(SOUNDDATA* pSound)
{
	for (auto& pVoice : pSound->apVoice)
	{
		// ボイスがあれば止めて破棄する
		if (pVoice != nullptr)
		{
			pVoice->Stop(0);
			pVoice->DestroyVoice();
			pVoice = nullptr;
		}
	}
	pSound->apVoice.clear();
}

//==================================================================================
// WAVEファイルの読み込み
//==================================================================================
HRESULT CSound::LoadWave(SOUNDDATA* pSound)
{
	HRESULT hr;
	DWORD dwChunkSize = 0;
	DWORD dwChunkPosition = 0;
	DWORD dwFiletype;

	// サウンドデータファイルを開く
	HANDLE hFile = CreateFile(pSound->fileName.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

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
	hr = ReadChunkData(hFile, &pSound->wfx, dwChunkSize, dwChunkPosition);

	// フォーマット情報が読めなければ終了する
	if (FAILED(hr))
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	//--- オーディオデータの読み込み ---//
	hr = CheckChunk(hFile, 'atad', &dwChunkSize, &dwChunkPosition);

	// dataチャンクが無ければ鳴らす音が無いので終了する
	if (hr != S_OK)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// オーディオデータの領域を確保して読み込む
	pSound->data.resize(dwChunkSize);
	hr = ReadChunkData(hFile, pSound->data.data(), dwChunkSize, dwChunkPosition);

	// ファイルは読み終わったので閉じる
	CloseHandle(hFile);

	// オーディオデータが読めなければ終了する
	if (FAILED(hr))
	{
		pSound->data.clear();
		return E_FAIL;
	}

	return S_OK;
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

	return S_OK;
}
