#ifndef CREATURE_H
#define CREATURE_H

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <random>


class Map;
class Hero;

struct MoveStep {
    int dx = 0;
    int dy = 0;
};

struct GameView {
    const Map& map; // const запрещает правилу хода изменять карту (защита от нечаянных мутаций, Лекция 4)
    int heroX = 0;
    int heroY = 0;
    const std::vector<std::unique_ptr<class Creature>>& creatures;
    std::mt19937& rng;
};

using MoveRule = std::function<MoveStep(const class Creature&, const GameView&)>;

class Creature {
protected:
    int x;
    int y;
    int hp;
    int maxHp;
    int attackDamage;
    char symbol;

    MoveRule moveRule;

    inline static int monsterCount = 0;

public:

    Creature(int startX, int startY, int startHp, int dmg, char sym, MoveRule rule)
        : x(startX), y(startY), hp(startHp), maxHp(startHp), attackDamage(dmg), symbol(sym), moveRule(std::move(rule)) {}

    // virtual ~Creature() = default: виртуальный деструктор обязателен для базового класса с наследованием.
    // При удалении наследника через указатель на базовый класс (Creature*) виртуальность гарантирует,
    // что сначала вызовется деструктор наследника (~AggressiveMonster), а затем деструктор базы (~Creature).
    // = default просит компилятор сгенерировать стандартную реализацию.
    virtual ~Creature() = default;

    // virtual: включает позднее (динамическое) связывание через таблицу виртуальных методов (vtable).
    // Это позволяет вызывать make_move у любого наследника через общий интерфейс Creature (полиморфизм).
    virtual void make_move(const Map& map, int heroX, int heroY, std::vector<std::unique_ptr<Creature>>& allMonsters, Hero& hero, std::mt19937& rng);

    // Сеттер правила поведения: позволяет динамически переключить стратегию монстра во время игры.
    void setMoveRule(MoveRule rule) {
        if (rule) { // Проверка, что std::function не пуст
            moveRule = std::move(rule);
        }
    }

    int getX() const { return x; }
    int getY() const { return y; }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    int getAttackDamage() const { return attackDamage; }
    char getSymbol() const { return symbol; }
    bool isAlive() const { return hp > 0; }

    void takeDamage(int amount) {
        if (amount <= 0) return;
        hp -= amount;
        if (hp < 0) hp = 0;
    }

    // static-метод: не привязан к конкретному объекту, не имеет указателя this и вызывается через имя класса Creature::getMonsterCount().
    static int getMonsterCount() { return monsterCount; }
};

MoveRule makeChaseHeroRule();
MoveRule makeFleeFromHeroRule();
MoveRule makeStandStillRule();
MoveRule makeRandomWanderRule();

MoveRule makeDrunkRule(const MoveRule& baseRule);


std::vector<const Creature*> filterCreatures(
    const std::vector<std::unique_ptr<Creature>>& creatures,
    const std::function<bool(const Creature&)>& predicate
);
std::vector<const Creature*> filterAliveCreatures(const std::vector<std::unique_ptr<Creature>>& creatures);
std::vector<const Creature*> filterCreaturesWithinDistance(
    const std::vector<std::unique_ptr<Creature>>& creatures,
    int targetX,
    int targetY,
    int maxDistance
);


std::vector<char> mapCreaturesToSymbols(const std::vector<const Creature*>& creatures);

int reduceTotalHp(const std::vector<const Creature*>& creatures);
int reduceTotalDamage(const std::vector<const Creature*>& creatures);

class AggressiveMonster : public Creature {
public:
    AggressiveMonster(int startX, int startY);
    ~AggressiveMonster() override { monsterCount--; }
};

class StaticMonster : public Creature {
public:
    StaticMonster(int startX, int startY);
    ~StaticMonster() override { monsterCount--; }
};

class RoamingMonster : public Creature {
public:
    RoamingMonster(int startX, int startY);
    ~RoamingMonster() override { monsterCount--; }
};

#endif // CREATURE_H