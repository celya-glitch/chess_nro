#pragma once
#include <vector>
#include <algorithm>
#include <climits>

// Кодування фігур: >0 білі, <0 чорні (1:Пішак, 2:Кінь, 3:Слон, 4:Тура, 5:Ферзь, 6:Король)
struct Move {
    int fromR, fromC;
    int toR, toC;
    int score = 0;
};

class ChessBot {
public:
    // Вага фігур
    static int getPieceValue(int piece) {
        switch (std::abs(piece)) {
            case 1: return 100;
            case 2: return 320;
            case 3: return 330;
            case 4: return 500;
            case 5: return 900;
            case 6: return 20000;
            default: return 0;
        }
    }

    // Бонус за позицію на дошці (стимулює контроль центру)
    static int getPositionBonus(int piece, int r, int c) {
        int centerBonus[8][8] = {
            {0,  0,  0,  0,  0,  0,  0,  0},
            {5, 10, 10,-20,-20, 10, 10,  5},
            {5, -5,-10,  0,  0,-10, -5,  5},
            {0,  0,  0, 20, 20,  0,  0,  0},
            {5,  5, 10, 25, 25, 10,  5,  5},
            {10,10, 20, 30, 30, 20, 10, 10},
            {50,50, 50, 50, 50, 50, 50, 50},
            {0,  0,  0,  0,  0,  0,  0,  0}
        };
        int row = (piece > 0) ? (7 - r) : r;
        int bonus = (std::abs(piece) == 6) ? 0 : centerBonus[row][c];
        return (piece > 0) ? bonus : -bonus;
    }

    // Повна оцінка дошки (+ на користь білих, - на користь чорних)
    static int evaluateBoard(int board[8][8]) {
        int total = 0;
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                int p = board[r][c];
                if (p != 0) {
                    int val = getPieceValue(p);
                    total += (p > 0 ? val : -val) + getPositionBonus(p, r, c);
                }
            }
        }
        return total;
    }

    // Алгоритм Minimax з Alpha-Beta відсіканням
    static int minimax(int board[8][8], int depth, int alpha, int beta, bool isWhiteTurn,
                       std::vector<Move> (*generateMoves)(int[8][8], bool)) {
        if (depth == 0) {
            return evaluateBoard(board);
        }

        std::vector<Move> moves = generateMoves(board, isWhiteTurn);
        if (moves.empty()) {
            return isWhiteTurn ? -19000 : 19000; // Мат або пат
        }

        if (isWhiteTurn) {
            int maxEval = INT_MIN;
            for (const auto& m : moves) {
                int captured = board[m.toR][m.toC];
                board[m.toR][m.toC] = board[m.fromR][m.fromC];
                board[m.fromR][m.fromC] = 0;

                int eval = minimax(board, depth - 1, alpha, beta, false, generateMoves);

                // Відкат ходу
                board[m.fromR][m.fromC] = board[m.toR][m.toC];
                board[m.toR][m.toC] = captured;

                maxEval = std::max(maxEval, eval);
                alpha = std::max(alpha, eval);
                if (beta <= alpha) break;
            }
            return maxEval;
        } else {
            int minEval = INT_MAX;
            for (const auto& m : moves) {
                int captured = board[m.toR][m.toC];
                board[m.toR][m.toC] = board[m.fromR][m.fromC];
                board[m.fromR][m.fromC] = 0;

                int eval = minimax(board, depth - 1, alpha, beta, true, generateMoves);

                // Відкат ходу
                board[m.fromR][m.fromC] = board[m.toR][m.toC];
                board[m.toR][m.toC] = captured;

                minEval = std::min(minEval, eval);
                beta = std::min(beta, eval);
                if (beta <= alpha) break;
            }
            return minEval;
        }
    }

    // Головна функція: повертає найкращий хід для бота
    static Move getBestMove(int board[8][8], int depth, bool botIsWhite,
                            std::vector<Move> (*generateMoves)(int[8][8], bool)) {
        std::vector<Move> moves = generateMoves(board, botIsWhite);
        Move bestMove = moves.empty() ? Move{-1, -1, -1, -1} : moves[0];
        int bestValue = botIsWhite ? INT_MIN : INT_MAX;

        for (const auto& m : moves) {
            int captured = board[m.toR][m.toC];
            board[m.toR][m.toC] = board[m.fromR][m.fromC];
            board[m.fromR][m.fromC] = 0;

            int boardVal = minimax(board, depth - 1, INT_MIN, INT_MAX, !botIsWhite, generateMoves);

            board[m.fromR][m.fromC] = board[m.toR][m.toC];
            board[m.toR][m.toC] = captured;

            if (botIsWhite && boardVal > bestValue) {
                bestValue = boardVal;
                bestMove = m;
            } else if (!botIsWhite && boardVal < bestValue) {
                bestValue = boardVal;
                bestMove = m;
            }
        }
        return bestMove;
    }
};
