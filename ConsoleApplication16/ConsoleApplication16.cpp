#include <iostream>
#include <string>
#include <memory>
#include <stdexcept>
#include <fstream>
#include <windows.h>
#include <Windows.h>

#pragma execution_character_set("utf-8")
using namespace std;

class Hero {
private:
    string name;
    int hp;
    int attack;
    int defense;
    bool blocking = false;

public:
    Hero(string name, int hp, int attack, int defense)
        : name(name), hp(hp), attack(attack), defense(defense) {
        if (hp <= 0 || attack < 0 || defense < 0)
            throw invalid_argument("Неверные характеристики героя");
    }

    virtual ~Hero() {}

    string getName() const { return name; }
    int getHp() const { return hp; }
    int getAttack() const { return attack; }
    int getDefense() const { return defense; }
    bool isAlive() const { return hp > 0; }

    void setName(string newName) { name = newName; }
    void setBlocking(bool value) { blocking = value; }

    // Методы для сохранения
    void setHp(int value) { hp = value; }
    bool getBlocking() const { return blocking; }

    virtual int calcDamage(const Hero& enemy) const {
        int dmg = attack - enemy.defense;
        return dmg < 1 ? 1 : dmg;
    }

    virtual string getInfo() const = 0;

    void attackEnemy(Hero& enemy) {
        int dmg = calcDamage(enemy);

        if (enemy.blocking) {
            dmg = dmg / 2;
            if (dmg < 1) dmg = 1;
            enemy.blocking = false;
            cout << enemy.name << " блокирует часть удара!" << endl;
        }

        enemy.hp -= dmg;
        if (enemy.hp < 0) enemy.hp = 0;

        cout << name << " атакует и наносит " << dmg << " урона." << endl;
    }

    void defend() {
        blocking = true;
        cout << name << " встаёт в защиту (следующий удар слабее вдвое)." << endl;
    }
};

class Warrior : public Hero {
public:
    Warrior() : Hero("Воин", 140, 15, 10) {}
    string getInfo() const override {
        return "Воин   - HP 140, атака 15, броня 10 (обычный урон)";
    }
};

class Archer : public Hero {
public:
    Archer() : Hero("Лучник", 100, 20, 5) {}

    int calcDamage(const Hero& enemy) const override {
        int dmg = getAttack() - enemy.getDefense() / 2;
        return dmg < 1 ? 1 : dmg;
    }

    string getInfo() const override {
        return "Лучник - HP 100, атака 20, броня 5 (игнорирует половину брони)";
    }
};

class Mage : public Hero {
public:
    Mage() : Hero("Маг", 80, 25, 2) {}

    int calcDamage(const Hero&) const override {
        return getAttack();
    }

    string getInfo() const override {
        return "Маг    - HP 80, атака 25, броня 2 (игнорирует всю броню)";
    }
};

unique_ptr<Hero> createHero(int id) {
    if (id == 1) return make_unique<Warrior>();
    if (id == 2) return make_unique<Archer>();
    if (id == 3) return make_unique<Mage>();
    throw invalid_argument("Такого героя нет");
}

int readInt(string text, int min, int max) {
    while (true) {
        cout << text;
        string line;

        if (!getline(cin, line))
            throw runtime_error("Ввод завершён");

        try {
            int value = stoi(line);

            if (value < min || value > max)
                throw out_of_range("вне диапазона");

            return value;
        }
        catch (const exception&) {
            cout << "Ошибка! Введите число от "
                << min << " до " << max << "." << endl;
        }
    }
}

void showHeroes() {
    for (int i = 1; i <= 3; i++)
        cout << i << " - " << createHero(i)->getInfo() << endl;
}

// Сохранение игры в файл
void saveGame(Hero& player, Hero& enemy,
    int heroId, int enemyId, bool enemyDefended) {

    ofstream file("save.txt");

    if (file.is_open()) {
        file << heroId << endl;
        file << enemyId << endl;
        file << player.getHp() << endl;
        file << enemy.getHp() << endl;
        file << player.getBlocking() << endl;
        file << enemy.getBlocking() << endl;
        file << enemyDefended << endl;

        file.close();

        cout << "Игра сохранена!" << endl;
    }
    else {
        cout << "Ошибка сохранения!" << endl;
    }
}

