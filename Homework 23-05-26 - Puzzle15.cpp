/**
 * @file 15_puzzle.cpp
 * @brief OOP 15-Puzzle Game with Human/Computer modes, Manual/Auto shuffle, and A* AI Solver.
 */

#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <vector>
#include <iomanip>
#include <chrono>
#include <random>
#include <queue>
#include <unordered_set>
#include <string>
#include <algorithm>
#include <thread>

 // ============================================================================
 // GAME LOGIC AND AI SOLVER
 // ============================================================================

class PuzzleGame {
private:
    int N; // Board size (3 for 8-puzzle, 4 for 15-puzzle)
    std::vector<int> board;
    int emptyPos;
    int moveCount;
    std::chrono::time_point<std::chrono::high_resolution_clock> startTime;

    // Checks if the current board is in the winning state
    bool isSolved(const std::vector<int>& b) const {
        for (int i = 0; i < N * N - 1; ++i) {
            if (b[i] != i + 1) return false;
        }
        return b.back() == 0;
    }

    // Displays the board
    void printBoard(const std::vector<int>& b) const {
        std::cout << "\n+";
        for (int i = 0; i < N; ++i) std::cout << "----+";
        std::cout << "\n";

        for (int i = 0; i < N * N; ++i) {
            if (i % N == 0) std::cout << "|";
            if (b[i] == 0) {
                std::cout << "    |"; // Empty tile
            }
            else {
                std::cout << std::setw(3) << b[i] << " |";
            }

            if ((i + 1) % N == 0) {
                std::cout << "\n+";
                for (int j = 0; j < N; ++j) std::cout << "----+";
                std::cout << "\n";
            }
        }
    }

    // Moves the empty tile. Direction: 'W' (Up), 'S' (Down), 'A' (Left), 'D' (Right)
    bool moveTile(std::vector<int>& b, int& emptyIdx, char dir) {
        int targetIdx = -1;
        if (dir == 'W' && emptyIdx >= N) targetIdx = emptyIdx - N;             // Slide empty UP
        else if (dir == 'S' && emptyIdx < N * (N - 1)) targetIdx = emptyIdx + N; // Slide empty DOWN
        else if (dir == 'A' && emptyIdx % N != 0) targetIdx = emptyIdx - 1;      // Slide empty LEFT
        else if (dir == 'D' && emptyIdx % N != N - 1) targetIdx = emptyIdx + 1;  // Slide empty RIGHT

        if (targetIdx != -1) {
            std::swap(b[emptyIdx], b[targetIdx]);
            emptyIdx = targetIdx;
            return true;
        }
        return false;
    }

    // --- AI SOLVER COMPONENTS (A* Search) ---

    // Generates a unique 64-bit hash for a board state to prevent visiting the same state twice
    uint64_t hashBoard(const std::vector<int>& b) const {
        uint64_t hash = 0;
        for (int x : b) {
            hash = (hash << 4) | x; // 4 bits is enough for numbers 0-15
        }
        return hash;
    }

    // Manhattan Distance Heuristic: Calculates how far each tile is from its target position
    int getManhattanDistance(const std::vector<int>& b) const {
        int dist = 0;
        for (int i = 0; i < N * N; ++i) {
            if (b[i] == 0) continue;
            int targetX = (b[i] - 1) % N;
            int targetY = (b[i] - 1) / N;
            int currX = i % N;
            int currY = i / N;
            dist += std::abs(targetX - currX) + std::abs(targetY - currY);
        }
        return dist;
    }

    // State structure for A* Priority Queue
    struct State {
        std::vector<int> b;
        int emptyIdx;
        int g; // Cost from start
        int h; // Heuristic cost to goal
        std::string path; // Moves taken to reach this state

        bool operator>(const State& other) const {
            return (g + h) > (other.g + other.h);
        }
    };

    // A* Pathfinding algorithm
    std::string solveAI() {
        std::priority_queue<State, std::vector<State>, std::greater<State>> pq;
        std::unordered_set<uint64_t> visited;

        pq.push({ board, emptyPos, 0, getManhattanDistance(board), "" });
        visited.insert(hashBoard(board));

        int maxIterations = 200000; // Limit to prevent infinite hangs on 4x4
        int iterations = 0;

        const char dirs[] = { 'W', 'S', 'A', 'D' };

        std::cout << "AI is calculating the best route... Please wait.\n";

        while (!pq.empty() && iterations < maxIterations) {
            State current = pq.top();
            pq.pop();
            iterations++;

            if (isSolved(current.b)) {
                return current.path;
            }

            for (char dir : dirs) {
                std::vector<int> nextBoard = current.b;
                int nextEmptyPos = current.emptyIdx;

                if (moveTile(nextBoard, nextEmptyPos, dir)) {
                    uint64_t hash = hashBoard(nextBoard);
                    if (visited.find(hash) == visited.end()) {
                        visited.insert(hash);
                        int h = getManhattanDistance(nextBoard);
                        pq.push({ nextBoard, nextEmptyPos, current.g + 1, h, current.path + dir });
                    }
                }
            }
        }
        return "TIMEOUT";
    }

public:
    PuzzleGame(int size) : N(size), moveCount(0) {
        board.resize(N * N);
        for (int i = 0; i < N * N - 1; ++i) board[i] = i + 1;
        board.back() = 0;
        emptyPos = N * N - 1;
    }

