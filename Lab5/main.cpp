#include <GL/freeglut.h>
#include "../common/lab_ui.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

namespace {

const float kPi = 3.14159265358979323846f;

struct Vec3 {
    float x, y, z;

    Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
    Vec3(float xValue, float yValue, float zValue)
        : x(xValue), y(yValue), z(zValue) {}

    Vec3 operator+(const Vec3& rhs) const {
        return Vec3(x + rhs.x, y + rhs.y, z + rhs.z);
    }
    Vec3 operator-(const Vec3& rhs) const {
        return Vec3(x - rhs.x, y - rhs.y, z - rhs.z);
    }
    Vec3 operator*(float scalar) const {
        return Vec3(x * scalar, y * scalar, z * scalar);
    }
};

Vec3 normalized(const Vec3& value) {
    const float length = std::sqrt(value.x * value.x + value.y * value.y +
                                   value.z * value.z);
    if (length < 1.0e-7f) {
        return Vec3(0.0f, 1.0f, 0.0f);
    }
    return value * (1.0f / length);
}

struct Vertex {
    Vec3 position;
    Vec3 normal;

    Vertex() {}
    Vertex(const Vec3& point, const Vec3& surfaceNormal)
        : position(point), normal(surfaceNormal) {}
};

struct TriangleMesh {
    std::vector<Vertex> triangles;
    std::vector<Vec3> wireEdges;
    std::set<std::array<int, 6> > wireEdgeKeys;

    void addTriangle(const Vertex& a, const Vertex& b, const Vertex& c) {
        triangles.push_back(a);
        triangles.push_back(b);
        triangles.push_back(c);
    }

