#include "4vec.hpp"
#include <cmath>

vec3::vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}
vec4::vec4(double x_, double y_, double z_, double t_)
    : x(x_), y(y_), z(z_), t(t_) {}

double dot(const vec3 &v1, const vec3 &v2) {
  return (v1.x * v2.x) + (v1.y * v2.y) + (v1.z * v2.z);
}

double dot(const vec4 &v1, const vec4 &v2) {
  return (vec4::c * vec4::c * v1.t * v2.t) - (v1.x * v2.x) - (v1.y * v2.y) -
         (v1.z * v2.z);
}

double vec3::lensq() const { return dot(*this, *this); }
double vec4::lensq() const { return dot(*this, *this); }

mat4 mat4::identity() {
  mat4 res;
  for (int i = 0; i < 4; ++i) {
    res.m[i][i] = 1.0;
  }
  return res;
}

mat4 mat4::rotation(const vec3 &axis, double angle_rad) {
  const double len_sq = axis.lensq();
  if (len_sq <= 0.0) {
    return identity();
  }
  const vec3 n = axis / std::sqrt(len_sq);
  const double cs = std::cos(angle_rad);
  const double sn = std::sin(angle_rad);
  const double one_m_c = 1.0 - cs;

  // Rodrigues' rotation formula embedded in the spatial 3x3 block.
  mat4 res = identity();
  res.m[0][0] = cs + one_m_c * n.x * n.x;
  res.m[0][1] = one_m_c * n.x * n.y - sn * n.z;
  res.m[0][2] = one_m_c * n.x * n.z + sn * n.y;

  res.m[1][0] = one_m_c * n.y * n.x + sn * n.z;
  res.m[1][1] = cs + one_m_c * n.y * n.y;
  res.m[1][2] = one_m_c * n.y * n.z - sn * n.x;

  res.m[2][0] = one_m_c * n.z * n.x - sn * n.y;
  res.m[2][1] = one_m_c * n.z * n.y + sn * n.x;
  res.m[2][2] = cs + one_m_c * n.z * n.z;
  return res;
}

mat4 mat4::boost(const vec3 &boost_velocity) {
  const double inv_c2 = 1.0 / (vec4::c * vec4::c);
  const double beta2 = dot(boost_velocity, boost_velocity) * inv_c2;
  if (beta2 >= 1.0) {
    return identity();
  }
  const double gamma = 1.0 / std::sqrt(1.0 - beta2);

  // Using gamma^2 / (gamma + 1) == (gamma - 1) / beta^2 avoids dividing by
  // zero when boost_velocity is 0.
  const double k = (gamma * gamma / (gamma + 1.0)) * inv_c2;
  const double u[3] = {boost_velocity.x, boost_velocity.y, boost_velocity.z};

  mat4 res = identity();
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      res.m[i][j] += k * u[i] * u[j];
    }
    res.m[i][3] = -gamma * u[i];
    res.m[3][i] = -gamma * u[i] * inv_c2;
  }
  res.m[3][3] = gamma;
  return res;
}

mat4 mat4::operator*(const mat4 &rhs) const {
  mat4 res;
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      double sum = 0.0;
      for (int k = 0; k < 4; ++k) {
        sum += m[i][k] * rhs.m[k][j];
      }
      res.m[i][j] = sum;
    }
  }
  return res;
}

vec4 mat4::operator*(const vec4 &v) const {
  return vec4(
      m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.t,
      m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.t,
      m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.t,
      m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.t);
}

mat4 mat4::inverse() const {
  const double c2 = vec4::c * vec4::c;
  const double inv_c2 = 1.0 / c2;
  mat4 res;
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      res.m[i][j] = m[j][i];
    }
    res.m[i][3] = -m[3][i] * c2;
    res.m[3][i] = -m[i][3] * inv_c2;
  }
  res.m[3][3] = m[3][3];
  return res;
}

vec3 mat4::frameVelocity() const {
  const mat4 inv = inverse();
  return vec3(inv.m[0][3] / inv.m[3][3], inv.m[1][3] / inv.m[3][3],
              inv.m[2][3] / inv.m[3][3]);
}

vec3 transformVelocity(const mat4 &lambda, const vec3 &velocity) {
  const vec4 w_prime = lambda * vec4(velocity.x, velocity.y, velocity.z, 1.0);
  return vec3(w_prime.x / w_prime.t, w_prime.y / w_prime.t,
              w_prime.z / w_prime.t);
}

vec4 lorentzBoost(const vec4 &event, const vec3 &boost_velocity) {
  return mat4::boost(boost_velocity) * event;
}

vec3 boostVelocity(const vec3 &velocity, const vec3 &boost_velocity) {
  return transformVelocity(mat4::boost(boost_velocity), velocity);
}