// Загрузка игры из файла
bool loadGame(unique_ptr<Hero>& player, unique_ptr<Hero>& enemy,
    int& heroId, int& enemyId, bool& enemyDefended) {

    ifstream file("save.txt");

    if (file.is_open()) {
        int hp1, hp2;
        bool block1, block2;

        file >> heroId >> enemyId;
        file >> hp1 >> hp2;
        file >> block1 >> block2;
        file >> enemyDefended;

        file.close();

        if (heroId < 1 || heroId > 3 ||
            enemyId < 1 || enemyId > 3) {
            cout << "Ошибка сохранения!" << endl;
            return false;
        }

        player = createHero(heroId);
        enemy = createHero(enemyId);

        if (hp1 <= 0 || hp1 > player->getHp() ||
            hp2 <= 0 || hp2 > enemy->getHp()) {
            cout << "Ошибка сохранения!" << endl;
            return false;
        }

        player->setName(player->getName() + " (вы)");
        enemy->setName(enemy->getName() + " (соперник)");

        player->setHp(hp1);
        enemy->setHp(hp2);

        player->setBlocking(block1);
        enemy->setBlocking(block2);

        cout << "Игра загружена!" << endl;
        return true;
    }
    else {
        cout << "Файл сохранения не найден!" << endl;
        return false;
    }
}

// Бой
bool battle(unique_ptr<Hero>& player, unique_ptr<Hero>& enemy,
    int& heroId, int& enemyId, bool& enemyDefended) {

    while (player->isAlive() && enemy->isAlive()) {

        cout << "\n" << player->getName() << ": "
            << player->getHp() << " HP   |   "
            << enemy->getName() << ": "
            << enemy->getHp() << " HP" << endl;

        cout << "\n1 - Атака";
        cout << "\n2 - Защита";
        cout << "\n3 - Сохранить игру";
        cout << "\n4 - Загрузить игру" << endl;

        int action = readInt("Ваш выбор: ", 1, 4);

        if (action == 3) {
            saveGame(*player, *enemy, heroId, enemyId, enemyDefended);
            continue;
        }

        if (action == 4) {
            loadGame(player, enemy, heroId, enemyId, enemyDefended);
            continue;
        }

        player->setBlocking(false);

        if (action == 1)
            player->attackEnemy(*enemy);
        else
            player->defend();

        if (!enemy->isAlive())
            break;

        // Ход соперника
        enemy->setBlocking(false);

        if (enemy->getHp() < 30 && !enemyDefended) {
            enemy->defend();
            enemyDefended = true;
        }
        else {
            enemy->attackEnemy(*player);
            enemyDefended = false;
        }
    }

    return player->isAlive();
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    try {
        cout << "АРЕНА ГЕРОЕВ" << endl;

        while (true) {
            cout << "\n1 - Выбрать героя";
            cout << "\n2 - Загрузить игру";
            cout << "\n0 - Выход" << endl;

            int choice = readInt("Ваш выбор: ", 0, 2);

            if (choice == 0) {
                cout << "До встречи!" << endl;
                break;
            }

            int heroId, enemyId;
            bool enemyDefended = false;

            unique_ptr<Hero> player;
            unique_ptr<Hero> enemy;

            if (choice == 1) {
                cout << "\nВыберите героя:" << endl;
                showHeroes();

                heroId = readInt("Ваш герой: ", 1, 3);

                cout << "\nВыберите соперника:" << endl;
                showHeroes();

                enemyId = readInt("Соперник: ", 1, 3);

                player = createHero(heroId);
                enemy = createHero(enemyId);

                player->setName(player->getName() + " (вы)");
                enemy->setName(enemy->getName() + " (соперник)");
            }
            else {
                if (!loadGame(player, enemy,
                    heroId, enemyId, enemyDefended)) {
                    continue;
                }
            }

            if (battle(player, enemy,
                heroId, enemyId, enemyDefended)) {

                cout << "\nПОБЕДА! Вы выиграли бой!" << endl;
            }
            else {
                cout << "\nВы проиграли сражение. Игра окончена." << endl;
                break;
            }
        }
    }
    catch (const exception& e) {
        cout << "Программа завершена: " << e.what() << endl;
    }

    return 0;
}
