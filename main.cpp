#include "4vec.hpp"
#include "camera.hpp"
#include "shader.hpp"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

constexpr int screen_width = 800;
constexpr int screen_height = 800;
constexpr double pi = 3.14159265358979323846;
constexpr float particle_radius = 0.2f;
constexpr int sphere_stacks = 16;
constexpr int sphere_sectors = 24;

class Particle {
public:
  vec3 position = vec3(0.0, 0.0, 0.0);
  vec3 velocity = vec3(0.0, 0.0, 0.0);
  double mass = 0.0;
  double time = 0.0; // coordinate time in the current frame

  Particle(double x, double y, double z, double vx, double vy, double vz,
           double mass_)
      : position(x, y, z), velocity(vx, vy, vz), mass(mass_) {}

  void update(double dt, double frame_time) {
    position += velocity * dt;
    time = frame_time;
  }

  void print() const {
    std::cout << "\033[K" << "Position (" << position.x << "," << position.y
              << "," << position.z << ")\n";
    std::cout << "\033[K" << "Velocity (" << velocity.x << "," << velocity.y
              << "," << velocity.z << ")\n";
    std::cout << "\033[K" << "Time " << time << "\n";
  }
};

class Frame {
public:
  std::vector<Particle> initial_particles;
  std::vector<Particle> particles;
  std::size_t base_particle_count = 0;
  mat4 transform = mat4::identity();
  vec3 frame_velocity = vec3(0.0, 0.0, 0.0);
  double time = 0.0;
  std::size_t active_frame = 0;

  // Apply any general homogeneous Lorentz transformation Lambda in O(1, 3)
  // (arbitrary composition of rotations and boosts) from the base inertial
  // frame. Because each particle transforms to a different coordinate time t',
  // propagate every free particle along its worldline to the common frame
  // time so all drawn positions represent a simultaneous slice.
  // Computing from initial_particles avoids accumulated floating-point drift
  // and the simultaneity-slice collapse caused by repeated back-and-forth
  // boosts (note: if forces/collisions are added later, boost from current
  // worldline histories instead).
  void applyTransform(const mat4 &lambda) {
    transform = lambda;
    frame_velocity = transform.frameVelocity();
    for (std::size_t i = 0; i < initial_particles.size(); ++i) {
      const Particle &src = initial_particles[i];
      Particle &dst = particles[i];

      const vec4 event(src.position.x, src.position.y, src.position.z,
                       src.time);
      const vec4 transformed = transform * event;
      const vec3 new_v = transformVelocity(transform, src.velocity);

      const double dt_sync = time - transformed.t;
      dst.velocity = new_v;
      dst.position =
          vec3(transformed.x, transformed.y, transformed.z) + new_v * dt_sync;
      dst.time = time;
      dst.mass = src.mass;
    }
  }

  // Compose an additional Lorentz transformation on top of the current frame.
  void composeTransform(const mat4 &step) { applyTransform(step * transform); }

  void rotateFrame(const vec3 &axis, double angle_rad) {
    composeTransform(mat4::rotation(axis, angle_rad));
  }

  void boostFrame(const vec3 &boost_velocity) {
    const double beta2 = boost_velocity.lensq() / (vec4::c * vec4::c);
    if (beta2 >= 1.0) {
      return;
    }
    composeTransform(mat4::boost(boost_velocity));
  }

  void switchFrame(const vec3 &boost_velocity) {
    const double beta2 = boost_velocity.lensq() / (vec4::c * vec4::c);
    if (beta2 >= 1.0) {
      return;
    }
    applyTransform(mat4::boost(boost_velocity));
  }

  void switchToParticle(std::size_t index) {
    if (index >= initial_particles.size()) {
      return;
    }
    active_frame = index;
    switchFrame(initial_particles[index].velocity);
  }

  void cycleParticle(int delta) {
    const std::size_t count = initial_particles.size();
    if (count == 0) {
      return;
    }
    const std::size_t step = static_cast<std::size_t>(
        (delta % static_cast<int>(count)) + static_cast<int>(count));
    switchToParticle((active_frame + step) % count);
  }

