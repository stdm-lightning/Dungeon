#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <memory>
#include <random>
#include "map.h"
#include "hero.h"
#include "creature.h"

namespace {

void printSummary(const Hero& hero, const std::vector<std::unique_ptr<Creature>>& monsters) {
    const int nearRadius = 3;
    std::vector<const Creature*> alive = filterAliveCreatures(monsters);
    std::vector<const Creature*> nearby = filterCreaturesWithinDistance(monsters, hero.getX(), hero.getY(), nearRadius);

    int totalAliveHp = reduceTotalHp(alive);
    int totalAliveDamage = reduceTotalDamage(alive);
    int totalNearbyDamage = reduceTotalDamage(nearby);

    std::cout << "[Сводка] Живых монстров: " << alive.size()
              << " | Рядом (радиус " << nearRadius << "): " << nearby.size()
              << " | Суммарное HP живых: " << totalAliveHp
              << " | Суммарный урон живых за ход: " << totalAliveDamage
              << " | Урон ближайших за ход: " << totalNearbyDamage << "\n";
}

void applyAiRuleToAllMonsters(std::vector<std::unique_ptr<Creature>>& monsters, const std::string& mode) {
    MoveRule selectedRule;
    std::string label;

    if (mode == "chase") {
        selectedRule = makeChaseHeroRule();
        label = "преследование героя";
    } else if (mode == "flee") {
        selectedRule = makeFleeFromHeroRule();
        label = "бегство от героя";
    } else if (mode == "stay") {
        selectedRule = makeStandStillRule();
        label = "стояние на месте";
    } else if (mode == "wander") {
        selectedRule = makeRandomWanderRule();
        label = "случайное блуждание";
    } else if (mode == "drunk") {
        selectedRule = makeDrunkRule(makeRandomWanderRule());
        label = "пьяный режим (1/6 случайный шаг)";
    } else {
        std::cout << "Неизвестный режим AI. Доступно: chase, flee, stay, wander, drunk\n";
        return;
    }

    for (auto& m : monsters) {
        if (m && m->isAlive()) {
            m->setMoveRule(selectedRule);
        }
    }
    std::cout << "[AI] Всем живым монстрам установлено правило: " << label << ".\n";
}

} // namespace

void demonstrateObjectLifetime() {
    std::cout << "=== ДЕМОНСТРАЦИЯ ВРЕМЕНИ ЖИЗНИ ОБЪЕКТОВ (Практика 10) ===\n";

    std::cout << "1. Создаём объект карты на стеке (stackMap):\n";
    Map stackMap(5, 5); // Уничтожится автоматически при выходе из функции demonstrateObjectLifetime()

    std::cout << "\n2. Создаём объект карты в куче (heapMap):\n";
    Map* heapMap = new Map(6, 6); // Выделяется в куче; требует явного delete, иначе будет утечка памяти

    std::cout << "\n3. Входим во вложенный блок { ... }:\n";
    {
        Map blockMap(4, 4);
        Hero defaultHero;
        std::cout << "   Завершаем работу внутри вложенного блока...\n";
    }
    std::cout << "4. Вышли из вложенного блока.\n";

    std::cout << "\n5. Явно удаляем объект в куче (delete heapMap):\n";
    delete heapMap;
    heapMap = nullptr;

    std::cout << "\n6. Завершаем функцию demonstrateObjectLifetime().\n";
}

