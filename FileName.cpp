#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
#include <cctype>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include <windows.h>

using namespace std;

const string RST = "\033[0m";
const string BG_L = "\033[48;5;180m";
const string BG_D = "\033[48;5;95m";
const string BG_LAST = "\033[48;5;107m";
const string BG_SEL = "\033[48;5;27m";
const string BG_CAP = "\033[48;5;160m";
const string BG_CUR = "\033[48;5;214m";
const string BG_CARD = "\033[48;5;236m";
const string BG_ACT = "\033[48;5;25m";
const string BG_CLK = "\033[48;5;28m";
const string BG_LOW = "\033[48;5;124m";
const string FG_W = "\033[1;97m";
const string FG_B = "\033[38;5;16m";
const string FG_HINT = "\033[1;92m";
const string FG_GOLD = "\033[1;93m";
const string FG_GRAY = "\033[38;5;248m";

struct Move {
    int r1, c1, r2, c2;
};

struct Backup {
    char piece, captured;
    bool wShort, wLong, bShort, bLong;
};

struct Bot {
    string name;
    int elo, depth, errPct;
    string color, desc;
};

struct MenuItem {
    string title, badge, color, desc;
};

struct Settings {
    bool pvp;
    int bot, sec;
    string title;
};

const vector<Bot> BOTS = {
    { "Миттенс", 1200, 1, 45, "\033[1;92m", "Новичок      | Часто зевает фигуры" },
    { "Витти Элиен", 1800, 2, 20, "\033[1;96m", "Любитель     | Борется за центр" },
    { "Готам Чесс", 2350, 3, 12, "\033[1;93m", "Мастер IM    | Острые тактики" },
    { "Хикару Накамура", 2750, 3, 5, "\033[1;95m", "Гроссмейстер | Быстрый счет" },
    { "Магнус Карлсон", 2880, 4, 0, "\033[1;91m", "Чемпион      | Без ошибок" }
};

int loadElo() {
    ifstream f("elo.txt");
    int elo = 400;
    if (f >> elo) return elo;
    return 400;
}

void saveElo(int elo) {
    ofstream f("elo.txt");
    f << elo;
}

int eloChange(int pElo, int bElo, double score) {
    double expected = 1.0 / (1.0 + pow(10.0, (bElo - pElo) / 400.0));
    return (int)round(32.0 * (score - expected));
}

void enableMouse(HANDLE inH) {
    SetConsoleMode(inH, ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT);
}

bool inRange(int v) {
    return v >= 0 && v < 8;
}

int textLen(const string& s) {
    int count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) count++;
    }
    return count;
}

string pad(const string& s, int width) {
    int n = textLen(s);
    if (n >= width) return s;
    return s + string(width - n, ' ');
}

string fmtClock(long long ms) {
    if (ms < 0) ms = 0;
    long long sec = ms / 1000;
    long long min = sec / 60;
    sec = sec % 60;
    string m = (min < 10 ? "0" : "") + to_string(min);
    string s = (sec < 10 ? "0" : "") + to_string(sec);
    if (ms < 10000) return m + ":" + s + "." + to_string((ms % 1000) / 100);
    return m + ":" + s;
}

