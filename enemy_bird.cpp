//==================================================================================
//
//  鳥クラスの処理 [enemy_bird.cpp]
//  Author : NAGATE
//
//==================================================================================

//**********************************************************************************
// インクルードファイル
//**********************************************************************************
#include "main.h"
#include "enemy_bird.h"
#include "manager.h"
#include "game.h"
#include "util.h"
#include "player.h"
#include "sound.h"
#include "enemy_manager.h"

//**********************************************************************************
// マクロ定義
//**********************************************************************************
#define MAX_FIELD_RANGE		(750.0f)			// 移動範囲
#define UTURN_FRAME			(120)				// 移動中Uターンするまでの長さ (INTERVALの指定がないとき)
#define BIRD_TURN_SPEED		(0.05f)				// 曲がるときの1フレームの回転量
#define ROTATION_RADIUS		(200.0f)			// 回るときの半径
#define ROTATION_SPREAD_FRAME	(60)			// 回り始めに半径が広がりきるまでの時間 (フレーム)
#define BIRD_BODY_RADIUS	(40.0f)			// 敵同士・マップのオブジェクトと当たるときの半径
											// (壁際のプレイヤーは壁から25、捕まえる距離は 10+25=35 なので、壁際でも届くよう 25+35=60 より小さくする)
#define BIRD_CATCH_BGM_FADE	(10)				// 掴まれたとき、それまでのBGMを消すフェードのフレーム数
#define BIRD_FOUND_BGM_FADE	(20)				// 見つかったとき、それまでのBGMを消すフェードのフレーム数
#define BIRD_CATCH_HITSTOP_FRAME	(45)		// 捕まえた瞬間に画面を止めるフレーム数
#define BIRD_CHASE_SPEED	(12.0f)				// プレイヤーを追いかける速さ (真っすぐ走るプレイヤーの全速 12.5 より少しだけ遅くする)
#define BIRD_CHASE_FRAME	(60 * 15)			// 追いかけるのをやめるまでの時間 (フレーム、15秒)
#define BIRD_RETURN_SPEED	(12.0f)				// 追うのをやめて、元の場所へ戻る速さ
#define BIRD_RETURN_BGM_FADE	(180)			// 追うのをやめたとき、ゲームのBGMへ切り替えるクロスフェードのフレーム数 (3秒)
#define BIRD_RISE_SPEED		(8.0f)				// 追いかけている間、ブロックに触れているときに上昇する速さ
#define BIRD_RISE_RANGE		(60.0f)				// プレイヤーとの横の距離がこれより遠いときだけ上昇する
											// (ブロックを挟んでいれば 40+25+ブロックの厚み(最小20) で85ほど離れるので、近ければ同じ側にいる)
#define BIRD_DROP_RANGE		(15.0f)				// 箱の上にいるとき、プレイヤーとの横の距離がこれ以下なら箱から降りる

//==================================================================================
// コンストラクタ
//==================================================================================
CEnemyBird::CEnemyBird()
{
	m_fSize = 0.0f;
	m_pBird = nullptr;
	m_nRotateCount = 0;
	m_state = STATE_SERCH;
	m_move = D3DXVECTOR2(0.0f, 0.0f);
	m_nMoveCount = 0;
	m_nTurnInterval = UTURN_FRAME;
	m_bTurn = false;
	m_bCatchBGMWait = false;
	m_nChaseCount = 0;
	m_fUturnRot = 0.0f;
	m_fTurnRemain = 0.0f;
	m_sType = STYPE_BOX;
	m_offpos = NULL_D3DXVECTOR3;
	m_bRotationStart = false;
	m_fRotationRadius = 0.0f;
	m_boxStartPos = NULL_D3DXVECTOR3;
	m_fBoxStartRot = 0.0f;
	m_nBoxCorner = 0;
	m_bBoxStart = false;
}

//==================================================================================
// デストラクタ
//==================================================================================
CEnemyBird::~CEnemyBird()
{
}

