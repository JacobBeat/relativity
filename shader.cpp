#include "shader.hpp"
#include <iostream>

namespace {

const char *particleVertexShaderSource =
    "#version 330 core\n"
    "layout(location = 0) in vec3 aPos;\n"
    "layout(location = 1) in vec3 aNormal;\n"
    "uniform vec3 uOffset;\n"
    "uniform mat4 uView;\n"
    "uniform mat4 uProj;\n"
    "out vec3 vWorldPos;\n"
    "out vec3 vNormal;\n"
    "void main() {\n"
    "  vec3 worldPos = aPos + uOffset;\n"
    "  vWorldPos = worldPos;\n"
    "  vNormal = aNormal;\n"
    "  gl_Position = uProj * uView * vec4(worldPos, 1.0);\n"
    "}\n";

const char *particleFragmentShaderSource =
    "#version 330 core\n"
    "in vec3 vWorldPos;\n"
    "in vec3 vNormal;\n"
    "uniform vec3 uColor;\n"
    "uniform vec3 uViewPos;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "  vec3 N = normalize(vNormal);\n"
    "  vec3 L = normalize(vec3(0.4, 0.8, 0.6));\n"
    "  vec3 V = normalize(uViewPos - vWorldPos);\n"
    "  vec3 H = normalize(L + V);\n"
    "  float diff = max(dot(N, L), 0.0);\n"
    "  float spec = pow(max(dot(N, H), 0.0), 32.0);\n"
    "  vec3 color = (0.25 + 0.7 * diff) * uColor + 0.25 * spec * vec3(1.0);\n"
    "  FragColor = vec4(color, 1.0);\n"
    "}\n";

const char *lineVertexShaderSource =
    "#version 330 core\n"
    "layout(location = 0) in vec3 aPos;\n"
    "layout(location = 1) in vec3 aColor;\n"
    "uniform mat4 uView;\n"
    "uniform mat4 uProj;\n"
    "out vec3 vColor;\n"
    "void main() {\n"
    "  vColor = aColor;\n"
    "  gl_Position = uProj * uView * vec4(aPos, 1.0);\n"
    "}\n";

const char *lineFragmentShaderSource =
    "#version 330 core\n"
    "in vec3 vColor;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "  FragColor = vec4(vColor, 1.0);\n"
    "}\n";

GLuint compileProgram(const char *vertSrc, const char *fragSrc,
                      const char *label) {
  GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(vertexShader, 1, &vertSrc, nullptr);
  glCompileShader(vertexShader);
  checkShaderCompile(vertexShader, label);

  GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(fragmentShader, 1, &fragSrc, nullptr);
  glCompileShader(fragmentShader);
  checkShaderCompile(fragmentShader, label);

  GLuint shaderProgram = glCreateProgram();
  glAttachShader(shaderProgram, vertexShader);
  glAttachShader(shaderProgram, fragmentShader);
  glLinkProgram(shaderProgram);
  checkProgramLink(shaderProgram);

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);
  return shaderProgram;
}

} // namespace

void checkShaderCompile(GLuint shader, const char *label) {
  int success = 0;
  char infoLog[512];
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success) {
    glGetShaderInfoLog(shader, 512, nullptr, infoLog);
    std::cerr << "Shader compile error (" << label << "): " << infoLog
              << std::endl;
  }
}

void checkProgramLink(GLuint program) {
  int success = 0;
  char infoLog[512];
  glGetProgramiv(program, GL_LINK_STATUS, &success);
  if (!success) {
    glGetProgramInfoLog(program, 512, nullptr, infoLog);
    std::cerr << "Program link error: " << infoLog << std::endl;
  }
}

GLuint createShaders() {
  return compileProgram(particleVertexShaderSource,
                        particleFragmentShaderSource, "particle");
}

GLuint createLineShaders() {
  return compileProgram(lineVertexShaderSource, lineFragmentShaderSource,
                        "line");
}
