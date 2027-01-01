#include "naval/world.hpp"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace {

constexpr float kPi = 3.14159265358979323846f;

struct Camera {
  float yaw = 35.0f;
  float pitch = 28.0f;
  float distance = 95.0f;
};

struct Splash {
  naval::Vec3 position;
  float age = 0;
};

bool keyDown(GLFWwindow* window, int key) {
  return glfwGetKey(window, key) == GLFW_PRESS;
}

void drawOcean(const naval::World& world) {
  constexpr float extent = 100.0f;
  constexpr float step = 5.0f;
  const naval::Environment& environment = world.environment();

  glBegin(GL_TRIANGLES);
  for (float x = -extent; x < extent; x += step) {
    for (float z = -extent; z < extent; z += step) {
      const float h00 = environment.waveHeight({x, 0, z});
      const float h10 = environment.waveHeight({x + step, 0, z});
      const float h01 = environment.waveHeight({x, 0, z + step});
      const float h11 = environment.waveHeight({x + step, 0, z + step});

      const auto vertex = [&](float px, float pz, float height) {
        const float foam = std::max(0.0f, height - 0.24f) * 1.8f;
        glColor3f(0.035f + foam * 0.65f, 0.22f + foam * 0.65f, 0.34f + foam * 0.55f);
        glVertex3f(px, height, pz);
      };

      vertex(x, z, h00);
      vertex(x + step, z, h10);
      vertex(x + step, z + step, h11);
      vertex(x, z, h00);
      vertex(x + step, z + step, h11);
      vertex(x, z + step, h01);
    }
  }
  glEnd();
}

void drawBox(naval::Vec3 center, naval::Vec3 right, naval::Vec3 up, naval::Vec3 forward,
             naval::Vec3 halfSize) {
  naval::Vec3 corners[8];
  for (int i = 0; i < 8; ++i) {
    const float sx = (i & 1) ? 1.0f : -1.0f;
    const float sy = (i & 2) ? 1.0f : -1.0f;
    const float sz = (i & 4) ? 1.0f : -1.0f;
    corners[i] = center + right * (halfSize.x * sx) + up * (halfSize.y * sy) + forward * (halfSize.z * sz);
  }

  constexpr int indices[36] = {
      0, 1, 2, 2, 1, 3, 4, 6, 5, 5, 6, 7, 0, 4, 1, 1, 4, 5,
      2, 3, 6, 6, 3, 7, 0, 2, 4, 4, 2, 6, 1, 5, 3, 3, 5, 7,
  };

  glBegin(GL_TRIANGLES);
  for (int index : indices) {
    glVertex3f(corners[index].x, corners[index].y, corners[index].z);
  }
  glEnd();
}

void drawShip(const naval::Ship& ship, int index) {
  const naval::Vec3 right = naval::rotate(ship.orientation, {1, 0, 0});
  const naval::Vec3 up = naval::rotate(ship.orientation, {0, 1, 0});
  const naval::Vec3 forward = naval::rotate(ship.orientation, {0, 0, 1});
  const std::array<std::array<float, 3>, naval::kShipCount> colors = {{
      {0.88f, 0.24f, 0.16f},
      {0.16f, 0.48f, 0.88f},
      {0.92f, 0.72f, 0.16f},
      {0.55f, 0.28f, 0.78f},
  }};

  glColor3fv(colors[index].data());
  drawBox(ship.position, right, up, forward, {1.6f, 0.65f, 3.8f});
  glColor3f(0.82f, 0.84f, 0.80f);
  drawBox(ship.position + up * 0.85f + forward * 0.4f, right, up, forward, {0.9f, 0.45f, 1.4f});
  glColor3f(0.12f, 0.13f, 0.14f);
  drawBox(ship.position + up * 0.8f + forward * 4.1f, right, up, forward, {0.18f, 0.18f, 1.25f});
}

void drawWorld(const naval::World& world, const std::vector<Splash>& splashes) {
  drawOcean(world);

  for (int i = 0; i < naval::kShipCount; ++i) {
    drawShip(world.ships()[i], i);
  }

  for (const naval::Debris& piece : world.debris()) {
    const naval::Vec3 right = naval::rotate(piece.orientation, {1, 0, 0});
    const naval::Vec3 up = naval::rotate(piece.orientation, {0, 1, 0});
    const naval::Vec3 forward = naval::rotate(piece.orientation, {0, 0, 1});
    glColor3f(0.38f, 0.24f, 0.12f);
    drawBox(piece.position, right, up, forward, {piece.radius, piece.radius * 0.35f, piece.radius * 0.8f});
  }

  glPointSize(7.0f);
  glColor3f(1.0f, 0.78f, 0.20f);
  glBegin(GL_POINTS);
  for (const naval::Projectile& projectile : world.projectiles()) {
    glVertex3f(projectile.position.x, projectile.position.y, projectile.position.z);
  }
  glEnd();

  for (const Splash& splash : splashes) {
    const float fade = std::max(0.0f, 1.0f - splash.age / 1.2f);
    glPointSize(4.0f + 14.0f * fade);
    glColor3f(0.65f + 0.35f * fade, 0.82f + 0.18f * fade, 0.95f);
    glBegin(GL_POINTS);
    glVertex3f(splash.position.x, splash.position.y + 0.2f, splash.position.z);
    glEnd();
  }
}

