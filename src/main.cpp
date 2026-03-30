#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <unistd.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#if defined(__linux__)
#include <GLFW/glfw3native.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "core/cpu_sampler.hpp"
#include "core/gl_utils.hpp"
#include "core/mesh.hpp"
#include "visualizers/sphere_visualizer.hpp"

namespace {
const char* kVertexShader = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec3 aColor;

uniform mat4 uMVP;
uniform mat4 uModel;

out vec3 vNormal;
out vec3 vColor;

void main() {
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vColor = aColor;
    gl_Position = uMVP * vec4(aPos, 1.0);
}
)GLSL";

const char* kFragmentShader = R"GLSL(
#version 330 core
in vec3 vNormal;
in vec3 vColor;
out vec4 FragColor;

void main() {
    vec3 n = normalize(vNormal);
    vec3 lightDir = normalize(vec3(1.0, 1.0, 0.5));
    float diff = max(dot(n, lightDir), 0.0);
    vec3 lit = (0.3 + 0.7 * diff) * vColor;
    FragColor = vec4(lit, 1.0);
}
)GLSL";

std::vector<glm::vec3> makeCoreDirections(int coreCount) {
    std::vector<glm::vec3> dirs;
    if (coreCount <= 0) {
        return dirs;
    }

    dirs.reserve(static_cast<size_t>(coreCount));
    for (int i = 0; i < coreCount; ++i) {
        float phi = std::acos(1.0f - 2.0f * (i + 0.5f) / static_cast<float>(coreCount));
        float theta = static_cast<float>(M_PI) * (1.0f + std::sqrt(5.0f)) * i;
        float x = std::sin(phi) * std::cos(theta);
        float y = std::cos(phi);
        float z = std::sin(phi) * std::sin(theta);
        dirs.emplace_back(x, y, z);
    }

    return dirs;
}

std::string parseMode(int argc, char** argv) {
    std::string mode = "sphere";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "sphere") {
            mode = arg;
            continue;
        }

        if (arg.rfind("--mode=", 0) == 0) {
            mode = arg.substr(7);
            continue;
        }

        if (arg == "--list-modes") {
            std::cout << "Available modes: sphere\n";
            std::exit(0);
        }
    }

    return mode;
}

std::string parseSphereMode(int argc, char** argv) {
    std::string smode = "wireframe";
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.rfind("--sphere-mode=", 0) == 0) {
            smode = arg.substr(14);
            break;
        }
    }
    return smode;
}
}  // namespace

int main(int argc, char** argv) {
    std::string mode = parseMode(argc, argv);

    std::unordered_map<std::string, std::function<std::unique_ptr<IVisualizer>()>> registry;
    registry["sphere"] = [] { return std::make_unique<SphereVisualizer>(); };

    auto it = registry.find(mode);
    if (it == registry.end()) {
        std::cerr << "Unknown mode: " << mode << "\n";
        std::cerr << "Use --list-modes to see valid options.\n";
        return 1;
    }

    std::unique_ptr<IVisualizer> visualizer = it->second();
    // parse sphere rendering mode and apply to sphere visualizer
    std::string sphereMode = parseSphereMode(argc, argv);
    if (auto* sv = dynamic_cast<SphereVisualizer*>(visualizer.get())) {
        sv->setMode(sphereMode);
    }

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // parse wallpaper flag early
    bool wallpaper = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--wallpaper") { wallpaper = true; break; }
    }
    if (wallpaper) {
        glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    }

    GLFWwindow* window = glfwCreateWindow(800, 600, "walvis", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return 1;
    }
    if (wallpaper) {
        // size and position to primary monitor
        GLFWmonitor* pm = glfwGetPrimaryMonitor();
        const GLFWvidmode* vm = glfwGetVideoMode(pm);
        if (vm) {
            glfwSetWindowPos(window, 0, 0);
            glfwSetWindowSize(window, vm->width, vm->height);
        }
#if defined(__linux__)
        // attempt to mark window as desktop background (X11 _NET_WM_WINDOW_TYPE_DESKTOP)
        Display* dpy = XOpenDisplay(nullptr);
        if (dpy) {
            Window xwin = (Window)glfwGetX11Window(window);
            Atom net_wm_window_type = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE", False);
            Atom net_wm_window_type_desktop = XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DESKTOP", False);
            Atom prop = net_wm_window_type_desktop;
            XChangeProperty(dpy, xwin, net_wm_window_type, XA_ATOM, 32, PropModeReplace, (unsigned char*)&prop, 1);
            XFlush(dpy);
            XCloseDisplay(dpy);
        }
#endif
    }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    // set polygon mode from sphere mode (wireframe vs solid)
    bool useWire = true;
    if (!parseSphereMode(argc, argv).rfind("wireframe", 0) == 0) useWire = false;
    // better: check sphereMode variable
    useWire = (sphereMode.rfind("wireframe", 0) == 0);
    glPolygonMode(GL_FRONT_AND_BACK, useWire ? GL_LINE : GL_FILL);
    glLineWidth(1.5f);

    Mesh mesh = make_uv_sphere(48, 96);
    std::vector<Vertex> baseVertices = mesh.vertices;
    std::vector<Vertex> dynamicVertices = baseVertices;

    int coreCount = static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN));
    std::vector<glm::vec3> coreDirections = makeCoreDirections(coreCount);

    visualizer->initialize(baseVertices, coreDirections);

    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(dynamicVertices.size() * sizeof(Vertex)),
                 dynamicVertices.data(),
                 GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(unsigned int)),
                 mesh.indices.data(),
                 GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    GLuint vs = compileShader(GL_VERTEX_SHADER, kVertexShader);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    GLuint program = linkProgram(vs, fs);

    CpuSampler cpuSampler(0.1);
    double lastFrameTime = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        int w = 0;
        int h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        double now = glfwGetTime();
        double dt = now - lastFrameTime;
        lastFrameTime = now;

        const std::vector<float>& coreUsage = cpuSampler.update(now, dt);
        visualizer->update(dt, coreUsage, baseVertices, coreDirections, dynamicVertices);

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER,
                        0,
                        static_cast<GLsizeiptr>(dynamicVertices.size() * sizeof(Vertex)),
                        dynamicVertices.data());

        glm::mat4 proj = glm::perspective(glm::radians(45.0f), w > 0 ? static_cast<float>(w) / static_cast<float>(h) : 1.0f, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 3.0f),
                                     glm::vec3(0.0f, 0.0f, 0.0f),
                                     glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::scale(model, glm::vec3(0.6f));
        // brain mode disabled: no extra tilt
        model = glm::rotate(model, static_cast<float>(now) * 0.3f, glm::vec3(0.0f, 1.0f, 0.0f));

        glm::mat4 mvp = proj * view * model;

        glUseProgram(program);
        GLint mvpLoc = glGetUniformLocation(program, "uMVP");
        GLint modelLoc = glGetUniformLocation(program, "uModel");
        glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, &mvp[0][0]);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES,
                       static_cast<GLsizei>(mesh.indices.size()),
                       GL_UNSIGNED_INT,
                       nullptr);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteProgram(program);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteVertexArrays(1, &vao);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
