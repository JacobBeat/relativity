#include "3vec.hpp"

vec2::vec2(double x_, double y_) : x(x_), y(y_) {}
vec3::vec3(double x_, double y_, double t_) : x(x_), y(y_), t(t_) {}

double dot(const vec2 &v1, const vec2 &v2) {
  return (v1.x * v2.x) + (v1.y * v2.y);
}
double dot(const vec3 &v1, const vec3 &v2) {
  return (vec3::c * vec3::c * v1.t * v2.t) - (v1.x * v2.x) - (v1.y * v2.y);
}

double vec2::lensq() const { return dot(*this, *this); }
double vec3::lensq() const { return dot(*this, *this); }