//==================================================================================
// 生成
//==================================================================================
CEnemyBird* CEnemyBird::Create(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move, int nType, int nInterval, const char* pModelFile)
{
	// インスタンスを生成
	CEnemyBird* pBird = new CEnemyBird;

	// 初期化
	pBird->Init(pos, rot, move, nType, nInterval, pModelFile);

	//ポインタを返す
	return pBird;
}

//==================================================================================
// 初期化
//==================================================================================
HRESULT CEnemyBird::Init(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move, int nType, int nInterval, const char* pModelFile)
{
	//CManager* pManager = CManager::GetManager();
	CTexture* pTexture = CManager::GetManager()->GetTexture();

	// 位置・角度・移動量を保存
	D3DXVECTOR3* pPos = GetPosition();
	*pPos = pos;
	D3DXVECTOR3* pRot = GetRotation();
	*pRot = rot;
	m_move = move;

	// オフセット保存
	m_offpos = pos;

	// ポリゴンサイズを保存
	m_fSize = POLYGON_SIZE;

	// 動作タイプを保存
	if (nType <= STYPE_MAX)
	{
		m_sType = static_cast<SERCH_TYPE>(nType);
	}

	// 曲がるまでの時間を保存 (Uターン・四角で使う。0以下なら指定なしとして最初の値のまま)
	if (nInterval > 0)
	{
		m_nTurnInterval = nInterval;
	}

	// 警告表示ポリゴンを生成
	m_pWarning = CObject3D::Create(*pPos, D3DXVECTOR3(m_fSize, 0.0f, m_fSize), pTexture->GetAddress(CTexture::TEX_WARNING), 1.0f);

	// 敵モデルを生成
	m_pBird = CObjectX::Create(D3DXVECTOR3(pPos->x, pPos->y + BIRD_HEIGHT, pPos->z), rot, pModelFile);

	// 当たり判定のサイズ設定
	m_fHitRange = m_fSize * 0.4f;

	// 敵同士・マップのオブジェクトと当たるときの半径を設定
	SetRadius(BIRD_BODY_RADIUS);

	// モデルを大きくする
	m_pBird->SetScale(D3DXVECTOR3(BIRD_MODEL_SCALE, BIRD_MODEL_SCALE, BIRD_MODEL_SCALE));
	m_pBird->SwitchScaling(true);

	return S_FALSE;
}

//==================================================================================
// 終了
//==================================================================================
void CEnemyBird::Uninit(void)
{
	//m_pWarning = NULL;;

	// オブジェクトの終了処理
	CEnemy::Release();
}

//==================================================================================
// モデルと警告ポリゴンごと終了する (設置モードで消すとき用)
// (ゲーム終了時は全オブジェクトがまとめて終了するので、通常のUninitでは部品に触らない)
//==================================================================================
void CEnemyBird::UninitAll(void)
{
	// 鳥のモデルがまだ生きていれば終了する
	if (m_pBird != nullptr && !m_pBird->IsDead())
	{
		m_pBird->Uninit();
	}
	m_pBird = nullptr;

	// 警告ポリゴンがまだ生きていれば終了する
	if (m_pWarning != nullptr && !m_pWarning->IsDead())
	{
		m_pWarning->Uninit();
	}
	m_pWarning = nullptr;

	// プレイヤーを掴んで飛んでいる途中なら、プレイヤーが消えた自分を追いかけないよう登録を外す
	// (掴んだときに自分をプレイヤーキラーに登録しているので)
	if (m_state == STATE_LEAVE)
	{
		CPlayer* pPlayer = GetPlayer();
		if (pPlayer != nullptr)
		{
			pPlayer->ResistKiller(nullptr);
		}
	}

	// 自分も終了する
	Uninit();
}