    void addWireEdge(const Vec3& first, const Vec3& second) {
        Vec3 start = first;
        Vec3 end = second;
        std::array<int, 3> startKey = {{
            static_cast<int>(std::lround(start.x * 100000.0f)),
            static_cast<int>(std::lround(start.y * 100000.0f)),
            static_cast<int>(std::lround(start.z * 100000.0f))
        }};
        std::array<int, 3> endKey = {{
            static_cast<int>(std::lround(end.x * 100000.0f)),
            static_cast<int>(std::lround(end.y * 100000.0f)),
            static_cast<int>(std::lround(end.z * 100000.0f))
        }};
        if (endKey < startKey) {
            std::swap(startKey, endKey);
            std::swap(start, end);
        }
        const std::array<int, 6> key = {{
            startKey[0], startKey[1], startKey[2],
            endKey[0], endKey[1], endKey[2]
        }};
        if (wireEdgeKeys.insert(key).second) {
            wireEdges.push_back(start);
            wireEdges.push_back(end);
        }
    }
};

enum SceneMode {
    CYLINDER = 0,
    CONE,
    SPHERE,
    ELLIPSOID,
    HYPERBOLOID,
    TOROID,
    BEZIER_CURVE,
    BEZIER_PATCH,
    MODE_COUNT
};

const char* const kModeNames[MODE_COUNT] = {
    "Cylinder", "Cone", "Sphere", "Ellipsoid",
    "Hyperboloid", "Toroid", "Bezier curve", "Bezier surface patch"
};

struct Color {
    float r, g, b;
};

const Color kColors[] = {
    {0.25f, 0.68f, 0.92f},
    {0.96f, 0.42f, 0.24f},
    {0.36f, 0.82f, 0.48f},
    {0.80f, 0.48f, 0.88f},
    {0.98f, 0.76f, 0.24f}
};
const int kColorCount = static_cast<int>(sizeof(kColors) / sizeof(kColors[0]));

int gWindowWidth = 1000;
int gWindowHeight = 720;
int gMode = CYLINDER;
int gColorIndex = 0;
float gRotationX = 22.0f;
float gRotationY = -30.0f;
float gZoom = 4.5f;
int gLastMouseX = 0;
int gLastMouseY = 0;
bool gDragging = false;
bool gShowHelp = false;
TriangleMesh gCylinder;
TriangleMesh gCone;
TriangleMesh gSphere;
TriangleMesh gEllipsoid;
TriangleMesh gHyperboloid;
TriangleMesh gToroid;

Vertex makeVertex(float x, float y, float z,
                  float nx, float ny, float nz) {
    return Vertex(Vec3(x, y, z), normalized(Vec3(nx, ny, nz)));
}

// Split each parameter-grid quad into two consistently wound triangles.
void addQuad(TriangleMesh& mesh, const Vertex& a, const Vertex& b,
             const Vertex& c, const Vertex& d) {
    mesh.addTriangle(a, d, c);
    mesh.addTriangle(a, c, b);
    mesh.addWireEdge(a.position, b.position);
    mesh.addWireEdge(b.position, c.position);
    mesh.addWireEdge(c.position, d.position);
    mesh.addWireEdge(d.position, a.position);
}

// Sample each angular slice to build the cylindrical side and two triangle-fan caps.
void buildCylinder() {
    const int slices = 48;
    const int stacks = 16;
    const float radius = 0.8f;
    const float bottom = -1.0f;
    const float top = 1.0f;
    for (int row = 0; row < stacks; ++row) {
        const float y0 = bottom + (top - bottom) *
            static_cast<float>(row) / stacks;
        const float y1 = bottom + (top - bottom) *
            static_cast<float>(row + 1) / stacks;
        for (int i = 0; i < slices; ++i) {
            const float a0 = 2.0f * kPi * static_cast<float>(i) / slices;
            const float a1 = 2.0f * kPi * static_cast<float>(i + 1) / slices;
            const float c0 = std::cos(a0), s0 = std::sin(a0);
            const float c1 = std::cos(a1), s1 = std::sin(a1);
            const Vertex b0 = makeVertex(radius * c0, y0, radius * s0, c0, 0, s0);
            const Vertex b1 = makeVertex(radius * c1, y0, radius * s1, c1, 0, s1);
            const Vertex t0 = makeVertex(radius * c0, y1, radius * s0, c0, 0, s0);
            const Vertex t1 = makeVertex(radius * c1, y1, radius * s1, c1, 0, s1);
            addQuad(gCylinder, b0, b1, t1, t0);
            if (row == 0) {
                gCylinder.addTriangle(
                    makeVertex(0, bottom, 0, 0, -1, 0),
                    makeVertex(radius * c0, bottom, radius * s0, 0, -1, 0),
                    makeVertex(radius * c1, bottom, radius * s1, 0, -1, 0));
            }
            if (row == stacks - 1) {
                gCylinder.addTriangle(
                    makeVertex(0, top, 0, 0, 1, 0),
                    makeVertex(radius * c1, top, radius * s1, 0, 1, 0),
                    makeVertex(radius * c0, top, radius * s0, 0, 1, 0));
            }
        }
    }
}

// Build one side triangle and one base-cap triangle for every angular slice.
void buildCone() {
    const int slices = 48;
    const float radius = 0.9f;
    const float bottom = -1.0f;
    const float apex = 1.0f;
    for (int i = 0; i < slices; ++i) {
        const float a0 = 2.0f * kPi * static_cast<float>(i) / slices;
        const float a1 = 2.0f * kPi * static_cast<float>(i + 1) / slices;
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);
        const Vec3 n0 = normalized(Vec3(c0, radius * 0.5f, s0));
        const Vec3 n1 = normalized(Vec3(c1, radius * 0.5f, s1));
        const Vertex side0(Vec3(radius * c1, bottom, radius * s1), n1);
        const Vertex side1(Vec3(radius * c0, bottom, radius * s0), n0);
        const Vertex tip(Vec3(0, apex, 0), normalized(n0 + n1));
        gCone.addTriangle(side0, side1, tip);
        gCone.addWireEdge(side0.position, side1.position);
        gCone.addWireEdge(side1.position, tip.position);
        gCone.addWireEdge(tip.position, side0.position);
        gCone.addTriangle(makeVertex(0, bottom, 0, 0, -1, 0),
                          makeVertex(radius * c0, bottom, radius * s0, 0, -1, 0),
                          makeVertex(radius * c1, bottom, radius * s1, 0, -1, 0));
    }
}

