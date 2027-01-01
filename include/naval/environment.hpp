#pragma once

#include "naval/math.hpp"

namespace naval {

struct Environment {
  float time = 0;
  Vec3 wind{3.5f, 0, 1.2f};
  Vec3 current{0.35f, 0, -0.18f};
  float waveAmplitude = 0.45f;
  float waveScale = 0.16f;
  float waveSpeed = 1.1f;

  float waveHeight(const Vec3& point) const;
  Vec3 windAt(const Vec3& point) const;
  Vec3 currentAt(const Vec3& point) const;
  void step(float dt);
};

}
