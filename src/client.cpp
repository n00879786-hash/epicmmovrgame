#include "openxr_probe.h"

#include <SFML/Graphics.hpp>
#include <SFML/Network.hpp>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

struct RemotePlayer {
  std::uint32_t id{};
  std::string name;
  sf::Vector2f position{};
  int hp{};
  int maxHp{};
  int level{};
  int xp{};
  int gold{};
};

struct RemoteNpc {
  std::uint32_t id{};
  std::string name;
  sf::Vector2f position{};
  int hp{};
  int maxHp{};
  int respawn{};
};

void drawWorld(sf::RenderTarget& target, const sf::View& view,
               const std::unordered_map<std::uint32_t, RemotePlayer>& players,
               const std::vector<RemoteNpc>& npcs,
               std::uint32_t localId) {
  target.setView(view);
  sf::RectangleShape floor({1600.0f, 900.0f});
  floor.setFillColor(sf::Color(18, 34, 42));
  target.draw(floor);

  for (int x = 0; x < 1600; x += 80) {
    sf::Vertex line[] = {sf::Vertex({float(x), 0.0f}, sf::Color(35, 68, 72)),
                         sf::Vertex({float(x), 900.0f}, sf::Color(35, 68, 72))};
    target.draw(line, 2, sf::Lines);
  }
  for (int y = 0; y < 900; y += 80) {
    sf::Vertex line[] = {sf::Vertex({0.0f, float(y)}, sf::Color(35, 68, 72)),
                         sf::Vertex({1600.0f, float(y)}, sf::Color(35, 68, 72))};
    target.draw(line, 2, sf::Lines);
  }

  for (const auto& npc : npcs) {
    if (npc.hp <= 0) continue;
    sf::CircleShape shape(npc.id == 5 ? 28.0f : 20.0f);
    shape.setOrigin(shape.getRadius(), shape.getRadius());
    shape.setPosition(npc.position);
    shape.setFillColor(npc.id == 5 ? sf::Color(180, 54, 120) : sf::Color(190, 128, 68));
    shape.setOutlineThickness(3.0f);
    shape.setOutlineColor(sf::Color(255, 211, 120));
    target.draw(shape);
  }

  for (const auto& [id, player] : players) {
    sf::CircleShape shape(id == localId ? 18.0f : 16.0f);
    shape.setOrigin(shape.getRadius(), shape.getRadius());
    shape.setPosition(player.position);
    shape.setFillColor(id == localId ? sf::Color(70, 220, 180) : sf::Color(90, 150, 230));
    shape.setOutlineThickness(id == localId ? 4.0f : 2.0f);
    shape.setOutlineColor(sf::Color::White);
    target.draw(shape);
  }
}