int runMenu(HANDLE outH, HANDLE inH, const string& title, const string& sub,
    const vector<MenuItem>& items, const string& backText) {
    cout << "\033[2J";
    int cur = 0;
    int n = (int)items.size();
    int backRow = 6 + n * 3 + 1;
    bool draw = true;
    string line = "    " + FG_GOLD + "+" + string(68, '=') + "+" + RST + "\n";

    while (true) {
        if (draw) {
            SetConsoleCursorPosition(outH, { 0, 0 });
            cout << line;
            cout << "    " << FG_GOLD << "|" << pad("  " + title, 68) << "|" << RST << "\n";
            cout << line;
            cout << "    " << FG_GOLD << "|" << RST << FG_W << pad("  " + sub, 68)
                << FG_GOLD << "|" << RST << "\n";
            cout << line << "\n";

            for (int i = 0; i < n; i++) {
                string bg = (i == cur) ? BG_ACT : BG_CARD;
                string mark = (i == cur) ? " >> [" : "    [";
                string left = mark + to_string(i + 1) + "] " + items[i].title;
                string right = items[i].badge + "  ";
                int gap = max(1, 68 - textLen(left) - textLen(right));
                cout << "    " << bg << string(68, ' ') << RST << "\n";
                cout << "    " << bg << FG_W << left << string(gap, ' ')
                    << items[i].color << right << RST << "\n";
                cout << "    " << bg << FG_GRAY << pad("        " + items[i].desc, 68) << RST << "\n";
            }

            int leftPad = max(0, (68 - textLen(backText)) / 2);
            string backBg = (cur == n) ? BG_CAP : BG_CARD;
            cout << "\n    " << backBg << FG_W << pad(string(leftPad, ' ') + backText, 68) << RST << "\n";
            draw = false;
        }

        enableMouse(inH);
        INPUT_RECORD rec;
        DWORD read = 0;
        ReadConsoleInput(inH, &rec, 1, &read);

        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            WORD k = rec.Event.KeyEvent.wVirtualKeyCode;
            if (k == VK_ESCAPE) return -1;
            if (k == VK_UP) { cur = (cur + n) % (n + 1); draw = true; }
            if (k == VK_DOWN) { cur = (cur + 1) % (n + 1); draw = true; }
            if (k >= '1' && k < '1' + n) return k - '1';
            if (k == VK_RETURN || k == VK_SPACE) return (cur == n) ? -1 : cur;
        }
        if (rec.EventType == MOUSE_EVENT) {
            auto& m = rec.Event.MouseEvent;
            int x = m.dwMousePosition.X;
            int y = m.dwMousePosition.Y;
            int hov = -1;
            if (x >= 4 && x < 72) {
                if (y >= 6 && y < 6 + n * 3) hov = (y - 6) / 3;
                if (y == backRow) hov = n;
            }
            if (hov != -1 && hov != cur) { cur = hov; draw = true; }
            bool click = (m.dwEventFlags == 0 || m.dwEventFlags == DOUBLE_CLICK);
            if (click && (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) && hov != -1) {
                return (hov == n) ? -1 : hov;
            }
        }
    }
}

bool pickOpponent(HANDLE outH, HANDLE inH, const string& name, int sec, int elo, Settings& set) {
    string sub = "Рейтинг: " + to_string(elo) + " Elo | Мышь или Стрелки + Enter";
    vector<MenuItem> opp = {
        { "Против бота", "Эло", "\033[1;92m", "5 уровней, случайный цвет" },
        { "На двоих локально", "2 игрока", "\033[1;96m", "За одним экраном с часами" }
    };
    while (true) {
        int c = runMenu(outH, inH, name + " : СОПЕРНИК", sub, opp, "[ НАЗАД (ESC) ]");
        if (c == -1) return false;
        if (c == 1) {
            set = { true, 0, sec, name + " (2 игрока)" };
            return true;
        }
        vector<MenuItem> botItems;
        for (const Bot& b : BOTS) {
            botItems.push_back({ b.name, to_string(b.elo) + " Elo", b.color, b.desc });
        }
        int bi = runMenu(outH, inH, name + " : ВЫБОР БОТА", sub, botItems, "[ НАЗАД (ESC) ]");
        if (bi != -1) {
            set = { false, bi, sec, name };
            return true;
        }
    }
}

bool pickSettings(HANDLE outH, HANDLE inH, int elo, Settings& set) {
    string sub = "Рейтинг: " + to_string(elo) + " Elo | Мышь или Стрелки + Enter";
    vector<MenuItem> mainItems = {
        { "Классика", "Без времени", "\033[1;97m", "Партия без часов" },
        { "Пуля", "1 мин", "\033[1;91m", "По 1 минуте каждому" },
        { "Блиц", "3 мин", "\033[1;93m", "По 3 минуты каждому" },
        { "Рапид", "10 мин", "\033[1;96m", "По 10 минут каждому" }
    };
    string names[4] = { "КЛАССИКА", "ПУЛЯ (1 МИН)", "БЛИЦ (3 МИН)", "РАПИД (10 МИН)" };
    int secs[4] = { 0, 60, 180, 600 };

    while (true) {
        int c = runMenu(outH, inH, "ШАХМАТЫ : МЕНЮ", sub, mainItems, "[ ВЫХОД (ESC) ]");
        if (c == -1) return false;
        if (pickOpponent(outH, inH, names[c], secs[c], elo, set)) return true;
    }
}

