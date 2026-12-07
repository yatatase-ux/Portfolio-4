#pragma once
#include "SceneBase.h"

#include "DxLib.h"
#include <vector>
#include <sstream>
#include <cmath>

// 画面サイズ
const int SCREEN_W = 1280;
const int SCREEN_H = 720;

// 「このノーツへの入力とみなす」距離のしきい値(ミリ秒)。
// GOOD_WINDOW_MSとは別の定数にしておくことで、判定の甘さ(GOOD_WINDOW_MS)とは
// 独立に「早すぎでもMissとして反応させる範囲」を調整できるようにしている
const double ACCEPT_RANGE_MS = 175.0;
// Accept：許容　Range：範囲　MS：ミリセカンド

// ノーツの出現位置(画面右端 = 敵の位置)
const int SPAWN_X = SCREEN_W - 50;
// Spawn：スポーン
const int LANE_CENTER_Y = 300; // 敵の高さ・分岐点の高さ
// Lane：レーン

// 分岐点(ここまでは全ノーツが同じ高さを直進する。全曲共通で固定)
const int BRANCH_X = 750;
// Branch：枝
const int STRAIGHTEN_X = 550;
// Straighten：真っすぐにする

// 判定窓の基準値(ミリ秒)。JudgeTimingと「押しても反応させる範囲」の両方で共通して使う
const double PERFECT_WINDOW_MS = 33.0;	// パーフェクトは前後 33ms
const double GOOD_WINDOW_MS = 83.0;		// グッドは前後 33ms以上 83ms以下
// WINDOW … ゲーム業界では「判定窓」という呼び方をするため、WINDOWが使われている

// LANE_CENTER_Yを基準に、判定位置がどれだけ上下に離れているか(ピクセル)。
// 赤はこの分だけ上へ、青はこの分だけ下へ分岐する、という「距離」そのものを定数化した
const int JUDGE_Y_OFFSET = 150;

// 判定位置(色ごとに高さが変わる。X座標は共通)
const int JUDGE_X = 200;
const int RED_JUDGE_Y = LANE_CENTER_Y - JUDGE_Y_OFFSET;  // 赤(熱い波動)は上へ分岐
const int BLUE_JUDGE_Y = LANE_CENTER_Y + JUDGE_Y_OFFSET; // 青(冷たい波動)は下へ分岐

// 「分岐前(敵→分岐点)」区間の距離と「分岐後(分岐点→判定位置)」区間の距離から、
// 全体の進行度(t: 0.0～1.0)のうち何割が分岐前の区間にあたるかを求めておく。
// 赤も青も分岐点からの距離は上下対称で同じなので、色によらず共通の値でよい。
const double SegmentBeforeBranchLength = static_cast<double>(SPAWN_X - BRANCH_X);
// Segment：区間　＝　↑分岐前の区間
// static_cast<型>(値)は、その値を指定した型に明示的に変換するための書き方
// 上記の static_cast<double> なら、int型で宣言した SPAWN_X らをdoubleで使って少数の計算を可能にしている

// 「分岐後、斜めに進む区間」の距離(分岐点→まっすぐに戻る地点)
const double SegmentDiagonalLength = std::sqrt(	// std::sqrt … 平方根の計算 std::sqrt(x) = √x
	static_cast<double>((BRANCH_X - STRAIGHTEN_X) * (BRANCH_X - STRAIGHTEN_X))			// 横方向の辺
	+ static_cast<double>((LANE_CENTER_Y - RED_JUDGE_Y) * (LANE_CENTER_Y - RED_JUDGE_Y))// 縦方向の辺
);
// Diagonal：対角(線)　＝　↑斜めに進む区間

// 「まっすぐに戻ってから判定位置まで進む区間」の距離
const double SegmentAfterStraightenLength = static_cast<double>(STRAIGHTEN_X - JUDGE_X);

// 全体の距離(3区間の合計)			　　分岐前　　　　　　　　　　斜め移動　　　　　　　　　真っすぐ
const double TotalPathLength = SegmentBeforeBranchLength + SegmentDiagonalLength + SegmentAfterStraightenLength;

// ハイスピード1.0のとき、1拍(4分音符1つ分の間隔)でノーツが何ピクセル進むか、を表す基準値。
// この値を大きくするほど、同じBPM・ハイスピードでもノーツは速く流れて見えるようになる。
// 曲ごとに変える値ではなく、ゲーム全体で共通の「基準の速さ」を決める定数
// (前回の1500msと同じく、これも感覚で決めた仮の値。実際に動かして調整する前提)
const double BASE_PIXELS_PER_BEAT = 250.0;

// 進行度t(0.0～1.0)のうち、「分岐点まで」「まっすぐに戻る地点まで」がそれぞれ何割にあたるか
//               分岐点まで　　　=　　　　分岐前　　　　　　 /　　合計
const double BranchProgressRatio = SegmentBeforeBranchLength / TotalPathLength;
//              真っすぐ戻るまで　　 =（　　　　分岐前　　　　　＋　　　　斜め移動　　　） /　　　合計　
const double StraightenProgressRatio = (SegmentBeforeBranchLength + SegmentDiagonalLength) / TotalPathLength;

