#include <GL/freeglut.h>
#include "../common/lab_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

const float kPi = 3.14159265358979323846f;
const float kCameraZ = 3.4f;
const float kBaseColor[3] = {0.20f, 0.56f, 0.92f};

struct Vec3 {
    float x, y, z;

    Vec3 operator+(const Vec3& rhs) const {
        return Vec3{x + rhs.x, y + rhs.y, z + rhs.z};
    }
    Vec3 operator-(const Vec3& rhs) const {
        return Vec3{x - rhs.x, y - rhs.y, z - rhs.z};
    }
    Vec3 operator*(float s) const {
        return Vec3{x * s, y * s, z * s};
    }
};

struct Color {
    float r, g, b;
};

struct Vertex {
    Vec3 position;
    Vec3 normal;
};

struct ScreenVertex {
    float x, y;
    float inverseZ;
    Vec3 normal;
    Color color;
};

enum ShadingMode {
    FLAT_LAMBERT = 1,
    GOURAUD = 2,
    TESSELLATED_PHONG = 3
};

int g_width = 800;
int g_height = 700;
int g_mode = TESSELLATED_PHONG;
float g_rotateX = -18.0f;
float g_rotateY = 25.0f;
std::vector<float> g_depth;
std::vector<unsigned char> g_pixels;

Vec3 operator*(float s, const Vec3& v) {
    return v * s;
}

// Dot product is the diffuse-light and view-angle primitive used by the CPU shader.
float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 normalize(const Vec3& v) {
    const float length = std::sqrt(dot(v, v));
    if (length <= 1.0e-8f) {
        return Vec3{0.0f, 0.0f, 1.0f};
    }
    return v * (1.0f / length);
}

float clamp01(float value) {
    return std::max(0.0f, std::min(1.0f, value));
}

// Evaluate ambient, Lambert diffuse, and a Blinn-style specular term for one normal.
Color illuminate(const Vec3& normal) {
    // A fixed directional light points from the surface toward the light.
    const Vec3 light = normalize(Vec3{-0.45f, 0.72f, 0.58f});
    const float diffuse = std::max(0.0f, dot(normal, light));
    const Vec3 view = normalize(Vec3{0.0f, 0.0f, kCameraZ} - normal);
    const Vec3 halfVector = normalize(light + view);
    const float specular = diffuse > 0.0f
        ? 0.28f * std::pow(std::max(0.0f, dot(normal, halfVector)), 28.0f)
        : 0.0f;
    const float ambient = 0.16f;
    const float intensity = ambient + 0.78f * diffuse;
    return Color{
        clamp01(kBaseColor[0] * intensity + specular),
        clamp01(kBaseColor[1] * intensity + specular),
        clamp01(kBaseColor[2] * intensity + specular)
    };
}

Vec3 rotatePoint(const Vec3& point) {
    const float rx = g_rotateX * kPi / 180.0f;
    const float ry = g_rotateY * kPi / 180.0f;
    const float cx = std::cos(rx), sx = std::sin(rx);
    const float cy = std::cos(ry), sy = std::sin(ry);
    const Vec3 aroundY{
        cy * point.x + sy * point.z,
        point.y,
        -sy * point.x + cy * point.z
    };
    return Vec3{
        aroundY.x,
        cx * aroundY.y - sx * aroundY.z,
        sx * aroundY.y + cx * aroundY.z
    };
}

Vertex makeSphereVertex(float latitude, float longitude) {
    const float cosLatitude = std::cos(latitude);
    const Vec3 p{
        cosLatitude * std::cos(longitude),
        std::sin(latitude),
        cosLatitude * std::sin(longitude)
    };
    return Vertex{rotatePoint(p), normalize(rotatePoint(p))};
}

ScreenVertex project(const Vertex& vertex) {
    const float cameraDistance = kCameraZ - vertex.position.z;
    const float focalLength = 0.92f * static_cast<float>(std::min(g_width, g_height));
    const float scale = focalLength / cameraDistance;
    return ScreenVertex{
        static_cast<float>(g_width) * 0.5f + vertex.position.x * scale,
        static_cast<float>(g_height) * 0.5f + vertex.position.y * scale,
        1.0f / cameraDistance,
        vertex.normal,
        Color{0.0f, 0.0f, 0.0f}
    };
}