  // Spawn a particle at the current frame's origin (0, 0, 0) at the current
  // frame time moving at frame_velocity (must satisfy |v| < c).
  bool spawnParticle(const vec3 &vel_in_current_frame, double mass = 2.0) {
    if (vel_in_current_frame.lensq() >= vec4::c * vec4::c) {
      return false;
    }
    const mat4 inv = transform.inverse();
    const vec4 base_event = inv * vec4(0.0, 0.0, 0.0, time);
    const vec3 base_vel = transformVelocity(inv, vel_in_current_frame);

    Particle p(base_event.x, base_event.y, base_event.z, base_vel.x, base_vel.y,
               base_vel.z, mass);
    p.time = base_event.t;
    initial_particles.push_back(p);
    particles.push_back(p);
    applyTransform(transform);
    return true;
  }

  void markBaseParticles() { base_particle_count = initial_particles.size(); }

  void reset() {
    if (initial_particles.size() > base_particle_count) {
      initial_particles.erase(
          initial_particles.begin() +
              static_cast<std::ptrdiff_t>(base_particle_count),
          initial_particles.end());
    }
    particles = initial_particles;
    transform = mat4::identity();
    frame_velocity = vec3(0.0, 0.0, 0.0);
    time = 0.0;
    active_frame = 0;
  }

  void update(double dt) {
    time += dt;
    for (Particle &p : particles) {
      p.update(dt, time);
    }
  }

  void printInfo(const Camera &camera, const std::string &status) const {
    std::cout << "\033[K" << "Frame: " << active_frame << "/"
              << particles.size() << " (v = (" << frame_velocity.x << ", "
              << frame_velocity.y << ", " << frame_velocity.z
              << "), t = " << time << ")";
    if (!status.empty()) {
      std::cout << " | " << status;
    }
    std::cout << "\n";
    std::cout << "\033[K" << "Camera: (" << camera.position.x << ", "
              << camera.position.y << ", " << camera.position.z
              << ") yaw=" << camera.yawDeg << " pitch=" << camera.pitchDeg
              << " fov=" << camera.fovDeg << "\n";
    for (std::size_t i = 0; i < particles.size(); ++i) {
      std::cout << "\033[K" << "Particle: " << i + 1 << "\n";
      particles[i].print();
    }
    // Clear any leftover lines (e.g. after reset deletes created particles).
    std::cout << "\033[J\033[" << (2 + 4 * particles.size()) << "A"
              << std::flush;
  }

  void addParticle(const Particle &p) {
    initial_particles.push_back(p);
    particles.push_back(p);
  }
};

struct AppState {
  Frame sys;
  Camera camera;
  bool paused = false;
  bool spawnRequested = false;
  bool dragging = false;
  double lastMouseX = 0.0;
  double lastMouseY = 0.0;
  int fbWidth = screen_width;
  int fbHeight = screen_height;
  std::string status;
};

int createSphereMesh(unsigned int &VAO, unsigned int &VBO, unsigned int &EBO,
                     float radius, int stacks, int sectors);
int createGridAndAxesMesh(unsigned int &VAO, unsigned int &VBO);
void promptSpawnParticle(AppState &state);
void processCameraInput(GLFWwindow *window, Camera &camera, double dt);
void framebufferSizeCallback(GLFWwindow *window, int width, int height);
void keyCallback(GLFWwindow *window, int key, int scancode, int action,
                 int mods);
void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);
void cursorPosCallback(GLFWwindow *window, double xpos, double ypos);
void scrollCallback(GLFWwindow *window, double xoffset, double yoffset);

