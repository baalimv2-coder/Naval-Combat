#pragma once

#include <cmath>

namespace naval {

struct Vec3 {
  float x = 0;
  float y = 0;
  float z = 0;
};

inline Vec3 operator+(Vec3 a, Vec3 b) {
  return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3 operator-(Vec3 a, Vec3 b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Vec3 operator-(Vec3 a) {
  return {-a.x, -a.y, -a.z};
}

inline Vec3 operator*(Vec3 a, float scalar) {
  return {a.x * scalar, a.y * scalar, a.z * scalar};
}

inline Vec3 operator*(float scalar, Vec3 a) {
  return a * scalar;
}

inline Vec3 operator/(Vec3 a, float scalar) {
  return {a.x / scalar, a.y / scalar, a.z / scalar};
}

inline Vec3& operator+=(Vec3& a, Vec3 b) {
  a = a + b;
  return a;
}

inline Vec3& operator-=(Vec3& a, Vec3 b) {
  a = a - b;
  return a;
}

inline Vec3& operator*=(Vec3& a, float scalar) {
  a = a * scalar;
  return a;
}

inline float dot(Vec3 a, Vec3 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline float length(Vec3 a) {
  return std::sqrt(dot(a, a));
}

inline Vec3 normalized(Vec3 a) {
  const float size = length(a);
  return size > 0.000001f ? a / size : Vec3{};
}

struct Quat {
  float w = 1;
  float x = 0;
  float y = 0;
  float z = 0;
};

inline Quat operator+(Quat a, Quat b) {
  return {a.w + b.w, a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Quat operator*(Quat a, float scalar) {
  return {a.w * scalar, a.x * scalar, a.y * scalar, a.z * scalar};
}

inline Quat operator*(Quat a, Quat b) {
  return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
          a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
          a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}

inline Quat normalized(Quat q) {
  const float size = std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
  return size > 0.000001f ? q * (1.0f / size) : Quat{};
}

inline Quat axisAngle(Vec3 axis, float angle) {
  axis = normalized(axis);
  const float half = angle * 0.5f;
  const float sine = std::sin(half);
  return normalized(Quat{std::cos(half), axis.x * sine, axis.y * sine, axis.z * sine});
}

inline Vec3 rotate(Quat q, Vec3 value) {
  q = normalized(q);
  const Vec3 axis{q.x, q.y, q.z};
  return value + cross(axis, cross(axis, value) + q.w * value) * 2.0f;
}

inline Quat integrate(Quat q, Vec3 angularVelocity, float dt) {
  const Quat omega{0, angularVelocity.x, angularVelocity.y, angularVelocity.z};
  return normalized(q + omega * q * (0.5f * dt));
}

}
