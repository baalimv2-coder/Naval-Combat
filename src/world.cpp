#include "naval/world.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace naval {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kGravity = 9.81f;
constexpr std::uint64_t kFnvOffset = 1469598103934665603ULL;
constexpr std::uint64_t kFnvPrime = 1099511628211ULL;

void hashWord(std::uint64_t& hash, std::uint64_t value) {
  for (int i = 0; i < 8; ++i) {
    hash ^= value & 0xffU;
    hash *= kFnvPrime;
    value >>= 8;
  }
}

void hashFloat(std::uint64_t& hash, float value) {
  std::uint32_t bits = 0;
  static_assert(sizeof(bits) == sizeof(value));
  std::memcpy(&bits, &value, sizeof(bits));
  hashWord(hash, bits);
}

void hashVec(std::uint64_t& hash, Vec3 value) {
  hashFloat(hash, value.x);
  hashFloat(hash, value.y);
  hashFloat(hash, value.z);
}

void hashQuat(std::uint64_t& hash, Quat value) {
  hashFloat(hash, value.w);
  hashFloat(hash, value.x);
  hashFloat(hash, value.y);
  hashFloat(hash, value.z);
}

float clamp(float value, float low, float high) {
  return std::max(low, std::min(value, high));
}

}

World::World() {
  reset();
}

void World::reset() {
  environment_ = Environment{};
  tick_ = 0;
  events_.clear();
  projectiles_.clear();
  debris_.clear();
  previousFire_.fill(false);

  const Vec3 positions[kShipCount] = {
      {-35, 0, 0},
      {35, 0, 0},
      {0, 0, -35},
      {0, 0, 35},
  };
  const float yaws[kShipCount] = {kPi * 0.5f, -kPi * 0.5f, 0, kPi};

  for (int i = 0; i < kShipCount; ++i) {
    Ship ship;
    ship.position = positions[i];
    ship.position.y = -0.1f;
    ship.orientation = axisAngle({0, 1, 0}, yaws[i]);
    ships_[i] = ship;
  }

  for (int i = 0; i < 18; ++i) {
    const float angle = static_cast<float>(i) * 2.399963f;
    const float radius = 12.0f + static_cast<float>(i % 5) * 7.0f;
    Debris piece;
    piece.position = {std::cos(angle) * radius, 0.1f, std::sin(angle) * radius};
    piece.orientation = axisAngle(normalized(Vec3{0.2f, 1.0f, 0.1f}), angle);
    piece.angularVelocity = {0.03f * static_cast<float>(i % 3 - 1),
                             0.08f * static_cast<float>(i % 4 - 1),
                             0.04f * static_cast<float>(i % 5 - 2)};
    piece.radius = 0.35f + static_cast<float>(i % 4) * 0.12f;
    debris_.push_back(piece);
  }
}

void World::step(const std::array<Input, kShipCount>& inputs, float dt) {
  if (dt <= 0) {
    return;
  }

  events_.clear();
  environment_.step(dt);

  for (int i = 0; i < kShipCount; ++i) {
    Ship& ship = ships_[i];
    ship.fireCooldown = std::max(0.0f, ship.fireCooldown - dt);
    stepShip(ship, inputs[i], dt);
    if (inputs[i].fire && !previousFire_[i] && ship.fireCooldown <= 0) {
      fire(i, ship);
    }
    previousFire_[i] = inputs[i].fire;
  }

  for (Projectile& projectile : projectiles_) {
    stepProjectile(projectile, dt);
  }
  projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(),
                                    [](const Projectile& projectile) { return !projectile.alive; }),
                     projectiles_.end());

  for (Debris& piece : debris_) {
    stepDebris(piece, dt);
  }

  ++tick_;
}

void World::stepShip(Ship& ship, const Input& input, float dt) {
  const Vec3 forward = rotate(ship.orientation, Vec3{0, 0, 1});
  const Vec3 up = rotate(ship.orientation, Vec3{0, 1, 0});
  const float thrust = clamp(input.thrust, -1.0f, 1.0f);
  const float rudder = clamp(input.rudder, -1.0f, 1.0f);

  Vec3 force{0, -ship.mass * kGravity, 0};
  Vec3 torque{};
  force += forward * (thrust * ship.mass * 1.4f);
  torque += up * (rudder * ship.mass * 0.9f);

  const Vec3 offsets[4] = {
      {1.4f, 0, 2.6f},
      {-1.4f, 0, 2.6f},
      {1.4f, 0, -2.6f},
      {-1.4f, 0, -2.6f},
  };

  for (const Vec3& localOffset : offsets) {
    const Vec3 offset = rotate(ship.orientation, localOffset);
    const Vec3 point = ship.position + offset;
    const float depth = environment_.waveHeight(point) - point.y;
    if (depth <= 0) {
      continue;
    }

    const float buoyancy = ship.mass * kGravity * std::min(depth * 2.5f, 0.35f);
    const Vec3 pointVelocity = ship.velocity + cross(ship.angularVelocity, offset);
    const Vec3 waterVelocity = environment_.currentAt(point);
    Vec3 pointForce{0, buoyancy, 0};
    pointForce -= (pointVelocity - waterVelocity) * (ship.mass * 0.45f);
    force += pointForce;
    torque += cross(offset, pointForce);
  }

  force -= (ship.velocity - environment_.currentAt(ship.position)) * (ship.mass * 0.12f);
  ship.velocity += force * (dt / ship.mass);
  ship.velocity.y = clamp(ship.velocity.y, -20.0f, 20.0f);

  ship.angularVelocity += Vec3{torque.x / (ship.mass * 5.0f),
                               torque.y / (ship.mass * 8.0f),
                               torque.z / (ship.mass * 5.0f)} * dt;
  ship.angularVelocity *= 1.0f / (1.0f + dt * 0.7f);
  const float angularSpeed = length(ship.angularVelocity);
  if (angularSpeed > 1.2f) {
    ship.angularVelocity *= 1.2f / angularSpeed;
  }

  ship.position += ship.velocity * dt;
  ship.position.y = clamp(ship.position.y, -5.0f, 20.0f);
  ship.orientation = integrate(ship.orientation, ship.angularVelocity, dt);
}