int main() {
  if (!glfwInit()) {
    return -1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  GLFWwindow *window = glfwCreateWindow(
      screen_width, screen_height, "Relativity Simulation", nullptr, nullptr);

  if (!window) {
    glfwTerminate();
    return -1;
  }

  AppState state;
  state.sys.addParticle(Particle(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 1.0, 0.0, -0.2, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 1.5, 0.0, -0.5, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 2.0, 0.0, -0.8, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 2.5, 0.0, -0.9, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 3.0, 0.0, -0.99, 0.0, 0.0, 2.0));
  state.sys.addParticle(Particle(1.0, 0.0, 0.0, 0.0, 0.2, 0.0, 2.0));
  state.sys.addParticle(Particle(0.0, 0.0, 1.0, 0.3, 0.2, -0.5, 2.0));
  state.sys.markBaseParticles();

  glfwSetWindowUserPointer(window, &state);
  glfwSetKeyCallback(window, keyCallback);
  glfwSetMouseButtonCallback(window, mouseButtonCallback);
  glfwSetCursorPosCallback(window, cursorPosCallback);
  glfwSetScrollCallback(window, scrollCallback);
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

  glfwGetFramebufferSize(window, &state.fbWidth, &state.fbHeight);
  glViewport(0, 0, state.fbWidth, state.fbHeight);
  glEnable(GL_DEPTH_TEST);

  GLuint particleShader = createShaders();
  GLint pOffsetLoc = glGetUniformLocation(particleShader, "uOffset");
  GLint pViewLoc = glGetUniformLocation(particleShader, "uView");
  GLint pProjLoc = glGetUniformLocation(particleShader, "uProj");
  GLint pColorLoc = glGetUniformLocation(particleShader, "uColor");
  GLint pViewPosLoc = glGetUniformLocation(particleShader, "uViewPos");

  GLuint lineShader = createLineShaders();
  GLint lViewLoc = glGetUniformLocation(lineShader, "uView");
  GLint lProjLoc = glGetUniformLocation(lineShader, "uProj");

  unsigned int sphereVAO = 0;
  unsigned int sphereVBO = 0;
  unsigned int sphereEBO = 0;
  int sphereIndexCount =
      createSphereMesh(sphereVAO, sphereVBO, sphereEBO, particle_radius,
                       sphere_stacks, sphere_sectors);

  unsigned int gridVAO = 0;
  unsigned int gridVBO = 0;
  int gridVertexCount = createGridAndAxesMesh(gridVAO, gridVBO);

  double lastFrame = glfwGetTime();

  while (!glfwWindowShouldClose(window)) {
    if (state.spawnRequested) {
      state.spawnRequested = false;
      promptSpawnParticle(state);
      lastFrame = glfwGetTime();
    }

    double currentFrame = glfwGetTime();
    double dt = currentFrame - lastFrame;
    lastFrame = currentFrame;

    processCameraInput(window, state.camera, dt);
    if (!state.paused) {
      state.sys.update(dt);
    }

    const float aspect = (state.fbHeight > 0)
                             ? static_cast<float>(state.fbWidth) /
                                   static_cast<float>(state.fbHeight)
                             : 1.0f;
    const Mat4f view = state.camera.getViewMatrix();
    const Mat4f proj = state.camera.getProjectionMatrix(aspect);

    glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Draw reference floor grid and RGB coordinate axes
    glUseProgram(lineShader);
    glUniformMatrix4fv(lViewLoc, 1, GL_FALSE, view.data());
    glUniformMatrix4fv(lProjLoc, 1, GL_FALSE, proj.data());
    glBindVertexArray(gridVAO);
    glDrawArrays(GL_LINES, 0, gridVertexCount);

    // Draw particles as lit 3D spheres
    glUseProgram(particleShader);
    glUniformMatrix4fv(pViewLoc, 1, GL_FALSE, view.data());
    glUniformMatrix4fv(pProjLoc, 1, GL_FALSE, proj.data());
    glUniform3f(pViewPosLoc, state.camera.position.x, state.camera.position.y,
                state.camera.position.z);
    glBindVertexArray(sphereVAO);
    for (std::size_t i = 0; i < state.sys.particles.size(); ++i) {
      const Particle &p = state.sys.particles[i];
      if (i == state.sys.active_frame) {
        glUniform3f(pColorLoc, 1.0f, 0.78f, 0.30f);
      } else {
        glUniform3f(pColorLoc, 0.78f, 0.88f, 1.0f);
      }
      glUniform3f(pOffsetLoc, static_cast<float>(p.position.x),
                  static_cast<float>(p.position.y),
                  static_cast<float>(p.position.z));
      glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, nullptr);
    }

    state.sys.printInfo(state.camera, state.status);
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glDeleteVertexArrays(1, &sphereVAO);
  glDeleteBuffers(1, &sphereVBO);
  glDeleteBuffers(1, &sphereEBO);
  glDeleteVertexArrays(1, &gridVAO);
  glDeleteBuffers(1, &gridVBO);
  glDeleteProgram(particleShader);
  glDeleteProgram(lineShader);
  glfwDestroyWindow(window);
  glfwTerminate();
  return 0;
}

int createSphereMesh(unsigned int &VAO, unsigned int &VBO, unsigned int &EBO,
                     float radius, int stacks, int sectors) {
  std::vector<float> vertices;
  vertices.reserve(static_cast<std::size_t>(stacks + 1) *
                   static_cast<std::size_t>(sectors + 1) * 6);

  for (int i = 0; i <= stacks; ++i) {
    const double stackAngle = pi * 0.5 - pi * i / stacks;
    const double cosStack = std::cos(stackAngle);
    const double ny = std::sin(stackAngle);

    for (int j = 0; j <= sectors; ++j) {
      const double sectorAngle = 2.0 * pi * j / sectors;
      const double nx = cosStack * std::cos(sectorAngle);
      const double nz = -cosStack * std::sin(sectorAngle);

      const float fnx = static_cast<float>(nx);
      const float fny = static_cast<float>(ny);
      const float fnz = static_cast<float>(nz);

      vertices.push_back(radius * fnx);
      vertices.push_back(radius * fny);
      vertices.push_back(radius * fnz);
      vertices.push_back(fnx);
      vertices.push_back(fny);
      vertices.push_back(fnz);
    }
  }

  std::vector<unsigned int> indices;
  indices.reserve(static_cast<std::size_t>(stacks) *
                  static_cast<std::size_t>(sectors) * 6);

  for (int i = 0; i < stacks; ++i) {
    unsigned int k1 = static_cast<unsigned int>(i * (sectors + 1));
    unsigned int k2 = k1 + static_cast<unsigned int>(sectors + 1);

    for (int j = 0; j < sectors; ++j, ++k1, ++k2) {
      if (i != 0) {
        indices.push_back(k1);
        indices.push_back(k2);
        indices.push_back(k1 + 1);
      }
      if (i != stacks - 1) {
        indices.push_back(k1 + 1);
        indices.push_back(k2);
        indices.push_back(k2 + 1);
      }
    }
  }

  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
               vertices.data(), GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
               indices.data(), GL_STATIC_DRAW);

  constexpr GLsizei stride = 6 * sizeof(float);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                        static_cast<void *>(nullptr));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<void *>(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glBindVertexArray(0);

  return static_cast<int>(indices.size());
}