//==================================================================================
// 配置した場所に戻して、探索からやり直す (モデルは読み直さない)
//==================================================================================
void CEnemyBird::ResetSearch(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR2 move)
{
	//--- 位置・角度・移動量 ---//
	*GetPosition() = pos;
	*GetRotation() = rot;
	m_move = move;			// 退場のときに書き換えられているので戻す

	// モデルを、配置した場所の空に戻す (掴んで飛ぶときに傾けた分も戻る)
	if (m_pBird != nullptr && !m_pBird->IsDead())
	{
		*m_pBird->GetPosition() = D3DXVECTOR3(pos.x, pos.y + BIRD_HEIGHT, pos.z);
		*m_pBird->GetRotation() = rot;
	}

	// 警告ポリゴンを、配置した場所の地面に戻す
	if (m_pWarning != nullptr && !m_pWarning->IsDead())
	{
		m_pWarning->SetPos(pos);
	}

	//--- 状態 ---//
	m_state = STATE_SERCH;
	m_bCatchBGMWait = false;
	m_nChaseCount = 0;

	// 捕まえるときに狭くした当たり判定を、見つけるときの広さに戻す
	m_fHitRange = m_fSize * 0.4f;

	//--- 探索の動き ---//
	// 曲がっている途中・回っている途中なら、最初からにする
	m_nMoveCount = 0;
	m_bTurn = false;
	m_fUturnRot = 0.0f;
	m_fTurnRemain = 0.0f;
	m_offpos = pos;
	m_bRotationStart = false;
	m_fRotationRadius = 0.0f;
	m_bBoxStart = false;
	m_nBoxCorner = 0;
}

//==================================================================================
// モデルの透明度を変える
//==================================================================================
void CEnemyBird::SetAlpha(float fAlpha)
{
	// モデルがあるときだけ変える
	if (m_pBird != nullptr && !m_pBird->IsDead())
	{
		m_pBird->SetAlpha(fAlpha);
	}
}