// Tessellate a sphere/ellipsoid by latitude and longitude; normals use inverse radii.
void buildSpheroid(TriangleMesh& mesh, float rx, float ry, float rz) {
    const int stacks = 32;
    const int slices = 48;
    for (int lat = 0; lat < stacks; ++lat) {
        const float p0 = -0.5f * kPi + kPi * static_cast<float>(lat) / stacks;
        const float p1 = -0.5f * kPi + kPi * static_cast<float>(lat + 1) / stacks;
        for (int lon = 0; lon < slices; ++lon) {
            const float t0 = 2.0f * kPi * static_cast<float>(lon) / slices;
            const float t1 = 2.0f * kPi * static_cast<float>(lon + 1) / slices;
            const float cp0 = std::cos(p0), sp0 = std::sin(p0);
            const float cp1 = std::cos(p1), sp1 = std::sin(p1);
            const Vertex a = makeVertex(rx * cp0 * std::cos(t0), ry * sp0,
                                        rz * cp0 * std::sin(t0),
                                        cp0 * std::cos(t0) / rx, sp0 / ry,
                                        cp0 * std::sin(t0) / rz);
            const Vertex b = makeVertex(rx * cp0 * std::cos(t1), ry * sp0,
                                        rz * cp0 * std::sin(t1),
                                        cp0 * std::cos(t1) / rx, sp0 / ry,
                                        cp0 * std::sin(t1) / rz);
            const Vertex c = makeVertex(rx * cp1 * std::cos(t1), ry * sp1,
                                        rz * cp1 * std::sin(t1),
                                        cp1 * std::cos(t1) / rx, sp1 / ry,
                                        cp1 * std::sin(t1) / rz);
            const Vertex d = makeVertex(rx * cp1 * std::cos(t0), ry * sp1,
                                        rz * cp1 * std::sin(t0),
                                        cp1 * std::cos(t0) / rx, sp1 / ry,
                                        cp1 * std::sin(t0) / rz);
            addQuad(mesh, a, b, c, d);
        }
    }
}

// Sample x²/a² + z²/a² - y²/b² = 1 as a stack of circular rings.
void buildHyperboloid() {
    const int stacks = 36;
    const int slices = 48;
    const float a = 0.55f;
    const float b = 0.8f;
    const float minY = -1.25f;
    const float maxY = 1.25f;
    for (int row = 0; row < stacks; ++row) {
        const float y0 = minY + (maxY - minY) * static_cast<float>(row) / stacks;
        const float y1 = minY + (maxY - minY) * static_cast<float>(row + 1) / stacks;
        const float r0 = a * std::sqrt(1.0f + (y0 / b) * (y0 / b));
        const float r1 = a * std::sqrt(1.0f + (y1 / b) * (y1 / b));
        for (int col = 0; col < slices; ++col) {
            const float t0 = 2.0f * kPi * static_cast<float>(col) / slices;
            const float t1 = 2.0f * kPi * static_cast<float>(col + 1) / slices;
            const Vertex v00 = makeVertex(r0 * std::cos(t0), y0, r0 * std::sin(t0),
                                          r0 * std::cos(t0) / (a * a),
                                          -y0 / (b * b),
                                          r0 * std::sin(t0) / (a * a));
            const Vertex v01 = makeVertex(r0 * std::cos(t1), y0, r0 * std::sin(t1),
                                          r0 * std::cos(t1) / (a * a),
                                          -y0 / (b * b),
                                          r0 * std::sin(t1) / (a * a));
            const Vertex v11 = makeVertex(r1 * std::cos(t1), y1, r1 * std::sin(t1),
                                          r1 * std::cos(t1) / (a * a),
                                          -y1 / (b * b),
                                          r1 * std::sin(t1) / (a * a));
            const Vertex v10 = makeVertex(r1 * std::cos(t0), y1, r1 * std::sin(t0),
                                          r1 * std::cos(t0) / (a * a),
                                          -y1 / (b * b),
                                          r1 * std::sin(t0) / (a * a));
            addQuad(gHyperboloid, v00, v01, v11, v10);
        }
    }
}