int endMenu(HANDLE outH, HANDLE inH) {
    int sel = 0;
    bool draw = true;
    while (true) {
        if (draw) {
            SetConsoleCursorPosition(outH, { 0, 31 });
            cout << "    " << (sel == 0 ? BG_SEL : BG_CARD) << FG_W << " [   РЕВАНШ   ] " << RST << "   "
                << (sel == 1 ? BG_SEL : BG_CARD) << FG_W << " [  В МЕНЮ  ] " << RST << "   "
                << (sel == 2 ? BG_CAP : BG_CARD) << FG_W << " [   ВЫХОД   ] " << RST << "      \n";
            draw = false;
        }
        enableMouse(inH);
        INPUT_RECORD rec;
        DWORD read = 0;
        ReadConsoleInput(inH, &rec, 1, &read);
        if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
            WORD k = rec.Event.KeyEvent.wVirtualKeyCode;
            if (k == VK_ESCAPE) return 2;
            if (k == VK_LEFT) { sel = (sel + 2) % 3; draw = true; }
            if (k == VK_RIGHT) { sel = (sel + 1) % 3; draw = true; }
            if (k == VK_RETURN || k == VK_SPACE) return sel;
        }
        if (rec.EventType == MOUSE_EVENT && rec.Event.MouseEvent.dwMousePosition.Y == 31) {
            auto& m = rec.Event.MouseEvent;
            int x = m.dwMousePosition.X;
            int hov = -1;
            if (x >= 4 && x < 20) hov = 0;
            if (x >= 23 && x < 37) hov = 1;
            if (x >= 40 && x <= 55) hov = 2;
            if (hov != -1 && hov != sel) { sel = hov; draw = true; }
            bool click = (m.dwEventFlags == 0 || m.dwEventFlags == DOUBLE_CLICK);
            if (click && (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) && hov != -1) return hov;
        }
    }
}

class Chess {
    vector<string> b = {
        "rnbqkbnr", "pppppppp", "........", "........",
        "........", "........", "PPPPPPPP", "RNBQKBNR"
    };
    bool wTurn = true;
    bool wShort = true, wLong = true, bShort = true, bLong = true;
    int lr1 = -1, lc1 = -1, lr2 = -1, lc2 = -1;
    string capW, capB;

    bool isWhite(char p) const {
        return isupper((unsigned char)p) != 0;
    }

    string art(char p, int line) const {
        char t = (char)tolower((unsigned char)p);
        if (t == 'p') return line == 0 ? "   ()   " : line == 1 ? "  (  )  " : " [====] ";
        if (t == 'r') return line == 0 ? " [wWWw] " : line == 1 ? "  |  |  " : " [____] ";
        if (t == 'n') return line == 0 ? "  _,,,  " : line == 1 ? " '-/ |  " : " [====] ";
        if (t == 'b') return line == 0 ? "  .++.  " : line == 1 ? "  (  )  " : " [====] ";
        if (t == 'q') return line == 0 ? " (o||o) " : line == 1 ? "  (  )  " : " [====] ";
        if (t == 'k') return line == 0 ? "  *++*  " : line == 1 ? " (|  |) " : " [====] ";
        return "        ";
    }

    int weight(char p) const {
        char t = (char)tolower((unsigned char)p);
        if (t == 'p') return 1;
        if (t == 'n' || t == 'b') return 3;
        if (t == 'r') return 5;
        if (t == 'q') return 9;
        return 0;
    }

    string fmtCap(const string& s) const {
        if (s.empty()) return "нет";
        string res;
        for (char c : s) {
            res += (char)toupper((unsigned char)c);
            res += ' ';
        }
        return res;
    }