//==================================================================================
// 更新
//==================================================================================
void CEnemyBird::Update(void)
{
	// プレイヤーの取得
	CPlayer* pPlayer = GetPlayer();

	// 捕まえた後なら、ヒットストップが終わって動き出したここで連れていくBGMを流す
	// (ヒットストップ中はUpdateが呼ばれないので、ここに来たときには画面が動き出している)
	if (m_bCatchBGMWait == true)
	{
		m_bCatchBGMWait = false;

		// サウンドがあれば、連れていかれるBGMに切り替える
		CSound* pSound = CManager::GetManager()->GetSound();
		if (pSound != nullptr)
		{
			pSound->PlayBGM(CSound::LABEL_BGM_ENEMY_CATCH);
		}
	}

	//===== 状態管理 =====//
	if (m_state == STATE_SERCH)						//--- 探索状態 ---//
	{
		//---- プレイヤー探知中動作 ----//
		if (m_sType == STYPE_UTURN)
		{
			// Uターンする
			Search_UTurn();
		}
		else if(m_sType == STYPE_ROTATION)
		{
			// 旋回
			Search_Rotation();
		}
		else if (m_sType == STYPE_BOX)
		{
			// 四角形
			Search_Box();
		}

		// モデル・警告ポリゴンの位置を、敵そのものの位置に合わせる
		SyncSearchPosition();

		// モデルの位置で敵同士・マップのオブジェクトとの当たり判定をして、押し出された量を受け取る
		D3DXVECTOR3 push = PushOutModel();

		// 押し出された分だけ、敵そのものの位置と回る・四角の基準の位置もずらす
		// (基準の位置をずらさないと、次のフレームで元の位置に戻ってめり込む)
		*GetPosition() += push;
		m_offpos += push;
		m_boxStartPos += push;

		// ずらした位置にモデル・警告ポリゴンを合わせ直す
		SyncSearchPosition();

		// モデルの向きを進んでいる向きに合わせる (どの動き方でも共通)
		SyncModelRot();

		// プレイヤーとの当たり判定
		if (Collision(pPlayer->GetPPos(), pPlayer->GetRadius(), GetPosition()))
		{
			// 当たったとき、捕食モードへ
			m_state = STATE_PREDATION;
			m_nChaseCount = 0;		// 追いかける時間を数え直す

			// サウンドがあれば、見つかった音を鳴らし、鳴り終わってから敵に追われるBGMを流す
			CSound* pSound = CManager::GetManager()->GetSound();
			if (pSound != nullptr)
			{
				pSound->PlayBGMAfterSE(CSound::LABEL_SE_ENEMY_HIT, CSound::LABEL_BGM_ENEMY, BIRD_FOUND_BGM_FADE);
			}

			// ゲームシーンなら、プレイヤーの上に「！」を出して画面を少し止める
			CScene* pScene = CManager::GetManager()->GetScene();
			if (pScene != nullptr && pScene->GetMode() == CScene::MODE_GAME)
			{
				static_cast<CGame*>(pScene)->FoundPlayer();
			}
		}
	}
	else if (m_state == STATE_PREDATION)			//--- 捕食状態 ---//
	{
		// 追いかける前のモデルの位置を覚える (箱の上から来たかの判定と、上昇に使う)
		const D3DXVECTOR3 posOld = *m_pBird->GetPosition();

		// プレイヤーを追っかけて捕まえる
		PredationPlayer(pPlayer);

		// まだ捕まえていなければ、モデルがめり込まないよう押し出し、ブロックに触れていたら上昇する
		if (m_state == STATE_PREDATION)
		{
			PushOutChase(pPlayer->GetPPos(), posOld);

			// 追いかけた時間を数え、決めた時間が経ったら諦めて元の場所へ戻る
			m_nChaseCount++;
			if (m_nChaseCount >= BIRD_CHASE_FRAME)
			{
				StopChase(pPlayer);
			}
		}
	}
	else if (m_state == STATE_RETURN)				//--- 帰還状態 ---//
	{
		// 元の場所へ戻る (着いたら探索に戻る)
		ReturnHome();
	}
	else if (m_state == STATE_LEAVE)				//--- 退場状態 ---//
	{
		// 飛んでいく
		D3DXVECTOR3* pRot = m_pBird->GetRotation();
		m_pBird->GetPosition()->x += m_move.x;
		m_pBird->GetPosition()->y += m_move.y;

		// 敵の位置をモデルと同機
		*GetPosition() = *m_pBird->GetPosition();
	}

	// 回る動きをしていない間は、次に回り始めたときにその位置を中心にし直す
	// (追跡中・帰還中は、戻った後に続きから回れるように中心を残す。し直すと、見つけるたびに回る場所がずれる)
	if (m_state == STATE_LEAVE || m_sType != STYPE_ROTATION)
	{
		m_bRotationStart = false;
	}

	// 四角に回る動きをしていない間は、次に回り始めたときにその位置を始点にし直す (追跡中・帰還中は同じ理由で残す)
	if (m_state == STATE_LEAVE || m_sType != STYPE_BOX)
	{
		m_bBoxStart = false;
	}
}

//==================================================================================
// 描画
//==================================================================================
void CEnemyBird::Draw(void)
{
}

//==================================================================================
// モデルの向きを進んでいる向きに合わせる
// (移動量がマイナスだと後ろ向きに進むので、そのときはモデルだけ半周反対を向かせる)
//==================================================================================
void CEnemyBird::SyncModelRot(void)
{
	// 自身の向きを取得
	float fRot = GetRotation()->y;

	// 移動量がマイナスなら後ろ向きに進んでいるので、頭が進む方を向くよう半周回す
	if (m_move.x < 0.0f)
	{
		fRot = RotCorrection(fRot + D3DX_PI);
	}

	// モデルの向きに反映
	m_pBird->GetRotation()->y = fRot;
}

