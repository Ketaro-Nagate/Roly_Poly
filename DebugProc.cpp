//=====================================================================
//
// DebugProc [DebugProc.cpp]
// Author : Nagate
// 
//=====================================================================

//*********************************************************************
// 
// ***** インクルードファイル *****
// 
//*********************************************************************
#include "debugProc.h"
#include "main.h"
#include "manager.h"
#include "renderer.h"

//*********************************************************************
// 
// ***** マクロ定義 *****
// 
//*********************************************************************


//*********************************************************************
// 
// ***** 構造体 *****
// 
//*********************************************************************


//*********************************************************************
// 
// ***** 列挙型 *****
// 
//*********************************************************************


//*********************************************************************
// 
// ***** プロトタイプ宣言 *****
// 
//*********************************************************************


//*********************************************************************
// 
// ***** グローバル変数 *****
// 
//*********************************************************************

//=====================================================================
// コンストラクタ
//=====================================================================
CDebugProc::CDebugProc()
{
	memset(&m_aStrDebug[0], 0, sizeof(m_aStrDebug));
	m_pFontDebug = NULL;
	m_bDraw = true;
}

//=====================================================================
// デストラクタ
//=====================================================================
CDebugProc::~CDebugProc()
{

}

//=====================================================================
// 初期化処理
//=====================================================================
void CDebugProc::Init(void)
{
#ifdef _DEBUG
	CManager* pManager = CManager::GetManager();

	CRenderer* Renderer = pManager->GetRenderer();

	LPDIRECT3DDEVICE9 pDevice = Renderer->GetDevice();

	D3DXFONT_DESC fontDesc = {
		30,								// Height
		0,								// Width (0 = 自動)
		FW_NORMAL,						// Weight
		1,								// MipLevels
		FALSE,							// Italic
		DEFAULT_CHARSET,				// CharSet
		OUT_DEFAULT_PRECIS,				// OutputPrecision
		CLIP_DEFAULT_PRECIS,			// Quality
		DEFAULT_PITCH | FF_DONTCARE,	// PitchAndFamily
		""
	};

	D3DXCreateFontIndirect(pDevice, &fontDesc, &m_pFontDebug);

	ZeroMemory(&m_aStrDebug[0], sizeof(m_aStrDebug));
#endif
}

//=====================================================================
// 終了処理
//=====================================================================
void CDebugProc::Uninit(void)
{
#ifdef _DEBUG
	// フォントを生成していれば破棄する
	if (m_pFontDebug != NULL)
	{
		m_pFontDebug->Release();
		m_pFontDebug = NULL;
	}
#endif
}

//=====================================================================
// 描画処理
//=====================================================================
void CDebugProc::Draw(void)
{
#ifdef _DEBUG
		RECT rect = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT };

		m_pFontDebug->DrawText(NULL, &m_aStrDebug[0], -1, &rect, DT_LEFT, WHITE);

		ZeroMemory(&m_aStrDebug[0], sizeof(m_aStrDebug));
#endif
}

