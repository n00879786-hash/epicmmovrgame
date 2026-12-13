#include "world.h"

#include <cassert>
#include <iostream>

int main() {
  epic::World world;
  world.addPlayer(42, "TestHero");
  assert(world.players().contains(42));
  world.movePlayer(42, {1.0f, 0.0f}, 1.0f);
  const auto& player = world.players().at(42);
  assert(player.position.x >= 30.0f && player.position.x <= 1570.0f);
  world.removePlayer(42);
  assert(!world.players().contains(42));
  world.tick(0.016f);
  assert(world.snapshot().find("N ") != std::string::npos);
  std::cout << "EpicMMO world tests passed\n";
  return 0;
}
