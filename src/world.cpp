#include "world.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace epic {

namespace {
constexpr float kWorldWidth = 1600.0f;
constexpr float kWorldHeight = 900.0f;

std::uint32_t hashName(const std::string& name) {
  std::uint32_t hash = 2166136261u;
  for (unsigned char c : name) {
    hash ^= c;
    hash *= 16777619u;
  }
  return hash;
}
}

Vec2 clampToWorld(Vec2 position) {
  position.x = std::clamp(position.x, 30.0f, kWorldWidth - 30.0f);
  position.y = std::clamp(position.y, 30.0f, kWorldHeight - 30.0f);
  return position;
}

float distance(Vec2 a, Vec2 b) {
  const float dx = a.x - b.x;
  const float dy = a.y - b.y;
  return std::sqrt(dx * dx + dy * dy);
}

World::World() {
  npcs_.push_back({1, "Forest Wisp", {260.0f, 250.0f}, {260.0f, 250.0f}, {1.0f, 0.0f}, 80, 80, 0});
  npcs_.push_back({2, "Stone Guardian", {720.0f, 420.0f}, {720.0f, 420.0f}, {0.0f, 1.0f}, 140, 140, 0});
  npcs_.push_back({3, "Aether Drake", {1250.0f, 270.0f}, {1250.0f, 270.0f}, {-1.0f, 0.0f}, 220, 220, 0});
  npcs_.push_back({4, "Shadow Wolf", {1040.0f, 720.0f}, {1040.0f, 720.0f}, {0.0f, -1.0f}, 100, 100, 0});
  npcs_.push_back({5, "The Void King", {800.0f, 800.0f}, {800.0f, 800.0f}, {1.0f, 0.0f}, 500, 500, 0});
}

void World::tick(float dt) {
  for (auto& npc : npcs_) {
    if (npc.hp <= 0) {
      npc.respawnSeconds = std::max(npc.respawnSeconds - static_cast<int>(dt), 0);
      if (npc.respawnSeconds == 0) {
        npc.hp = npc.maxHp;
        npc.position = npc.origin;
      }
      continue;
    }

    npc.position.x += npc.direction.x * 18.0f * dt;
    npc.position.y += npc.direction.y * 18.0f * dt;
    if (distance(npc.position, npc.origin) > 130.0f) {
      npc.direction.x *= -1.0f;
      npc.direction.y *= -1.0f;
    }
  }
}

void World::addPlayer(std::uint32_t id, const std::string& name) {
  const std::uint32_t seed = hashName(name);
  Player player;
  player.id = id;
  player.name = name.empty() ? "Wayfarer" : name;
  player.position = {(seed % 700u) + 450.0f, (seed / 700u % 500u) + 180.0f};
  players_[id] = player;
}

void World::removePlayer(std::uint32_t id) {
  players_.erase(id);
}

void World::movePlayer(std::uint32_t id, Vec2 direction, float dt) {
  auto it = players_.find(id);
  if (it == players_.end()) return;
  const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
  if (length > 0.0f) {
    direction.x /= length;
    direction.y /= length;
  }
  it->second.position.x += direction.x * 260.0f * dt;
  it->second.position.y += direction.y * 260.0f * dt;
  it->second.position = clampToWorld(it->second.position);
}

bool World::attackPlayer(std::uint32_t id) {
  auto player = players_.find(id);
  if (player == players_.end()) return false;

  Npc* target = nullptr;
  float nearest = 95.0f;
  for (auto& npc : npcs_) {
    if (npc.hp <= 0) continue;
    const float d = distance(player->second.position, npc.position);
    if (d < nearest) {
      nearest = d;
      target = &npc;
    }
  }
  if (!target) return false;

  const int damage = 18 + player->second.stats.level * 4;
  target->hp = std::max(0, target->hp - damage);
  if (target->hp == 0) {
    target->respawnSeconds = 25;
    player->second.stats.xp += target->maxHp;
    player->second.stats.gold += 25 + target->maxHp / 8;
    while (player->second.stats.xp >= player->second.stats.level * 100) {
      player->second.stats.xp -= player->second.stats.level * 100;
      player->second.stats.level++;
      player->second.stats.maxHp += 12;
      player->second.stats.hp = player->second.stats.maxHp;
    }
  }
  return true;
}

std::string World::snapshot() const {
  std::ostringstream out;
  for (const auto& [id, player] : players_) {
    std::string name = player.name;
    std::replace(name.begin(), name.end(), ' ', '_');
    out << "P " << id << ' ' << name << ' ' << player.position.x << ' '
        << player.position.y << ' ' << player.stats.hp << ' ' << player.stats.maxHp << ' '
        << player.stats.level << ' ' << player.stats.xp << ' ' << player.stats.gold << '\n';
  }
  for (const auto& npc : npcs_) {
    out << "N " << npc.id << ' ' << npc.name << ' ' << npc.position.x << ' '
        << npc.position.y << ' ' << npc.hp << ' ' << npc.maxHp << ' ' << npc.respawnSeconds << '\n';
  }
  return out.str();
}

} // namespace epic
