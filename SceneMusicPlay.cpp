#include "SceneMusicPlay.h"

SceneMusicPlay::SceneMusicPlay()
{
    // 1msあたり何拍分の時間が経過するか(BPMは「1分間に何拍か」なので60000で割る)
    const double beatsPerMs = timing.bpm / 60000.0;

    // 1msあたり何ピクセル進むか。
    // BPMが上がるほど、ハイスピードが上がるほど、この値は大きくなる=速く流れる
    const double pixelsPerMs = BASE_PIXELS_PER_BEAT * beatsPerMs * timing.highSpeed;

    // 経路の全長(TotalPathLength)を、1msあたりに進む距離(pixelsPerMs)で割れば、
    // 出現位置から判定位置まで届くのにかかる時間(ミリ秒)が求まる
    noteTravelTimeMs = TotalPathLength / pixelsPerMs;
}

SceneMusicPlay::~SceneMusicPlay()
{

}

SCENE_ENTER(SceneMusicPlay)
{
    startTimeMs = GetNowCount();
}

SCENE_INPUT(SceneMusicPlay)
{
    // ---- キー入力のチェックと判定 ----
    for (NoteColor color : { NoteColor::Red, NoteColor::Blue })
    {
        // キーが押されていなければ以降の処理は無視
        if (!IsColorKeyJustPressed(color)) continue;

        // 「既に出現している(画面上に見えている)」同色の未判定ノーツの中から、
        // 判定時刻が一番近いものを探す。まだ出現していないノーツは対象にしない
        NoteData* target = nullptr;
        double bestAbsDelta = 1e9;  // 最も判定窓に近い(msが最小)ノーツを探すための値
        // 最小の値を出すための兎に角大きい数値（10億ms≒11日）

        for (auto& note : notes)
        {
            // 既に判定済のノーツやノーツの色とチェック中の色が違う場合は以降の処理をスルー
            if (note.judged || note.color != color) continue;

            //                 今何msか - ノーツの判定時刻
            const double delta = nowMs - note.judgeTimeMs;  // このノーツが今の経過時間からどれだけ離れているか
            // delta(絶対値)が現状の最小値より小さければ(判定枠により近ければ)
            if (std::abs(delta) < bestAbsDelta)
            {
                bestAbsDelta = std::abs(delta); // 代入
                target = &note;                 // ターゲットの今回のノーツに
            }
        }

        // ターゲットノーツが空(Null)で無い　かつ　最も判定枠に近いノーツが判定範囲より近ければ
        if (target != nullptr && bestAbsDelta <= ACCEPT_RANGE_MS)
        {
            // ACCEPT_RANGE_MS以内なら必ず判定する。
            // ACCEPT_RANGE_MSをGOOD_WINDOW_MSより大きくしておけば、
            // 「判定対象にはなるが判定窓の外(早すぎ)」というケースが生まれ、
            // JudgeTiming内で自動的にMissになる。
            // ACCEPT_RANGE_MSがGOOD_WINDOW_MS以下のままだと、対象になった時点で
            // 必ずGood以上になり、早すぎのMissは発生しないので注意。
            const double delta = nowMs - target->judgeTimeMs;   // ターゲットノーツがどの位置にいるか(経過msから逆算)
            const JudgeResult result = JudgeTiming(delta);      // 判定関数の戻り値を取得
            target->judged = true;                              // 判定したかどうかのフラグをTrueに
            lastJudgeText = JudgeResultToString(result);        // 判定に応じて文字列を設定
        }
    }
}

SCENE_UPDATE(SceneMusicPlay)
{
    //             現在の総カウント - スタート時点のカウント数
    nowMs = GetNowCount() - startTimeMs;  // 現在何ms経ったかをカウントする変数

    // ---- 判定窓を過ぎても押されなかったノーツを自動でMiss扱いにする ----
    /*  for(auto& note : notes) とは↓
        for(int i = 0; i < note.size(); i++)
        {
            NoteData& note = notes[i];
            ここから先は範囲for文の中身と同じ
        }
    */
    for (auto& note : notes)
    {
        if (note.judged) continue;

        if (nowMs - note.judgeTimeMs > GOOD_WINDOW_MS)
        {
            note.judged = true;
            miss++;
            lastJudgeText = "Miss (auto)";
        }
    }
}

