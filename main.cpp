#include "3vec.hpp"
#include "shader.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

constexpr int screen_width = 800;
constexpr int screen_height = 800;
constexpr double pi = 3.14159265358979323846;
constexpr float viewport_size = 20.0f;
constexpr int circle_segments = 50;
constexpr float particle_radius = 0.02f;

class Particle {
public:
  vec2 position = vec2(0.0, 0.0);
  vec2 velocity = vec2(0.0, 0.0);
  double mass = 0.0;
  double time = 0.0; // coordinate time in the current frame

  Particle(double x, double y, double vx, double vy, double mass_)
      : position(x, y), velocity(vx, vy), mass(mass_) {}

  void update(double dt, double frame_time) {
    position += velocity * dt;
    time = frame_time;
  }

  void print() const {
    std::cout << "\033[K" << "Position (" << position.x << "," << position.y
              << ")\n";
    std::cout << "\033[K" << "Velocity (" << velocity.x << "," << velocity.y
              << ")\n";
    std::cout << "\033[K" << "Time " << time << "\n";
  }
};

class Frame {
public:
  std::vector<Particle> initial_particles;
  std::vector<Particle> particles;
  double frame_velocity = 0.0;
  double time = 0.0;
  std::size_t active_frame = 0;

  // Boost from the base (initial) inertial frame by x_velocity along +x.
  // Because each particle transforms to a different coordinate time t',
  // propagate every free particle along its worldline to the common frame
  // time so all drawn positions represent a simultaneous slice.
  // Computing from initial_particles avoids accumulated floating-point drift
  // and the simultaneity-slice collapse caused by repeated back-and-forth
  // boosts (note: if forces/collisions are added later, boost from current
  // worldline histories instead).
  void switchFrame(double x_velocity) {
    const double beta = x_velocity / vec3::c;
    if (std::abs(beta) >= 1.0) {
      return;
    }
    const double gamma = 1.0 / std::sqrt(1.0 - beta * beta);
    const double inv_c2 = 1.0 / (vec3::c * vec3::c);

    frame_velocity = x_velocity;
    for (std::size_t i = 0; i < initial_particles.size(); ++i) {
      const Particle &src = initial_particles[i];
      Particle &dst = particles[i];

      const double new_x = gamma * (src.position.x - x_velocity * src.time);
      const double new_t = gamma * (src.time - (beta / vec3::c) * src.position.x);
      const double denom = 1.0 - (src.velocity.x * x_velocity) * inv_c2;
      const double new_vx = (src.velocity.x - x_velocity) / denom;
      const double new_vy = src.velocity.y / (gamma * denom);

      const double dt_sync = time - new_t;
      dst.velocity = vec2(new_vx, new_vy);
      dst.position =
          vec2(new_x + new_vx * dt_sync, src.position.y + new_vy * dt_sync);
      dst.time = time;
      dst.mass = src.mass;
    }
  }

  void switchToParticle(std::size_t index) {
    if (index >= initial_particles.size()) {
      return;
    }
    active_frame = index;
    switchFrame(initial_particles[index].velocity.x);
  }

  void reset() {
    particles = initial_particles;
    frame_velocity = 0.0;
    time = 0.0;
    active_frame = 0;
  }

  void update(double dt) {
    time += dt;
    for (Particle &p : particles) {
      p.update(dt, time);
    }
  }

  void printInfo() const {
    std::cout << "\033[K" << "Frame: " << active_frame
              << " (v = " << frame_velocity << ", t = " << time << ")\n";
    for (std::size_t i = 0; i < particles.size(); ++i) {
      std::cout << "\033[K" << "Particle: " << i + 1 << "\n";
      particles[i].print();
    }
    std::cout << "\033[" << (1 + 4 * particles.size()) << "A" << std::flush;
  }

  void addParticle(const Particle &p) {
    initial_particles.push_back(p);
    particles.push_back(p);
  }
};

struct AppState {
  Frame sys;
  bool paused = false;
};

int createCircleMesh(unsigned int &VAO, unsigned int &VBO, float radius,
                     int segments);
void framebufferSizeCallback(GLFWwindow *window, int width, int height);
void keyCallback(GLFWwindow *window, int key, int scancode, int action,
                 int mods);