int main(int argc, char** argv) {
  std::string host = "127.0.0.1";
  unsigned short port = 7777;
  std::string name = "Traveler";
  bool vr = false;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--vr") vr = true;
    else if (arg == "--host" && i + 1 < argc) host = argv[++i];
    else if (arg == "--port" && i + 1 < argc) port = static_cast<unsigned short>(std::stoi(argv[++i]));
    else if (arg == "--name" && i + 1 < argc) name = argv[++i];
  }

  std::cout << "Runtime: " << epic::openxrRuntimeStatus() << '\n';

  sf::RenderWindow window(
      vr ? sf::VideoMode(1920, 1080) : sf::VideoMode(1280, 720),
      vr ? "EpicMMO VR - Stereo Mode" : "EpicMMO VR",
      sf::Style::Default);
  window.setFramerateLimit(60);

  sf::TcpSocket socket;
  socket.setBlocking(false);
  if (socket.connect(sf::IpAddress(host), port, sf::seconds(5)) != sf::Socket::Done) {
    std::cerr << "Could not connect to " << host << ':' << port << '\n';
    return 1;
  }

  std::string login = "NAME " + name + "\n";
  socket.send(login.c_str(), login.size());

  sf::Font font;
  if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
    std::cerr << "Could not load system font\n";
  }

  std::unordered_map<std::uint32_t, RemotePlayer> players;
  std::vector<RemoteNpc> npcs;
  std::string chat;
  std::uint32_t localId = 0;
  sf::Clock attackClock;

  while (window.isOpen()) {
    sf::Event event;
    while (window.pollEvent(event)) {
      if (event.type == sf::Event::Closed) window.close();
      if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) window.close();
      if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Space) {
        std::string attack = "ATTACK\n";
        if (attackClock.getElapsedTime().asSeconds() >= 0.35f) {
          socket.send(attack.c_str(), attack.size());
          attackClock.restart();
        }
      }
      if (event.type == sf::Event::TextEntered && event.text.unicode >= 32 && event.text.unicode < 127) {
        if (chat.size() < 180) chat.push_back(static_cast<char>(event.text.unicode));
      }
      if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::BackSpace) {
        if (!chat.empty()) chat.pop_back();
      }
      if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter) {
        if (!chat.empty()) {
          std::string message = "CHAT " + chat + "\n";
          socket.send(message.c_str(), message.size());
          chat.clear();
        }
      }
    }

    float dx = 0.0f;
    float dy = 0.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) dx -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) dx += 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) dy -= 1.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) dy += 1.0f;
    if (dx != 0.0f || dy != 0.0f) {
      std::string move = "MOVE " + std::to_string(dx) + " " + std::to_string(dy) + "\n";
      socket.send(move.c_str(), move.size());
    }

    char buffer[16384];
    std::size_t received = 0;
    sf::Socket::Status status = socket.receive(buffer, sizeof(buffer), received);
    if (status == sf::Socket::Done) {
      std::string incoming(buffer, received);
      std::istringstream lines(incoming);
      std::string line;
      while (std::getline(lines, line)) {
        std::istringstream fields(line);
        std::string type;
        fields >> type;
        if (type == "WELCOME") {
          fields >> localId;
        } else if (type == "P") {
          RemotePlayer p;
          fields >> p.id >> p.name >> p.position.x >> p.position.y >> p.hp >> p.maxHp >> p.level >> p.xp >> p.gold;
          players[p.id] = p;
        } else if (type == "N") {
          RemoteNpc n;
          fields >> n.id >> n.name >> n.position.x >> n.position.y >> n.hp >> n.maxHp >> n.respawn;
          bool found = false;
          for (auto& existing : npcs) if (existing.id == n.id) { existing = n; found = true; break; }
          if (!found) npcs.push_back(n);
        } else if (type == "CHAT") {
          std::string rest;
          std::getline(fields, rest);
          if (!rest.empty()) chat = rest;
        }
      }
    }
    if (status == sf::Socket::Disconnected) {
      std::cerr << "Server disconnected\n";
      break;
    }

    sf::View worldView({800.0f, 450.0f}, {1600.0f, 900.0f});
    auto local = players.find(localId);
    if (local != players.end()) {
      worldView.setCenter(local->second.position);
    }

    window.clear(sf::Color(8, 14, 20));
    if (vr) {
      const sf::Vector2u size = window.getSize();
      sf::View leftView = worldView;
      leftView.setViewport({0.0f, 0.0f, 0.5f, 1.0f});
      leftView.move({-18.0f, 0.0f});
      sf::View rightView = worldView;
      rightView.setViewport({0.5f, 0.0f, 0.5f, 1.0f});
      rightView.move({18.0f, 0.0f});
      drawWorld(window, leftView, players, npcs, localId);
      drawWorld(window, rightView, players, npcs, localId);

      sf::RectangleShape divider({8.0f, float(size.y)});
      divider.setPosition(float(size.x) / 2.0f - 4.0f, 0.0f);
      divider.setFillColor(sf::Color(20, 45, 55));
      window.draw(divider);
    } else {
      sf::View defaultView({640.0f, 360.0f}, {1280.0f, 720.0f});
      worldView.setSize(1280.0f, 720.0f);
      worldView.setViewport({0.0f, 0.0f, 1.0f, 1.0f});
      drawWorld(window, worldView, players, npcs, localId);
    }

    window.setView(window.getDefaultView());
    if (font.getInfo().family != "Unknown") {
      sf::Text title("EpicMMO VR", font, 24);
      title.setPosition(20.0f, 10.0f);
      title.setFillColor(sf::Color::White);
      window.draw(title);

      if (local != players.end()) {
        std::ostringstream stats;
        stats << "LV " << local->second.level << "  HP " << local->second.hp << "/" << local->second.maxHp
              << "  XP " << local->second.xp << "  GOLD " << local->second.gold;
        sf::Text statsText(stats.str(), font, 18);
        statsText.setPosition(20.0f, 44.0f);
        window.draw(statsText);
      }
      sf::Text controls("WASD Move  |  Space Attack  |  Enter Chat", font, 16);
      controls.setPosition(20.0f, window.getSize().y - 38.0f);
      controls.setFillColor(sf::Color(190, 220, 220));
      window.draw(controls);
      if (!chat.empty()) {
        sf::Text chatText(chat, font, 16);
        chatText.setPosition(300.0f, window.getSize().y - 38.0f);
        window.draw(chatText);
      }
    }
    window.display();
  }
  return 0;
}
