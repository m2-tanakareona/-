#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <ctime>
#include <limits>
#include <unordered_set>
#include <chrono>
#include <iomanip>

using namespace std;
using namespace std::chrono;

// 判定結果
class GuessResult {
public:
    int hit;
    int blow;
    GuessResult(int h, int b) : hit(h), blow(b) {}
    void display() const {
        cout << "Hit: " << hit << ", Blow: " << blow << endl;
    }
};

// 1プレイの統計
struct PlayStats {
    int attempts{};
    double seconds{};   // 経過時間（秒）
};

// ゲーム本体
class HitAndBlowGame {
private:
    vector<int> answer;
    mt19937 rng;

    vector<int> parseGuess(const string& guessStr) const {
        vector<int> guess;
        guess.reserve(guessStr.size());
        for (char c : guessStr) {
            if (isdigit(static_cast<unsigned char>(c))) {
                guess.push_back(c - '0');
            }
        }
        return guess;
    }

    static bool noDuplicate(const vector<int>& v) {
        unordered_set<int> s(v.begin(), v.end());
        return s.size() == v.size();
    }

public:
    HitAndBlowGame() : rng(static_cast<uint32_t>(steady_clock::now().time_since_epoch().count())) {}

    void generateAnswer(int digits) {
        vector<int> pool{ 0,1,2,3,4,5,6,7,8,9 };
        shuffle(pool.begin(), pool.end(), rng);
        answer.assign(pool.begin(), pool.begin() + digits);
    }

    GuessResult judge(const vector<int>& guess) const {
        int hit = 0, blow = 0;
        for (size_t i = 0; i < guess.size(); ++i) {
            if (guess[i] == answer[i]) {
                ++hit;
            }
            else if (find(answer.begin(), answer.end(), guess[i]) != answer.end()) {
                ++blow;
            }
        }
        return GuessResult(hit, blow);
    }

    PlayStats playOnce(int digits) {
        generateAnswer(digits);
        cout << "==== Hit and Blow ====\n";
        cout << digits << "桁の数字を当ててください（数字は重複しません）\n";

        int attempts = 0;
        const auto t0 = steady_clock::now();

        while (true) {
            cout << "予想を入力（例: ";
            if (digits == 3) cout << "123";
            else if (digits == 4) cout << "1234";
            else cout << "12345";
            cout << "）> ";

            string input;
            cin >> input;

            // 長さ･数字チェック
            if ((int)input.size() != digits ||
                !all_of(input.begin(), input.end(),
                    [](unsigned char ch) { return isdigit(ch); })) {
                cout << digits << "桁の数字だけを入力してください。\n";
                continue;
            }

            vector<int> guess = parseGuess(input);

            // 重複チェック
            if (!noDuplicate(guess)) {
                cout << "数字は重複しないようにしてください。\n";
                continue;
            }

            ++attempts;
            GuessResult result = judge(guess);
            result.display();

            if (result.hit == digits) {
                const auto t1 = steady_clock::now();
                double sec = duration_cast<duration<double>>(t1 - t0).count();
                cout << "正解！ゲームクリア！ (" << attempts << " 回目, クリアタイム "
                    << fixed << setprecision(2) << sec << " 秒)\n";
                return PlayStats{ attempts, sec };
            }
        }
    }
};

// メイン関数
int main() {
    HitAndBlowGame game;
    int bestAttempts = numeric_limits<int>::max();
    double bestTimeSec = numeric_limits<double>::infinity();
    int currentDigits = 4;

    while (true) {
        // 桁数選択
        while (true) {
            cout << "\n桁数を選んでください [3/4/5] （qで終了）> ";
            string sel;
            if (!getline(cin, sel)) return 0; // EOF対策
            if (sel.empty()) { // 空Enterなら前回の設定を使う
                break;
            }
            if (sel[0] == 'q' || sel[0] == 'Q') return 0;
            if (sel[0] == '3' || sel[0] == '4' || sel[0] == '5') {
                currentDigits = sel[0] - '0';
                break;
            }
            cout << "3, 4, 5 のいずれかを入力してください。\n";
        }

        // 1ゲーム実行
        PlayStats st = game.playOnce(currentDigits);

        // ベスト更新（回数優先、同回数なら時間で比較）
        bool updated = false;
        if (st.attempts < bestAttempts ||
            (st.attempts == bestAttempts && st.seconds < bestTimeSec)) {
            bestAttempts = st.attempts;
            bestTimeSec = st.seconds;
            updated = true;
        }

        if (updated) {
            cout << "🎉 新記録！ 最短記録 "
                << bestAttempts << " 回 / "
                << fixed << setprecision(2) << bestTimeSec << " 秒\n";
        }
        else if (bestAttempts != numeric_limits<int>::max()) {
            cout << "最短記録: " << bestAttempts << " 回 / "
                << fixed << setprecision(2) << bestTimeSec << " 秒\n";
        }

        // 再挑戦
        cout << "\nEnterキーで再挑戦（桁数選択に戻る）、qで終了 > ";
        string cmd;
        if (!getline(cin, cmd)) break; // 入力ストリーム終了
        if (!cmd.empty() && (cmd[0] == 'q' || cmd[0] == 'Q')) break;
        // 空Enterならループ継続（桁数選択から）
    }

    cout << "また遊んでね！\n";
    return 0;
}
