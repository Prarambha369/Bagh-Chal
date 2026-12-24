#include <iostream>
#include <vector>
#include <limits>
#include <cstdlib>
using namespace std;

const int BOARD_SIZE = 5;
const int EMPTY = 0;
const int TIGER = 1;
const int GOAT = 2;
const int TIGER_PLAYER = 0;
const int GOAT_PLAYER = 1;
const int PLACEMENT_PHASE = 0;
const int MOVEMENT_PHASE = 1;

class BaghChal {
    vector<vector<int>> board;
    int goatsPlaced, goatsCaptured, currentPlayer, phase;
public:
    BaghChal() {
        board = vector<vector<int>>(BOARD_SIZE, vector<int>(BOARD_SIZE, EMPTY));
        goatsPlaced = goatsCaptured = 0;
        currentPlayer = GOAT_PLAYER;
        phase = PLACEMENT_PHASE;
        // Place tigers at corners
        board[0][0] = board[0][4] = board[4][0] = board[4][4] = TIGER;
    }

    void printBoard() {
        cout << "\n    0   1   2   3   4" << endl;
        for (int i = 0; i < BOARD_SIZE; ++i) {
            cout << "  +---+---+---+---+---+" << endl;
            cout << i << " |";
            for (int j = 0; j < BOARD_SIZE; ++j) {
                if (board[i][j] == TIGER) cout << " T |";
                else if (board[i][j] == GOAT) cout << " G |";
                else cout << "   |";
            }
            cout << endl;
        }
        cout << "  +---+---+---+---+---+" << endl;
        cout << "Goats placed: " << goatsPlaced << "/20, Goats captured: " << goatsCaptured << "/5\n";
    }

    static bool onBoard(int r, int c) {
        return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE;
    }

    // Lines go up, down, left and right from every point; diagonal lines only
    // from points where row + col is even.
    static bool linked(int r, int c, int tr, int tc) {
        if (!onBoard(r, c) || !onBoard(tr, tc)) return false;
        int dr = abs(tr - r), dc = abs(tc - c);
        if (dr + dc == 1) return true;
        return dr == 1 && dc == 1 && (r + c) % 2 == 0;
    }

    bool isValidMove(int fromRow, int fromCol, int toRow, int toCol) {
        if (!onBoard(toRow, toCol) || board[toRow][toCol] != EMPTY) return false;
        if (linked(fromRow, fromCol, toRow, toCol)) return true;
        // A capture is a straight jump along a line over an adjacent goat.
        int dr = toRow - fromRow, dc = toCol - fromCol;
        if (board[fromRow][fromCol] == TIGER && (abs(dr) == 0 || abs(dr) == 2) &&
            (abs(dc) == 0 || abs(dc) == 2) && (dr || dc)) {
            int midRow = fromRow + dr / 2, midCol = fromCol + dc / 2;
            return linked(fromRow, fromCol, midRow, midCol) &&
                   linked(midRow, midCol, toRow, toCol) && board[midRow][midCol] == GOAT;
        }
        return false;
    }

    bool canTigersMove() {
        for (int i = 0; i < BOARD_SIZE; ++i) {
            for (int j = 0; j < BOARD_SIZE; ++j) {
                if (board[i][j] == TIGER) {
                    for (int dr = -2; dr <= 2; ++dr) {
                        for (int dc = -2; dc <= 2; ++dc) {
                            if (dr == 0 && dc == 0) continue;
                            int ni = i + dr, nj = j + dc;
                            if (ni >= 0 && ni < BOARD_SIZE && nj >= 0 && nj < BOARD_SIZE) {
                                if (isValidMove(i, j, ni, nj))
                                    return true;
                            }
                        }
                    }
                }
            }
        }
        return false;
    }

    // Reads whole numbers; skips a line that is not numbers. Returns false at end of input.
    template <typename... T>
    static bool readInts(T&... out) {
        while (true) {
            if ((cin >> ... >> out)) return true;
            if (cin.eof()) return false;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter numbers only: ";
        }
    }

    void play() {
        while (true) {
            printBoard();
            if (goatsCaptured >= 5) {
                cout << "\nTigers win!\n";
                break;
            }
            if (phase == MOVEMENT_PHASE && !canTigersMove()) {
                cout << "\nGoats win!\n";
                break;
            }
            if (phase == PLACEMENT_PHASE && goatsPlaced < 20 && currentPlayer == GOAT_PLAYER) {
                cout << "Goat Placement Phase. Enter row and col to place goat: ";
                int r, c;
                if (!readInts(r, c)) return;
                if (r < 0 || r >= BOARD_SIZE || c < 0 || c >= BOARD_SIZE || board[r][c] != EMPTY) {
                    cout << "Invalid placement. Try again.\n";
                    continue;
                }
                board[r][c] = GOAT;
                goatsPlaced++;
                if (goatsPlaced == 20) phase = MOVEMENT_PHASE;
                currentPlayer = TIGER_PLAYER;
            } else {
                if (currentPlayer == TIGER_PLAYER) cout << "Tiger's turn. ";
                else cout << "Goat's turn. ";
                cout << "Enter from_row from_col to_row to_col: ";
                int fr, fc, tr, tc;
                if (!readInts(fr, fc, tr, tc)) return;
                if (fr < 0 || fr >= BOARD_SIZE || fc < 0 || fc >= BOARD_SIZE ||
                    tr < 0 || tr >= BOARD_SIZE || tc < 0 || tc >= BOARD_SIZE) {
                    cout << "Invalid coordinates. Try again.\n";
                    continue;
                }
                if (board[fr][fc] == EMPTY) {
                    cout << "No piece at source. Try again.\n";
                    continue;
                }
                if (currentPlayer == TIGER_PLAYER && board[fr][fc] != TIGER) {
                    cout << "Select a tiger. Try again.\n";
                    continue;
                }
                if (currentPlayer == GOAT_PLAYER && board[fr][fc] != GOAT) {
                    cout << "Select a goat. Try again.\n";
                    continue;
                }
                if (!isValidMove(fr, fc, tr, tc)) {
                    cout << "Invalid move. Try again.\n";
                    continue;
                }
                // Execute move
                if (board[fr][fc] == TIGER && (abs(tr - fr) == 2 || abs(tc - fc) == 2)) {
                    int mr = (fr + tr) / 2, mc = (fc + tc) / 2;
                    if (board[mr][mc] == GOAT) {
                        board[mr][mc] = EMPTY;
                        goatsCaptured++;
                    }
                }
                board[tr][tc] = board[fr][fc];
                board[fr][fc] = EMPTY;
                currentPlayer = 1 - currentPlayer;
            }
        }
    }
};

int main() {
    BaghChal game;
    game.play();
    return 0;
}
