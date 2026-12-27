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

vec4 lorentzBoost(const vec4 &event, const vec3 &boost_velocity) {
  const double inv_c2 = 1.0 / (vec4::c * vec4::c);
  const double beta2 = dot(boost_velocity, boost_velocity) * inv_c2;
  const double gamma = 1.0 / std::sqrt(1.0 - beta2);

  const vec3 r(event.x, event.y, event.z);
  const double u_dot_r = dot(boost_velocity, r);

  // Using gamma^2 / (gamma + 1) == (gamma - 1) / beta^2 avoids dividing by
  // zero when boost_velocity is 0.
  const double factor = (gamma * gamma / (gamma + 1.0)) * u_dot_r * inv_c2;
  const vec3 r_prime = r + boost_velocity * factor - boost_velocity * (gamma * event.t);
  const double t_prime = gamma * (event.t - u_dot_r * inv_c2);

  return vec4(r_prime.x, r_prime.y, r_prime.z, t_prime);
}

vec3 boostVelocity(const vec3 &velocity, const vec3 &boost_velocity) {
  const double inv_c2 = 1.0 / (vec4::c * vec4::c);
  const double beta2 = dot(boost_velocity, boost_velocity) * inv_c2;
  const double gamma = 1.0 / std::sqrt(1.0 - beta2);

  const double u_dot_v = dot(boost_velocity, velocity);
  const double denom = 1.0 - u_dot_v * inv_c2;
  const double factor = (gamma / (gamma + 1.0)) * u_dot_v * inv_c2;

  return (velocity / gamma - boost_velocity + boost_velocity * factor) / denom;
}