// 赤/青それぞれに対応するキー(企画メモの配置そのまま)
const int RedKeys[] = { KEY_INPUT_E, KEY_INPUT_R, KEY_INPUT_T, KEY_INPUT_Y, KEY_INPUT_U, KEY_INPUT_I };		// 赤ノーツ対応キー
const int BlueKeys[] = { KEY_INPUT_D, KEY_INPUT_F, KEY_INPUT_G, KEY_INPUT_H, KEY_INPUT_J, KEY_INPUT_K };	// 青ノーツ対応キー

// ノーツの色(赤=熱い波動 / 青=冷たい波動)
enum class NoteColor
{
	None,
	Red,
	Blue
};

// 判定結果の種類
enum class JudgeResult
{
	Miss,
	EarlyGood,
	LateGood,
	Perfect
};

// 1曲分のBPM・オフセット・ハイスピードを管理する構造体
struct SongTiming
{
	double bpm;			// Beats Per Minutes　　1分間に何拍あるか＝曲の速さ
	double offsetMs;	// 曲が始まるまでの時間(ms)
	double highSpeed;	// 曲の流れる速度
};
// BPM × HS　　　　BPM300のHS1.0と、BPM200のHS1.5は見た目の速度は同じ

// パース済みの1ノーツ分のデータ
struct NoteData
{
	int measureIndex;	// 何小節目に属するか(0始まり)
	int subdivision;	// 属する小節が何分割（最小で何分音符か）されているか
	int positionInBar;	// 小節内の何番目のノーツか(0始まり)
	NoteColor color;	// 赤ノーツか青ノーツか(１か２か)
	double judgeTimeMs;	// このノーツを判定する時刻（曲頭から何ms か）
	bool judged = false; // このノーツが既に判定済みかどうか
};



class SceneMusicPlay : public SceneBase
{
	int nowMs = 0;

	// 直前フレームのキー入力状態(押した瞬間だけを検知するために保持しておく)
	bool prevRedKeyDown[6] = {};	// 赤ノーツ用のキー
	bool prevBlueKeyDown[6] = {};	// 青ノーツ用のキー

	// 企画メモの例と同じ設定でテスト譜面を用意(動作確認用に4小節に伸ばしている)
	SongTiming timing{ 150.0, 500.0, 1.0 };	// 仮の曲情報　｛　BPM, オフセット, HS　｝
	std::string testChart = // 仮の譜面情報
		"0 1 0 2/\
			0 1 2 1/\
			00 11 22 11/\
			0000 1110 2220 1110/\
			0000 1120 2210 1210/\
			000 111 222 111/\
			000 122 122 122/\
			000000 112211 221122 112211/\
			00000000 11111111 11111111 11111111";

	std::vector<NoteData> notes = ParseChart(testChart, timing);

	// ノーツが出現してから判定位置に届くまでの時間(ミリ秒)。ハイスピードに相当する値
	// コンストラクタで設定する(将来的にはtiming.highSpeedと連動させる想定)
	double noteTravelTimeMs;

	std::string lastJudgeText = ""; // 直近の判定結果を画面表示するための変数

	int startTimeMs = 0; // ゲーム開始時刻を基準点にする

	int miss = 0;
	int good = 0;
	int perfect = 0;

public:

	SceneMusicPlay();
	~SceneMusicPlay();

	SCENE_CLASS(SceneMusicPlay);


	// 譜面文字列("0101/0121"形式)をパースしてNoteDataのリストを作る(前回と同じ処理)
	std::vector<NoteData> ParseChart(const std::string& chartText, const SongTiming& timing);

	// 文字列から空白文字(スペース・タブ・改行・復帰)をすべて取り除いた
	// 新しい文字列を返す。譜面を見やすく書くために入れた空白や改行は、
	// パースの際には無視したいのでここで使う
	std::string RemoveWhitespace(const std::string& text);

	// 指定した色のキー(6つのうちどれか)が「今フレームで新たに押されたか」を判定する関数
	bool IsColorKeyJustPressed(NoteColor color);

	// 判定窓から判定結果を求める(前回と同じ処理。数値は仮の初期値)
	JudgeResult JudgeTiming(double deltaMs, double perfectWindowMs = PERFECT_WINDOW_MS, double goodWindowMs = GOOD_WINDOW_MS);

	// 判定結果を文字列に変換(画面表示用)
	std::string JudgeResultToString(JudgeResult result);

	// 進行度tと色から、ノーツの現在位置(x, y)を求める関数
	// t = 0.0で出現位置(敵)、t = BranchProgressRatioで分岐点、t = 1.0で判定位置になる
	void GetNotePosition(NoteColor color, double t, int& outX, int& outY);

};

