#include <GL/freeglut.h>
#include "../common/lab_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

// Lab 3: 2-D homogeneous-coordinate transforms in FreeGLUT.
// All triangle edges are rasterized in software with Bresenham and emitted
// only as GL_POINTS.  No GL_LINE or GL_POLYGON drawing functions are used.

struct Matrix3 {
    double v[3][3];
};

struct Point {
    double x, y;
    Point() : x(0.0), y(0.0) {}
    Point(double px, double py) : x(px), y(py) {}
};

static const double PI = 3.14159265358979323846;
static const int WIDTH = 800;
static const int HEIGHT = 600;

enum Mode { TRANSLATE = 1, SCALE = 2, ROTATE = 3, REFLECT = 4 };

static Mode mode = TRANSLATE;
static Point originalA(220.0, 180.0);
static Point originalB(360.0, 180.0);
static Point originalC(290.0, 330.0);

// Return the homogeneous identity matrix used as the base for every 2D transform.
static Matrix3 identity()
{
    Matrix3 r = { { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } };
    return r;
}

// Multiply 3x3 homogeneous matrices; composition is applied right-to-left to points.
static Matrix3 multiply(const Matrix3 &a, const Matrix3 &b)
{
    Matrix3 r = { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } };
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                r.v[i][j] += a.v[i][k] * b.v[k][j];
    return r;
}

// Build the homogeneous translation matrix for vector (tx, ty).
static Matrix3 translation(double tx, double ty)
{
    Matrix3 r = identity();
    r.v[0][2] = tx;
    r.v[1][2] = ty;
    return r;
}

// Build a scale matrix; currentTransform wraps it with T(C) and T(-C) for a pivot.
static Matrix3 scaling(double sx, double sy)
{
    Matrix3 r = identity();
    r.v[0][0] = sx;
    r.v[1][1] = sy;
    return r;
}

// Build the counter-clockwise 2D rotation matrix around the origin.
static Matrix3 rotation(double radians)
{
    Matrix3 r = identity();
    double c = std::cos(radians);
    double s = std::sin(radians);
    r.v[0][0] = c;
    r.v[0][1] = -s;
    r.v[1][0] = s;
    r.v[1][1] = c;
    return r;
}

// Apply a homogeneous affine matrix to a 2D point whose implicit w coordinate is 1.
static Point transformPoint(const Matrix3 &m, Point p)
{
    double x = m.v[0][0] * p.x + m.v[0][1] * p.y + m.v[0][2];
    double y = m.v[1][0] * p.x + m.v[1][1] * p.y + m.v[1][2];
    return { x, y };
}

