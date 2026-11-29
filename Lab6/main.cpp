#include <GL/freeglut.h>
#include "../common/lab_ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace {

struct Vec3 {
    float x, y, z;
};

struct ScreenVertex {
    float x, y, inverseDepth;
};

struct Face {
    std::array<int, 4> indices;
    int count;
    std::array<float, 3> color;
    Vec3 normal;
    float depth;
    bool visible;
};

struct Pixel {
    unsigned char r, g, b;
};

const float kPi = 3.14159265358979323846f;
const Vec3 kVertices[] = {
    {-1.0f, -1.0f,  1.0f}, { 1.0f, -1.0f,  1.0f},
    { 1.0f,  1.0f,  1.0f}, {-1.0f,  1.0f,  1.0f},
    {-1.0f, -1.0f, -1.0f}, { 1.0f, -1.0f, -1.0f},
    { 1.0f,  1.0f, -1.0f}, {-1.0f,  1.0f, -1.0f}
};

const std::array<float, 3> kFaceColors[] = {
    {{0.95f, 0.30f, 0.22f}}, {{0.24f, 0.64f, 0.95f}},
    {{0.30f, 0.82f, 0.42f}}, {{0.95f, 0.72f, 0.24f}},
    {{0.72f, 0.36f, 0.90f}}, {{0.20f, 0.82f, 0.78f}}
};

const int kWidth = 800;
const int kHeight = 600;
int gWidth = kWidth;
int gHeight = kHeight;
int gMode = 1;
float gAngleX = 20.0f;
float gAngleY = -25.0f;
std::vector<Pixel> gPixels;
std::vector<unsigned char> gCovered;
std::vector<float> gDepth;

Vec3 Add(const Vec3& a, const Vec3& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 Subtract(const Vec3& a, const Vec3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 Scale(const Vec3& v, float s) {
    return {v.x * s, v.y * s, v.z * s};
}

// Cross product supplies the unnormalized face normal for back-face testing.
Vec3 Cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

// Dot product compares a face normal with the vector toward the camera.
float Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Rotate(const Vec3& v) {
    const float ax = gAngleX * kPi / 180.0f;
    const float ay = gAngleY * kPi / 180.0f;
    const float cx = std::cos(ax), sx = std::sin(ax);
    const float cy = std::cos(ay), sy = std::sin(ay);
    const Vec3 aroundY = {cy * v.x + sy * v.z, v.y, -sy * v.x + cy * v.z};
    return {aroundY.x, cx * aroundY.y - sx * aroundY.z,
            sx * aroundY.y + cx * aroundY.z - 4.5f};
}

// Store a pixel only when its inverse depth is nearer than the saved value.
void PutPixel(int x, int y, const std::array<float, 3>& color,
              float inverseDepth, bool useDepth) {
    if (x < 0 || x >= gWidth || y < 0 || y >= gHeight) {
        return;
    }
    const std::size_t index = static_cast<std::size_t>(y) * gWidth + x;
    if (useDepth && inverseDepth <= gDepth[index]) {
        return;
    }
    if (useDepth) {
        gDepth[index] = inverseDepth;
    }
    const float r = std::max(0.0f, std::min(1.0f, color[0]));
    const float g = std::max(0.0f, std::min(1.0f, color[1]));
    const float b = std::max(0.0f, std::min(1.0f, color[2]));
    gPixels[index] = {static_cast<unsigned char>(r * 255.0f),
                      static_cast<unsigned char>(g * 255.0f),
                      static_cast<unsigned char>(b * 255.0f)};
    gCovered[index] = 1;
}

// Test pixel centers with barycentric coordinates and optionally update the CPU Z-buffer.
void RasterizeTriangle(const ScreenVertex& a, const ScreenVertex& b,
                       const ScreenVertex& c,
                       const std::array<float, 3>& color, bool useDepth) {
    const float denominator = (b.y - c.y) * (a.x - c.x) +
                              (c.x - b.x) * (a.y - c.y);
    if (std::fabs(denominator) < 1.0e-6f) {
        return;
    }
    const int minX = std::max(0, static_cast<int>(std::floor(
        std::min(a.x, std::min(b.x, c.x)))));
    const int maxX = std::min(gWidth - 1, static_cast<int>(std::ceil(
        std::max(a.x, std::max(b.x, c.x)))));
    const int minY = std::max(0, static_cast<int>(std::floor(
        std::min(a.y, std::min(b.y, c.y)))));
    const int maxY = std::min(gHeight - 1, static_cast<int>(std::ceil(
        std::max(a.y, std::max(b.y, c.y)))));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float wa = ((b.y - c.y) * (px - c.x) +
                              (c.x - b.x) * (py - c.y)) / denominator;
            const float wb = ((c.y - a.y) * (px - c.x) +
                              (a.x - c.x) * (py - c.y)) / denominator;
            const float wc = 1.0f - wa - wb;
            if (wa < -1.0e-5f || wb < -1.0e-5f || wc < -1.0e-5f) {
                continue;
            }
            const float inverseDepth =
                wa * a.inverseDepth + wb * b.inverseDepth + wc * c.inverseDepth;
            PutPixel(x, y, color, inverseDepth, useDepth);
        }
    }
}