SCENE_DRAW(SceneMusicPlay)
{
    // 判定枠の描画(赤=上、青=下)
    DrawLineBox(JUDGE_X - 30, RED_JUDGE_Y - 30, JUDGE_X + 30, RED_JUDGE_Y + 30, GetColor(255, 120, 120));
    DrawLineBox(JUDGE_X - 30, BLUE_JUDGE_Y - 30, JUDGE_X + 30, BLUE_JUDGE_Y + 30, GetColor(120, 160, 255));

    // 分岐点も目印として小さい丸で描画しておく
    DrawCircle(BRANCH_X, LANE_CENTER_Y, 5, GetColor(255, 255, 255), TRUE);
    DrawCircle(STRAIGHTEN_X, RED_JUDGE_Y, 5, GetColor(255, 255, 255), TRUE);
    DrawCircle(STRAIGHTEN_X, BLUE_JUDGE_Y, 5, GetColor(255, 255, 255), TRUE);

    // 未判定のノーツだけを、現在時刻に応じた位置に描画する
    for (const auto& note : notes)
    {
        // 判定済なら表示しない
        if (note.judged) continue;

        const double spawnTimeMs = note.judgeTimeMs - noteTravelTimeMs; // ノーツをスポーンさせるタイミング
        const double t = (nowMs - spawnTimeMs) / noteTravelTimeMs;      // ノーツ出現地点～判定位置までの何％進んだか
        // tが0(0%)以下か、1.3(130%)以上なら描画しない
        if (t < 0.0 || t > 1.3) continue; // 画面外にいる間は描画をスキップ

        int x = 0;
        int y = 0;
        GetNotePosition(note.color, t, x, y); // 分岐を考慮した現在位置を求める

        const int color = (note.color == NoteColor::Red)
            ? GetColor(255, 80, 80)
            : GetColor(80, 160, 255);

        DrawBox(x - 20, y - 20, x + 20, y + 20, color, TRUE);
        DrawBox(x - 20, y - 20, x + 20, y + 20, GetColor(0, 0, 0), FALSE, 10);
        DrawBox(x - 20, y - 20, x + 20, y + 20, GetColor(255, 255, 255), FALSE, 3);
    }

    // 直近の判定結果とキー案内を表示
    DrawString(20, 20, lastJudgeText.c_str(), GetColor(255, 255, 255));
    DrawString(20, 50, "赤:E R T Y U I  青:D F G H J K  ESCで終了", GetColor(200, 200, 200));
    DrawFormatString(150, 20, GetColor(255, 255, 255), "Perfect:%d  Good:%d  Miss:%d", perfect, good, miss);

}

SCENE_EXIT(SceneMusicPlay)
{

}

std::vector<NoteData> SceneMusicPlay::ParseChart(const std::string& chartText, const SongTiming& timing)
{
    // 見やすさのために入れたスペースや改行を先に取り除いてから処理する
    const std::string cleanedText = RemoveWhitespace(chartText);

    std::vector<NoteData> notes;
    std::stringstream ss(cleanedText); // ← ここをchartTextからcleanedTextに変更
    // ↑std::getlineで使える型に直している
    std::string measureStr;
    int measureIndex = 0;

    //                 60000ms＝1分　/　BPM
    const double beatMs = 60000.0 / timing.bpm;   // 1拍の長さ(ミリ秒)
    const double measureMs = beatMs * 4.0;        // 1小節の長さ(4拍子固定)

    while (std::getline(ss, measureStr, '/'))
    {
        // 1小節の中身に空白を含めてどれだけのノーツが入っているか
        const int subdivision = static_cast<int>(measureStr.size()); // 文字数=分割数

        // 1小節ごとにノーツの設定を行っていく
        for (int i = 0; i < subdivision; ++i)
        {
            const char c = measureStr[i];       // ノーツ情報の文字列を取得
            NoteColor color = NoteColor::None;  // ノーツカラーを一旦無しで宣言

            if (c == '1')      color = NoteColor::Red;  // １なら赤ノーツ
            else if (c == '2') color = NoteColor::Blue; // ２なら青ノーツ
            else continue; // ０はノーツが無いので、以下の処理を全て飛ばしてforループの頭へ

            // ノーツが入っている場合のみ新たにノーツを作り、情報を設定していく
            NoteData newNote;
            newNote.measureIndex = measureIndex;   // 何小節目か
            newNote.subdivision = subdivision;     // この小節が何分割されているか
            newNote.positionInBar = i;             // 小節内の何番目のノーツか(空白を含めて)
            newNote.color = color;                 // 色

            const double ratioInMeasure = static_cast<double>(i) / subdivision; // 小節内のどの割合(位置)にノーツがあるか
            newNote.judgeTimeMs = timing.offsetMs + measureIndex * measureMs + ratioInMeasure * measureMs;
            // ノーツ判定時刻＝ 曲のオフセット ＋ 小節番号＊1小節の時間 ＋ 小節内の割合＊1小節の時間

            notes.push_back(newNote);  // Venctorの末尾に新しい要素を追加する関数
        }

        ++measureIndex;
    }

    return notes;
}