    bool pathFree(int r1, int c1, int r2, int c2) const {
        int dr = (r2 > r1) ? 1 : (r2 < r1 ? -1 : 0);
        int dc = (c2 > c1) ? 1 : (c2 < c1 ? -1 : 0);
        int r = r1 + dr, c = c1 + dc;
        while (r != r2 || c != c2) {
            if (b[r][c] != '.') return false;
            r += dr;
            c += dc;
        }
        return true;
    }

    bool canStep(int r1, int c1, int r2, int c2) const {
        if (!inRange(r1) || !inRange(c1) || !inRange(r2) || !inRange(c2)) return false;
        if (r1 == r2 && c1 == c2) return false;
        char p = b[r1][c1], target = b[r2][c2];
        if (p == '.') return false;
        if (target != '.' && isWhite(p) == isWhite(target)) return false;

        int dr = r2 - r1, dc = c2 - c1;
        int ar = abs(dr), ac = abs(dc);
        char t = (char)tolower((unsigned char)p);

        if (t == 'p') {
            int dir = isWhite(p) ? -1 : 1;
            int startRow = isWhite(p) ? 6 : 1;
            if (dc == 0 && target == '.') {
                if (dr == dir) return true;
                return r1 == startRow && dr == 2 * dir && b[r1 + dir][c1] == '.';
            }
            return ac == 1 && dr == dir && target != '.';
        }
        if (t == 'r') return (dr == 0 || dc == 0) && pathFree(r1, c1, r2, c2);
        if (t == 'n') return (ar == 2 && ac == 1) || (ar == 1 && ac == 2);
        if (t == 'b') return ar == ac && pathFree(r1, c1, r2, c2);
        if (t == 'q') return (dr == 0 || dc == 0 || ar == ac) && pathFree(r1, c1, r2, c2);
        if (t == 'k') return ar <= 1 && ac <= 1;
        return false;
    }