void setupCamera(int width, int height, const Camera& camera) {
  const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
  const float nearPlane = 1.0f;
  const float top = nearPlane * 0.7f;
  const float right = top * aspect;

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glFrustum(-right, right, -top, top, nearPlane, 600.0);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glTranslatef(0.0f, 0.0f, -camera.distance);
  glRotatef(camera.pitch, 1.0f, 0.0f, 0.0f);
  glRotatef(camera.yaw, 0.0f, 1.0f, 0.0f);
}

}

int main() {
  if (!glfwInit()) {
    return EXIT_FAILURE;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

  GLFWwindow* window = glfwCreateWindow(1280, 720, "Naval Combat - Prototype", nullptr, nullptr);
  if (!window) {
    glfwTerminate();
    return EXIT_FAILURE;
  }

  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);
  glEnable(GL_DEPTH_TEST);

  naval::World world;
  Camera camera;
  std::vector<Splash> splashes;
  std::array<naval::Input, naval::kShipCount> inputs = {};
  double previousTime = glfwGetTime();
  double accumulator = 0;

  while (!glfwWindowShouldClose(window)) {
    if (keyDown(window, GLFW_KEY_ESCAPE)) {
      glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if (keyDown(window, GLFW_KEY_LEFT)) {
      camera.yaw -= 1.2f;
    }
    if (keyDown(window, GLFW_KEY_RIGHT)) {
      camera.yaw += 1.2f;
    }
    if (keyDown(window, GLFW_KEY_UP)) {
      camera.pitch = std::min(75.0f, camera.pitch + 0.8f);
    }
    if (keyDown(window, GLFW_KEY_DOWN)) {
      camera.pitch = std::max(5.0f, camera.pitch - 0.8f);
    }
    if (keyDown(window, GLFW_KEY_EQUAL)) {
      camera.distance = std::max(35.0f, camera.distance - 0.5f);
    }
    if (keyDown(window, GLFW_KEY_MINUS)) {
      camera.distance = std::min(180.0f, camera.distance + 0.5f);
    }

    inputs[0].thrust = (keyDown(window, GLFW_KEY_W) ? 1.0f : 0.0f) -
                       (keyDown(window, GLFW_KEY_S) ? 1.0f : 0.0f);
    inputs[0].rudder = (keyDown(window, GLFW_KEY_A) ? 1.0f : 0.0f) -
                       (keyDown(window, GLFW_KEY_D) ? 1.0f : 0.0f);
    inputs[0].fire = keyDown(window, GLFW_KEY_SPACE);

    for (int i = 1; i < naval::kShipCount; ++i) {
      inputs[i].thrust = 0.45f;
      inputs[i].rudder = 0.25f * std::sin(static_cast<float>(world.tick()) * 0.002f + static_cast<float>(i));
      inputs[i].fire = world.tick() % (960 + i * 120) == static_cast<unsigned>(i * 30);
    }

    const double now = glfwGetTime();
    const double frameTime = std::min(0.1, now - previousTime);
    accumulator += frameTime;
    previousTime = now;

    while (accumulator >= naval::kFixedDt) {
      world.step(inputs);
      for (const naval::Event& event : world.events()) {
        if (event.type == naval::EventType::Splash) {
          splashes.push_back({event.position, 0.0f});
        }
      }
      accumulator -= naval::kFixedDt;
    }

    for (Splash& splash : splashes) {
      splash.age += static_cast<float>(frameTime);
    }
    splashes.erase(std::remove_if(splashes.begin(), splashes.end(),
                                  [](const Splash& splash) { return splash.age > 1.2f; }),
                   splashes.end());

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);
    glClearColor(0.32f, 0.55f, 0.72f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    setupCamera(width, height, camera);
    drawWorld(world, splashes);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwDestroyWindow(window);
  glfwTerminate();
  return EXIT_SUCCESS;
}
