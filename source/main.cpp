#include <switch.h>
#include <SDL.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include "bot.hpp"

const int SCREEN_W = 1280;
const int SCREEN_H = 720;
const int TILE_SIZE = 80;
const int BOARD_OFFSET_X = (SCREEN_W - TILE_SIZE * 8) / 2;
const int BOARD_OFFSET_Y = (SCREEN_H - TILE_SIZE * 8) / 2;

int board[8][8] = {
    {-4, -2, -3, -5, -6, -3, -2, -4},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 1,  1,  1,  1,  1,  1,  1,  1},
    { 4,  2,  3,  5,  6,  3,  2,  4}
};

bool inBounds(int r, int c) {
    return r >= 0 && r < 8 && c >= 0 && c < 8;
}

void addPieceMoves(int b[8][8], int r, int c, std::vector<Move>& moves) {
    int p = b[r][c];
    if (p == 0) return;
    bool isWhite = p > 0;
    int type = std::abs(p);

    auto canLand = [&](int nr, int nc) {
        if (!inBounds(nr, nc)) return false;
        if (b[nr][nc] == 0) return true;
        return (b[nr][nc] > 0) != isWhite;
    };

    if (type == 1) {
        int dir = isWhite ? -1 : 1;
        int startRow = isWhite ? 6 : 1;
        if (inBounds(r + dir, c) && b[r + dir][c] == 0) {
            moves.push_back({r, c, r + dir, c, 0});
            if (r == startRow && b[r + 2 * dir][c] == 0) {
                moves.push_back({r, c, r + 2 * dir, c, 0});
            }
        }
        for (int dc : {-1, 1}) {
            if (inBounds(r + dir, c + dc) && b[r + dir][c + dc] != 0 &&
                (b[r + dir][c + dc] > 0) != isWhite) {
                moves.push_back({r, c, r + dir, c + dc, 0});
            }
        }
    } else if (type == 2) {
        int dr[] = {-2, -2, -1, -1, 1, 1, 2, 2};
        int dc[] = {-1, 1, -2, 2, -2, 2, -1, 1};
        for (int i = 0; i < 8; ++i) {
            if (canLand(r + dr[i], c + dc[i]))
                moves.push_back({r, c, r + dr[i], c + dc[i], 0});
        }
    } else if (type == 6) {
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if ((dr != 0 || dc != 0) && canLand(r + dr, c + dc))
                    moves.push_back({r, c, r + dr, c + dc, 0});
            }
        }
    } else {
        int dirs[8][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};
        int start = (type == 3) ? 4 : 0;
        int end   = (type == 4) ? 4 : 8;
        for (int d = start; d < end; ++d) {
            int nr = r + dirs[d][0], nc = c + dirs[d][1];
            while (inBounds(nr, nc)) {
                if (b[nr][nc] == 0) {
                    moves.push_back({r, c, nr, nc, 0});
                } else {
                    if ((b[nr][nc] > 0) != isWhite)
                        moves.push_back({r, c, nr, nc, 0});
                    break;
                }
                nr += dirs[d][0];
                nc += dirs[d][1];
            }
        }
    }
}

bool isKingInCheck(int b[8][8], bool whiteKing) {
    int kr = -1, kc = -1;
    int target = whiteKing ? 6 : -6;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if (b[r][c] == target) { kr = r; kc = c; }

    if (kr == -1) return true;
    std::vector<Move> enemyMoves;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if (b[r][c] != 0 && (b[r][c] > 0) != whiteKing)
                addPieceMoves(b, r, c, enemyMoves);

    for (const auto& m : enemyMoves)
        if (m.toR == kr && m.toC == kc) return true;
    return false;
}