//==================================================================================
// 敵同士・マップのオブジェクトとの当たり判定に使う位置 (モデルの位置で判定する)
//==================================================================================
D3DXVECTOR3* CEnemyBird::GetHitPosition(void)
{
	// モデルがまだないときは、敵そのものの位置を使う
	if (m_pBird == nullptr)
	{
		return GetPosition();
	}

	// モデルの位置を返す
	return m_pBird->GetPosition();
}

//==================================================================================
// 探索中の位置同期
// (探索中は敵そのものの位置が元になるので、モデルと警告ポリゴンの横の位置をそれに合わせる。
//  高さはそれぞれのものを残す : モデルは空の高さ、警告ポリゴンは地面の高さ)
//==================================================================================
void CEnemyBird::SyncSearchPosition(void)
{
	// 敵そのものの位置を取得
	const D3DXVECTOR3* pPos = GetPosition();

	// モデルの横の位置を合わせる (高さはそのまま)
	m_pBird->GetPosition()->x = pPos->x;
	m_pBird->GetPosition()->z = pPos->z;

	// 警告ポリゴンの横の位置を合わせる (高さはそのまま)
	m_pWarning->SetPos(D3DXVECTOR3(pPos->x, m_pWarning->GetPosition().y, pPos->z));
}

//==================================================================================
// モデルの位置で敵同士・マップのオブジェクトとの当たり判定をして、めり込んでいたら押し出す
// 戻り値 : 押し出された量 (横方向だけ)
//==================================================================================
D3DXVECTOR3 CEnemyBird::PushOutModel(void)
{
	// 押し出す前のモデルの位置を覚える
	D3DXVECTOR3* pBirdPos = m_pBird->GetPosition();
	const D3DXVECTOR3 posBefore = *pBirdPos;

	// 敵同士・マップのオブジェクトとの当たり判定 (当たっていたらモデルの位置が押し出される)
	CollisionEnemy();
	CollisionMap();

	// 押し出された量を求める (高さは変えない)
	D3DXVECTOR3 push = *pBirdPos - posBefore;
	push.y = 0.0f;
	pBirdPos->y = posBefore.y;

	return push;
}

//==================================================================================
// 追いかけている間の当たり判定
// (ブロックに引っかかって止まらないよう、触れている間は上昇して、上を越えて追いかける)
//==================================================================================
void CEnemyBird::PushOutChase(const D3DXVECTOR3* pPlayerPos, D3DXVECTOR3 posOld)
{
	D3DXVECTOR3* pBirdPos = m_pBird->GetPosition();

	// 敵同士の当たり判定 (重なっていたら横に押し出される)
	CollisionEnemy();

	// プレイヤーまでの横の距離を求める (高さは見ない)
	D3DXVECTOR3 vec = *pPlayerPos - *pBirdPos;
	vec.y = 0.0f;
	const float fLength = D3DXVec3Length(&vec);

	// プレイヤーのほぼ真上まで来ていたら、箱の上に留まらずに横へ降りる
	const bool bDrop = (fLength <= BIRD_DROP_RANGE);

	// マップのオブジェクトとの当たり判定 (横から触れていたらtrueが返る)
	const bool bTouch = CollisionMapChase(posOld, bDrop);

	// ブロックに触れていて、プレイヤーがまだ遠ければ上昇する
	// (近いときも上昇すると、壁際のプレイヤーをいつまでも捕まえられない)
	if (bTouch == true && fLength > BIRD_RISE_RANGE)
	{
		const float fRiseY = posOld.y + BIRD_RISE_SPEED;		// 上昇した後の高さ

		// 追いかけて下がった分は打ち消し、必ず前のフレームより上がるようにする
		if (pBirdPos->y < fRiseY)
		{
			pBirdPos->y = fRiseY;
		}
	}
}