int createGridAndAxesMesh(unsigned int &VAO, unsigned int &VBO) {
  std::vector<float> vertices;
  auto pushVertex = [&vertices](float x, float y, float z, float r, float g,
                                float b) {
    vertices.push_back(x);
    vertices.push_back(y);
    vertices.push_back(z);
    vertices.push_back(r);
    vertices.push_back(g);
    vertices.push_back(b);
  };

  constexpr float gridExtent = 20.0f;
  constexpr float gridStep = 2.0f;
  constexpr float gr = 0.25f;
  constexpr float gg = 0.27f;
  constexpr float gb = 0.32f;

  for (float v = -gridExtent; v <= gridExtent; v += gridStep) {
    pushVertex(v, 0.0f, -gridExtent, gr, gg, gb);
    pushVertex(v, 0.0f, gridExtent, gr, gg, gb);
    pushVertex(-gridExtent, 0.0f, v, gr, gg, gb);
    pushVertex(gridExtent, 0.0f, v, gr, gg, gb);
  }

  // Lift horizontal axes slightly above y=0 to avoid z-fighting with the grid.
  constexpr float axisLen = 10.0f;
  constexpr float axisLift = 0.01f;
  // +X (red)
  pushVertex(0.0f, axisLift, 0.0f, 0.9f, 0.25f, 0.25f);
  pushVertex(axisLen, axisLift, 0.0f, 0.9f, 0.25f, 0.25f);
  // +Y (green)
  pushVertex(0.0f, 0.0f, 0.0f, 0.25f, 0.9f, 0.25f);
  pushVertex(0.0f, axisLen, 0.0f, 0.25f, 0.9f, 0.25f);
  // +Z (blue)
  pushVertex(0.0f, axisLift, 0.0f, 0.25f, 0.45f, 0.95f);
  pushVertex(0.0f, axisLift, axisLen, 0.25f, 0.45f, 0.95f);

  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(vertices.size() * sizeof(float)),
               vertices.data(), GL_STATIC_DRAW);

  constexpr GLsizei stride = 6 * sizeof(float);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                        static_cast<void *>(nullptr));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<void *>(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glBindVertexArray(0);

  return static_cast<int>(vertices.size() / 6);
}

void promptSpawnParticle(AppState &state) {
  std::cout << "\033[JEnter new particle velocity (vx vy vz, |v| < " << vec4::c
            << "): " << std::flush;

  double vx = 0.0;
  double vy = 0.0;
  double vz = 0.0;
  if (!(std::cin >> vx >> vy >> vz)) {
    if (std::cin.eof()) {
      state.status = "Spawn cancelled (stdin closed)";
      return;
    }
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    state.status = "Spawn cancelled (invalid input)";
  } else {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (state.sys.spawnParticle(vec3(vx, vy, vz))) {
      state.status = "Added particle (frame " +
                     std::to_string(state.sys.particles.size() - 1) + ")";
    } else {
      state.status = "Rejected particle (|v| must be < c)";
    }
  }
  // Overwrite the prompt line on the next info redraw.
  std::cout << "\033[1A\033[J" << std::flush;
}