int main() {
  if (!glfwInit()) {
    return -1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  GLFWwindow *window = glfwCreateWindow(screen_width, screen_height,
                                        "Relativity Simulation", nullptr,
                                        nullptr);

  if (!window) {
    glfwTerminate();
    return -1;
  }

  AppState state;
  state.sys.addParticle(Particle(0.0, 0.0, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 1.0, -0.2, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 1.5, -0.5, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 2.0, -0.8, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 2.5, -0.9, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 3.0, -0.99, 0.0, 2.0));
  state.sys.addParticle(Particle(1.0, 0.0, 0.0, 0.2, 2.0));

  glfwSetWindowUserPointer(window, &state);
  glfwSetKeyCallback(window, keyCallback);
  glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);

  glewExperimental = GL_TRUE;
  GLenum glewErr = glewInit();
  // On native Wayland (EGL), Fedora's GLX build of GLEW returns
  // GLEW_ERROR_NO_GLX_DISPLAY (4) after already loading OpenGL entry points.
  if (glewErr != GLEW_OK && glewErr != GLEW_ERROR_NO_GLX_DISPLAY) {
    std::cerr << "Failed to initialize GLEW: " << glewGetErrorString(glewErr)
              << "\n";
    glfwDestroyWindow(window);
    glfwTerminate();
    return -1;
  }
  if (!glCreateShader || !glGenVertexArrays) {
    std::cerr << "OpenGL core functions failed to load (GLEW status: "
              << glewGetErrorString(glewErr) << ")\n";
    glfwDestroyWindow(window);
    glfwTerminate();
    return -1;
  }

  glViewport(0, 0, screen_width, screen_height);

  GLuint shaderProgram = createShaders();
  GLint offsetLoc = glGetUniformLocation(shaderProgram, "uOffset");

  unsigned int circleVAO = 0;
  unsigned int circleVBO = 0;
  int circleVertexCount =
      createCircleMesh(circleVAO, circleVBO, particle_radius, circle_segments);

  double lastFrame = glfwGetTime();

  while (!glfwWindowShouldClose(window)) {
    double currentFrame = glfwGetTime();
    double dt = currentFrame - lastFrame;
    lastFrame = currentFrame;

    if (!state.paused) {
      state.sys.update(dt);
    }

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderProgram);
    glBindVertexArray(circleVAO);
    for (const Particle &p : state.sys.particles) {
      glUniform2f(offsetLoc,
                  static_cast<float>(p.position.x / viewport_size),
                  static_cast<float>(p.position.y / viewport_size));
      glDrawArrays(GL_TRIANGLE_FAN, 0, circleVertexCount);
    }

    state.sys.printInfo();
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glDeleteVertexArrays(1, &circleVAO);
  glDeleteBuffers(1, &circleVBO);
  glDeleteProgram(shaderProgram);
  glfwDestroyWindow(window);
  glfwTerminate();
  return 0;
}

int createCircleMesh(unsigned int &VAO, unsigned int &VBO, float radius,
                     int segments) {
  std::vector<float> vertices;
  vertices.reserve(static_cast<std::size_t>(segments + 2) * 2);

  // Center vertex for triangle fan
  vertices.push_back(0.0f);
  vertices.push_back(0.0f);

  for (int i = 0; i <= segments; ++i) {
    const double angle = 2.0 * pi * i / segments;
    vertices.push_back(radius * static_cast<float>(std::cos(angle)));
    vertices.push_back(radius * static_cast<float>(std::sin(angle)));
  }

  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
               vertices.data(), GL_STATIC_DRAW);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float),
                        static_cast<void *>(nullptr));
  glEnableVertexAttribArray(0);
  glBindVertexArray(0);

  return segments + 2;
}

void framebufferSizeCallback(GLFWwindow * /*window*/, int width, int height) {
  glViewport(0, 0, width, height);
}

void keyCallback(GLFWwindow *window, int key, int /*scancode*/, int action,
                 int /*mods*/) {
  if (action != GLFW_PRESS) {
    return;
  }
  auto *state = static_cast<AppState *>(glfwGetWindowUserPointer(window));
  if (!state) {
    return;
  }

  if (key == GLFW_KEY_ESCAPE) {
    glfwSetWindowShouldClose(window, true);
  } else if (key == GLFW_KEY_SPACE) {
    state->paused = !state->paused;
  } else if (key == GLFW_KEY_R) {
    state->sys.reset();
  } else if (key >= GLFW_KEY_0 && key <= GLFW_KEY_5) {
    state->sys.switchToParticle(static_cast<std::size_t>(key - GLFW_KEY_0));
  }
}
