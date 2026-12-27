#pragma once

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

// Relativistic 4-vectors (3+1), all components assumed contravariant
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

double dot(const vec3 &v1, const vec3 &v2);
double dot(const vec4 &v1, const vec4 &v2);

// General 3+1 Lorentz boost of a spacetime event into a frame moving at
// boost_velocity relative to the event's frame (requires |boost_velocity| < c).
vec4 lorentzBoost(const vec4 &event, const vec3 &boost_velocity);

// General 3D relativistic velocity transformation into a frame moving at
// boost_velocity relative to the velocity's frame (requires |boost_velocity| < c).
vec3 boostVelocity(const vec3 &velocity, const vec3 &boost_velocity);