    bool attacked(int tr, int tc, bool byW) const {
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                if (b[r][c] != '.' && isWhite(b[r][c]) == byW && canStep(r, c, tr, tc)) {
                    return true;
                }
            }
        }
        return false;
    }

    bool inCheck(bool w) const {
        char king = w ? 'K' : 'k';
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                if (b[r][c] == king) return attacked(r, c, !w);
            }
        }
        return false;
    }

    void apply(const Move& m, Backup& k) {
        k = { b[m.r1][m.c1], b[m.r2][m.c2], wShort, wLong, bShort, bLong };
        b[m.r2][m.c2] = k.piece;
        b[m.r1][m.c1] = '.';

        if (tolower((unsigned char)k.piece) == 'k' && abs(m.c2 - m.c1) == 2) {
            int rf = (m.c2 == 6) ? 7 : 0;
            int rt = (m.c2 == 6) ? 5 : 3;
            b[m.r1][rt] = b[m.r1][rf];
            b[m.r1][rf] = '.';
        }
        if (k.piece == 'P' && m.r2 == 0) b[m.r2][m.c2] = 'Q';
        if (k.piece == 'p' && m.r2 == 7) b[m.r2][m.c2] = 'q';

        if (m.r1 == 7 && m.c1 == 4) { wShort = false; wLong = false; }
        if (m.r1 == 0 && m.c1 == 4) { bShort = false; bLong = false; }
        if ((m.r1 == 7 && m.c1 == 7) || (m.r2 == 7 && m.c2 == 7)) wShort = false;
        if ((m.r1 == 7 && m.c1 == 0) || (m.r2 == 7 && m.c2 == 0)) wLong = false;
        if ((m.r1 == 0 && m.c1 == 7) || (m.r2 == 0 && m.c2 == 7)) bShort = false;
        if ((m.r1 == 0 && m.c1 == 0) || (m.r2 == 0 && m.c2 == 0)) bLong = false;
    }

    void undo(const Move& m, const Backup& k) {
        wShort = k.wShort;
        wLong = k.wLong;
        bShort = k.bShort;
        bLong = k.bLong;
        b[m.r1][m.c1] = k.piece;
        b[m.r2][m.c2] = k.captured;

        if (tolower((unsigned char)k.piece) == 'k' && abs(m.c2 - m.c1) == 2) {
            int rf = (m.c2 == 6) ? 7 : 0;
            int rt = (m.c2 == 6) ? 5 : 3;
            b[m.r1][rf] = b[m.r1][rt];
            b[m.r1][rt] = '.';
        }
    }

    bool canCastle(int r, int c2, bool w) const {
        char rook = w ? 'R' : 'r';
        if (c2 == 6) {
            if (!(w ? wShort : bShort)) return false;
            if (b[r][5] != '.' || b[r][6] != '.' || b[r][7] != rook) return false;
            return !attacked(r, 4, !w) && !attacked(r, 5, !w) && !attacked(r, 6, !w);
        }
        if (c2 == 2) {
            if (!(w ? wLong : bLong)) return false;
            if (b[r][3] != '.' || b[r][2] != '.' || b[r][1] != '.' || b[r][0] != rook) return false;
            return !attacked(r, 4, !w) && !attacked(r, 3, !w) && !attacked(r, 2, !w);
        }
        return false;
    }

    bool legal(int r1, int c1, int r2, int c2, bool w) {
        char p = b[r1][c1];
        if (p == '.' || isWhite(p) != w) return false;
        if (tolower((unsigned char)p) == 'k' && r1 == r2 && c1 == 4 && abs(c2 - c1) == 2) {
            if (r1 != (w ? 7 : 0)) return false;
            return canCastle(r1, c2, w);
        }
        if (!canStep(r1, c1, r2, c2)) return false;
        Move m = { r1, c1, r2, c2 };
        Backup k;
        apply(m, k);
        bool chk = inCheck(w);
        undo(m, k);
        return !chk;
    }

    int evaluate() const {
        int score = 0;
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                char p = b[r][c];
                if (p == '.') continue;
                int v = weight(p) * 100;
                char t = (char)tolower((unsigned char)p);
                if (t == 'n') v = 320;
                if (t == 'b') v = 330;
                if (t == 'k') v = 20000;
                if (r >= 2 && r <= 5 && c >= 2 && c <= 5) v += 15;
                score += isWhite(p) ? v : -v;
            }
        }
        return score;
    }

    vector<Move> getMoves(bool w) {
        vector<Move> list;
        for (int r1 = 0; r1 < 8; r1++) {
            for (int c1 = 0; c1 < 8; c1++) {
                if (b[r1][c1] == '.' || isWhite(b[r1][c1]) != w) continue;
                for (int r2 = 0; r2 < 8; r2++) {
                    for (int c2 = 0; c2 < 8; c2++) {
                        if (legal(r1, c1, r2, c2, w)) list.push_back({ r1, c1, r2, c2 });
                    }
                }
            }
        }
        return list;
    }

    int minimax(int depth, int alpha, int beta, bool maxW) {
        if (depth == 0) return evaluate();
        vector<Move> list = getMoves(maxW);
        if (list.empty()) {
            if (inCheck(maxW)) return maxW ? -100000 - depth : 100000 + depth;
            return 0;
        }
        int best = maxW ? -1000000 : 1000000;
        for (const Move& m : list) {
            Backup k;
            apply(m, k);
            int val = minimax(depth - 1, alpha, beta, !maxW);
            undo(m, k);
            if (maxW) {
                best = max(best, val);
                alpha = max(alpha, val);
            }
            else {
                best = min(best, val);
                beta = min(beta, val);
            }
            if (beta <= alpha) break;
        }
        return best;
    }