    void autoShuffle(int difficultyMoves = 50) {
        std::cout << "Auto-shuffling board...\n";
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        const char dirs[] = { 'W', 'S', 'A', 'D' };

        for (int i = 0; i < difficultyMoves; ++i) {
            char randDir = dirs[std::rand() % 4];
            moveTile(board, emptyPos, randDir);
        }
        moveCount = 0;
    }

    void manualShuffle() {
        std::cout << "\n--- Manual Shuffle Mode ---\n";
        std::cout << "Use W, A, S, D to scramble the board. Enter 'Q' when finished.\n";

        char move;
        while (true) {
            printBoard(board);
            std::cout << "Shuffle Move (W/A/S/D or Q to start game): ";
            std::cin >> move;
            move = std::toupper(move);
            if (move == 'Q') break;

            if (!moveTile(board, emptyPos, move)) {
                std::cout << "[Invalid move]\n";
            }
        }
        moveCount = 0;
    }

    void playHuman() {
        startTime = std::chrono::high_resolution_clock::now();
        char move;

        while (!isSolved(board)) {
            printBoard(board);
            std::cout << "Moves: " << moveCount << " | Enter move (W=Up, S=Down, A=Left, D=Right): ";
            std::cin >> move;
            move = std::toupper(move);

            if (moveTile(board, emptyPos, move)) {
                moveCount++;
            }
            else {
                std::cout << "[Invalid move! Hit a wall.]\n";
            }
        }
        showStats();
    }

    void playComputer() {
        startTime = std::chrono::high_resolution_clock::now();
        std::string path = solveAI();

        if (path == "TIMEOUT") {
            std::cout << "\n[Error] The puzzle is too scrambled for the AI to solve within the time limit.\n";
            std::cout << "A* is highly memory intensive for 15-puzzle. Try a simpler shuffle or the 8-puzzle.\n";
            return;
        }

        std::cout << "\nAI found a solution in " << path.length() << " moves!\n";
        std::cout << "Playing sequence automatically...\n";

        for (char move : path) {
            printBoard(board);
            std::cout << "AI moves empty space: " << move << "\n";
            std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Delay to watch AI play

            moveTile(board, emptyPos, move);
            moveCount++;
        }
        showStats();
    }

    void showStats() const {
        auto endTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = endTime - startTime;

        printBoard(board);
        std::cout << "\n====================================\n";
        std::cout << "      PUZZLE SOLVED! YOU WIN!       \n";
        std::cout << "====================================\n";
        std::cout << "STATISTICS:\n";
        std::cout << "- Total Moves: " << moveCount << "\n";
        std::cout << "- Time Elapsed: " << std::fixed << std::setprecision(2) << elapsed.count() << " seconds\n";
        std::cout << "====================================\n";
    }
};

// ============================================================================
// MAIN MENU & ENTRY POINT
// ============================================================================

int main() {
    while (true) {
        std::cout << "\n====================================\n";
        std::cout << "           THE PUZZLE GAME          \n";
        std::cout << "====================================\n";

        int sizeChoice, shuffleChoice, playerChoice;

        std::cout << "Select Game Mode:\n";
        std::cout << "1. 8-Puzzle (3x3 Grid)\n";
        std::cout << "2. 15-Puzzle (4x4 Grid)\n";
        std::cout << "3. Exit Game\n";
        std::cout << "Choice: ";
        std::cin >> sizeChoice;

        if (sizeChoice == 3) break;
        int gridSize = (sizeChoice == 1) ? 3 : 4;

        PuzzleGame game(gridSize);

        std::cout << "\nSelect Shuffle Mode:\n";
        std::cout << "1. Computer Auto-Shuffle\n";
        std::cout << "2. Manual Shuffle\n";
        std::cout << "Choice: ";
        std::cin >> shuffleChoice;

        if (shuffleChoice == 2) {
            game.manualShuffle();
        }
        else {
            // Give 4x4 fewer shuffles by default to ensure AI can solve it quickly if needed
            game.autoShuffle(gridSize == 3 ? 50 : 35);
        }

        std::cout << "\nSelect Player Mode:\n";
        std::cout << "1. Human Plays\n";
        std::cout << "2. Computer Plays (AI Auto-Solve)\n";
        std::cout << "Choice: ";
        std::cin >> playerChoice;

        if (playerChoice == 2) {
            game.playComputer();
        }
        else {
            game.playHuman();
        }
    }

    std::cout << "Thank you for playing!\n";
    return 0;
}