void World::fire(int index, Ship& ship) {
  const Vec3 forward = rotate(ship.orientation, Vec3{0, 0, 1});
  const Vec3 up = rotate(ship.orientation, Vec3{0, 1, 0});

  Projectile projectile;
  projectile.position = ship.position + forward * 4.0f + up * 1.2f;
  projectile.velocity = ship.velocity + forward * 48.0f + up * 3.0f;
  projectile.owner = index;
  projectiles_.push_back(projectile);

  ship.velocity -= forward * (projectile.mass * 48.0f / ship.mass);
  ship.fireCooldown = 0.8f;
  events_.push_back({EventType::CannonFired, projectile.position, 48.0f});
}

void World::stepProjectile(Projectile& projectile, float dt) {
  projectile.age += dt;
  const Vec3 relative = projectile.velocity - environment_.windAt(projectile.position);
  const float speed = length(relative);
  const float area = kPi * projectile.radius * projectile.radius;
  const float drag = 0.5f * 1.225f * 0.47f * area * speed / projectile.mass;

  projectile.velocity += Vec3{0, -kGravity, 0} * dt;
  projectile.velocity -= relative * (drag * dt);
  projectile.position += projectile.velocity * dt;

  for (int i = 0; i < kShipCount; ++i) {
    if (i == projectile.owner || projectile.age < 0.2f) {
      continue;
    }
    const Ship& ship = ships_[i];
    if (length(projectile.position - ship.position) < 3.2f) {
      const float impactSpeed = length(projectile.velocity);
      Ship& target = ships_[i];
      target.velocity += normalized(projectile.velocity) * (projectile.mass * impactSpeed / target.mass) * 0.35f;
      projectile.alive = false;
      events_.push_back({EventType::Hit, projectile.position, impactSpeed});
      return;
    }
  }

  const float water = environment_.waveHeight(projectile.position);
  if (projectile.position.y <= water && projectile.velocity.y < 0) {
    projectile.alive = false;
    events_.push_back({EventType::Splash, projectile.position, length(projectile.velocity)});
    return;
  }

  if (projectile.age > 8.0f) {
    projectile.alive = false;
  }
}

void World::stepDebris(Debris& piece, float dt) {
  const Vec3 current = environment_.currentAt(piece.position);
  piece.velocity -= (piece.velocity - current) * (0.7f * dt);
  piece.velocity += environment_.windAt(piece.position) * (0.015f * dt);

  const float targetHeight = environment_.waveHeight(piece.position) + piece.radius * 0.15f;
  const float verticalAcceleration = (targetHeight - piece.position.y) * 5.0f - piece.velocity.y * 2.0f;
  piece.velocity.y += verticalAcceleration * dt;
  piece.position += piece.velocity * dt;
  piece.orientation = integrate(piece.orientation, piece.angularVelocity, dt);
  piece.angularVelocity *= 1.0f / (1.0f + dt * 0.4f);
}

std::uint64_t World::checksum() const {
  std::uint64_t hash = kFnvOffset;
  hashWord(hash, tick_);
  hashFloat(hash, environment_.time);
  hashVec(hash, environment_.wind);
  hashVec(hash, environment_.current);
  hashFloat(hash, environment_.waveAmplitude);
  hashFloat(hash, environment_.waveScale);
  hashFloat(hash, environment_.waveSpeed);

  for (const Ship& ship : ships_) {
    hashVec(hash, ship.position);
    hashVec(hash, ship.velocity);
    hashVec(hash, ship.angularVelocity);
    hashQuat(hash, ship.orientation);
    hashFloat(hash, ship.fireCooldown);
  }

  hashWord(hash, projectiles_.size());
  for (const Projectile& projectile : projectiles_) {
    hashVec(hash, projectile.position);
    hashVec(hash, projectile.velocity);
    hashFloat(hash, projectile.age);
    hashWord(hash, static_cast<std::uint64_t>(projectile.owner));
  }

  hashWord(hash, debris_.size());
  for (const Debris& piece : debris_) {
    hashVec(hash, piece.position);
    hashVec(hash, piece.velocity);
    hashVec(hash, piece.angularVelocity);
    hashQuat(hash, piece.orientation);
  }

  return hash;
}

}
