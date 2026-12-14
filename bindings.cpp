#include <emscripten/bind.h>
#include <algorithm>
#include <functional>
#include <utility>
#include <vector>
#include "TowerGame.h"

using Move = std::pair<int, int>;

// ---------- Solver ----------
static void hanoi(int k, int a, int b, int c, std::vector<Move>& moves) {
    if (k == 0) return;
    hanoi(k - 1, a, c, b, moves);
    moves.emplace_back(a, c);
    hanoi(k - 1, b, a, c, moves);
}

std::vector<Move> solve(int n, int src = 0, int aux = 1, int dst = 2) {
    std::vector<Move> moves;
    moves.reserve((1u << n) - 1);
    hanoi(n, src, aux, dst, moves);
    return moves;
}

static void moveDisk(int d, int target, std::vector<int>& where,
                     std::vector<Move>& moves) {
    if (d == 0) return;
    if (where[d] == target) {
        moveDisk(d - 1, target, where, moves);
        return;
    }
    int src = where[d];
    int other = 3 - src - target;
    moveDisk(d - 1, other, where, moves);
    moves.emplace_back(src, target);
    where[d] = target;
    moveDisk(d - 1, target, where, moves);
}

std::vector<Move> solveFromState(const std::vector<std::vector<int>>& pegs, int dst = 2) {
    int maxDisk = 0;
    for (const auto& s : pegs)
        for (int d : s) maxDisk = std::max(maxDisk, d);

    std::vector<int> where(maxDisk + 1, 0);
    for (int p = 0; p < 3; ++p)
        for (int d : pegs[p]) where[d] = p;

    std::vector<Move> moves;
    moveDisk(maxDisk, dst, where, moves);
    return moves;
}

// ---------- Auto-Play ----------
class AutoPlayer {
public:
    AutoPlayer(std::vector<Move> moves = {},
               std::function<void(int, int)> applyMove = nullptr,
               double delay = 0.4)
        : moves_(std::move(moves)), applyMove_(std::move(applyMove)),
          delay_(delay) {}

    void start() { running_ = true; }
    void pause() { running_ = false; }
    void stop() { running_ = false; index_ = 0; timer_ = 0.0; }

    bool finished() const { return index_ >= moves_.size(); }
    bool running() const { return running_; }

    void update(double dt) {
        if (!running_ || finished()) return;
        timer_ += dt;
        if (timer_ >= delay_) {
            timer_ = 0.0;
            if (applyMove_) {
                applyMove_(moves_[index_].first, moves_[index_].second);
            }
            ++index_;
            if (finished()) running_ = false;
        }
    }

private:
    std::vector<Move> moves_;
    std::function<void(int, int)> applyMove_;
    double delay_;
    size_t index_ = 0;
    bool running_ = false;
    double timer_ = 0.0;
};

// ---------- Web Bridge ----------
class WebTowerController {
private:
    TowerGame game;
    AutoPlayer player;

public:
    explicit WebTowerController(int disks = 3) : game(disks) {}

    void reset(int disks) {
        player.stop();
        game.reset(disks);
    }

    bool canMove(int fromRod, int toRod) const {
        return game.canMove(fromRod, toRod);
    }

    bool makeMove(int fromRod, int toRod) {
        if (player.running()) return false;
        return game.makeMove(fromRod, toRod);
    }

    bool isWon() const { return game.isWon(); }
    int getMoveCount() const { return game.getMoveCount(); }
    int getNumDisks() const { return game.getNumDisks(); }
    int getMinMoves() const { return game.getMinMoves(); }

    std::vector<int> getRodState(int rod) const {
        return game.getRodState(rod);
    }

    void startAutoSolve(double delaySeconds) {
        if (game.isWon()) return;
        std::vector<std::vector<int>> pegs = {
            game.getRodState(0),
            game.getRodState(1),
            game.getRodState(2)
        };
        std::vector<Move> moves = solveFromState(pegs, 2);
        player = AutoPlayer(
            std::move(moves),
            [this](int from, int to) { game.makeMove(from, to); },
            delaySeconds
        );
        player.start();
    }

    void stopAutoSolve() {
        player.stop();
    }

    bool isAutoSolving() const {
        return player.running();
    }

    void updateAutoSolve(double dt) {
        player.update(dt);
    }
};

EMSCRIPTEN_BINDINGS(tower_game_module) {
    emscripten::register_vector<int>("VectorInt");

    emscripten::class_<WebTowerController>("TowerGame")
        .constructor<int>()
        .function("reset", &WebTowerController::reset)
        .function("canMove", &WebTowerController::canMove)
        .function("makeMove", &WebTowerController::makeMove)
        .function("isWon", &WebTowerController::isWon)
        .function("getMoveCount", &WebTowerController::getMoveCount)
        .function("getNumDisks", &WebTowerController::getNumDisks)
        .function("getMinMoves", &WebTowerController::getMinMoves)
        .function("getRodState", &WebTowerController::getRodState)
        .function("startAutoSolve", &WebTowerController::startAutoSolve)
        .function("stopAutoSolve", &WebTowerController::stopAutoSolve)
        .function("isAutoSolving", &WebTowerController::isAutoSolving)
        .function("updateAutoSolve", &WebTowerController::updateAutoSolve);
}