//=====================================================================
// 入力
//=====================================================================
void CDebugProc::PrintDebug(const char* fmt, ...)
{
#ifdef _DEBUG
	// 表示が有効なときだけ文字列を追加する(消せるようにする)
	if (m_bDraw == true)
	{
		va_list ap;
		char aBuffer[2048] = {};
		char aValue[128] = {};
		char aSpec[32] = {};		// 1つ分の%指定 (例: "%.1f" "%5d")

		va_start(ap, fmt);

		// 書式文字列を1文字ずつ見て、%指定を値に置き換える
		for (int i = 0; fmt[i] != '\0'; i++)
		{
			// 通常の文字はそのまま追加
			if (fmt[i] != '%')
			{
				const size_t len = strlen(aBuffer);		// 今の文字数

				// 入りきるときだけ追加する
				if (len < sizeof(aBuffer) - 1)
				{
					aBuffer[len] = fmt[i];
				}
				continue;
			}

			//--- %指定を読み取る ( %[フラグ][幅][.桁数][長さ]型 ) ---//
			int nSpecLen = 0;		// aSpecに入れた文字数
			int j = i + 1;			// 読んでいる位置
			aSpec[nSpecLen++] = '%';

			// フラグ (- 左寄せ / + 符号 / 空白 / # / 0 埋め)
			while (fmt[j] == '-' || fmt[j] == '+' || fmt[j] == ' ' || fmt[j] == '#' || fmt[j] == '0')
			{
				// 長すぎる指定ははみ出さないよう読み飛ばす
				if (nSpecLen < (int)sizeof(aSpec) - 8) aSpec[nSpecLen++] = fmt[j];
				j++;
			}

			// 幅 (数字が続く間)
			while (fmt[j] >= '0' && fmt[j] <= '9')
			{
				// 長すぎる指定ははみ出さないよう読み飛ばす
				if (nSpecLen < (int)sizeof(aSpec) - 8) aSpec[nSpecLen++] = fmt[j];
				j++;
			}

			// 桁数 (.のあとに数字)
			if (fmt[j] == '.')
			{
				aSpec[nSpecLen++] = fmt[j];
				j++;

				// 数字が続く間
				while (fmt[j] >= '0' && fmt[j] <= '9')
				{
					// 長すぎる指定ははみ出さないよう読み飛ばす
					if (nSpecLen < (int)sizeof(aSpec) - 8) aSpec[nSpecLen++] = fmt[j];
					j++;
				}
			}

			// 長さの指定 (l / ll / h)。intと同じ大きさで受け取るので読み飛ばすだけ
			bool bLongLong = false;		// %lld のように64bitの整数か
			if (fmt[j] == 'l' && fmt[j + 1] == 'l')
			{
				bLongLong = true;
				j += 2;
			}
			else if (fmt[j] == 'l' || fmt[j] == 'h')
			{
				j++;
			}

			// 型の文字を付けて、1つ分の指定を完成させる
			const char type = fmt[j];		// 型 (d, f, s など)
			aSpec[nSpecLen++] = type;
			aSpec[nSpecLen] = '\0';

			// 対応していない指定のときに前の値が残らないよう空にしておく
			aValue[0] = '\0';

			// 型に合わせて引数を取り出し、読み取った指定のまま文字列にする
			switch (type)
			{
			case 'd':
			case 'i':
				// 64bitの整数は、指定に ll を戻して変換する
				if (bLongLong == true)
				{
					aSpec[nSpecLen - 1] = 'l';
					aSpec[nSpecLen] = 'l';
					aSpec[nSpecLen + 1] = type;
					aSpec[nSpecLen + 2] = '\0';
					snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, long long));
				}
				else
				{
					snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, int));
				}
				break;

			case 'u':
			case 'x':
			case 'X':
			case 'o':
				snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, unsigned int));
				break;

			case 'f':
			case 'F':
			case 'e':
			case 'E':
			case 'g':
			case 'G':
				// float は可変長引数では double に昇格して渡されるため double で受け取る
				snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, double));
				break;

			case 'c':
				// char は可変長引数では int に昇格して渡されるため int で受け取る
				snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, int));
				break;

			case 's':
				snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, char*));
				break;

			case 'p':
				snprintf(aValue, sizeof(aValue), aSpec, va_arg(ap, void*));
				break;

			case '%':
				// %% は % を1文字出す
				strcpy(aValue, "%");
				break;

			case '\0':
				// 書式の最後が%で終わっていたら、そこで終わる
				j--;
				break;
			}

			// 変換した値を、入りきる分だけ連結する
			strncat(aBuffer, aValue, sizeof(aBuffer) - strlen(aBuffer) - 1);

			// 読み取った指定の最後の文字まで進める
			i = j;
		}

		va_end(ap);

		// 表示用の文字列に追加する (入りきらない分は切り捨てて、あふれないようにする)
		const size_t used = strlen(m_aStrDebug);		// すでに入っている文字数
		const size_t rest = sizeof(m_aStrDebug) - used;	// 残りの空き (終端の'\0'を含む)

		// 空きがあるときだけ追加する
		if (rest > 1)
		{
			strncat(&m_aStrDebug[0], &aBuffer[0], rest - 1);
		}
	}
#endif
}

//=====================================================================
// 表示切り替え
//=====================================================================
void CDebugProc::SwitchDebugProc(void)
{
	m_bDraw ^= true;
}