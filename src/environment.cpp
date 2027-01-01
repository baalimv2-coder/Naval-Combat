#include "naval/environment.hpp"

#include <algorithm>
#include <cmath>

namespace naval {

float Environment::waveHeight(const Vec3& point) const {
  const float a = point.x * waveScale + point.z * waveScale * 0.5f - time * waveSpeed;
  const float b = point.x * -waveScale * 0.55f + point.z * waveScale * 1.3f - time * waveSpeed * 1.25f;
  const float c = point.x * waveScale * 1.9f - point.z * waveScale * 1.7f - time * waveSpeed * 1.6f;
  return waveAmplitude * (std::sin(a) + 0.55f * std::sin(b) + 0.25f * std::sin(c)) / 1.8f;
}

Vec3 Environment::windAt(const Vec3& point) const {
  const float height = std::max(0.0f, point.y);
  const float profile = 0.65f + 0.35f * std::min(height / 12.0f, 1.0f);
  const float gust = 1.0f + 0.12f * std::sin(time * 0.7f + point.x * 0.03f + point.z * 0.02f);
  return wind * (profile * gust);
}

Vec3 Environment::currentAt(const Vec3& point) const {
  const float angle = 0.15f * std::sin(point.x * 0.025f + time * 0.08f) +
                      0.1f * std::cos(point.z * 0.03f - time * 0.06f);
  const float sine = std::sin(angle);
  const float cosine = std::cos(angle);
  const Vec3 rotated{current.x * cosine - current.z * sine, 0, current.x * sine + current.z * cosine};
  const float strength = 0.85f + 0.15f * std::sin(point.x * 0.04f - point.z * 0.035f + time * 0.1f);
  return rotated * strength;
}

void Environment::step(float dt) {
  time += dt;
}

}