float edge(float ax, float ay, float bx, float by, float px, float py) {
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

// Keep the nearest shaded fragment in the software depth and color buffers.
void storePixel(int x, int y, float depth, const Color& color) {
    const std::size_t index = static_cast<std::size_t>(y) *
        static_cast<std::size_t>(g_width) + static_cast<std::size_t>(x);
    if (depth >= g_depth[index]) {
        return;
    }
    g_depth[index] = depth;
    g_pixels[index * 3] = static_cast<unsigned char>(clamp01(color.r) * 255.0f);
    g_pixels[index * 3 + 1] = static_cast<unsigned char>(clamp01(color.g) * 255.0f);
    g_pixels[index * 3 + 2] = static_cast<unsigned char>(clamp01(color.b) * 255.0f);
}

// CPU triangle rasterizer: barycentric weights interpolate depth and shading inputs.
void rasterizeTriangle(ScreenVertex a, ScreenVertex b, ScreenVertex c,
                       const Vec3& flatNormal) {
    float area = edge(a.x, a.y, b.x, b.y, c.x, c.y);
    if (std::fabs(area) < 1.0e-6f) {
        return;
    }
    if (area < 0.0f) {
        std::swap(b, c);
        area = -area;
    }

    const int minX = std::max(0, static_cast<int>(std::floor(
        std::min(a.x, std::min(b.x, c.x)))));
    const int maxX = std::min(g_width - 1, static_cast<int>(std::ceil(
        std::max(a.x, std::max(b.x, c.x)))));
    const int minY = std::max(0, static_cast<int>(std::floor(
        std::min(a.y, std::min(b.y, c.y)))));
    const int maxY = std::min(g_height - 1, static_cast<int>(std::ceil(
        std::max(a.y, std::max(b.y, c.y)))));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float wa = edge(b.x, b.y, c.x, c.y, px, py) / area;
            const float wb = edge(c.x, c.y, a.x, a.y, px, py) / area;
            const float wc = edge(a.x, a.y, b.x, b.y, px, py) / area;
            if (wa < -1.0e-6f || wb < -1.0e-6f || wc < -1.0e-6f) {
                continue;
            }

            // Perspective-correct interpolation uses reciprocal camera depth.
            const float inverseZ = wa * a.inverseZ + wb * b.inverseZ +
                wc * c.inverseZ;
            if (inverseZ <= 0.0f) {
                continue;
            }
            const float depth = 1.0f / inverseZ;
            Color color;
            if (g_mode == FLAT_LAMBERT) {
                color = illuminate(flatNormal);
            } else if (g_mode == GOURAUD) {
                const float pa = wa * a.inverseZ / inverseZ;
                const float pb = wb * b.inverseZ / inverseZ;
                const float pc = wc * c.inverseZ / inverseZ;
                color = Color{
                    pa * a.color.r + pb * b.color.r + pc * c.color.r,
                    pa * a.color.g + pb * b.color.g + pc * c.color.g,
                    pa * a.color.b + pb * b.color.b + pc * c.color.b
                };
            } else {
                const float pa = wa * a.inverseZ / inverseZ;
                const float pb = wb * b.inverseZ / inverseZ;
                const float pc = wc * c.inverseZ / inverseZ;
                const Vec3 interpolatedNormal = normalize(
                    pa * a.normal + pb * b.normal + pc * c.normal);
                color = illuminate(interpolatedNormal);
            }
            storePixel(x, y, depth, color);
        }
    }
}

void drawSphere() {
    // Coarser geometry makes the per-face and per-vertex methods visible;
    // the Phong-like mode uses a denser CPU-tessellated sphere.
    int latitudeSteps = 20;
    int longitudeSteps = 32;
    if (g_mode == GOURAUD) {
        latitudeSteps = 30;
        longitudeSteps = 48;
    } else if (g_mode == TESSELLATED_PHONG) {
        latitudeSteps = 56;
        longitudeSteps = 88;
    }

    const float dLatitude = kPi / static_cast<float>(latitudeSteps);
    const float dLongitude = 2.0f * kPi / static_cast<float>(longitudeSteps);
    for (int row = 0; row < latitudeSteps; ++row) {
        const float lat0 = -0.5f * kPi + static_cast<float>(row) * dLatitude;
        const float lat1 = lat0 + dLatitude;
        for (int column = 0; column < longitudeSteps; ++column) {
            const float lon0 = static_cast<float>(column) * dLongitude;
            const float lon1 = lon0 + dLongitude;
            const Vertex vertices[4] = {
                makeSphereVertex(lat0, lon0),
                makeSphereVertex(lat1, lon0),
                makeSphereVertex(lat1, lon1),
                makeSphereVertex(lat0, lon1)
            };
            const int triangles[2][3] = {{0, 1, 2}, {0, 2, 3}};
            for (int triangle = 0; triangle < 2; ++triangle) {
                const Vertex& v0 = vertices[triangles[triangle][0]];
                const Vertex& v1 = vertices[triangles[triangle][1]];
                const Vertex& v2 = vertices[triangles[triangle][2]];
                Vec3 faceNormal = normalize(cross(
                    v1.position - v0.position, v2.position - v0.position));
                const Vec3 center = (v0.position + v1.position + v2.position) *
                    (1.0f / 3.0f);
                if (dot(faceNormal, center) < 0.0f) {
                    faceNormal = faceNormal * -1.0f;
                }

                ScreenVertex a = project(v0);
                ScreenVertex b = project(v1);
                ScreenVertex c = project(v2);
                if (g_mode == GOURAUD) {
                    a.color = illuminate(a.normal);
                    b.color = illuminate(b.normal);
                    c.color = illuminate(c.normal);
                }
                rasterizeTriangle(a, b, c, faceNormal);
            }
        }
    }
}

