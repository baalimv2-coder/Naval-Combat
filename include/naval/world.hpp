#pragma once

#include "naval/environment.hpp"
#include "naval/math.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace naval {

inline constexpr float kFixedDt = 1.0f / 240.0f;
inline constexpr int kShipCount = 4;

struct Input {
  float thrust = 0;
  float rudder = 0;
  bool fire = false;
};

struct Ship {
  Vec3 position{};
  Vec3 velocity{};
  Vec3 angularVelocity{};
  Quat orientation{};
  float mass = 1200;
  float fireCooldown = 0;
};

struct Projectile {
  Vec3 position{};
  Vec3 velocity{};
  float radius = 0.18f;
  float mass = 8;
  float age = 0;
  int owner = -1;
  bool alive = true;
};

struct Debris {
  Vec3 position{};
  Vec3 velocity{};
  Vec3 angularVelocity{};
  Quat orientation{};
  float radius = 0.5f;
};

enum class EventType {
  CannonFired,
  Splash,
  Hit,
};

struct Event {
  EventType type = EventType::CannonFired;
  Vec3 position{};
  float strength = 0;
};

class World {
 public:
  World();

  void reset();
  void step(const std::array<Input, kShipCount>& inputs, float dt = kFixedDt);

  std::uint32_t tick() const {
    return tick_;
  }

  const Environment& environment() const {
    return environment_;
  }

  const std::array<Ship, kShipCount>& ships() const {
    return ships_;
  }

  const std::vector<Projectile>& projectiles() const {
    return projectiles_;
  }

  const std::vector<Debris>& debris() const {
    return debris_;
  }

  const std::vector<Event>& events() const {
    return events_;
  }

  std::uint64_t checksum() const;

 private:
  void stepShip(Ship& ship, const Input& input, float dt);
  void fire(int index, Ship& ship);
  void stepProjectile(Projectile& projectile, float dt);
  void stepDebris(Debris& debris, float dt);

  Environment environment_{};
  std::array<Ship, kShipCount> ships_{};
  std::array<bool, kShipCount> previousFire_{};
  std::vector<Projectile> projectiles_{};
  std::vector<Debris> debris_{};
  std::vector<Event> events_{};
  std::uint32_t tick_ = 0;
};

}