static void bresenham(int x0, int y0, int x1, int y1)
{
    // Integer Bresenham line rasterization.  Round transformed vertices first.
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        if (x0 >= 0 && x0 < WIDTH && y0 >= 0 && y0 < HEIGHT)
            glVertex2i(x0, y0);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * error;
        if (e2 >= dy) {
            error += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

static void drawOutline(Point a, Point b, Point c)
{
    int ax = static_cast<int>(std::lround(a.x));
    int ay = static_cast<int>(std::lround(a.y));
    int bx = static_cast<int>(std::lround(b.x));
    int by = static_cast<int>(std::lround(b.y));
    int cx = static_cast<int>(std::lround(c.x));
    int cy = static_cast<int>(std::lround(c.y));
    glBegin(GL_POINTS);
    bresenham(ax, ay, bx, by);
    bresenham(bx, by, cx, cy);
    bresenham(cx, cy, ax, ay);
    glEnd();
}

// Click workflow data
static Point click1(0.0, 0.0);
static Point click2(0.0, 0.0);
static bool haveClick1 = false;
static bool haveClick2 = false;
static bool haveCenter = false;
static Point center(400.0, 300.0);
static double scaleValue = 1.25;
static double angleDegrees = 45.0;
static int windowWidth = WIDTH;
static int windowHeight = HEIGHT;

// Reflect across y=mx+b by converting its signed-distance formula into a 3x3 matrix.
static Matrix3 reflectionMatrixFromLine(double m, double b)
{
    // y = mx+b written as mx - y + b = 0.
    // Reflection of (x,y) across Ax+By+C=0:
    // (x',y')=(x,y)-2(Ax+By+C)/(A^2+B^2)*(A,B).
    double A = m;
    double B = -1.0;
    double C = b;
    double denom = A * A + B * B;
    Matrix3 r = identity();
    r.v[0][0] = 1.0 - 2.0 * A * A / denom;
    r.v[0][1] = -2.0 * A * B / denom;
    r.v[0][2] = -2.0 * A * C / denom;
    r.v[1][0] = -2.0 * A * B / denom;
    r.v[1][1] = 1.0 - 2.0 * B * B / denom;
    r.v[1][2] = -2.0 * B * C / denom;
    return r;
}

static double lineSlope = 1.0;
static double lineIntercept = 0.0;
static bool haveLine = false;
static bool verticalLine = false;
static double verticalX = 0.0;

static Matrix3 reflectionMatrixFromLine(double m, double b);
static Matrix3 verticalReflectionMatrix(double x);
static Matrix3 lineReflectionTransform();

static Matrix3 currentTransform()
{
    if (mode == TRANSLATE) {
        if (haveClick1 && haveClick2)
            return translation(click2.x - click1.x, click2.y - click1.y);
        return identity();
    }
    if (mode == SCALE) {
        if (!haveCenter)
            return identity();
        // M = T(C) * S * T(-C)
        Matrix3 s = scaling(scaleValue, scaleValue);
        return multiply(translation(center.x, center.y),
                        multiply(s, translation(-center.x, -center.y)));
    }
    if (mode == ROTATE) {
        if (!haveCenter)
            return identity();
        // M = T(C) * R(angle) * T(-C)
        double radians = angleDegrees * PI / 180.0;
        Matrix3 r = rotation(radians);
        return multiply(translation(center.x, center.y),
                        multiply(r, translation(-center.x, -center.y)));
    }
    if (haveLine)
        return lineReflectionTransform();
    return identity();
}

static void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    glPointSize(1.0f);
    glColor3f(0.17f, 0.22f, 0.29f);
    glBegin(GL_POINTS);
    for (int x = 12; x < windowWidth; x += 24)
        for (int y = 12; y < windowHeight; y += 24)
            glVertex2i(x, y);
    glEnd();

    glColor3f(0.30f, 0.35f, 0.42f);
    glBegin(GL_POINTS);
    for (int x = 0; x < windowWidth; x += 48)
        for (int y = 0; y < windowHeight; ++y)
            glVertex2i(x, y);
    for (int y = 0; y < windowHeight; y += 48)
        for (int x = 0; x < windowWidth; ++x)
            glVertex2i(x, y);
    glEnd();
    glColor3f(0.55f, 0.61f, 0.69f);
    glBegin(GL_POINTS);
    for (int x = 0; x < windowWidth; ++x)
        glVertex2i(x, windowHeight / 2);
    for (int y = 0; y < windowHeight; ++y)
        glVertex2i(windowWidth / 2, y);
    glEnd();

    glColor3f(0.18f, 0.55f, 1.0f);
    glPointSize(2.0f);
    drawOutline(originalA, originalB, originalC);

    Matrix3 m = currentTransform();
    Point aa = transformPoint(m, originalA);
    Point bb = transformPoint(m, originalB);
    Point cc = transformPoint(m, originalC);
    glColor3f(1.0f, 0.25f, 0.35f);
    glPointSize(2.0f);
    drawOutline(aa, bb, cc);

    // Mark two-point workflow selections and the center.
    glPointSize(5.0f);
    glBegin(GL_POINTS);
    if (mode == TRANSLATE && haveClick1) {
        glColor3f(1.0f, 1.0f, 0.0f);
        glVertex2i(static_cast<int>(click1.x), static_cast<int>(click1.y));
    }
    if (mode == TRANSLATE && haveClick2) {
        glColor3f(1.0f, 1.0f, 0.0f);
        glVertex2i(static_cast<int>(click2.x), static_cast<int>(click2.y));
    }
    if ((mode == SCALE || mode == ROTATE) && haveCenter) {
        glColor3f(1.0f, 1.0f, 0.0f);
        glVertex2i(static_cast<int>(center.x), static_cast<int>(center.y));
    }
    if (mode == REFLECT && haveClick1) {
        glColor3f(1.0f, 1.0f, 0.0f);
        glVertex2i(static_cast<int>(click1.x), static_cast<int>(click1.y));
    }
    if (mode == REFLECT && haveClick2) {
        glColor3f(1.0f, 1.0f, 0.0f);
        glVertex2i(static_cast<int>(click2.x), static_cast<int>(click2.y));
    }
    glEnd();

    char line[160];
    if (mode == TRANSLATE) {
        if (haveClick1 && !haveClick2)
            std::snprintf(line, sizeof(line),
                "TRANSLATE: first point set; click destination for vector");
        else if (haveClick1 && haveClick2)
            std::snprintf(line, sizeof(line),
                "TRANSLATE vector: (%.1f, %.1f)",
                click2.x - click1.x, click2.y - click1.y);
        else
            std::snprintf(line, sizeof(line),
                "TRANSLATE: click start point, then destination");
    } else if (mode == SCALE) {
        std::snprintf(line, sizeof(line),
            "SCALE: %s +/- scale 0.10 (s=%.2f)",
            haveCenter ? "center selected" : "click center", scaleValue);
    } else if (mode == ROTATE) {
        std::snprintf(line, sizeof(line),
            "ROTATE: %s +/- angle 5 deg (angle=%.1f)",
            haveCenter ? "center selected" : "click center", angleDegrees);
    } else {
        if (haveLine)
            if (verticalLine)
                std::snprintf(line, sizeof(line),
                    "REFLECT across vertical line x = %.3f", verticalX);
            else
                std::snprintf(line, sizeof(line),
                    "REFLECT across y = %.3fx + %.3f", lineSlope, lineIntercept);
        else
            std::snprintf(line, sizeof(line),
                "REFLECT: click two points on the reflection line");
    }
    const labui::Color accent = {0.24f, 0.78f, 0.94f, 1.0f};
    labui::beginOverlay(windowWidth, windowHeight);
    labui::panel(12.0f, windowHeight - 116.0f, windowWidth - 24.0f,
                 104.0f, accent);
    labui::text(30.0f, windowHeight - 42.0f, "LAB 03  /  2D TRANSFORM STUDIO",
                labui::Color{0.95f, 0.97f, 1.0f, 1.0f}, true);
    labui::text(30.0f, windowHeight - 62.0f,
                "Homogeneous matrices  |  original ABC vs transformed A'B'C'",
                labui::Color{0.68f, 0.78f, 0.90f, 1.0f});
    const float tabY = windowHeight - 104.0f;
    const float tabWidth = std::min(170.0f, (windowWidth - 100.0f) / 4.0f);
    labui::pill(30.0f, tabY, tabWidth, 24.0f, "1 TRANSLATE",
                mode == TRANSLATE, accent);
    labui::pill(38.0f + tabWidth, tabY, tabWidth, 24.0f, "2 SCALE",
                mode == SCALE, accent);
    labui::pill(46.0f + tabWidth * 2.0f, tabY, tabWidth, 24.0f, "3 ROTATE",
                mode == ROTATE, accent);
    labui::pill(54.0f + tabWidth * 3.0f, tabY, tabWidth, 24.0f, "4 REFLECT",
                mode == REFLECT, accent);

    labui::panel(12.0f, 12.0f, windowWidth - 24.0f, 88.0f, accent);
    labui::text(30.0f, 76.0f, "CURRENT STEP",
                labui::Color{0.56f, 0.68f, 0.82f, 1.0f});
    labui::text(30.0f, 55.0f, line,
                labui::Color{0.98f, 0.82f, 0.53f, 1.0f}, true);
    labui::text(30.0f, 32.0f,
                "Click to choose vector / pivot / mirror line   |   +/- adjust   |   R reset",
                labui::Color{0.68f, 0.78f, 0.90f, 1.0f});
    labui::rectangle(windowWidth - 275.0f, 30.0f, 10.0f, 10.0f,
                     labui::Color{0.18f, 0.55f, 1.0f, 1.0f});
    labui::text(windowWidth - 258.0f, 30.0f, "ABC original",
                labui::Color{0.80f, 0.88f, 0.98f, 1.0f});
    labui::rectangle(windowWidth - 150.0f, 30.0f, 10.0f, 10.0f,
                     labui::Color{1.0f, 0.25f, 0.35f, 1.0f});
    labui::text(windowWidth - 133.0f, 30.0f, "A'B'C'",
                labui::Color{0.80f, 0.88f, 0.98f, 1.0f});
    labui::endOverlay();

    glutSwapBuffers();
}

static void reshape(int w, int h)
{
    windowWidth = w;
    windowHeight = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(w), 0.0, static_cast<double>(h), -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void mouse(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN)
        return;
    // FreeGLUT reports y from the top; convert to Cartesian y from the bottom.
    Point p = { static_cast<double>(x),
                static_cast<double>(windowHeight - y) };

    if (mode == SCALE || mode == ROTATE) {
        center = p;
        haveCenter = true;
    } else if (mode == TRANSLATE) {
        if (!haveClick1) {
            click1 = p;
            haveClick1 = true;
            haveClick2 = false;
        } else if (!haveClick2) {
            click2 = p;
            haveClick2 = true;
        } else {
            click1 = p;
            haveClick1 = true;
            haveClick2 = false;
        }
    } else if (mode == REFLECT) {
        if (!haveClick1) {
            click1 = p;
            haveClick1 = true;
            haveClick2 = false;
            haveLine = false;
        } else if (!haveClick2) {
            click2 = p;
            haveClick2 = true;
            if (std::abs(click2.x - click1.x) < 0.0001) {
                // A vertical line x=c is not representable as y=mx+b,
                // so retain it as a separate homogeneous matrix.
                lineSlope = 0.0;
                lineIntercept = click1.x;
                verticalLine = true;
                verticalX = click1.x;
                haveLine = true;
            } else {
                lineSlope = (click2.y - click1.y) /
                            (click2.x - click1.x);
                lineIntercept = click1.y - lineSlope * click1.x;
                verticalLine = false;
                haveLine = true;
            }
        } else {
            click1 = p;
            haveClick1 = true;
            haveClick2 = false;
            haveLine = false;
            verticalLine = false;
        }
    }
    glutPostRedisplay();
}

static Matrix3 verticalReflectionMatrix(double x)
{
    Matrix3 r = identity();
    r.v[0][0] = -1.0;
    r.v[0][2] = 2.0 * x;
    return r;
}

static void keyboard(unsigned char key, int, int)
{
    if (key >= '1' && key <= '4') {
        mode = static_cast<Mode>(key - '0');
        if (mode == SCALE || mode == ROTATE) {
            // Center may remain selected when switching transform modes.
        }
        glutPostRedisplay();
        return;
    }
    if (key == 'r' || key == 'R') {
        scaleValue = 1.25;
        angleDegrees = 45.0;
        glutPostRedisplay();
        return;
    }
    if (key == '+' || key == '=') {
        if (mode == SCALE)
            scaleValue += 0.10;
        else if (mode == ROTATE)
            angleDegrees += 5.0;
    } else if (key == '-' || key == '_') {
        if (mode == SCALE)
            scaleValue -= 0.10;
        else if (mode == ROTATE)
            angleDegrees -= 5.0;
    } else if (key == 27) {
        glutLeaveMainLoop();
    }
    glutPostRedisplay();
}

static Matrix3 lineReflectionTransform()
{
    if (verticalLine)
        return verticalReflectionMatrix(verticalX);
    return reflectionMatrixFromLine(lineSlope, lineIntercept);
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIDTH, HEIGHT);
    glutCreateWindow("Lab 3 - 2D Homogeneous Matrix Transformations");

    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);

    reshape(WIDTH, HEIGHT);
    glutMainLoop();
    return 0;
}