// Parameterize the torus with major angle u and tube angle v, then mesh each cell.
void buildToroid() {
    const int rings = 48;
    const int sides = 20;
    const float majorRadius = 0.68f;
    const float minorRadius = 0.30f;
    for (int i = 0; i < rings; ++i) {
        const float u0 = 2.0f * kPi * static_cast<float>(i) / rings;
        const float u1 = 2.0f * kPi * static_cast<float>(i + 1) / rings;
        for (int j = 0; j < sides; ++j) {
            const float v0 = 2.0f * kPi * static_cast<float>(j) / sides;
            const float v1 = 2.0f * kPi * static_cast<float>(j + 1) / sides;
            const auto point = [majorRadius, minorRadius](float u, float v) {
                const float radial = majorRadius + minorRadius * std::cos(v);
                return Vec3(radial * std::cos(u), minorRadius * std::sin(v),
                            radial * std::sin(u));
            };
            const auto normal = [](float u, float v) {
                return normalized(Vec3(std::cos(v) * std::cos(u), std::sin(v),
                                        std::cos(v) * std::sin(u)));
            };
            const Vertex a(point(u0, v0), normal(u0, v0));
            const Vertex b(point(u1, v0), normal(u1, v0));
            const Vertex c(point(u1, v1), normal(u1, v1));
            const Vertex d(point(u0, v1), normal(u0, v1));
            addQuad(gToroid, a, b, c, d);
        }
    }
}

// De Casteljau repeatedly linearly interpolates neighboring control points.
// The final point after three interpolation levels is the cubic Bezier value.
Vec3 deCasteljau(const Vec3 control[4], float t) {
    Vec3 level[4] = {control[0], control[1], control[2], control[3]};
    for (int remaining = 3; remaining > 0; --remaining) {
        for (int i = 0; i < remaining; ++i) {
            level[i] = level[i] * (1.0f - t) + level[i + 1] * t;
        }
    }
    return level[0];
}

const Vec3 kCurveControl[4] = {
    Vec3(-1.35f, -0.85f, 0.0f),
    Vec3(-0.65f, 1.25f, 0.0f),
    Vec3(0.55f, -1.25f, 0.0f),
    Vec3(1.35f, 0.75f, 0.0f)
};

const Vec3 kPatchControl[4][4] = {
    {Vec3(-1.2f, -0.2f, -1.2f), Vec3(-1.2f, 0.1f, -0.4f),
     Vec3(-1.2f, 0.1f, 0.4f), Vec3(-1.2f, -0.2f, 1.2f)},
    {Vec3(-0.4f, 0.2f, -1.2f), Vec3(-0.4f, 0.9f, -0.4f),
     Vec3(-0.4f, 0.55f, 0.4f), Vec3(-0.4f, 0.15f, 1.2f)},
    {Vec3(0.4f, -0.1f, -1.2f), Vec3(0.4f, 0.55f, -0.4f),
     Vec3(0.4f, 0.95f, 0.4f), Vec3(0.4f, 0.15f, 1.2f)},
    {Vec3(1.2f, -0.2f, -1.2f), Vec3(1.2f, 0.1f, -0.4f),
     Vec3(1.2f, 0.1f, 0.4f), Vec3(1.2f, -0.2f, 1.2f)}
};

// A tensor-product patch applies the same cubic De Casteljau construction in
// each parameter: first interpolate each row in u, then those results in v.
Vec3 evaluatePatch(float u, float v) {
    Vec3 acrossRows[4];
    for (int row = 0; row < 4; ++row) {
        acrossRows[row] = deCasteljau(kPatchControl[row], u);
    }
    return deCasteljau(acrossRows, v);
}