//==================================================================================
// 追うのをやめて、元の場所へ戻り始める
//==================================================================================
void CEnemyBird::StopChase(CPlayer* pPlayer)
{
	m_state = STATE_RETURN;
	m_nChaseCount = 0;

	// ほかの敵がまだ追いかけている、またはプレイヤーが捕まっているなら、BGMはそのままにする
	if (IsOtherChasing() == true || pPlayer->GetState() == CPlayer::STATE_DEATH)
	{
		return;
	}

	// サウンドがあれば、追われるBGMを徐々に消しながら、ゲームのBGMを徐々に流す
	CSound* pSound = CManager::GetManager()->GetSound();
	if (pSound != nullptr)
	{
		pSound->PlayBGM(CSound::LABEL_BGM_GAME, BIRD_RETURN_BGM_FADE);
	}
}

//==================================================================================
// 元の場所 (警告ポリゴンの真上) へ戻る
// (追跡中も敵そのものの位置は警告ポリゴンと同じ場所に残っているので、そこを目指す)
//==================================================================================
void CEnemyBird::ReturnHome(void)
{
	D3DXVECTOR3* pBirdPos = m_pBird->GetPosition();
	const D3DXVECTOR3 posOld = *pBirdPos;										// 動く前の位置
	const D3DXVECTOR3 posHome = *GetPosition() + D3DXVECTOR3(0.0f, BIRD_HEIGHT, 0.0f);	// 戻る場所
	D3DXVECTOR3 vec = posHome - *pBirdPos;										// 戻る場所までのベクトル

	// 1フレームで届く距離まで来たら、ぴったり合わせて探索に戻る
	if (D3DXVec3Length(&vec) <= BIRD_RETURN_SPEED)
	{
		*pBirdPos = posHome;
		m_state = STATE_SERCH;

		// 捕まえるときに狭くした当たり判定を、見つけるときの広さに戻す
		m_fHitRange = m_fSize * 0.4f;
		return;
	}

	// 戻る場所のほぼ真下では向きが定まらないので、横に離れているときだけ進む方を向く
	if (fabsf(vec.x) + fabsf(vec.z) > BIRD_RETURN_SPEED)
	{
		m_pBird->GetRotation()->y = atan2f(-vec.x, -vec.z);
	}

	// 戻る場所へ飛ぶ
	*pBirdPos += VectorNormalize(vec) * BIRD_RETURN_SPEED;

	// 追跡中と同じように、ブロックに触れていたら上昇して越える
	PushOutChase(&posHome, posOld);
}

//==================================================================================
// 自分のほかに、プレイヤーを追いかけている敵がいるか
//==================================================================================
bool CEnemyBird::IsOtherChasing(void)
{
	// ゲームシーンを取得
	CGame* pGame = dynamic_cast<CGame*>(CManager::GetManager()->GetScene());

	// ゲームシーン以外、または敵マネージャーがないときは、ほかの敵はいない
	if (pGame == nullptr || pGame->GetEnemyManager() == nullptr)
	{
		return false;
	}

	for (CEnemy* pOther : *pGame->GetEnemyManager()->GetAllEnemy())
	{
		// 自分以外の生きている敵が追いかけていれば、いると返す
		if (pOther != nullptr && pOther != this && !pOther->IsDead() && pOther->IsChasing())
		{
			return true;
		}
	}

	return false;
}

//==================================================================================
// 索敵動作 Uターン
//==================================================================================
void CEnemyBird::Search_UTurn(void)
{
	// 自身の位置角度を取得
	D3DXVECTOR3* pPos = GetPosition();
	D3DXVECTOR3* pRot = GetRotation();

	// 位置更新
	pPos->x += m_move.x * -sinf(pRot->y);
	pPos->z += m_move.x * -cosf(pRot->y);

	// 移動中カウント更新
	if (m_bTurn == false)
	{
		m_nMoveCount++;
	}

	// カウント経過でUターン
	if (m_nMoveCount % m_nTurnInterval == 0)
	{
		// 反対向きまで (半周) 曲がり始める
		StartTurn(D3DX_PI);
		m_nMoveCount = 1;
	}

	// Uターン中なら回転を進める
	if (m_bTurn == true)
	{
		// 曲がっている途中の回転
		UpdateTurn();
	}
}

