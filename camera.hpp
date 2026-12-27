#pragma once

#include <array>
#include <cmath>

struct Vec3f {
  float x;
  float y;
  float z;

  Vec3f operator+(const Vec3f &v) const { return {x + v.x, y + v.y, z + v.z}; }
  Vec3f operator-(const Vec3f &v) const { return {x - v.x, y - v.y, z - v.z}; }
  Vec3f operator*(float s) const { return {x * s, y * s, z * s}; }
  Vec3f &operator+=(const Vec3f &v) {
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
  }
  Vec3f &operator-=(const Vec3f &v) {
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
  }
};

inline float dot(const Vec3f &a, const Vec3f &b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3f cross(const Vec3f &a, const Vec3f &b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline Vec3f normalize(const Vec3f &v) {
  const float len = std::sqrt(dot(v, v));
  if (len <= 0.0f) {
    return {0.0f, 0.0f, 0.0f};
  }
  return {v.x / len, v.y / len, v.z / len};
}

// Column-major 4x4 matrix matching OpenGL's memory layout.
struct Mat4f {
  std::array<float, 16> m{};

  const float *data() const { return m.data(); }
};

inline Mat4f perspective(float fovYRad, float aspect, float nearZ, float farZ) {
  Mat4f res;
  const float f = 1.0f / std::tan(fovYRad * 0.5f);
  res.m[0] = f / aspect;
  res.m[5] = f;
  res.m[10] = (farZ + nearZ) / (nearZ - farZ);
  res.m[11] = -1.0f;
  res.m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
  return res;
}

inline Mat4f lookAt(const Vec3f &eye, const Vec3f &center, const Vec3f &up) {
  const Vec3f f = normalize(center - eye);
  const Vec3f s = normalize(cross(f, up));
  const Vec3f u = cross(s, f);

  Mat4f res;
  res.m[0] = s.x;
  res.m[1] = u.x;
  res.m[2] = -f.x;
  res.m[3] = 0.0f;

  res.m[4] = s.y;
  res.m[5] = u.y;
  res.m[6] = -f.y;
  res.m[7] = 0.0f;

  res.m[8] = s.z;
  res.m[9] = u.z;
  res.m[10] = -f.z;
  res.m[11] = 0.0f;

  res.m[12] = -dot(s, eye);
  res.m[13] = -dot(u, eye);
  res.m[14] = dot(f, eye);
  res.m[15] = 1.0f;
  return res;
}

class Camera {
public:
  static constexpr float deg_to_rad = 3.14159265358979323846f / 180.0f;
  static constexpr Vec3f world_up{0.0f, 1.0f, 0.0f};

  Vec3f position;
  float yawDeg;
  float pitchDeg;
  float fovDeg;
  float moveSpeed;
  float sensitivity;

  Camera() { reset(); }

  void reset() {
    position = {0.0f, 5.0f, 28.0f};
    yawDeg = -90.0f;
    pitchDeg = -7.125f; // looks cleanly at (0, 1.5, 0)
    fovDeg = 45.0f;
    moveSpeed = 15.0f;
    sensitivity = 0.15f;
  }

  Vec3f getFront() const {
    const float yaw = yawDeg * deg_to_rad;
    const float pitch = pitchDeg * deg_to_rad;
    return normalize({std::cos(yaw) * std::cos(pitch), std::sin(pitch),
                      std::sin(yaw) * std::cos(pitch)});
  }

  Vec3f getRight() const { return normalize(cross(getFront(), world_up)); }

  Mat4f getViewMatrix() const {
    return lookAt(position, position + getFront(), world_up);
  }

  Mat4f getProjectionMatrix(float aspect) const {
    return perspective(fovDeg * deg_to_rad, aspect, 0.1f, 200.0f);
  }

  void rotate(float dx, float dy) {
    yawDeg += dx * sensitivity;
    pitchDeg -= dy * sensitivity;
    if (pitchDeg > 89.0f) {
      pitchDeg = 89.0f;
    } else if (pitchDeg < -89.0f) {
      pitchDeg = -89.0f;
    }
  }

  void zoom(float yOffset) {
    fovDeg -= yOffset * 2.5f;
    if (fovDeg < 15.0f) {
      fovDeg = 15.0f;
    } else if (fovDeg > 90.0f) {
      fovDeg = 90.0f;
    }
  }
};
