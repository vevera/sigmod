#define SIGMOD_IMPLEMENTATION_
// #define SIGMOD_DEBUG_
#include "../../sigmod.hpp"

#include <iostream>

struct Player {
  sigmod::signal<int> onDamageTaken;
  sigmod::signal<int, int> onHealthChanged;

  int hp = 100;

  void take_damage(int dmg) {
    int old = hp;
    hp -= dmg;
    if (hp < 0) hp = 0;

    onDamageTaken.emit(dmg);
    onHealthChanged.emit(old, hp);
  }
};

struct UI {
  void updateHealthBar(int oldHP, int newHP) {
    std::cout << "[UI] HP: " << oldHP << " -> " << newHP << "\n";
  }
};

class AchievementSystem {
 public:
  AchievementSystem(Player& player) {
    onDeath.connect(
        []() { std::cout << "[Achievement] First Death unlocked!\n"; },
        sigmod::connection_flags::ConnectionFireOnce);

    player.onHealthChanged.connect([this](int oldHP, int newHP) {
      if (newHP <= 0) {
        onDeath.emit();
      }
    });
  }

 private:
  sigmod::signal<> onDeath;
};

int main(void) {
  std::cout << "player damage example!\n";

  Player player;
  UI ui;
  AchievementSystem achievements(player);

  player.onDamageTaken.connect([&player](int dmg) {
    std::cout << "[Audio] Play damage sound (" << dmg << ")\n";
  });

  player.onHealthChanged.connect(ui, &UI::updateHealthBar);

  player.take_damage(31);
  player.take_damage(80);
  player.take_damage(10);

  return 0;
}
