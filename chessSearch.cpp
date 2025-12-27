#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <utility>
#include <cstdint>
#include <stdexcept>
#include <algorithm>
#include <cctype>

using namespace std;

// ---------------- Part 1: Piece representation ----------------
enum Piece
{
    EMPTY = 0,
    WP,
    WN,
    WB,
    WR,
    WQ,
    WK,
    BP,
    BN,
    BB,
    BR,
    BQ,
    BK
};

// ---------------- Part 2: Move struct ----------------
struct Move
{
    int from = -1;
    int to = -1;
    char promotion = 0;

    bool isCapture = false;
    bool isCastleKingSide = false;
    bool isCastleQueenSide = false;
    bool isEnPassant = false;
};

// ---------------- Part 3: Board state + FEN + apply move ----------------
struct Board
{
    Piece sq[64];

    bool whiteToMove = true;
    bool whiteCastleK = true, whiteCastleQ = true;
    bool blackCastleK = true, blackCastleQ = true;

    int enPassantSquare = -1;
    int halfmoveClock = 0;
    int fullmoveNumber = 1;

    static int index(int file, int rank) { return rank * 8 + file; }
    static int fileOf(int s) { return s % 8; }
    static int rankOf(int s) { return s / 8; }

    bool isWhite(Piece p) const { return p >= WP && p <= WK; }
    bool isBlack(Piece p) const { return p >= BP && p <= BK; }

    Piece at(int s) const { return sq[s]; }

    static char pieceChar(Piece p)
    {
        switch (p)
        {
        case WP:
            return 'P';
        case WN:
            return 'N';
        case WB:
            return 'B';
        case WR:
            return 'R';
        case WQ:
            return 'Q';
        case WK:
            return 'K';
        case BP:
            return 'p';
        case BN:
            return 'n';
        case BB:
            return 'b';
        case BR:
            return 'r';
        case BQ:
            return 'q';
        case BK:
            return 'k';
        default:
            return ' ';
        }
    }

    Board() { reset(); }

    void reset()
    {
        // White pieces
        sq[index(0, 0)] = WR;
        sq[index(1, 0)] = WN;
        sq[index(2, 0)] = WB;
        sq[index(3, 0)] = WQ;
        sq[index(4, 0)] = WK;
        sq[index(5, 0)] = WB;
        sq[index(6, 0)] = WN;
        sq[index(7, 0)] = WR;

        for (int f = 0; f < 8; ++f)
            sq[index(f, 1)] = WP;

        for (int r = 2; r <= 5; ++r)
            for (int f = 0; f < 8; ++f)
                sq[index(f, r)] = EMPTY;

        for (int f = 0; f < 8; ++f)
            sq[index(f, 6)] = BP;

        // Black pieces
        sq[index(0, 7)] = BR;
        sq[index(1, 7)] = BN;
        sq[index(2, 7)] = BB;
        sq[index(3, 7)] = BQ;
        sq[index(4, 7)] = BK;
        sq[index(5, 7)] = BB;
        sq[index(6, 7)] = BN;
        sq[index(7, 7)] = BR;

        whiteToMove = true;
        whiteCastleK = whiteCastleQ = blackCastleK = blackCastleQ = true;
        enPassantSquare = -1;
        halfmoveClock = 0;
        fullmoveNumber = 1;
    }

    string fen() const
    {
        string out;

        for (int r = 7; r >= 0; --r)
        {
            int empties = 0;
            for (int f = 0; f < 8; ++f)
            {
                Piece p = sq[index(f, r)];
                if (p == EMPTY)
                    empties++;
                else
                {
                    if (empties)
                    {
                        out.push_back(char('0' + empties));
                        empties = 0;
                    }
                    out.push_back(pieceChar(p));
                }
            }
            if (empties)
                out.push_back(char('0' + empties));
            if (r)
                out.push_back('/');
        }

        out += whiteToMove ? " w " : " b ";

        string c;
        if (whiteCastleK)
            c += 'K';
        if (whiteCastleQ)
            c += 'Q';
        if (blackCastleK)
            c += 'k';
        if (blackCastleQ)
            c += 'q';
        out += c.empty() ? "-" : c;

        out += ' ';
        if (enPassantSquare == -1)
            out += "-";
        else
        {
            int f = fileOf(enPassantSquare), r = rankOf(enPassantSquare);
            out.push_back(char('a' + f));
            out.push_back(char('1' + r));
        }

        out += ' ';
        out += to_string(halfmoveClock);
        out += ' ';
        out += to_string(fullmoveNumber);

        return out;
    }

