#include "naval/world.hpp"

#include <array>
#include <cmath>
#include <cstdio>

namespace {

int failures = 0;

void check(bool condition, const char* message) {
  if (!condition) {
    std::fprintf(stderr, "FAIL: %s\n", message);
    ++failures;
  }
}

bool near(float a, float b, float tolerance) {
  return std::fabs(a - b) <= tolerance;
}

std::array<naval::Input, naval::kShipCount> neutralInputs() {
  return {};
}

void testDeterministicReplay() {
  naval::World first;
  naval::World second;
  std::array<naval::Input, naval::kShipCount> inputs = neutralInputs();
  inputs[0].thrust = 0.6f;
  inputs[0].rudder = 0.2f;
  inputs[0].fire = true;

  for (int i = 0; i < 480; ++i) {
    inputs[0].fire = i == 0;
    first.step(inputs);
    second.step(inputs);
  }

  check(first.tick() == 480, "fixed-step tick count");
  check(first.checksum() == second.checksum(), "identical replay checksum");
}

void testCannonFireAndRecoil() {
  naval::World world;
  const naval::Vec3 before = world.ships()[0].velocity;
  std::array<naval::Input, naval::kShipCount> inputs = neutralInputs();
  inputs[0].fire = true;
  world.step(inputs);

  check(world.projectiles().size() == 1, "cannon creates one projectile");
  check(!world.events().empty(), "cannon emits an event");
  check(naval::length(world.ships()[0].velocity - before) > 0.01f, "cannon applies recoil");

  for (int i = 0; i < 48; ++i) {
    world.step(inputs);
  }
  check(world.projectiles().size() <= 1, "held fire does not automatically repeat");
}

void testBuoyancyKeepsShipAtSurface() {
  naval::World world;
  const auto inputs = neutralInputs();
  for (int i = 0; i < 2400; ++i) {
    world.step(inputs);
  }

  const naval::Ship& ship = world.ships()[0];
  const float water = world.environment().waveHeight(ship.position);
  check(std::isfinite(ship.position.y), "buoyancy remains finite");
  check(std::fabs(ship.position.y - water) < 2.0f, "hull remains near the water surface");
}

void testDebrisDriftsWithCurrent() {
  naval::World world;
  const naval::Vec3 initial = world.debris().front().position;
  const auto inputs = neutralInputs();
  for (int i = 0; i < 240; ++i) {
    world.step(inputs);
  }

  const naval::Debris& piece = world.debris().front();
  check(naval::length(piece.position - initial) > 0.05f, "debris moves with the environment");
  check(naval::length(piece.velocity) > 0.01f, "debris acquires a drift velocity");
}

void testProjectileProducesSplash() {
  naval::World world;
  std::array<naval::Input, naval::kShipCount> inputs = neutralInputs();
  inputs[0].fire = true;
  bool splash = false;

  for (int i = 0; i < 1920; ++i) {
    inputs[0].fire = i == 0;
    world.step(inputs);
    for (const naval::Event& event : world.events()) {
      splash = splash || event.type == naval::EventType::Splash;
    }
  }

  check(splash, "projectile produces a water splash");
}

}

int main() {
  testDeterministicReplay();
  testCannonFireAndRecoil();
  testBuoyancyKeepsShipAtSurface();
  testDebrisDriftsWithCurrent();
  testProjectileProducesSplash();

  if (failures == 0) {
    std::puts("Naval physics tests passed");
  }
  return failures == 0 ? 0 : 1;
}
