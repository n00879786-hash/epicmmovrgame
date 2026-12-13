#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace epic {

struct Vec2 {
  float x{};
  float y{};
};

struct Stats {
  int hp{100};
  int maxHp{100};
  int level{1};
  int xp{};
  int gold{};
};

struct Player {
  std::uint32_t id{};
  std::string name;
  Vec2 position{};
  Stats stats;
};

struct Npc {
  std::uint32_t id{};
  std::string name;
  Vec2 position{};
  Vec2 origin{};
  Vec2 direction{};
  int hp{80};
  int maxHp{80};
  int respawnSeconds{};
};

Vec2 clampToWorld(Vec2 position);
float distance(Vec2 a, Vec2 b);

class World {
public:
  World();
  void tick(float dt);
  void addPlayer(std::uint32_t id, const std::string& name);
  void removePlayer(std::uint32_t id);
  void movePlayer(std::uint32_t id, Vec2 direction, float dt);
  bool attackPlayer(std::uint32_t id);
  std::string snapshot() const;
  const std::unordered_map<std::uint32_t, Player>& players() const { return players_; }
  const std::vector<Npc>& npcs() const { return npcs_; }

private:
  std::unordered_map<std::uint32_t, Player> players_;
  std::vector<Npc> npcs_;
};

} // namespace epic
