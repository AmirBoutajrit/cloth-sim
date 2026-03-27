#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <iostream>
#include <vector>

const int W = 800;
const int H = 600;

const int NR = 20;
const int NC = 20;
const float SP = 0.1f;
const float DAMP = 0.99f;
const float GRAV = 1.5f;

struct Node {
    glm::vec3 p, pp;
    bool fixed;
};

struct Link {
    int a, b;
    float len;
};

std::vector<Node> cloth;
std::vector<Link> links;
int grabbed = -1;

glm::vec3 unproject(double mx, double my) {
    float x = (float(mx) / W) * 2.f - 1.f;
    float y = 1.f - (float(my) / H) * 2.f;
    return { x * 2.4f, y * 1.8f, 0.f };
}

void mouseBtn(GLFWwindow* win, int btn, int action, int) {
    if (btn != GLFW_MOUSE_BUTTON_LEFT) return;

    if (action == GLFW_PRESS) {
        double mx, my;
        glfwGetCursorPos(win, &mx, &my);
        auto mp = unproject(mx, my);

        float best = 0.25f;
        grabbed = -1;
        for (int i = 0; i < (int)cloth.size(); i++) {
            float d = glm::length(glm::vec2(cloth[i].p - mp));
            if (d < best) { best = d; grabbed = i; }
        }
    } else {
        grabbed = -1;
    }
}

void init() {
    cloth.clear();
    links.clear();

    for (int r = 0; r < NR; r++) {
        for (int c = 0; c < NC; c++) {
            Node n;
            n.p = { c * SP - (NC * SP) / 2.f, 1.f - r * SP, 0.f };
            n.pp = n.p;
            n.fixed = r == 0 && (c == 0 || c == NC - 1);
            cloth.push_back(n);
        }
    }

    auto id = [](int r, int c){ return r * NC + c; };

    for (int r = 0; r < NR; r++) {
        for (int c = 0; c < NC; c++) {
            if (c+1 < NC) links.push_back({id(r,c), id(r,c+1), SP});
            if (r+1 < NR) links.push_back({id(r,c), id(r+1,c), SP});
            if (r+1 < NR && c+1 < NC) links.push_back({id(r,c), id(r+1,c+1), SP*1.41421f});
            if (r+1 < NR && c-1 >= 0) links.push_back({id(r,c), id(r+1,c-1), SP*1.41421f});
            if (c+2 < NC) links.push_back({id(r,c), id(r,c+2), SP*2.f});
            if (r+2 < NR) links.push_back({id(r,c), id(r+2,c), SP*2.f});
        }
    }
}

void step(float dt, glm::vec3 mp) {
    if (grabbed >= 0) {
        cloth[grabbed].p  = mp;
        cloth[grabbed].pp = mp;
    }

    for (int i = 0; i < (int)cloth.size(); i++) {
        auto& n = cloth[i];
        if (n.fixed || i == grabbed) continue;
        glm::vec3 v = (n.p - n.pp) * DAMP;
        n.pp = n.p;
        n.p += v;
        n.p.y -= GRAV * dt * dt;
    }

    for (int iter = 0; iter < 10; iter++) {
        for (auto& lk : links) {
            auto& a = cloth[lk.a];
            auto& b = cloth[lk.b];
            glm::vec3 d = b.p - a.p;
            float l = glm::length(d);
            if (l < 1e-4f) continue;
            glm::vec3 fix = d * 0.5f * ((l - lk.len) / l);
            if (!a.fixed && lk.a != grabbed) a.p += fix;
            if (!b.fixed && lk.b != grabbed) b.p -= fix;
        }
    }

    for (auto& n : cloth) {
        if (n.p.y < -1.2f) { n.p.y = -1.2f; n.pp.y = -1.2f; }
    }
}

void draw() {
    glColor3f(0.6f, 0.8f, 1.f);
    glLineWidth(1.f);
    for (auto& lk : links) {
        auto& a = cloth[lk.a]; auto& b = cloth[lk.b];
        glBegin(GL_LINES);
            glVertex3f(a.p.x, a.p.y, a.p.z);
            glVertex3f(b.p.x, b.p.y, b.p.z);
        glEnd();
    }

    glPointSize(8.f);
    glBegin(GL_POINTS);
    for (int i = 0; i < (int)cloth.size(); i++) {
        if (i == grabbed)         glColor3f(1, 1, 0);
        else if (cloth[i].fixed)  glColor3f(1, .3f, .3f);
        else continue;
        glVertex3f(cloth[i].p.x, cloth[i].p.y, cloth[i].p.z);
    }
    glEnd();
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);

    auto win = glfwCreateWindow(W, H, "cloth", nullptr, nullptr);
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    glfwSetMouseButtonCallback(win, mouseBtn);

    init();

    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glFrustum(-0.8f, 0.8f, -0.6f, 0.6f, 1.f, 100.f);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glTranslatef(0, 0, -3.f);

    while (!glfwWindowShouldClose(win)) {
        double mx, my;
        glfwGetCursorPos(win, &mx, &my);
        step(1.f/60.f, unproject(mx, my));

        glClearColor(.1f, .1f, .1f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        draw();

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwTerminate();
}