    void apply(const Move &m)
    {
        if (m.isCastleKingSide || m.isCastleQueenSide)
        {
            if (whiteToMove)
            {
                int r = 0;
                sq[index(4, r)] = EMPTY;
                if (m.isCastleKingSide)
                {
                    sq[index(6, r)] = WK;
                    sq[index(7, r)] = EMPTY;
                    sq[index(5, r)] = WR;
                }
                else
                {
                    sq[index(2, r)] = WK;
                    sq[index(0, r)] = EMPTY;
                    sq[index(3, r)] = WR;
                }
                whiteCastleK = whiteCastleQ = false;
            }
            else
            {
                int r = 7;
                sq[index(4, r)] = EMPTY;
                if (m.isCastleKingSide)
                {
                    sq[index(6, r)] = BK;
                    sq[index(7, r)] = EMPTY;
                    sq[index(5, r)] = BR;
                }
                else
                {
                    sq[index(2, r)] = BK;
                    sq[index(0, r)] = EMPTY;
                    sq[index(3, r)] = BR;
                }
                blackCastleK = blackCastleQ = false;
            }
            enPassantSquare = -1;
            halfmoveClock++;
        }
        else
        {
            Piece moving = sq[m.from];
            Piece captured = EMPTY;

            if (m.isEnPassant)
            {
                int capSq = whiteToMove ? (m.to - 8) : (m.to + 8);
                captured = sq[capSq];
                sq[capSq] = EMPTY;
            }
            else
            {
                captured = sq[m.to];
            }

            sq[m.from] = EMPTY;

            Piece placed = moving;
            if (m.promotion)
            {
                if (whiteToMove)
                {
                    if (m.promotion == 'Q')
                        placed = WQ;
                    if (m.promotion == 'R')
                        placed = WR;
                    if (m.promotion == 'B')
                        placed = WB;
                    if (m.promotion == 'N')
                        placed = WN;
                }
                else
                {
                    if (m.promotion == 'Q')
                        placed = BQ;
                    if (m.promotion == 'R')
                        placed = BR;
                    if (m.promotion == 'B')
                        placed = BB;
                    if (m.promotion == 'N')
                        placed = BN;
                }
            }
            sq[m.to] = placed;

            auto disableRookCastlingIfSquare = [&](int sqr, Piece rookPiece)
            {
                int f = fileOf(sqr), r = rankOf(sqr);
                if (rookPiece == WR && r == 0 && f == 0)
                    whiteCastleQ = false;
                if (rookPiece == WR && r == 0 && f == 7)
                    whiteCastleK = false;
                if (rookPiece == BR && r == 7 && f == 0)
                    blackCastleQ = false;
                if (rookPiece == BR && r == 7 && f == 7)
                    blackCastleK = false;
            };

            if (moving == WK)
            {
                whiteCastleK = whiteCastleQ = false;
            }
            if (moving == BK)
            {
                blackCastleK = blackCastleQ = false;
            }
            if (moving == WR)
                disableRookCastlingIfSquare(m.from, WR);
            if (moving == BR)
                disableRookCastlingIfSquare(m.from, BR);

            if (captured == WR)
                disableRookCastlingIfSquare(m.to, WR);
            if (captured == BR)
                disableRookCastlingIfSquare(m.to, BR);

            enPassantSquare = -1;
            if ((moving == WP || moving == BP) &&
                abs(rankOf(m.from) - rankOf(m.to)) == 2)
            {
                enPassantSquare = whiteToMove ? (m.from + 8) : (m.from - 8);
            }

            if (moving == WP || moving == BP || captured != EMPTY)
                halfmoveClock = 0;
            else
                halfmoveClock++;
        }

        if (!whiteToMove)
            fullmoveNumber++;
        whiteToMove = !whiteToMove;
    }
};

using U64 = uint64_t;

// Convert (file 0..7, rank 0..7) to bit index 0..63 (same mapping as Board::index)
static inline int sqIndex(int file, int rank)
{
    return rank * 8 + file;
}