void DrawFace(const Face& face, const std::array<Vec3, 8>& transformed,
              bool useDepth) {
    ScreenVertex projected[4];
    const float focal = 0.88f * static_cast<float>(std::min(gWidth, gHeight));
    for (int i = 0; i < face.count; ++i) {
        const Vec3& v = transformed[static_cast<std::size_t>(face.indices[i])];
        const float depth = -v.z;
        if (depth <= 0.1f) {
            return;
        }
        projected[i] = {static_cast<float>(gWidth) * 0.5f + focal * v.x / depth,
                        static_cast<float>(gHeight) * 0.5f + focal * v.y / depth,
                        1.0f / depth};
    }
    RasterizeTriangle(projected[0], projected[1], projected[2],
                      face.color, useDepth);
    RasterizeTriangle(projected[0], projected[2], projected[3],
                      face.color, useDepth);
}

void drawReferenceGrid() {
    const float nearPlane = 0.1f;
    const float focal = 0.88f * static_cast<float>(std::min(gWidth, gHeight));
    const float halfHeight = nearPlane * static_cast<float>(gHeight) /
                             (2.0f * focal);
    const float halfWidth = nearPlane * static_cast<float>(gWidth) /
                            (2.0f * focal);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-halfWidth, halfWidth, -halfHeight, halfHeight,
              nearPlane, 100.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -4.5f);
    glRotatef(gAngleX, 1.0f, 0.0f, 0.0f);
    glRotatef(gAngleY, 0.0f, 1.0f, 0.0f);
    labui::referenceGrid(5.5f, -1.25f, 0.5f);
}