// Approximate the patch tangents with finite differences and cross them for a normal.
Vec3 patchNormal(float u, float v) {
    const float epsilon = 0.001f;
    const float u0 = std::max(0.0f, u - epsilon);
    const float u1 = std::min(1.0f, u + epsilon);
    const float v0 = std::max(0.0f, v - epsilon);
    const float v1 = std::min(1.0f, v + epsilon);
    const Vec3 du = evaluatePatch(u1, v) - evaluatePatch(u0, v);
    const Vec3 dv = evaluatePatch(u, v1) - evaluatePatch(u, v0);
    return normalized(Vec3(dv.y * du.z - dv.z * du.y,
                           dv.z * du.x - dv.x * du.z,
                           dv.x * du.y - dv.y * du.x));
}

void drawMesh(const TriangleMesh& mesh) {
    glBegin(GL_TRIANGLES);
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        const Vertex& vertex = mesh.triangles[i];
        glNormal3f(vertex.normal.x, vertex.normal.y, vertex.normal.z);
        glVertex3f(vertex.position.x, vertex.position.y, vertex.position.z);
    }
    glEnd();
}

void drawMeshWireframe(const TriangleMesh& mesh) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glLineWidth(0.7f);
    glColor4f(0.72f, 0.84f, 0.92f, 0.30f);
    glBegin(GL_LINES);
    for (std::size_t i = 0; i + 1 < mesh.wireEdges.size(); i += 2) {
        const Vec3& a = mesh.wireEdges[i];
        const Vec3& b = mesh.wireEdges[i + 1];
        glVertex3f(a.x, a.y, a.z);
        glVertex3f(b.x, b.y, b.z);
    }
    glEnd();
    glPopAttrib();
}

