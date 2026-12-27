#pragma once

#include <array>

// 3-d vector for purely spatial components
struct vec3 {
  double x;
  double y;
  double z;

  vec3 operator+(const vec3 &v) const { return {x + v.x, y + v.y, z + v.z}; }
  vec3 operator-(const vec3 &v) const { return {x - v.x, y - v.y, z - v.z}; }
  vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
  vec3 &operator+=(const vec3 &v) {
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
  }

  double lensq() const;

  vec3(double x_, double y_, double z_);
};

// Relativistic 4-vectors (3+1), all components assumed contravariant: (x, y, z, t)
struct vec4 {
  static constexpr double c = 1.0;
  double x;
  double y;
  double z;
  double t;

  vec4 operator+(const vec4 &v) const {
    return {x + v.x, y + v.y, z + v.z, t + v.t};
  }
  vec4 operator-(const vec4 &v) const {
    return {x - v.x, y - v.y, z - v.z, t - v.t};
  }
  vec4 operator*(double s) const { return {x * s, y * s, z * s, t * s}; }
  vec4 operator/(double s) const { return {x / s, y / s, z / s, t / s}; }
  vec4 &operator+=(const vec4 &v) {
    x += v.x;
    y += v.y;
    z += v.z;
    t += v.t;
    return *this;
  }

  double lensq() const;

  vec4(double x_, double y_, double z_, double t_);
};

// Row-major 4x4 matrix representing a general homogeneous Lorentz
// transformation Lambda in O(1, 3) acting on (x, y, z, t).
struct mat4 {
  std::array<std::array<double, 4>, 4> m{};

  static mat4 identity();
  static mat4 rotation(const vec3 &axis, double angle_rad);
  static mat4 boost(const vec3 &boost_velocity);

  mat4 operator*(const mat4 &rhs) const;
  vec4 operator*(const vec4 &v) const;

  // Minkowski inverse: Lambda^{-1} = eta^{-1} * Lambda^T * eta
  // (exact for any orthogonal Lorentz transformation in O(1, 3)).
  mat4 inverse() const;

  // Velocity of this frame's spatial origin in the original (base) frame.
  vec3 frameVelocity() const;
};

double dot(const vec3 &v1, const vec3 &v2);
double dot(const vec4 &v1, const vec4 &v2);

// Transform a 3-velocity under an arbitrary Lorentz transformation Lambda
// by transforming the tangent 4-vector w = (vx, vy, vz, 1) and dividing by w'.t.
vec3 transformVelocity(const mat4 &lambda, const vec3 &velocity);

// Convenience wrappers for pure 3+1 boosts (requires |boost_velocity| < c).
vec4 lorentzBoost(const vec4 &event, const vec3 &boost_velocity);
vec3 boostVelocity(const vec3 &velocity, const vec3 &boost_velocity);