public:
    void drawClock(HANDLE outH, const string& hdr, bool timed, long long wMs, long long bMs) const {
        SetConsoleCursorPosition(outH, { 0, 0 });
        if (!timed) {
            cout << hdr << string(25, ' ') << "\n";
            return;
        }
        string wBg = wTurn ? (wMs < 15000 ? BG_LOW : BG_CLK) : BG_CARD;
        string bBg = !wTurn ? (bMs < 15000 ? BG_LOW : BG_CLK) : BG_CARD;
        cout << wBg << FG_W << " БЕЛЫЕ: " << fmtClock(wMs) << " " << RST << "  "
            << bBg << FG_W << " ЧЕРНЫЕ: " << fmtClock(bMs) << " " << RST << "  "
            << FG_GOLD << hdr << RST << string(15, ' ') << "\n";
    }

    void draw(HANDLE outH, int sr, int sc, int curR, int curC, const string& hdr,
        bool flip, bool timed, long long wMs, long long bMs) {
        drawClock(outH, hdr, timed, wMs, bMs);
        string cols = flip ? "       h       g       f       e       d       c       b       a"
            : "       a       b       c       d       e       f       g       h";
        cout << FG_GRAY << "Мышь / Стрелки + Enter | ESC - сдаться" << RST << string(25, ' ') << "\n";
        cout << cols << string(15, ' ') << "\n";

        for (int vr = 0; vr < 8; vr++) {
            int r = flip ? 7 - vr : vr;
            for (int line = 0; line < 3; line++) {
                cout << (line == 1 ? "  " + to_string(8 - r) + " " : "    ");
                for (int vc = 0; vc < 8; vc++) {
                    int c = flip ? 7 - vc : vc;
                    bool hint = (sr != -1 && legal(sr, sc, r, c, wTurn));
                    string bg = ((r + c) % 2 == 0) ? BG_L : BG_D;
                    if (r == curR && c == curC) bg = BG_CUR;
                    else if (r == sr && c == sc) bg = BG_SEL;
                    else if (hint && b[r][c] != '.') bg = BG_CAP;
                    else if ((r == lr1 && c == lc1) || (r == lr2 && c == lc2)) bg = BG_LAST;

                    cout << bg;
                    if (b[r][c] == '.') {
                        cout << (hint && line == 1 ? FG_HINT + "  (())  " : "        ") << RST;
                    }
                    else {
                        cout << (isWhite(b[r][c]) ? FG_W : FG_B) << art(b[r][c], line) << RST;
                    }
                }
                cout << (line == 1 ? " " + to_string(8 - r) : "  ") << string(15, ' ') << "\n";
            }
        }

        int wp = 0, bp = 0;
        for (char c : capW) wp += weight(c);
        for (char c : capB) bp += weight(c);
        int diff = wp - bp;
        cout << cols << string(15, ' ') << "\n";
        cout << "Белые съели" << (diff > 0 ? " (+" + to_string(diff) + ")" : "") << ": " << fmtCap(capW) << string(25, ' ') << "\n";
        cout << "Черные съели" << (diff < 0 ? " (+" + to_string(-diff) + ")" : "") << ": " << fmtCap(capB) << string(25, ' ') << "\n";
    }

    bool hasMove() { return !getMoves(wTurn).empty(); }
    bool canSelect(int r, int c) const { return inRange(r) && inRange(c) && b[r][c] != '.' && isWhite(b[r][c]) == wTurn; }
    bool whiteTurn() const { return wTurn; }
    bool check() const { return inCheck(wTurn); }

    bool move(int r1, int c1, int r2, int c2) {
        if (!legal(r1, c1, r2, c2, wTurn)) return false;
        if (b[r2][c2] != '.') {
            if (wTurn) capW += b[r2][c2];
            else capB += b[r2][c2];
        }
        Backup k;
        apply({ r1, c1, r2, c2 }, k);
        lr1 = r1;
        lc1 = c1;
        lr2 = r2;
        lc2 = c2;
        wTurn = !wTurn;
        return true;
    }

    void botMove(const Bot& bot, bool botW, bool timed, long long remMs, int baseSec) {
        vector<Move> list = getMoves(botW);
        if (list.empty()) return;

        int depth = bot.depth;
        if (timed) {
            if (remMs < 8000) depth = 1;
            else if ((remMs < 25000 || baseSec <= 60) && depth > 2) depth = 2;
            else if (baseSec <= 180 && depth > 3) depth = 3;
        }
        if (bot.errPct > 0 && rand() % 100 < bot.errPct) {
            Move m = list[rand() % (int)list.size()];
            move(m.r1, m.c1, m.r2, m.c2);
            return;
        }
        for (size_t i = 0; i < list.size(); i++) {
            swap(list[i], list[rand() % list.size()]);
        }
        int best = botW ? -1000000 : 1000000;
        Move bestM = list[0];
        for (const Move& m : list) {
            Backup k;
            apply(m, k);
            int val = minimax(depth - 1, -1000000, 1000000, !botW);
            undo(m, k);
            if (tolower((unsigned char)k.piece) == 'k' && abs(m.c2 - m.c1) == 2) {
                val += botW ? 35 : -35;
            }
            if ((botW && val > best) || (!botW && val < best)) {
                best = val;
                bestM = m;
            }
        }
        move(bestM.r1, bestM.c1, bestM.r2, bestM.c2);
    }
};