std::string SceneMusicPlay::RemoveWhitespace(const std::string& text)
{
    std::string result;
    result.reserve(text.size()); // 最大でも元の文字数を超えないので予約しておく

    for (char c : text)
    {
        // スペース・タブ・改行(\n)・復帰(\r)以外の文字だけを残す
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
        {
            result += c;
        }
    }

    return result;
}

bool SceneMusicPlay::IsColorKeyJustPressed(NoteColor color)
{
    const int* keys = (color == NoteColor::Red) ? RedKeys : BlueKeys;   // ノーツカラーに応じたキーコード
    bool* prevState = (color == NoteColor::Red) ? prevRedKeyDown : prevBlueKeyDown; // キーの入力状態

    bool pressed = false;
    for (int i = 0; i < 6; ++i)
    {
        const bool nowDown = (CheckHitKey(keys[i]) != 0);
        if (nowDown && !prevState[i])
        {
            pressed = true; // 前フレームは押されておらず、今回押された瞬間
        }
        prevState[i] = nowDown;
    }
    return pressed;
}

JudgeResult SceneMusicPlay::JudgeTiming(double deltaMs, double perfectWindowMs, double goodWindowMs)
{
    const double absDelta = std::abs(deltaMs);  // ターゲットノーツの位置の絶対値

    // ノーツ位置がパーフェクトの範囲内
    if (absDelta <= perfectWindowMs)      return JudgeResult::Perfect;
    // パーフェクト以上グッド以下のとき            ターゲットノーツの方が前ならEarly　　　　後ならLate
    else if (absDelta <= goodWindowMs)    return (deltaMs < 0.0) ? JudgeResult::EarlyGood : JudgeResult::LateGood;
    // それ以外はミス
    else                                  return JudgeResult::Miss;
}

// 判定結果を文字列に変換(画面表示用)
std::string SceneMusicPlay::JudgeResultToString(JudgeResult result)
{
    switch (result)
    {
    case JudgeResult::Perfect:
        perfect++;
        return "Perfect";
    case JudgeResult::EarlyGood:
        good++;
        return "EarlyGood";
    case JudgeResult::LateGood:
        good++;
        return "LateGood";
    default:
        miss++;
        return "Miss";
    }
}

void SceneMusicPlay::GetNotePosition(NoteColor color, double t, int& outX, int& outY)
{
    // 赤ノーツか青ノーツか
    const int judgeY = (color == NoteColor::Red) ? RED_JUDGE_Y : BLUE_JUDGE_Y;

    // ① 出現位置→分岐点: まっすぐ横に進む
    if (t <= BranchProgressRatio)
    {
        // 例：t=0.2のとき… 0.2/0.4(分岐前の割合)=0.5=進行度50％
        const double localT = t / BranchProgressRatio;  // 現在の進行度（全体）を分岐前に限った比率に変換する
        //                      始点　　+ (  終点   -   始点 ) * 進行度
        outX = static_cast<int>(SPAWN_X + (BRANCH_X - SPAWN_X) * localT);   // x座標をSPAWN_Xからどれだけ進んだ位置かで計算
        outY = LANE_CENTER_Y;
    }
    // ② 分岐点→まっすぐに戻る地点: 斜めに進む(赤は上へ、青は下へ)
    else if (t <= StraightenProgressRatio)
    {
        const double localT = (t - BranchProgressRatio) / (StraightenProgressRatio - BranchProgressRatio);
        outX = static_cast<int>(BRANCH_X + (STRAIGHTEN_X - BRANCH_X) * localT);
        outY = static_cast<int>(LANE_CENTER_Y + (judgeY - LANE_CENTER_Y) * localT);
    }
    // ③ まっすぐに戻る地点→判定位置: 高さ(judgeY)を保ったまま、また横に進む
    else
    {
        const double localT = (t - StraightenProgressRatio) / (1.0 - StraightenProgressRatio);
        outX = static_cast<int>(STRAIGHTEN_X + (JUDGE_X - STRAIGHTEN_X) * localT);
        outY = judgeY;
    }
}