static inline U64 bitAt(int sq)
{
    return (U64(1) << sq);
}

// Extract pawn bitboards from the current Board
static pair<U64, U64> pawnMaskFromBoard(const Board &b)
{
    U64 wp = 0, bp = 0;
    for (int s = 0; s < 64; ++s)
    {
        if (b.at(s) == WP)
            wp |= bitAt(s);
        else if (b.at(s) == BP)
            bp |= bitAt(s);
    }
    return {wp, bp};
}

// Parse ONLY the piece-placement part of FEN (the first field).
// Ignores everything except 'P' and 'p'. Digits skip squares. '/' moves to next rank.
static pair<U64, U64> pawnMaskFromFEN(const string &fenOrPlacement)
{
    // Take first token if full FEN is given
    string placement = fenOrPlacement;
    {
        stringstream ss(fenOrPlacement);
        ss >> placement; // first field only
    }

    U64 wp = 0, bp = 0;

    int rank = 7; // FEN starts from rank 8 (index 7)
    int file = 0;

    for (char c : placement)
    {
        if (c == '/')
        {
            rank--;
            file = 0;
            continue;
        }
        if (c >= '1' && c <= '8')
        {
            file += (c - '0');
            continue;
        }

        // Piece letter
        if (file < 0 || file > 7 || rank < 0 || rank > 7)
        {
            throw runtime_error("Invalid FEN placement (out of bounds).");
        }

        int s = sqIndex(file, rank);
        if (c == 'P')
            wp |= bitAt(s);
        else if (c == 'p')
            bp |= bitAt(s);

        file++;
    }

    return {wp, bp};
}

// ---------------- Part 4: move feasibility helpers ----------------
static bool clearLine(const Board &b, int from, int to, int df, int dr)
{
    int f = Board::fileOf(from) + df;
    int r = Board::rankOf(from) + dr;
    while (true)
    {
        int s = Board::index(f, r);
        if (s == to)
            break;
        if (b.at(s) != EMPTY)
            return false;
        f += df;
        r += dr;
    }
    return true;
}

static bool canKnight(int from, int to)
{
    int df = abs(Board::fileOf(from) - Board::fileOf(to));
    int dr = abs(Board::rankOf(from) - Board::rankOf(to));
    return (df == 1 && dr == 2) || (df == 2 && dr == 1);
}

static bool canKing(int from, int to)
{
    int df = abs(Board::fileOf(from) - Board::fileOf(to));
    int dr = abs(Board::rankOf(from) - Board::rankOf(to));
    return max(df, dr) == 1;
}

static bool canBishop(const Board &b, int from, int to)
{
    int f1 = Board::fileOf(from), r1 = Board::rankOf(from);
    int f2 = Board::fileOf(to), r2 = Board::rankOf(to);
    int df = f2 - f1, dr = r2 - r1;
    if (abs(df) != abs(dr) || df == 0)
        return false;
    return clearLine(b, from, to, (df > 0 ? 1 : -1), (dr > 0 ? 1 : -1));
}

static bool canRook(const Board &b, int from, int to)
{
    int f1 = Board::fileOf(from), r1 = Board::rankOf(from);
    int f2 = Board::fileOf(to), r2 = Board::rankOf(to);
    if (f1 != f2 && r1 != r2)
        return false;
    int df = (f2 == f1) ? 0 : (f2 > f1 ? 1 : -1);
    int dr = (r2 == r1) ? 0 : (r2 > r1 ? 1 : -1);
    return clearLine(b, from, to, df, dr);
}

static bool canQueen(const Board &b, int from, int to)
{
    return canBishop(b, from, to) || canRook(b, from, to);
}