//==================================================================================
// 曲がり始める (今の向きから fAngle だけ左回りに曲がる)
//==================================================================================
void CEnemyBird::StartTurn(float fAngle)
{
	// 曲がり終わりの向きと、回す量を覚える
	m_fUturnRot = RotCorrection(GetRotation()->y + fAngle);
	m_fTurnRemain = fAngle;
	m_bTurn = true;
}

//==================================================================================
// 曲がっている途中の回転 (回した量を数えるので、何回曲がっても毎回同じ回り方になる)
//==================================================================================
void CEnemyBird::UpdateTurn(void)
{
	D3DXVECTOR3* pRot = GetRotation();

	// 1フレーム分回す (残りが少なければ残りだけ回す)
	float fStep = BIRD_TURN_SPEED;
	if (m_fTurnRemain < fStep)
	{
		fStep = m_fTurnRemain;
	}

	// 向きを回して、残りの回転量を減らす
	pRot->y = RotCorrection(pRot->y + fStep);
	m_fTurnRemain -= fStep;

	// 回し切ったら、誤差がたまらないよう曲がり終わりの向きにぴったり合わせて終える
	if (m_fTurnRemain <= 0.0f)
	{
		pRot->y = m_fUturnRot;
		m_fTurnRemain = 0.0f;
		m_bTurn = false;
	}
}

//==================================================================================
// 索敵動作 回転
//==================================================================================
void CEnemyBird::Search_Rotation(void)
{
	// 自身の位置角度を取得
	D3DXVECTOR3* pPos = GetPosition();
	D3DXVECTOR3* pRot = GetRotation();

	// 回り始めなら、呼び出した時点の位置を回る中心にする
	if (m_bRotationStart == false)
	{
		m_offpos = *pPos;
		m_fRotationRadius = 0.0f;
		m_bRotationStart = true;
	}

	// 中心にいきなり半径分飛ばないよう、半径を少しずつ広げる
	m_fRotationRadius += ROTATION_RADIUS / (float)ROTATION_SPREAD_FRAME;

	// 決めた半径まで広がったらそこで止める
	if (m_fRotationRadius > ROTATION_RADIUS)
	{
		m_fRotationRadius = ROTATION_RADIUS;
	}

	// 回転角度を更新 (m_move.x を円周上を進む速さとして、半径で割って1フレームの回転量にする)
	pRot->y += m_move.x / ROTATION_RADIUS;
	pRot->y = RotCorrection(pRot->y);

	// 中心を軸に位置を回転
	pPos->x = m_offpos.x + m_fRotationRadius * cosf(-pRot->y);
	pPos->z = m_offpos.z + m_fRotationRadius * sinf(-pRot->y);

}

//==================================================================================
// 索敵動作 回転
//==================================================================================
void CEnemyBird::Search_Box(void)
{
	// 自身の位置角度を取得
	D3DXVECTOR3* pPos = GetPosition();
	D3DXVECTOR3* pRot = GetRotation();

	// 回り始めなら、呼び出した時点の位置と向きを四角の始点にする
	if (m_bBoxStart == false)
	{
		m_boxStartPos = *pPos;
		m_fBoxStartRot = pRot->y;
		m_nBoxCorner = 0;
		m_bTurn = false;

		// 1辺目も2辺目以降と同じ長さになるよう、カウントを曲がり終わりと同じ値から始める
		m_nMoveCount = 1;
		m_bBoxStart = true;
	}

	// 位置更新
	pPos->x += m_move.x * -sinf(pRot->y);
	pPos->z += m_move.x * -cosf(pRot->y);

	// 移動中カウント更新
	if (m_bTurn == false)
	{
		m_nMoveCount++;
	}

	// カウント経過で角で曲がる
	if (m_nMoveCount % m_nTurnInterval == 0)
	{
		// 直角 (4分の1周) 曲がり始める
		StartTurn(HALF_PI);
		m_nMoveCount = 1;
	}

	// 角で曲がっている途中なら回転を進める
	if (m_bTurn == true)
	{
		// 曲がっている途中の回転
		UpdateTurn();

		// この角を曲がり終えたら、曲がった角を数える
		if (m_bTurn == false)
		{
			m_nBoxCorner++;
		}
	}

	// 4つの角を曲がって1周したら、誤差がたまらないよう始点の位置と向きにぴったり戻す
	if (m_nBoxCorner >= 4)
	{
		*pPos = m_boxStartPos;
		pRot->y = m_fBoxStartRot;
		m_nBoxCorner = 0;
	}

}