void runGame() {
    demonstrateObjectLifetime();

    std::cout << "\n=== ПРОВЕРКА БЕЗОПАСНОЙ ЗАГРУЗКИ ПРИ ОШИБКЕ В ФАЙЛЕ ===\n";
    try {
        Map brokenMap = Map::loadFromFile("non_existent_level.txt");
    } catch (const std::exception& e) {
        std::cout << "Перехвачена ошибка загрузки: " << e.what()
                  << " (утечек памяти нет)\n";
    }

    std::cout << "\n=== ЗАПУСК ИГРЫ «ПОДЗЕМЕЛЬЕ» (C++17, Практики 13-14) ===\n";

    std::random_device rd;
    std::mt19937 rng(rd());


    Map gameMap = [&]() {
        try {
            return Map::loadFromFile("level.txt");
        } catch (...) { // catch (...) перехватывает любое исключение
            Map fallback(10, 6);
            fallback.initDefaultRoom();
            fallback.startHeroX = 1;
            fallback.startHeroY = 1;
            return fallback;
        }
    }();

    Hero hero(gameMap.startHeroX, gameMap.startHeroY, 100);

    std::vector<std::unique_ptr<Creature>> monsters;
    monsters.push_back(std::make_unique<AggressiveMonster>(2, 1));
    monsters.push_back(std::make_unique<StaticMonster>(4, 4));
    monsters.push_back(std::make_unique<RoamingMonster>(7, 2));

    std::cout << "Всего создано монстров на уровне: " << Creature::getMonsterCount() << "\n\n";

    int turnCount = 1;
    bool isRunning = true;

    std::cout << "Доступные команды: north (n), south (s), east (e), west (w), "
              << "look, status, hit N, summary, ai <chase|flee|stay|wander|drunk>, quit (q)\n\n";

    while (isRunning) {
        MapRenderer::render(gameMap, hero.getX(), hero.getY(), monsters);

        std::cout << "\n[Ход " << turnCount << "] Введите команду > ";

        std::string line;
        if (!std::getline(std::cin, line)) { // Безопасное чтение всей строки без риска переполнения буфера
            break;
        }

        std::istringstream iss(line);
        std::string cmd;
        if (!(iss >> cmd)) {
            continue; // Пустая строка — пропускаем итерацию
        }

        // Приводим команду к нижнему регистру для поддержки ввода в любом регистре (NORTH и north)
        for (char& c : cmd) {
            if (c >= 'A' && c <= 'Z') {
                c = static_cast<char>(c - 'A' + 'a');
            }
        }

        if (cmd == "go") {
            if (!(iss >> cmd)) {
                std::cout << "Укажите направление после 'go'.\n";
                continue;
            }
            for (char& c : cmd) {
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            }
        }

        bool heroMoved = false;

        if (cmd == "quit" || cmd == "q") {
            std::cout << "Выход из игры...\n";
            isRunning = false;
        } else if (cmd == "north" || cmd == "n") {
            if (hero.move(0, -1, gameMap, monsters, rng)) { heroMoved = true; turnCount++; }
        } else if (cmd == "south" || cmd == "s") {
            if (hero.move(0, 1, gameMap, monsters, rng)) { heroMoved = true; turnCount++; }
        } else if (cmd == "east" || cmd == "e") {
            if (hero.move(1, 0, gameMap, monsters, rng)) { heroMoved = true; turnCount++; }
        } else if (cmd == "west" || cmd == "w") {
            if (hero.move(-1, 0, gameMap, monsters, rng)) { heroMoved = true; turnCount++; }
        } else if (cmd == "look" || cmd == "l") {
            std::cout << "Герой осматривается вокруг.\n";
            inspectCurrentTile(hero, gameMap);
        } else if (cmd == "status") {
            hero.printStatus();
        } else if (cmd == "summary") {
            printSummary(hero, monsters);
        } else if (cmd == "ai") {
            std::string mode;
            if (iss >> mode) {
                for (char& c : mode) {
                    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
                }
                applyAiRuleToAllMonsters(monsters, mode);
            } else {
                std::cout << "Укажите режим: ai <chase|flee|stay|wander|drunk>\n";
            }
        } else if (cmd == "hit") {
            int dmg = 0;
            if (iss >> dmg && dmg >= 0) {
                hero.takeDamage(dmg);
                turnCount++;
            } else {
                std::cout << "Ошибка: укажите неотрицательное число урона.\n";
            }
        } else {
            std::cout << "Неизвестная команда.\n";
        }

        // Полиморфный ход всех живых монстров (в цикле нет ни одной проверки конкретного типа монстра)
        if (heroMoved) {
            for (const auto& monster : monsters) {
                if (monster && monster->isAlive()) {
                    monster->make_move(gameMap, hero.getX(), hero.getY(), monsters, hero, rng);
                }
            }
        }

        if (hero.getHp() <= 0) {
            std::cout << "\n========================================\n";
            std::cout << "        ВЫ МЕРТВЫ! ИГРА ОКОНЧЕНА.       \n";
            std::cout << "========================================\n";
            isRunning = false;
        }

        std::cout << "----------------------------------------\n";
    }

    std::cout << "Завершение main(). Память монстров и карты очистится автоматически через RAII.\n";
}