static bool canPawn(const Board &b, int from, int to, bool capture, bool white,
                    int enPassantSquare)
{
    int f1 = Board::fileOf(from), r1 = Board::rankOf(from);
    int f2 = Board::fileOf(to), r2 = Board::rankOf(to);
    int df = f2 - f1;
    int dr = r2 - r1;

    Piece target = b.at(to);

    if (white)
    {
        if (capture)
        {
            if (dr != 1 || abs(df) != 1)
                return false;
            if (target != EMPTY && b.isBlack(target))
                return true;
            return (to == enPassantSquare);
        }
        else
        {
            if (df != 0)
                return false;
            if (dr == 1)
                return target == EMPTY;
            if (dr == 2 && r1 == 1)
            {
                int mid = Board::index(f1, r1 + 1);
                return b.at(mid) == EMPTY && target == EMPTY;
            }
            return false;
        }
    }
    else
    {
        if (capture)
        {
            if (dr != -1 || abs(df) != 1)
                return false;
            if (target != EMPTY && b.isWhite(target))
                return true;
            return (to == enPassantSquare);
        }
        else
        {
            if (df != 0)
                return false;
            if (dr == -1)
                return target == EMPTY;
            if (dr == -2 && r1 == 6)
            {
                int mid = Board::index(f1, r1 - 1);
                return b.at(mid) == EMPTY && target == EMPTY;
            }
            return false;
        }
    }
}

// ---------------- Part 5: SAN parsing ----------------
static bool parseSAN(const string &sanRaw, const Board &b, Move &out)
{
    string san = sanRaw;

    // strip + # ! ?
    while (!san.empty() && (san.back() == '+' || san.back() == '#' || san.back() == '!' || san.back() == '?'))
        san.pop_back();

    // castling
    if (san == "O-O" || san == "0-0")
    {
        out.isCastleKingSide = true;
        return true;
    }
    if (san == "O-O-O" || san == "0-0-0")
    {
        out.isCastleQueenSide = true;
        return true;
    }

    // promotion
    char promo = 0;
    size_t eq = san.find('=');
    if (eq != string::npos && eq + 1 < san.size())
    {
        promo = (char)toupper(san[eq + 1]);
        san = san.substr(0, eq);
    }

    bool capture = (san.find('x') != string::npos);

    if (san.size() < 2)
        return false;
    char dfc = san[san.size() - 2];
    char drc = san[san.size() - 1];
    if (dfc < 'a' || dfc > 'h' || drc < '1' || drc > '8')
        return false;
    int to = Board::index(dfc - 'a', drc - '1');

    string prefix = san.substr(0, san.size() - 2);
    bool white = b.whiteToMove;

    bool pawnMove = true;
    char pieceLetter = 0;
    if (!prefix.empty() && string("NBRQK").find(prefix[0]) != string::npos)
    {
        pawnMove = false;
        pieceLetter = prefix[0];
    }

    vector<int> candidates;

    if (pawnMove)
    {
        char fromFileChar = 0;
        for (char c : prefix)
            if (c >= 'a' && c <= 'h')
            {
                fromFileChar = c;
                break;
            }
        int neededFromFile = fromFileChar ? (fromFileChar - 'a') : (dfc - 'a');

        for (int s = 0; s < 64; ++s)
        {
            Piece p = b.at(s);
            if (white && p != WP)
                continue;
            if (!white && p != BP)
                continue;

            if (fromFileChar && Board::fileOf(s) != neededFromFile)
                continue;
            if (canPawn(b, s, to, capture, white, b.enPassantSquare))
                candidates.push_back(s);
        }
    }
    else
    {
        string dis;
        for (size_t i = 1; i < prefix.size(); ++i)
            if (prefix[i] != 'x')
                dis.push_back(prefix[i]);

        char disFile = 0, disRank = 0;
        for (char c : dis)
        {
            if (c >= 'a' && c <= 'h')
                disFile = c;
            if (c >= '1' && c <= '8')
                disRank = c;
        }

        Piece neededPiece = EMPTY;
        if (white)
        {
            if (pieceLetter == 'N')
                neededPiece = WN;
            else if (pieceLetter == 'B')
                neededPiece = WB;
            else if (pieceLetter == 'R')
                neededPiece = WR;
            else if (pieceLetter == 'Q')
                neededPiece = WQ;
            else
                neededPiece = WK;
        }
        else
        {
            if (pieceLetter == 'N')
                neededPiece = BN;
            else if (pieceLetter == 'B')
                neededPiece = BB;
            else if (pieceLetter == 'R')
                neededPiece = BR;
            else if (pieceLetter == 'Q')
                neededPiece = BQ;
            else
                neededPiece = BK;
        }

        for (int s = 0; s < 64; ++s)
        {
            if (b.at(s) != neededPiece)
                continue;
            if (disFile && Board::fileOf(s) != (disFile - 'a'))
                continue;
            if (disRank && Board::rankOf(s) != (disRank - '1'))
                continue;

            bool ok = false;
            if (pieceLetter == 'N')
                ok = canKnight(s, to);
            else if (pieceLetter == 'B')
                ok = canBishop(b, s, to);
            else if (pieceLetter == 'R')
                ok = canRook(b, s, to);
            else if (pieceLetter == 'Q')
                ok = canQueen(b, s, to);
            else if (pieceLetter == 'K')
                ok = canKing(s, to);

            if (ok)
                candidates.push_back(s);
        }
    }

    if (candidates.empty())
        return false;

    out.from = candidates[0];
    out.to = to;
    out.promotion = promo;
    out.isCapture = capture;

    if (pawnMove && capture && b.at(to) == EMPTY && b.enPassantSquare == to)
        out.isEnPassant = true;

    return true;
}