//==================================================================================
// 当たり判定
//==================================================================================
bool CEnemyBird::Collision(D3DXVECTOR3* Ppos, float fPRadius, D3DXVECTOR3* EPos)
{
	// 自分とHit対象のベクトル
	D3DXVECTOR3 vecToPos = *EPos - *Ppos;

	// 球判定
	if (D3DXVec3Length(&vecToPos) <= (double)m_fHitRange + (double)fPRadius)
	{
		return true;
	}

	return false;
}

//==================================================================================
// プレイヤーを捕食
//==================================================================================
void CEnemyBird::PredationPlayer(CPlayer* pPlayer)
{
	// モデルの位置ポインタを取得
	D3DXVECTOR3* pBirdPos = m_pBird->GetPosition();
	D3DXVECTOR3* pBirdRot = m_pBird->GetRotation();

	// プレイヤーの情報取得
	D3DXVECTOR3* pPlayerPos = pPlayer->GetPPos();		// プレイヤーの位置へのポインタ
	float fPRadius = pPlayer->GetRadius();				// プレイヤーの半径

	//===== 自身のモデルとプレイヤーの当たり判定を行う =====//
	// 近距離で当たれるようにする
	m_fHitRange = 10.0f;

	if (Collision(pPlayerPos, fPRadius, pBirdPos) == false)
	{// *非接触*
		// プレイヤーに向く
		D3DXVECTOR3 EtoP = *pPlayerPos - *pBirdPos;			// 自身からプレイヤーへのベクトル
		pBirdRot->y = atan2f(-EtoP.x, -EtoP.z);				// ベクトルから角度を出す

		// 飛んで追っかける
		*pBirdPos += VectorNormalize(EtoP) * BIRD_CHASE_SPEED;
	}
	else
	{// *接触*
		//----- プレイヤーを掴んで飛んでいく -----//
		D3DXVECTOR3* pos = GetPosition();		// プレイヤーがついてこれるようにposを鳥の位置に更新
		*pos = *pBirdPos;

		pBirdRot->y = -HALF_PI - 0.1f;			// 右上を見る
		pBirdRot->x = HALF_PI * 0.3f;
		m_move = D3DXVECTOR2(4.0f, 4.0f);		// 右上に飛んでいく
		m_state = STATE_LEAVE;					// 状態を退場にする

		// 自分をプレイヤーキラーに登録
		pPlayer->ResistKiller(this);

		// プレイヤーは死ぬ
		pPlayer->SetState(CPlayer::STATE_DEATH);

		// プレイヤーを操作不能にする
		pPlayer->SwitchControl(false);

		// サウンドがあれば、それまでのBGMを消して掴まれた音を鳴らす
		CSound* pSound = CManager::GetManager()->GetSound();
		if (pSound != nullptr)
		{
			pSound->FadeOutBGM(BIRD_CATCH_BGM_FADE);
			pSound->Play(CSound::LABEL_SE_ENEMY_GRAB);
		}

		// 連れていかれるBGMは、ヒットストップが終わって動き出してから流す
		m_bCatchBGMWait = true;

		// 捕まえた瞬間に画面をビタッと止める
		CManager::GetManager()->SetHitStop(BIRD_CATCH_HITSTOP_FRAME);
	}
}