void drawMeshWithWireframe(const TriangleMesh& mesh) {
    glPushAttrib(GL_POLYGON_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    drawMesh(mesh);
    glPopAttrib();
    drawMeshWireframe(mesh);
}

void drawCurve() {
    glDisable(GL_LIGHTING);
    glPointSize(3.0f);
    glColor3f(0.25f, 0.7f, 1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i <= 640; ++i) {
        const Vec3 point =
            deCasteljau(kCurveControl, static_cast<float>(i) / 640.0f);
        glVertex3f(point.x, point.y, point.z);
    }
    glEnd();

    // Sample the control polygon as individual points too; the Bezier curve
    // and its guide never use OpenGL's built-in line rasterizer.
    glPointSize(1.0f);
    glColor3f(0.55f, 0.55f, 0.58f);
    glBegin(GL_POINTS);
    for (int segment = 0; segment < 3; ++segment) {
        for (int step = 0; step <= 80; ++step) {
            const float t = static_cast<float>(step) / 80.0f;
            const Vec3 point = kCurveControl[segment] * (1.0f - t) +
                               kCurveControl[segment + 1] * t;
            glVertex3f(point.x, point.y, point.z);
        }
    }
    glEnd();
    glPointSize(9.0f);
    glColor3f(1.0f, 0.72f, 0.18f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 4; ++i) {
        glVertex3f(kCurveControl[i].x, kCurveControl[i].y, kCurveControl[i].z);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawPatchControlNet() {
    glDisable(GL_LIGHTING);
    glColor3f(0.16f, 0.18f, 0.22f);
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            for (int step = 0; step <= 32; ++step) {
                const float t = static_cast<float>(step) / 32.0f;
                const Vec3 rowPoint = kPatchControl[i][j] * (1.0f - t) +
                                      kPatchControl[i][j + 1] * t;
                const Vec3 columnPoint = kPatchControl[j][i] * (1.0f - t) +
                                         kPatchControl[j + 1][i] * t;
                glVertex3f(rowPoint.x, rowPoint.y, rowPoint.z);
                glVertex3f(columnPoint.x, columnPoint.y, columnPoint.z);
            }
        }
    }
    glEnd();
    glPointSize(6.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            glVertex3f(kPatchControl[i][j].x, kPatchControl[i][j].y,
                       kPatchControl[i][j].z);
        }
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

// Tessellate the tensor-product Bezier patch into CPU-sampled triangle pairs.
void drawBezierPatch() {
    const int divisions = 30;
    const Color color = kColors[gColorIndex];
    glColor3f(color.r, color.g, color.b);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < divisions; ++i) {
        const float u0 = static_cast<float>(i) / divisions;
        const float u1 = static_cast<float>(i + 1) / divisions;
        for (int j = 0; j < divisions; ++j) {
            const float v0 = static_cast<float>(j) / divisions;
            const float v1 = static_cast<float>(j + 1) / divisions;
            const Vec3 p00 = evaluatePatch(u0, v0);
            const Vec3 p10 = evaluatePatch(u1, v0);
            const Vec3 p11 = evaluatePatch(u1, v1);
            const Vec3 p01 = evaluatePatch(u0, v1);
            const Vec3 n00 = patchNormal(u0, v0);
            const Vec3 n10 = patchNormal(u1, v0);
            const Vec3 n11 = patchNormal(u1, v1);
            const Vec3 n01 = patchNormal(u0, v1);
            glNormal3f(n00.x, n00.y, n00.z); glVertex3f(p00.x, p00.y, p00.z);
            glNormal3f(n01.x, n01.y, n01.z); glVertex3f(p01.x, p01.y, p01.z);
            glNormal3f(n11.x, n11.y, n11.z); glVertex3f(p11.x, p11.y, p11.z);
            glNormal3f(n00.x, n00.y, n00.z); glVertex3f(p00.x, p00.y, p00.z);
            glNormal3f(n11.x, n11.y, n11.z); glVertex3f(p11.x, p11.y, p11.z);
            glNormal3f(n10.x, n10.y, n10.z); glVertex3f(p10.x, p10.y, p10.z);
        }
    }
    glEnd();
    drawPatchControlNet();
}

void drawOverlay() {
    const labui::Color accent = {
        kColors[gColorIndex].r, kColors[gColorIndex].g,
        kColors[gColorIndex].b, 1.0f
    };
    labui::beginOverlay(gWindowWidth, gWindowHeight);
    if (gShowHelp) {
        labui::panel(12.0f, gWindowHeight - 126.0f,
                     gWindowWidth - 24.0f, 114.0f, accent);
        labui::text(28.0f, gWindowHeight - 36.0f,
                    "LAB 05  /  CURVES + SURFACES",
                    labui::Color{0.95f, 0.97f, 1.0f, 1.0f}, true);
        char status[128];
        std::snprintf(status, sizeof(status), "ACTIVE: %s    MATERIAL: %d / %d",
                      kModeNames[gMode], gColorIndex + 1, kColorCount);
        labui::text(28.0f, gWindowHeight - 58.0f, status,
                    labui::Color{0.98f, 0.82f, 0.53f, 1.0f});
        const float tabWidth = (gWindowWidth - 92.0f) / 4.0f;
        for (int i = 0; i < MODE_COUNT; ++i) {
            const int row = i / 4;
            const int column = i % 4;
            char label[32];
            std::snprintf(label, sizeof(label), "%d  %s", i + 1,
                          i == BEZIER_CURVE ? "BEZIER CURVE" :
                          i == BEZIER_PATCH ? "BEZIER PATCH" : kModeNames[i]);
            labui::pill(28.0f + column * (tabWidth + 8.0f),
                        gWindowHeight - 88.0f - row * 28.0f,
                        tabWidth, 22.0f, label, gMode == i, accent);
        }

        labui::panel(12.0f, 12.0f, gWindowWidth - 24.0f, 68.0f, accent);
        labui::text(28.0f, 56.0f,
                    "Drag: orbit    Wheel / +/-: zoom    C: change color    Space: next object",
                    labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
        labui::text(28.0f, 34.0f,
                    "1-8 select   H hide controls   R reset view   Esc quit",
                    labui::Color{0.62f, 0.73f, 0.87f, 1.0f});
    } else {
        static const char* const titles[MODE_COUNT] = {
            "1. CYLINDER", "2. CONE", "3. SPHERE", "4. ELLIPSOID",
            "5. HYPERBOLOID", "6. TOROID",
            "7. BEZIER CURVE", "8. BEZIER SURFACE"
        };
        labui::text(20.0f, gWindowHeight - 28.0f, titles[gMode],
                    labui::Color{0.92f, 0.95f, 0.98f, 1.0f});
        labui::text(20.0f, 18.0f,
                    "Oxyz axes | Oxy grid | Drag: orbit | Wheel / +/-: zoom | H: controls",
                    labui::Color{0.68f, 0.74f, 0.82f, 1.0f});
    }
    labui::endOverlay();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -gZoom);
    glRotatef(gRotationX, 1.0f, 0.0f, 0.0f);
    glRotatef(gRotationY, 0.0f, 1.0f, 0.0f);

    const GLfloat lightPosition[] = {2.5f, 3.5f, 4.0f, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
    labui::referenceGrid(6.0f, -1.15f, 0.5f);
    const Color color = kColors[gColorIndex];
    glColor3f(color.r, color.g, color.b);

    switch (gMode) {
        case CYLINDER:
            drawMeshWithWireframe(gCylinder); break;
        case CONE:
            drawMeshWithWireframe(gCone); break;
        case SPHERE:
            drawMeshWithWireframe(gSphere); break;
        case ELLIPSOID:
            drawMeshWithWireframe(gEllipsoid); break;
        case HYPERBOLOID:
            drawMeshWithWireframe(gHyperboloid); break;
        case TOROID:
            drawMeshWithWireframe(gToroid); break;
        case BEZIER_CURVE: drawCurve(); break;
        case BEZIER_PATCH: drawBezierPatch(); break;
        default: break;
    }
    drawOverlay();
    glutSwapBuffers();
}

void reshape(int width, int height) {
    gWindowWidth = std::max(1, width);
    gWindowHeight = std::max(1, height);
    glViewport(0, 0, gWindowWidth, gWindowHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, static_cast<double>(gWindowWidth) / gWindowHeight,
                   0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(0);
    }
    if (key >= '1' && key <= '8') {
        gMode = static_cast<int>(key - '1');
    } else {
        switch (key) {
            case ' ': gMode = (gMode + 1) % MODE_COUNT; break;
            case 'c':
            case 'C': gColorIndex = (gColorIndex + 1) % kColorCount; break;
            case 'h':
            case 'H': gShowHelp = !gShowHelp; break;
            case '+':
            case '=': gZoom = std::max(2.0f, gZoom - 0.25f); break;
            case '-':
            case '_': gZoom = std::min(12.0f, gZoom + 0.25f); break;
            case 'r':
            case 'R':
                gRotationX = 22.0f;
                gRotationY = -30.0f;
                gZoom = 4.5f;
                break;
            default: break;
        }
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        gDragging = (state == GLUT_DOWN);
        gLastMouseX = x;
        gLastMouseY = y;
    } else if (state == GLUT_DOWN && button == 3) {
        gZoom = std::max(2.0f, gZoom - 0.25f);
    } else if (state == GLUT_DOWN && button == 4) {
        gZoom = std::min(12.0f, gZoom + 0.25f);
    }
    glutPostRedisplay();
}

void motion(int x, int y) {
    if (gDragging) {
        gRotationY += static_cast<float>(x - gLastMouseX) * 0.6f;
        gRotationX += static_cast<float>(y - gLastMouseY) * 0.6f;
        gLastMouseX = x;
        gLastMouseY = y;
        glutPostRedisplay();
    }
}

void initialize() {
    buildCylinder();
    buildCone();
    buildSpheroid(gSphere, 1.0f, 1.0f, 1.0f);
    buildSpheroid(gEllipsoid, 1.0f, 0.68f, 0.78f);
    buildHyperboloid();
    buildToroid();

    glClearColor(0.075f, 0.09f, 0.13f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    const GLfloat ambient[] = {0.24f, 0.24f, 0.24f, 1.0f};
    const GLfloat diffuse[] = {0.92f, 0.92f, 0.92f, 1.0f};
    const GLfloat specular[] = {0.25f, 0.25f, 0.25f, 1.0f};
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 28.0f);
    glShadeModel(GL_SMOOTH);
}

}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(gWindowWidth, gWindowHeight);
    glutCreateWindow("Lab 5 - Parametric Meshes and Bezier Geometry");
    initialize();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutMainLoop();
    return 0;
}