int main() {
    srand((unsigned int)time(nullptr));
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE outH = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE inH = GetStdHandle(STD_INPUT_HANDLE);

    DWORD outMode = 0;
    GetConsoleMode(outH, &outMode);
    SetConsoleMode(outH, outMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SMALL_RECT rect = { 0, 0, 85, 34 };
    SetConsoleWindowInfo(outH, TRUE, &rect);
    SetConsoleScreenBufferSize(outH, { 86, 35 });
    SetConsoleWindowInfo(outH, TRUE, &rect);
    CONSOLE_CURSOR_INFO info = { 1, FALSE };
    SetConsoleCursorInfo(outH, &info);
    enableMouse(inH);

    int elo = loadElo();
    Settings set;
    if (!pickSettings(outH, inH, elo, set)) return 0;

    while (true) {
        Bot bot = BOTS[set.bot];
        bool timed = set.sec > 0;
        bool pW = set.pvp ? true : (rand() % 2 == 0);
        bool flip = !set.pvp && !pW;
        long long wMs = (long long)set.sec * 1000;
        long long bMs = wMs;
        ULONGLONG tick = GetTickCount64();
        ULONGLONG lastDraw = tick;

        cout << "\033[2J\033[H";
        Chess g;
        int sr = -1, sc = -1;
        int curR = pW ? 6 : 1, curC = 4;
        bool dirty = true;
        string hdr = set.pvp ? set.title : set.title + (pW ? " [Вы: БЕЛЫЕ] vs " : " [Вы: ЧЕРНЫЕ] vs ") + bot.name;

        auto showEnd = [&](const string& msg, double score) {
            if (!set.pvp) {
                int d = eloChange(elo, bot.elo, score);
                elo += d;
                saveElo(elo);
                cout << FG_GOLD << msg << " Рейтинг: " << (d >= 0 ? "+" : "") << d
                    << " -> " << elo << " Elo" << RST << string(12, ' ') << "\n";
            }
            else {
                cout << FG_GOLD << msg << RST << string(28, ' ') << "\n";
            }
            };

        auto click = [&](int r, int c) {
            if (!set.pvp && g.whiteTurn() != pW) return;
            if (sr != -1 && g.move(sr, sc, r, c)) {
                sr = -1;
                sc = -1;
                dirty = true;
            }
            else if (g.canSelect(r, c)) {
                sr = r;
                sc = c;
                dirty = true;
            }
            else if (sr != -1) {
                sr = -1;
                sc = -1;
                dirty = true;
            }
            };

        while (true) {
            if (timed) {
                ULONGLONG now = GetTickCount64();
                long long dt = (long long)(now - tick);
                tick = now;
                if (g.whiteTurn()) wMs -= dt;
                else bMs -= dt;

                if (wMs <= 0 || bMs <= 0) {
                    wMs = max(0LL, wMs);
                    bMs = max(0LL, bMs);
                    g.draw(outH, sr, sc, curR, curC, hdr, flip, timed, wMs, bMs);
                    bool whiteLost = (wMs <= 0);
                    showEnd(whiteLost ? "ВРЕМЯ ВЫШЛО! Победили ЧЕРНЫЕ!" : "ВРЕМЯ ВЫШЛО! Победили БЕЛЫЕ!",
                        whiteLost != pW ? 1.0 : 0.0);
                    break;
                }
                if (now - lastDraw >= 150) {
                    g.drawClock(outH, hdr, timed, wMs, bMs);
                    lastDraw = now;
                }
            }

            if (dirty) {
                g.draw(outH, sr, sc, curR, curC, hdr, flip, timed, wMs, bMs);
                if (!g.hasMove()) {
                    if (g.check()) {
                        if (set.pvp) {
                            showEnd(g.whiteTurn() ? "МАТ! Победили ЧЕРНЫЕ!" : "МАТ! Победили БЕЛЫЕ!", 0.0);
                        }
                        else {
                            bool won = (g.whiteTurn() != pW);
                            showEnd(won ? "МАТ! Вы победили " + bot.name + "!" : "МАТ! Победил " + bot.name + "!",
                                won ? 1.0 : 0.0);
                        }
                    }
                    else {
                        showEnd("ПАТ! Ничья!", 0.5);
                    }
                    break;
                }

                string turn = set.pvp
                    ? (g.whiteTurn() ? "Ход ИГРОКА 1 (БЕЛЫЕ)" : "Ход ИГРОКА 2 (ЧЕРНЫЕ)")
                    : (g.whiteTurn() == pW ? "Ваш ход" : bot.name + " думает...");
                cout << turn << (g.check() ? "  [!] ШАХ!" : "") << string(25, ' ') << "\n";
                dirty = false;
            }

            if (!set.pvp && g.whiteTurn() != pW) {
                ULONGLONG t0 = GetTickCount64();
                long long rem = g.whiteTurn() ? wMs : bMs;
                g.botMove(bot, !pW, timed, rem, set.sec);

                long long pause = (!timed || set.sec >= 600) ? 250 : (set.sec >= 180 ? 120 : 40);
                if (timed && rem < 15000) pause = 0;
                long long spent = (long long)(GetTickCount64() - t0);
                if (spent < pause) Sleep((DWORD)(pause - spent));

                if (timed) {
                    ULONGLONG now = GetTickCount64();
                    long long dt = (long long)(now - tick);
                    tick = now;
                    if (pW) bMs -= dt;
                    else wMs -= dt;
                }
                dirty = true;
                continue;
            }

            enableMouse(inH);
            if (WaitForSingleObject(inH, 80) != WAIT_OBJECT_0) continue;
            INPUT_RECORD rec;
            DWORD read = 0;
            ReadConsoleInput(inH, &rec, 1, &read);

            if (rec.EventType == KEY_EVENT && rec.Event.KeyEvent.bKeyDown) {
                WORD k = rec.Event.KeyEvent.wVirtualKeyCode;
                if (k == VK_ESCAPE) {
                    showEnd(set.pvp ? "Партия завершена." : "Вы сдались!", 0.0);
                    break;
                }
                int step = flip ? -1 : 1;
                if (k == VK_UP && inRange(curR - step)) { curR -= step; dirty = true; }
                if (k == VK_DOWN && inRange(curR + step)) { curR += step; dirty = true; }
                if (k == VK_LEFT && inRange(curC - step)) { curC -= step; dirty = true; }
                if (k == VK_RIGHT && inRange(curC + step)) { curC += step; dirty = true; }
                if (k == VK_RETURN || k == VK_SPACE) click(curR, curC);
            }
            if (rec.EventType == MOUSE_EVENT) {
                auto& m = rec.Event.MouseEvent;
                int x = m.dwMousePosition.X;
                int y = m.dwMousePosition.Y;
                bool isClick = (m.dwEventFlags == 0 || m.dwEventFlags == DOUBLE_CLICK);
                if (isClick && (m.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED) &&
                    y >= 3 && y < 27 && x >= 4 && x < 68) {
                    curR = flip ? 7 - (y - 3) / 3 : (y - 3) / 3;
                    curC = flip ? 7 - (x - 4) / 8 : (x - 4) / 8;
                    click(curR, curC);
                }
            }
        }

        int next = endMenu(outH, inH);
        if (next == 2) break;
        if (next == 1 && !pickSettings(outH, inH, elo, set)) break;
    }
    return 0;
}