void drawReferenceGrid() {
    const float nearPlane = 0.1f;
    const float focal = 0.92f * static_cast<float>(std::min(g_width, g_height));
    const float halfHeight = nearPlane * static_cast<float>(g_height) /
                             (2.0f * focal);
    const float halfWidth = nearPlane * static_cast<float>(g_width) /
                            (2.0f * focal);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-halfWidth, halfWidth, -halfHeight, halfHeight,
              nearPlane, 100.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -kCameraZ);
    glRotatef(g_rotateX + 35.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(g_rotateY, 0.0f, 1.0f, 0.0f);
    labui::referenceGrid(5.5f, -1.18f, 0.5f);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawReferenceGrid();
    const std::size_t pixelCount = static_cast<std::size_t>(g_width) *
        static_cast<std::size_t>(g_height);
    g_depth.assign(pixelCount, std::numeric_limits<float>::infinity());
    g_pixels.assign(pixelCount * 3, 0);
    drawSphere();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(g_width), 0.0,
            static_cast<double>(g_height), -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int y = 0; y < g_height; ++y) {
        for (int x = 0; x < g_width; ++x) {
            const std::size_t index = static_cast<std::size_t>(y) *
                static_cast<std::size_t>(g_width) + static_cast<std::size_t>(x);
            if (g_depth[index] == std::numeric_limits<float>::infinity()) {
                continue;
            }
            glColor3ub(g_pixels[index * 3], g_pixels[index * 3 + 1],
                       g_pixels[index * 3 + 2]);
            glVertex2i(x, y);
        }
    }
    glEnd();

    const char* modeLabel = g_mode == FLAT_LAMBERT
        ? "Flat / Lambert: one face normal shades each triangle"
        : g_mode == GOURAUD
            ? "Gouraud: shade vertices, then interpolate their colors"
            : "Phong-like: interpolate normals, illuminate each CPU pixel";
    const labui::Color accent = {0.72f, 0.53f, 0.96f, 1.0f};
    labui::beginOverlay(g_width, g_height);
    labui::panel(12.0f, g_height - 100.0f, g_width - 24.0f, 88.0f, accent);
    labui::text(28.0f, g_height - 30.0f, "LAB 07  /  SHADING LAB",
                labui::Color{0.95f, 0.97f, 1.0f, 1.0f}, true);
    labui::text(28.0f, g_height - 52.0f, modeLabel,
                labui::Color{0.98f, 0.82f, 0.53f, 1.0f});
    const float tabWidth = (g_width - 88.0f) / 3.0f;
    labui::pill(28.0f, g_height - 88.0f, tabWidth, 22.0f,
                "1 FLAT / LAMBERT", g_mode == FLAT_LAMBERT, accent);
    labui::pill(36.0f + tabWidth, g_height - 88.0f, tabWidth, 22.0f,
                "2 GOURAUD", g_mode == GOURAUD, accent);
    labui::pill(44.0f + tabWidth * 2.0f, g_height - 88.0f, tabWidth, 22.0f,
                "3 PHONG-LIKE", g_mode == TESSELLATED_PHONG, accent);
    labui::panel(12.0f, 12.0f, g_width - 24.0f, 58.0f, accent);
    labui::text(28.0f, 48.0f,
                "1 / 2 / 3: shading    Arrow keys: rotate    Esc: quit",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::text(28.0f, 28.0f,
                g_mode == TESSELLATED_PHONG
                    ? "CPU Phong-like approximation; fixed-pipeline lighting is not used."
                    : "CPU rasterization keeps the shading method visible and comparable.",
                labui::Color{0.62f, 0.73f, 0.87f, 1.0f});
    labui::endOverlay();
    glutSwapBuffers();
}

void reshape(int width, int height) {
    g_width = std::max(1, width);
    g_height = std::max(1, height);
    glViewport(0, 0, g_width, g_height);
    glutPostRedisplay();
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(0);
    }
    if (key >= '1' && key <= '3') {
        g_mode = key - '0';
        glutPostRedisplay();
    }
}

void specialKeys(int key, int, int) {
    const float step = 5.0f;
    if (key == GLUT_KEY_LEFT) {
        g_rotateY -= step;
    } else if (key == GLUT_KEY_RIGHT) {
        g_rotateY += step;
    } else if (key == GLUT_KEY_UP) {
        g_rotateX -= step;
    } else if (key == GLUT_KEY_DOWN) {
        g_rotateX += step;
    } else {
        return;
    }
    glutPostRedisplay();
}

} // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(g_width, g_height);
    glutCreateWindow("Lab 7 - Flat, Gouraud and Phong-like Shading");

    // All visibility and lighting are computed by the CPU rasterizer.
    glShadeModel(GL_SMOOTH);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glClearColor(0.035f, 0.045f, 0.065f, 1.0f);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMainLoop();
    return 0;
}
