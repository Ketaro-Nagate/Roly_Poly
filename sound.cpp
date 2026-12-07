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
// サウンドの情報
const CSound::SOUNDINFO CSound::m_aSoundInfo[LABEL_MAX] =
{
	{"data/BGM/bgm000.wav", -1},		// BGM0
	{"data/BGM/bgm001.wav", -1},		// BGM1
	{"data/BGM/bgm002.wav", -1},		// BGM2
	{"data/SE/shot000.wav", 0},			// 弾発射音
	{"data/SE/hit000.wav", 0},			// ヒット音
	{"data/SE/explosion000.wav", 0},	// 爆発音
	{"data/SE/shot.wav", 0},			// Player弾発射音
	{"data/SE/hit.wav", 0},				// 弾ヒット音
	{"data/SE/Select.wav", 0},			// エンター音
};

//==================================================================================
// コンストラクタ
//==================================================================================
CSound::CSound()
{
	m_pXAudio2 = nullptr;
	m_pMasteringVoice = nullptr;
	m_bInitCOM = false;

	for (int nCntSound = 0; nCntSound < LABEL_MAX; nCntSound++)
	{
		m_apSourceVoice[nCntSound] = nullptr;
		m_apDataAudio[nCntSound] = nullptr;
		m_aSizeAudio[nCntSound] = 0;
	}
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

	//--- サウンドデータの読み込み ---//
	for (int nCntSound = 0; nCntSound < LABEL_MAX; nCntSound++)
	{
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
	for (int nCntSound = 0; nCntSound < LABEL_MAX; nCntSound++)
	{
		// ソースボイスが生成されていれば、停止して破棄する
		if (m_apSourceVoice[nCntSound] != nullptr)
		{
			m_apSourceVoice[nCntSound]->Stop(0);
			m_apSourceVoice[nCntSound]->DestroyVoice();
			m_apSourceVoice[nCntSound] = nullptr;
		}

		// オーディオデータが読み込まれていれば開放する
		if (m_apDataAudio[nCntSound] != nullptr)
		{
			free(m_apDataAudio[nCntSound]);
			m_apDataAudio[nCntSound] = nullptr;
		}
		m_aSizeAudio[nCntSound] = 0;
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
// 再生 (再生中なら最初から鳴らし直す)
//==================================================================================
HRESULT CSound::Play(LABEL label)
{
	// 範囲外のラベルは再生できないので何もしない
	if (label < 0 || label >= LABEL_MAX)
	{
		return E_FAIL;
	}

	// 読み込めていない音は再生できないので何もしない
	if (m_apSourceVoice[label] == nullptr)
	{
		return E_FAIL;
	}

	XAUDIO2_VOICE_STATE xa2state;
	XAUDIO2_BUFFER buffer;

	// バッファの値設定
	memset(&buffer, 0, sizeof(XAUDIO2_BUFFER));
	buffer.AudioBytes = m_aSizeAudio[label];
	buffer.pAudioData = m_apDataAudio[label];
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = m_aSoundInfo[label].nCntLoop;

	// 再生状態を取得
	m_apSourceVoice[label]->GetState(&xa2state);

	// 再生中なら、一度止めて残っているバッファを消す
	if (xa2state.BuffersQueued != 0)
	{
		m_apSourceVoice[label]->Stop(0);
		m_apSourceVoice[label]->FlushSourceBuffers();
	}

	// オーディオバッファを登録して再生
	m_apSourceVoice[label]->SubmitSourceBuffer(&buffer);
	m_apSourceVoice[label]->Start(0);

	return S_OK;
}

//==================================================================================
// 停止 (ラベル指定)
//==================================================================================
void CSound::Stop(LABEL label)
{
	// 範囲外のラベルは止められないので何もしない
	if (label < 0 || label >= LABEL_MAX)
	{
		return;
	}

	// 読み込めていない音は鳴っていないので何もしない
	if (m_apSourceVoice[label] == nullptr)
	{
		return;
	}

	XAUDIO2_VOICE_STATE xa2state;

	// 再生状態を取得
	m_apSourceVoice[label]->GetState(&xa2state);

	// 再生中なら、止めて残っているバッファを消す
	if (xa2state.BuffersQueued != 0)
	{
		m_apSourceVoice[label]->Stop(0);
		m_apSourceVoice[label]->FlushSourceBuffers();
	}
}

//==================================================================================
// 停止 (全て)
//==================================================================================
void CSound::Stop(void)
{
	for (int nCntSound = 0; nCntSound < LABEL_MAX; nCntSound++)
	{
		// 生成されているソースボイスだけ止める
		if (m_apSourceVoice[nCntSound] != nullptr)
		{
			m_apSourceVoice[nCntSound]->Stop(0);
		}
	}
}

//==================================================================================
// WAVEファイルの読み込み
//==================================================================================
HRESULT CSound::LoadWave(int nIdx)
{
	HRESULT hr;
	DWORD dwChunkSize = 0;
	DWORD dwChunkPosition = 0;
	DWORD dwFiletype;
	WAVEFORMATEXTENSIBLE wfx;
	XAUDIO2_BUFFER buffer;

	// バッファのクリア
	memset(&wfx, 0, sizeof(WAVEFORMATEXTENSIBLE));
	memset(&buffer, 0, sizeof(XAUDIO2_BUFFER));

	// サウンドデータファイルを開く
	HANDLE hFile = CreateFile(m_aSoundInfo[nIdx].pFilename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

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
	hr = CheckChunk(hFile, 'atad', &m_aSizeAudio[nIdx], &dwChunkPosition);

	// dataチャンクが無ければ鳴らす音が無いので終了する
	if (hr != S_OK)
	{
		CloseHandle(hFile);
		return E_FAIL;
	}

	// オーディオデータの領域を確保して読み込む
	m_apDataAudio[nIdx] = (BYTE*)malloc(m_aSizeAudio[nIdx]);

	// 領域が確保できなければ終了する
	if (m_apDataAudio[nIdx] == nullptr)
	{
		CloseHandle(hFile);
		return E_OUTOFMEMORY;
	}

	hr = ReadChunkData(hFile, m_apDataAudio[nIdx], m_aSizeAudio[nIdx], dwChunkPosition);

	// ファイルは読み終わったので閉じる
	CloseHandle(hFile);

	// オーディオデータが読めなければ確保した領域を開放して終了する
	if (FAILED(hr))
	{
		free(m_apDataAudio[nIdx]);
		m_apDataAudio[nIdx] = nullptr;
		return E_FAIL;
	}

	// ソースボイスの生成
	hr = m_pXAudio2->CreateSourceVoice(&m_apSourceVoice[nIdx], &(wfx.Format));

	// ソースボイスが無いと鳴らせないので、確保した領域を開放して終了する
	if (FAILED(hr))
	{
		m_apSourceVoice[nIdx] = nullptr;
		free(m_apDataAudio[nIdx]);
		m_apDataAudio[nIdx] = nullptr;
		return E_FAIL;
	}

	// バッファの値設定
	buffer.AudioBytes = m_aSizeAudio[nIdx];
	buffer.pAudioData = m_apDataAudio[nIdx];
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.LoopCount = m_aSoundInfo[nIdx].nCntLoop;

	// オーディオバッファの登録
	m_apSourceVoice[nIdx]->SubmitSourceBuffer(&buffer);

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