std::vector<Move> getAllLegalMoves(int b[8][8], bool isWhiteTurn) {
    std::vector<Move> pseudo, legal;
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if (b[r][c] != 0 && (b[r][c] > 0) == isWhiteTurn)
                addPieceMoves(b, r, c, pseudo);

    for (const auto& m : pseudo) {
        int captured = b[m.toR][m.toC];
        b[m.toR][m.toC] = b[m.fromR][m.fromC];
        b[m.fromR][m.fromC] = 0;

        if (!isKingInCheck(b, isWhiteTurn)) {
            legal.push_back(m);
        }

        b[m.fromR][m.fromC] = b[m.toR][m.toC];
        b[m.toR][m.toC] = captured;
    }
    return legal;
}
void fillCircle(SDL_Renderer* ren, int cx, int cy, int r) {
    for (int dy = -r; dy <= r; ++dy) {
        int dx = (int)std::sqrt(r * r - dy * dy);
        SDL_RenderDrawLine(ren, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

void drawPiece(SDL_Renderer* ren, int piece, int x, int y) {
    if (piece == 0) return;
    bool isWhite = piece > 0;
    int type = std::abs(piece);

    SDL_Color fill = isWhite ? SDL_Color{245, 245, 248, 255} : SDL_Color{32, 34, 40, 255};
    SDL_Color trim = isWhite ? SDL_Color{25, 25, 30, 255}    : SDL_Color{220, 185, 95, 255};

    int cx = x + TILE_SIZE / 2;
    int bot = y + TILE_SIZE - 10;

    SDL_Rect base1 = {cx - 22, bot - 6, 44, 6};
    SDL_Rect base2 = {cx - 17, bot - 11, 34, 5};
    SDL_SetRenderDrawColor(ren, fill.r, fill.g, fill.b, 255);
    SDL_RenderFillRect(ren, &base1);
    SDL_RenderFillRect(ren, &base2);
    SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
    SDL_RenderDrawRect(ren, &base1);
    SDL_RenderDrawRect(ren, &base2);

    SDL_SetRenderDrawColor(ren, fill.r, fill.g, fill.b, 255);

    if (type == 1) {
        SDL_Rect body = {cx - 10, bot - 28, 20, 17};
        SDL_RenderFillRect(ren, &body);
        fillCircle(ren, cx, bot - 35, 9);
        SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
        SDL_RenderDrawRect(ren, &body);
    } else if (type == 2) {
        SDL_Rect neck  = {cx - 8, bot - 36, 18, 25};
        SDL_Rect snout = {cx - 18, bot - 42, 22, 12};
        SDL_Rect ear   = {cx + 2, bot - 48, 6, 8};
        SDL_RenderFillRect(ren, &neck);
        SDL_RenderFillRect(ren, &snout);
        SDL_RenderFillRect(ren, &ear);
        SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
        SDL_RenderDrawRect(ren, &neck);
        SDL_RenderDrawRect(ren, &snout);
        SDL_Rect eye = {cx - 11, bot - 39, 3, 3};
        SDL_RenderFillRect(ren, &eye);
    } else if (type == 3) {
        SDL_Rect body = {cx - 11, bot - 35, 22, 24};
        SDL_RenderFillRect(ren, &body);
        fillCircle(ren, cx, bot - 39, 10);
        fillCircle(ren, cx, bot - 51, 3);
        SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
        SDL_RenderDrawRect(ren, &body);
        SDL_RenderDrawLine(ren, cx - 5, bot - 43, cx + 5, bot - 35);
    } else if (type == 4) {
        SDL_Rect tower = {cx - 14, bot - 38, 28, 27};
        SDL_Rect top   = {cx - 17, bot - 45, 34, 7};
        SDL_RenderFillRect(ren, &tower);
        SDL_RenderFillRect(ren, &top);
        for (int i = -1; i <= 1; ++i) {
            SDL_Rect battlement = {cx + i * 12 - 4, bot - 51, 8, 6};
            SDL_RenderFillRect(ren, &battlement);
        }
        SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
        SDL_RenderDrawRect(ren, &tower);
        SDL_RenderDrawRect(ren, &top);
    } else if (type == 5) {
        SDL_Rect body = {cx - 12, bot - 42, 24, 31};
        SDL_RenderFillRect(ren, &body);
        for (int i = -2; i <= 2; ++i) {
            int spikeH = (i == 0) ? 12 : (std::abs(i) == 1 ? 9 : 6);
            SDL_Rect spike = {cx + i * 7 - 2, bot - 42 - spikeH, 4, spikeH};
            SDL_RenderFillRect(ren, &spike);
            fillCircle(ren, cx + i * 7, bot - 43 - spikeH, 2);
        }
        SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
        SDL_RenderDrawRect(ren, &body);
    } else if (type == 6) {
        SDL_Rect body   = {cx - 13, bot - 42, 26, 31};
        SDL_Rect crossV = {cx - 2, bot - 57, 4, 15};
        SDL_Rect crossH = {cx - 7, bot - 52, 14, 4};
        SDL_RenderFillRect(ren, &body);
        SDL_RenderFillRect(ren, &crossV);
        SDL_RenderFillRect(ren, &crossH);
        SDL_SetRenderDrawColor(ren, trim.r, trim.g, trim.b, 255);
        SDL_RenderDrawRect(ren, &body);
        SDL_RenderDrawRect(ren, &crossV);
        SDL_RenderDrawRect(ren, &crossH);
    }
}

void resetBoard() {
    int init[8][8] = {
        {-4, -2, -3, -5, -6, -3, -2, -4},
        {-1, -1, -1, -1, -1, -1, -1, -1},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 1,  1,  1,  1,  1,  1,  1,  1},
        { 4,  2,  3,  5,  6,  3,  2,  4}
    };
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            board[r][c] = init[r][c];
}

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK);
    SDL_Window* win = SDL_CreateWindow("Switch Chess", 0, 0, SCREEN_W, SCREEN_H, 0);
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    hidInitializeTouchScreen();
    HidTouchScreenState touchState = {0};
    s32 prevTouchCount = 0;

    int curR = 6, curC = 4;
    int selR = -1, selC = -1;
    bool whiteTurn = true;
    std::vector<Move> legalMoves = getAllLegalMoves(board, true);

    auto handleCellSelect = [&](int targetR, int targetC) {
        if (board[targetR][targetC] > 0) {
            selR = targetR;
            selC = targetC;
        } else if (selR != -1) {
            for (const auto& m : legalMoves) {
                if (m.fromR == selR && m.fromC == selC && m.toR == targetR && m.toC == targetC) {
                    board[m.toR][m.toC] = board[m.fromR][m.fromC];
                    board[m.fromR][m.fromC] = 0;
                    if (board[m.toR][m.toC] == 1 && m.toR == 0) board[m.toR][m.toC] = 5;

                    selR = selC = -1;
                    whiteTurn = false;
                    break;
                }
            }
        }
    };

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);

        if (kDown & HidNpadButton_Plus) break;
        if (kDown & HidNpadButton_Minus) {
            resetBoard();
            whiteTurn = true;
            selR = selC = -1;
            legalMoves = getAllLegalMoves(board, true);
        }

        if (whiteTurn) {
            if (kDown & HidNpadButton_AnyUp)    curR = (curR + 7) % 8;
            if (kDown & HidNpadButton_AnyDown)  curR = (curR + 1) % 8;
            if (kDown & HidNpadButton_AnyLeft)  curC = (curC + 7) % 8;
            if (kDown & HidNpadButton_AnyRight) curC = (curC + 1) % 8;

            if (kDown & HidNpadButton_B) {
                selR = selC = -1;
            }
            if (kDown & HidNpadButton_A) {
                handleCellSelect(curR, curC);
            }

            if (hidGetTouchScreenStates(&touchState, 1)) {
                if (touchState.count > 0 && prevTouchCount == 0) {
                    int tx = touchState.touches[0].x;
                    int ty = touchState.touches[0].y;
                    int c = (tx - BOARD_OFFSET_X) / TILE_SIZE;
                    int r = (ty - BOARD_OFFSET_Y) / TILE_SIZE;

                    if (tx >= BOARD_OFFSET_X && ty >= BOARD_OFFSET_Y && inBounds(r, c)) {
                        curR = r;
                        curC = c;
                        handleCellSelect(r, c);
                    }
                }
                prevTouchCount = touchState.count;
            }
        }

        SDL_SetRenderDrawColor(ren, 28, 32, 38, 255);
        SDL_RenderClear(ren);

        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                SDL_Rect tile = {BOARD_OFFSET_X + c * TILE_SIZE, BOARD_OFFSET_Y + r * TILE_SIZE, TILE_SIZE, TILE_SIZE};
                bool light = (r + c) % 2 == 0;
                if (light) SDL_SetRenderDrawColor(ren, 218, 200, 170, 255);
                else       SDL_SetRenderDrawColor(ren, 135, 98, 68, 255);
                SDL_RenderFillRect(ren, &tile);

                if (selR != -1) {
                    for (const auto& m : legalMoves) {
                        if (m.fromR == selR && m.fromC == selC && m.toR == r && m.toC == c) {
                            SDL_SetRenderDrawColor(ren, 80, 200, 120, 160);
                            SDL_Rect dot = {tile.x + 28, tile.y + 28, 24, 24};
                            SDL_RenderFillRect(ren, &dot);
                        }
                    }
                }

                if (r == selR && c == selC) {
                    SDL_SetRenderDrawColor(ren, 240, 200, 40, 255);
                    SDL_RenderDrawRect(ren, &tile);
                }

                if (r == curR && c == curC) {
                    SDL_SetRenderDrawColor(ren, 50, 160, 255, 255);
                    SDL_Rect cur = {tile.x + 2, tile.y + 2, TILE_SIZE - 4, TILE_SIZE - 4};
                    SDL_RenderDrawRect(ren, &cur);
                }

                drawPiece(ren, board[r][c], tile.x, tile.y);
            }
        }

        SDL_RenderPresent(ren);

        if (!whiteTurn) {
            Move aiMove = ChessBot::getBestMove(board, 3, false, getAllLegalMoves);
            if (aiMove.fromR != -1) {
                board[aiMove.toR][aiMove.toC] = board[aiMove.fromR][aiMove.fromC];
                board[aiMove.fromR][aiMove.fromC] = 0;
                if (board[aiMove.toR][aiMove.toC] == -1 && aiMove.toR == 7)
                    board[aiMove.toR][aiMove.toC] = -5;
            }
            whiteTurn = true;
            legalMoves = getAllLegalMoves(board, true);
        }
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