void Display() {
    const std::size_t pixelCount = static_cast<std::size_t>(gWidth) * gHeight;
    gPixels.assign(pixelCount, Pixel{15, 19, 29});
    gCovered.assign(pixelCount, 0);
    gDepth.assign(pixelCount, 0.0f);

    std::array<Vec3, 8> transformed;
    for (std::size_t i = 0; i < transformed.size(); ++i) {
        transformed[i] = Rotate(kVertices[i]);
    }
    const int faceIndices[6][4] = {
        {0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7},
        {1, 5, 6, 2}, {3, 2, 6, 7}, {4, 5, 1, 0}
    };
    std::array<Face, 6> faces;
    for (int i = 0; i < 6; ++i) {
        Face& face = faces[static_cast<std::size_t>(i)];
        face.count = 4;
        face.color = kFaceColors[i];
        face.visible = true;
        for (int j = 0; j < 4; ++j) {
            face.indices[static_cast<std::size_t>(j)] = faceIndices[i][j];
        }
        const Vec3 p0 = transformed[static_cast<std::size_t>(face.indices[0])];
        const Vec3 p1 = transformed[static_cast<std::size_t>(face.indices[1])];
        const Vec3 p2 = transformed[static_cast<std::size_t>(face.indices[2])];
        face.normal = Cross(Subtract(p1, p0), Subtract(p2, p0));
        Vec3 center = {0.0f, 0.0f, 0.0f};
        for (int j = 0; j < 4; ++j) {
            center = Add(center, transformed[static_cast<std::size_t>(
                face.indices[static_cast<std::size_t>(j)])]);
        }
        center = Scale(center, 0.25f);
        face.depth = -center.z;
        // A positive normal/view dot product marks a face turned toward the camera.
        face.visible = Dot(face.normal, Scale(center, -1.0f)) > 0.0f;
    }

    if (gMode == 3) {
        std::stable_sort(faces.begin(), faces.end(),
            [](const Face& a, const Face& b) { return a.depth > b.depth; });
    }
    for (const Face& face : faces) {
        if (gMode == 1 && !face.visible) {
            continue;
        }
        DrawFace(face, transformed, gMode == 2);
    }

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glClearColor(15.0f / 255.0f, 19.0f / 255.0f, 29.0f / 255.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    drawReferenceGrid();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, gWidth, 0.0, gHeight, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int y = 0; y < gHeight; ++y) {
        for (int x = 0; x < gWidth; ++x) {
            const std::size_t index = static_cast<std::size_t>(y) * gWidth + x;
            if (gCovered[index] == 0) {
                continue;
            }
            const Pixel& pixel = gPixels[index];
            glColor3ub(pixel.r, pixel.g, pixel.b);
            glVertex2i(x, y);
        }
    }
    glEnd();

    const char* modeLabel = gMode == 1 ? "CPU back-face: normal dot view"
                            : gMode == 2 ? "CPU depth buffer: per-pixel"
                                         : "Painter: sort far faces first";
    const labui::Color accent = {0.35f, 0.75f, 0.96f, 1.0f};
    labui::beginOverlay(gWidth, gHeight);
    labui::panel(12.0f, gHeight - 108.0f, gWidth - 24.0f, 96.0f, accent);
    labui::text(28.0f, gHeight - 34.0f, "LAB 06  /  HIDDEN-SURFACE STUDIO",
                labui::Color{0.95f, 0.97f, 1.0f, 1.0f}, true);
    labui::text(28.0f, gHeight - 56.0f, modeLabel,
                labui::Color{0.98f, 0.82f, 0.53f, 1.0f});
    const float tabWidth = (gWidth - 88.0f) / 3.0f;
    labui::pill(28.0f, gHeight - 99.0f, tabWidth, 22.0f,
                "1 BACK-FACE", gMode == 1, accent);
    labui::pill(36.0f + tabWidth, gHeight - 99.0f, tabWidth, 22.0f,
                "2 DEEP-BUFFER", gMode == 2, accent);
    labui::pill(44.0f + tabWidth * 2.0f, gHeight - 99.0f, tabWidth, 22.0f,
                "3 DEEP-SORT", gMode == 3, accent);
    labui::panel(12.0f, 12.0f, gWidth - 24.0f, 58.0f, accent);
    labui::text(28.0f, 48.0f,
                "1 / 2 / 3: algorithm    Arrow keys: rotate    R: reset",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::text(28.0f, 28.0f,
                "All visibility and depth decisions are computed on the CPU.",
                labui::Color{0.62f, 0.73f, 0.87f, 1.0f});
    labui::endOverlay();
    glutSwapBuffers();
}

void Reshape(int width, int height) {
    gWidth = std::max(1, width);
    gHeight = std::max(1, height);
    glViewport(0, 0, gWidth, gHeight);
    glutPostRedisplay();
}

void Keyboard(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(0);
    }
    if (key >= '1' && key <= '3') {
        gMode = key - '0';
    } else if (key == 'r' || key == 'R') {
        gAngleX = 20.0f;
        gAngleY = -25.0f;
    }
    glutPostRedisplay();
}

void Special(int key, int, int) {
    const float step = 5.0f;
    if (key == GLUT_KEY_LEFT) gAngleY -= step;
    if (key == GLUT_KEY_RIGHT) gAngleY += step;
    if (key == GLUT_KEY_UP) gAngleX -= step;
    if (key == GLUT_KEY_DOWN) gAngleX += step;
    glutPostRedisplay();
}

}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(kWidth, kHeight);
    glutCreateWindow("Lab 6 - CPU visibility algorithms");
    glutDisplayFunc(Display);
    glutReshapeFunc(Reshape);
    glutKeyboardFunc(Keyboard);
    glutSpecialFunc(Special);
    glutMainLoop();
    return 0;
}