// ---------------- Part 6: PGN cleanup + tokenization ----------------
static string readFile(const string &path)
{
    ifstream in(path);
    if (!in)
        throw runtime_error("Could not open: " + path);
    stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static string stripHeaders(const string &pgn)
{
    stringstream in(pgn);
    string line, out;
    bool inMoves = false;

    while (getline(in, line))
    {
        if (!inMoves)
        {
            if (!line.empty() && line[0] == '[')
                continue;
            if (line.find('[') == string::npos)
                inMoves = true;
        }
        if (inMoves)
        {
            out += line;
            out.push_back(' ');
        }
    }
    return out;
}

static string stripCommentsAndVariations(const string &s)
{
    string out;
    bool brace = false, paren = false;
    for (char c : s)
    {
        if (c == '{')
        {
            brace = true;
            continue;
        }
        if (c == '}')
        {
            brace = false;
            continue;
        }
        if (c == '(')
        {
            paren = true;
            continue;
        }
        if (c == ')')
        {
            paren = false;
            continue;
        }
        if (brace || paren)
            continue;
        out.push_back(c);
    }
    return out;
}

static bool isResult(const string &t)
{
    return t == "1-0" || t == "0-1" || t == "1/2-1/2" || t == "*";
}

static bool isMoveNumber(const string &t)
{
    int i = 0;
    while (i < (int)t.size() && isdigit((unsigned char)t[i]))
        i++;
    if (i == 0)
        return false;
    return (i < (int)t.size() && t[i] == '.');
}

static vector<string> extractSANMoves(const string &movesText)
{
    string cleaned = stripCommentsAndVariations(movesText);
    stringstream ss(cleaned);

    vector<string> moves;
    string tok;
    while (ss >> tok)
    {
        if (isResult(tok))
            continue;
        if (isMoveNumber(tok))
            continue;

        // Skip NAGs like $1, $2, $9
        if (!tok.empty() && tok[0] == '$')
            continue;

        // Handle "1.e4"
        size_t dot = tok.find('.');
        if (dot != string::npos)
        {
            string after = tok.substr(dot + 1);
            if (after.empty())
                continue;
            tok = after;
        }

        moves.push_back(tok);
    }
    return moves;
}

// ---------------- Part 7: main ----------------
int main(int argc, char **argv)
{
    if (argc < 2)
    {
        cerr << "Usage: " << argv[0] << " game.pgn\n";
        return 1;
    }

    bool doPawnMatch = (argc >= 3);
    pair<U64, U64> targetPawnMask{0, 0};

    if (doPawnMatch)
    {
        targetPawnMask = pawnMaskFromFEN(argv[2]);
    }

    try
    {
        string pgn = readFile(argv[1]);
        string movesText = stripHeaders(pgn);
        vector<string> moves = extractSANMoves(movesText);

        Board b;

        int n = 1;
        for (const string &san : moves)
        {
            Move m;
            if (!parseSAN(san, b, m))
            {
                cerr << "Failed to parse SAN: " << san << "\n";
                break;
            }
            b.apply(m);
            cout << b.fen() << "  ; " << n++ << ". " << san << "\n";

                        if (doPawnMatch)
            {
                auto cur = pawnMaskFromBoard(b);

                // EXACT match: both white pawn bitboard and black pawn bitboard must match
                if (cur == targetPawnMask)
                {
                    cout << ">>> PAWN STRUCTURE MATCH at ply " << n
                         << " after move " << san << "\n";
                }
            }
        }
    }
    catch (const exception &e)
    {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