void processCameraInput(GLFWwindow *window, Camera &camera, double dt) {
  const float velocity = camera.moveSpeed * static_cast<float>(dt);
  const Vec3f front = camera.getFront();
  const Vec3f right = camera.getRight();

  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
    camera.position += front * velocity;
  }
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
    camera.position -= front * velocity;
  }
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
    camera.position -= right * velocity;
  }
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
    camera.position += right * velocity;
  }
  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
    camera.position += Camera::world_up * velocity;
  }
  if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
    camera.position -= Camera::world_up * velocity;
  }
}

void framebufferSizeCallback(GLFWwindow *window, int width, int height) {
  auto *state = static_cast<AppState *>(glfwGetWindowUserPointer(window));
  if (state) {
    state->fbWidth = width;
    state->fbHeight = height;
  }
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

  constexpr double rotStep = pi / 12.0; // 15 degrees per press
  if (key == GLFW_KEY_ESCAPE) {
    glfwSetWindowShouldClose(window, true);
  } else if (key == GLFW_KEY_SPACE) {
    state->paused = !state->paused;
  } else if (key == GLFW_KEY_R) {
    state->sys.reset();
    state->status = "Reset to initial particles";
  } else if (key == GLFW_KEY_N) {
    state->spawnRequested = true;
  } else if (key == GLFW_KEY_C) {
    state->camera.reset();
  } else if (key == GLFW_KEY_RIGHT || key == GLFW_KEY_UP) {
    state->sys.cycleParticle(1);
  } else if (key == GLFW_KEY_LEFT || key == GLFW_KEY_DOWN) {
    state->sys.cycleParticle(-1);
  } else if (key == GLFW_KEY_I) {
    state->sys.rotateFrame(vec3(1.0, 0.0, 0.0), rotStep);
  } else if (key == GLFW_KEY_K) {
    state->sys.rotateFrame(vec3(1.0, 0.0, 0.0), -rotStep);
  } else if (key == GLFW_KEY_J) {
    state->sys.rotateFrame(vec3(0.0, 1.0, 0.0), rotStep);
  } else if (key == GLFW_KEY_L) {
    state->sys.rotateFrame(vec3(0.0, 1.0, 0.0), -rotStep);
  } else if (key == GLFW_KEY_U) {
    state->sys.rotateFrame(vec3(0.0, 0.0, 1.0), rotStep);
  } else if (key == GLFW_KEY_O) {
    state->sys.rotateFrame(vec3(0.0, 0.0, 1.0), -rotStep);
  } else if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) {
    state->sys.switchToParticle(static_cast<std::size_t>(key - GLFW_KEY_0));
  }
}

void mouseButtonCallback(GLFWwindow *window, int button, int action,
                         int /*mods*/) {
  if (button != GLFW_MOUSE_BUTTON_LEFT && button != GLFW_MOUSE_BUTTON_RIGHT) {
    return;
  }
  auto *state = static_cast<AppState *>(glfwGetWindowUserPointer(window));
  if (!state) {
    return;
  }
  if (action == GLFW_PRESS) {
    state->dragging = true;
    glfwGetCursorPos(window, &state->lastMouseX, &state->lastMouseY);
  } else if (action == GLFW_RELEASE) {
    state->dragging = false;
  }
}

void cursorPosCallback(GLFWwindow *window, double xpos, double ypos) {
  auto *state = static_cast<AppState *>(glfwGetWindowUserPointer(window));
  if (!state || !state->dragging) {
    return;
  }
  const float dx = static_cast<float>(xpos - state->lastMouseX);
  const float dy = static_cast<float>(ypos - state->lastMouseY);
  state->lastMouseX = xpos;
  state->lastMouseY = ypos;
  state->camera.rotate(dx, dy);
}

void scrollCallback(GLFWwindow *window, double /*xoffset*/, double yoffset) {
  auto *state = static_cast<AppState *>(glfwGetWindowUserPointer(window));
  if (!state) {
    return;
  }
  state->camera.zoom(static_cast<float>(yoffset));
}
