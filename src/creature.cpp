#include "creature.h"
#include "map.h"
#include "hero.h"
#include <iostream>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <array>


namespace {


bool isCellFreeForMove(int targetX, int targetY, int heroX, int heroY, const std::vector<std::unique_ptr<Creature>>& allMonsters) {
    if (targetX == heroX && targetY == heroY) return false;
    for (const auto& m : allMonsters) {
        if (m && m->isAlive() && m->getX() == targetX && m->getY() == targetY) {
            return false;
        }
    }
    return true;
}

int manhattanDistance(int x1, int y1, int x2, int y2) {
    return std::abs(x1 - x2) + std::abs(y1 - y2);
}


MoveStep stepAlongPreferredAxis(int cx, int cy, int tx, int ty, int signDir) {
    const std::array<MoveStep, 2> candidates = {{
        MoveStep{ (tx > cx ? 1 : (tx < cx ? -1 : 0)) * signDir, 0 },
        MoveStep{ 0, (ty > cy ? 1 : (ty < cy ? -1 : 0)) * signDir }
    }};

    for (const auto& step : candidates) {
        if (step.dx != 0 || step.dy != 0) {
            return step;
        }
    }
    return MoveStep{0, 0};
}

}


MoveRule makeChaseHeroRule() {
    return [](const Creature& self, const GameView& view) -> MoveStep {
        return stepAlongPreferredAxis(self.getX(), self.getY(), view.heroX, view.heroY, 1);
    };
}

MoveRule makeFleeFromHeroRule() {
    return [](const Creature& self, const GameView& view) -> MoveStep {
        return stepAlongPreferredAxis(self.getX(), self.getY(), view.heroX, view.heroY, -1);
    };
}

MoveRule makeStandStillRule() {
    return [](const Creature& /*self*/, const GameView& /*view*/) -> MoveStep {
        return MoveStep{0, 0};
    };
}

MoveRule makeRandomWanderRule() {
    return [](const Creature& /*self*/, const GameView& view) -> MoveStep {
        static const std::array<MoveStep, 5> dirs = {{
            MoveStep{0, -1},
            MoveStep{0, 1},
            MoveStep{1, 0},
            MoveStep{-1, 0},
            MoveStep{0, 0}
        }};
        std::uniform_int_distribution<std::size_t> dist(0, dirs.size() - 1);
        return dirs[dist(view.rng)];
    };
}

MoveRule makeDrunkRule(const MoveRule& baseRule) {
    return [baseRule](const Creature& self, const GameView& view) -> MoveStep {
        std::uniform_int_distribution<int> chanceDist(1, 6);
        if (chanceDist(view.rng) == 1) { // Вероятность 1 к 6: монстр оступается и идёт в случайную сторону
            static const std::array<MoveStep, 4> randomSteps = {{
                MoveStep{0, -1},
                MoveStep{0, 1},
                MoveStep{1, 0},
                MoveStep{-1, 0}
            }};
            std::uniform_int_distribution<std::size_t> dirDist(0, randomSteps.size() - 1);
            return randomSteps[dirDist(view.rng)];
        }
        return baseRule ? baseRule(self, view) : MoveStep{0, 0};
    };
}


void Creature::make_move(const Map& map, int heroX, int heroY, std::vector<std::unique_ptr<Creature>>& allMonsters, Hero& hero, std::mt19937& rng) {
    if (!isAlive() || !moveRule) {
        return;
    }

    GameView view{map, heroX, heroY, allMonsters, rng};
    MoveStep step = moveRule(*this, view);

    if (step.dx == 0 && step.dy == 0) {
        return;
    }

    int targetX = x + step.dx;
    int targetY = y + step.dy;

    if (targetX == heroX && targetY == heroY) {
        std::cout << "[БОЙ] Существо (" << symbol << ") атакует героя и наносит "
                  << attackDamage << " ед. урона!\n";
        hero.takeDamage(attackDamage);
        return;
    }

    if (map.isWalkable(targetX, targetY) && isCellFreeForMove(targetX, targetY, heroX, heroY, allMonsters)) {
        x = targetX;
        y = targetY;
    }
}


std::vector<const Creature*> filterCreatures(
    const std::vector<std::unique_ptr<Creature>>& creatures,
    const std::function<bool(const Creature&)>& predicate
) {
    std::vector<const Creature*> rawPtrs;
    rawPtrs.reserve(creatures.size());
    std::transform(
        creatures.begin(),
        creatures.end(),
        std::back_inserter(rawPtrs),
        [](const std::unique_ptr<Creature>& ptr) -> const Creature* {
            return ptr ? ptr.get() : nullptr;
        }
    );

    std::vector<const Creature*> result;
    result.reserve(rawPtrs.size());

    std::copy_if(
        rawPtrs.begin(),
        rawPtrs.end(),
        std::back_inserter(result),
        [&predicate](const Creature* c) -> bool {
            return c != nullptr && predicate(*c);
        }
    );

    return result;
}

std::vector<const Creature*> filterAliveCreatures(const std::vector<std::unique_ptr<Creature>>& creatures) {
    auto isAlivePred = [](const Creature& c) -> bool { return c.isAlive(); };
    return filterCreatures(creatures, isAlivePred);
}

// Комбинирует два независимых предиката (isAlivePred и isNearPred) в составной предикат (конъюнкцию).
std::vector<const Creature*> filterCreaturesWithinDistance(
    const std::vector<std::unique_ptr<Creature>>& creatures,
    int targetX,
    int targetY,
    int maxDistance
) {
    auto isAlivePred = [](const Creature& c) -> bool { return c.isAlive(); };
    auto isNearPred = [targetX, targetY, maxDistance](const Creature& c) -> bool {
        return manhattanDistance(c.getX(), c.getY(), targetX, targetY) <= maxDistance;
    };

    auto combinedPred = [isAlivePred, isNearPred](const Creature& c) -> bool {
        return isAlivePred(c) && isNearPred(c);
    };

    return filterCreatures(creatures, combinedPred);
}

std::vector<char> mapCreaturesToSymbols(const std::vector<const Creature*>& creatures) {
    std::vector<char> symbols;
    symbols.reserve(creatures.size());

    std::transform(
        creatures.begin(),
        creatures.end(),
        std::back_inserter(symbols),
        [](const Creature* c) -> char {
            return c ? c->getSymbol() : '?';
        }
    );

    return symbols;
}


int reduceTotalHp(const std::vector<const Creature*>& creatures) {
    return std::accumulate(
        creatures.begin(),
        creatures.end(),
        0,
        [](int acc, const Creature* c) -> int {
            return acc + (c ? c->getHp() : 0);
        }
    );
}

int reduceTotalDamage(const std::vector<const Creature*>& creatures) {
    return std::accumulate(
        creatures.begin(),
        creatures.end(),
        0,
        [](int acc, const Creature* c) -> int {
            return acc + (c ? c->getAttackDamage() : 0);
        }
    );
}


AggressiveMonster::AggressiveMonster(int startX, int startY)
    : Creature(startX, startY, 100, 8, 'A', makeChaseHeroRule()) {
    monsterCount++;
}

StaticMonster::StaticMonster(int startX, int startY)
    : Creature(startX, startY, 100, 5, 'S', makeStandStillRule()) {
    monsterCount++;
}

RoamingMonster::RoamingMonster(int startX, int startY)
    : Creature(startX, startY, 100, 8, 'R', makeDrunkRule(makeRandomWanderRule())) {
    monsterCount++;
}