#include "world.h"

#include <SFML/Network.hpp>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <memory>
#include <sstream>
#include <thread>
#include <unordered_map>
#include <vector>

std::atomic<bool> running{true};
void stopServer(int) { running = false; }

int main(int argc, char** argv) {
  unsigned short port = 7777;
  if (argc > 1) port = static_cast<unsigned short>(std::stoi(argv[1]));

  sf::TcpListener listener;
  listener.setBlocking(false);
  if (listener.listen(port) != sf::Socket::Done) {
    std::cerr << "Could not listen on port " << port << '\n';
    return 1;
  }

  std::signal(SIGINT, stopServer);
  std::signal(SIGTERM, stopServer);

  epic::World world;
  sf::SocketSelector selector;
  std::unordered_map<std::uint32_t, std::unique_ptr<sf::TcpSocket>> clients;
  std::uint32_t nextId = 1;
  auto previousTick = std::chrono::steady_clock::now();
  float snapshotAccumulator = 0.0f;

  std::cout << "EpicMMO VR server listening on 0.0.0.0:" << port << '\n';

  while (running) {
    sf::TcpSocket* socket = new sf::TcpSocket();
    socket->setBlocking(false);
    if (listener.accept(*socket) == sf::Socket::Done) {
      const std::uint32_t id = nextId++;
      selector.add(*socket);
      world.addPlayer(id, "Wayfarer");
      clients[id].reset(socket);
      std::cout << "Player " << id << " connected\n";
      std::string welcome = "WELCOME " + std::to_string(id) + "\n";
      socket->send(welcome.c_str(), welcome.size());
    } else {
      delete socket;
    }
    for (auto& [id, client] : clients) {
      if (selector.isReady(*client)) {
      char buffer[4096];
      std::size_t received = 0;
      const sf::Socket::Status status = client->receive(buffer, sizeof(buffer), received);
        if (status == sf::Socket::Disconnected) {
          world.removePlayer(id);
          selector.remove(*client);
          continue;
        }
        if (status != sf::Socket::Done) continue;
      std::string message(buffer, received);
        std::istringstream lines(message);
        std::string line;
        while (std::getline(lines, line)) {
          std::istringstream command(line);
          std::string verb;
          command >> verb;
          if (verb == "NAME") {
            std::string name;
            std::getline(command, name);
            if (!name.empty() && name[0] == ' ') name.erase(0, 1);
            std::replace(name.begin(), name.end(), ' ', '_');
            world.addPlayer(id, name.substr(0, 24));
          } else if (verb == "MOVE") {
            float x{}, y{};
            command >> x >> y;
            world.movePlayer(id, {x, y}, 1.0f / 20.0f);
          } else if (verb == "ATTACK") {
            world.attackPlayer(id);
          } else if (verb == "CHAT") {
            std::string text;
            std::getline(command, text);
            if (!text.empty() && text[0] == ' ') text.erase(0, 1);
            text = text.substr(0, 180);
            if (text.empty()) continue;
            auto it = world.players().find(id);
            const std::string name = it == world.players().end() ? "Wayfarer" : it->second.name;
            const std::string chat = "CHAT " + name + ": " + text + "\n";
            for (const auto& [otherId, other] : clients) {
              (void)otherId;
              other->send(chat.c_str(), chat.size());
            }
          }
        }
      }
    }

    std::erase_if(clients, [&](const auto& entry) {
      const bool gone = entry.first != 0 && world.players().find(entry.first) == world.players().end();
      if (gone) selector.remove(*entry.second);
      return gone;
    });

    const auto now = std::chrono::steady_clock::now();
    const float dt = std::chrono::duration<float>(now - previousTick).count();
    previousTick = now;
    world.tick(dt);
    snapshotAccumulator += dt;
    if (snapshotAccumulator >= 0.1f) {
      snapshotAccumulator = 0.0f;
      const std::string snapshot = "STATE\n" + world.snapshot();
      for (const auto& [id, client] : clients) {
        (void)id;
        client->send(snapshot.c_str(), snapshot.size());
      }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }

  listener.close();
  std::cout << "Server stopped\n";
  return 0;
}
