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
static const int WIDTH = 1280;
static const int HEIGHT = 720;
static const int SIDEBAR_WIDTH = 220;
static const double GRID_UNIT = 32.0;

enum Mode { TRANSLATE = 1, SCALE = 2, ROTATE = 3, REFLECT = 4 };

static Mode mode = REFLECT;
static Point originalA(630.0, 250.0);
static Point originalB(870.0, 250.0);
static Point originalC(750.0, 470.0);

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
static Point center(750.0, 360.0);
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
static double lineIntercept = HEIGHT * 0.5 -
    (SIDEBAR_WIDTH + (WIDTH - SIDEBAR_WIDTH) * 0.5) + GRID_UNIT;
static bool haveLine = true;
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
    glColor3f(0.13f, 0.16f, 0.21f);
    glBegin(GL_POINTS);
    for (int x = SIDEBAR_WIDTH + 8; x < windowWidth; x += 16)
        for (int y = 8; y < windowHeight; y += 16)
            glVertex2i(x, y);
    glEnd();

    const double axisX = SIDEBAR_WIDTH +
        (windowWidth - SIDEBAR_WIDTH) * 0.5;
    const double axisY = windowHeight * 0.5;
    glColor3f(0.10f, 0.13f, 0.18f);
    glBegin(GL_POINTS);
    for (int unit = 1; axisX + unit * GRID_UNIT < windowWidth; ++unit) {
        const int x = static_cast<int>(axisX + unit * GRID_UNIT);
        for (int y = 0; y < windowHeight; ++y)
            glVertex2i(x, y);
    }
    for (int unit = 1; axisX - unit * GRID_UNIT >= SIDEBAR_WIDTH; ++unit) {
        const int x = static_cast<int>(axisX - unit * GRID_UNIT);
        for (int y = 0; y < windowHeight; ++y)
            glVertex2i(x, y);
    }
    for (int unit = 1; axisY + unit * GRID_UNIT < windowHeight; ++unit) {
        const int y = static_cast<int>(axisY + unit * GRID_UNIT);
        for (int x = SIDEBAR_WIDTH; x < windowWidth; ++x)
            glVertex2i(x, y);
    }
    for (int unit = 1; axisY - unit * GRID_UNIT >= 0; ++unit) {
        const int y = static_cast<int>(axisY - unit * GRID_UNIT);
        for (int x = SIDEBAR_WIDTH; x < windowWidth; ++x)
            glVertex2i(x, y);
    }
    glEnd();
    glColor3f(0.30f, 0.40f, 0.49f);
    glBegin(GL_POINTS);
    for (int x = SIDEBAR_WIDTH; x < windowWidth; ++x)
        glVertex2i(x, static_cast<int>(axisY));
    for (int y = 0; y < windowHeight; ++y)
        glVertex2i(static_cast<int>(axisX), y);
    glEnd();

    glColor3f(0.82f, 0.88f, 0.94f);
    glPointSize(2.0f);
    drawOutline(originalA, originalB, originalC);

    Matrix3 m = currentTransform();
    Point aa = transformPoint(m, originalA);
    Point bb = transformPoint(m, originalB);
    Point cc = transformPoint(m, originalC);
    glColor3f(1.0f, 0.36f, 0.39f);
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
                "Choose vector endpoint");
        else if (haveClick1 && haveClick2)
            std::snprintf(line, sizeof(line),
                "Vector (%.1f, %.1f) units",
                (click2.x - click1.x) / GRID_UNIT,
                (click2.y - click1.y) / GRID_UNIT);
        else
            std::snprintf(line, sizeof(line),
                "Choose vector start");
    } else if (mode == SCALE) {
        std::snprintf(line, sizeof(line),
            "Scale %s (%.2f)",
            haveCenter ? "at pivot" : "choose pivot", scaleValue);
    } else if (mode == ROTATE) {
        std::snprintf(line, sizeof(line),
            "Rotate %s (%.1f deg)",
            haveCenter ? "at pivot" : "choose pivot", angleDegrees);
    } else {
        if (haveLine)
            if (verticalLine)
                std::snprintf(line, sizeof(line),
                    "Mirror x = %.2f", (verticalX - axisX) / GRID_UNIT);
            else
                std::snprintf(line, sizeof(line),
                    "Mirror y=%.2fx%+.2f", lineSlope,
                    (lineSlope * axisX + lineIntercept - axisY) / GRID_UNIT);
        else
            std::snprintf(line, sizeof(line),
                "Choose two mirror points");
    }
    const labui::Color accent = {0.24f, 0.78f, 0.94f, 1.0f};
    labui::beginOverlay(windowWidth, windowHeight);
    labui::rectangle(0.0f, 0.0f, static_cast<float>(SIDEBAR_WIDTH),
                     static_cast<float>(windowHeight),
                     labui::Color{0.035f, 0.045f, 0.065f, 1.0f});
    labui::rectangle(static_cast<float>(SIDEBAR_WIDTH - 2), 0.0f, 2.0f,
                     static_cast<float>(windowHeight),
                     labui::Color{0.15f, 0.72f, 0.68f, 1.0f});
    labui::text(16.0f, windowHeight - 30.0f, "LAB 03",
                labui::Color{0.93f, 0.97f, 1.0f, 1.0f}, true);
    labui::text(16.0f, windowHeight - 49.0f, "2D GEOMETRIC TRANSFORMS",
                labui::Color{0.64f, 0.72f, 0.82f, 1.0f});
    labui::text(14.0f, windowHeight - 82.0f, "TRANSFORM",
                labui::Color{0.47f, 0.59f, 0.71f, 1.0f});

    const float rowWidth = SIDEBAR_WIDTH - 28.0f;
    const float rowHeight = 28.0f;
    const float firstRowY = windowHeight - 126.0f;
    labui::pill(14.0f, firstRowY, rowWidth, rowHeight, "T   TRANSLATE",
                mode == TRANSLATE, accent);
    labui::pill(14.0f, firstRowY - 36.0f, rowWidth, rowHeight,
                "S   SCALE ABOUT CENTER", mode == SCALE, accent);
    labui::pill(14.0f, firstRowY - 72.0f, rowWidth, rowHeight,
                "R   ROTATE ABOUT CENTER", mode == ROTATE, accent);
    labui::pill(14.0f, firstRowY - 108.0f, rowWidth, rowHeight,
                "M   REFLECT / 2 CLICKS", mode == REFLECT, accent);

    labui::divider(14.0f, windowHeight - 260.0f, rowWidth,
                   labui::Color{0.20f, 0.27f, 0.36f, 0.9f});
    labui::text(14.0f, windowHeight - 282.0f, "PARAMETERS",
                labui::Color{0.47f, 0.59f, 0.71f, 1.0f});
    char value[64];
    std::snprintf(value, sizeof(value), "SCALE     %.2f", scaleValue);
    labui::text(14.0f, windowHeight - 305.0f, value,
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    std::snprintf(value, sizeof(value), "ANGLE     %.1f deg", angleDegrees);
    labui::text(14.0f, windowHeight - 326.0f, value,
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    labui::text(14.0f, windowHeight - 360.0f, "QUICK ACTIONS",
                labui::Color{0.47f, 0.59f, 0.71f, 1.0f});
    labui::text(14.0f, windowHeight - 382.0f, "+ / -  adjust parameter",
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    labui::text(14.0f, windowHeight - 402.0f, "R       reset scale / angle",
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    labui::text(14.0f, windowHeight - 422.0f, "Click canvas to set points",
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});

    labui::divider(14.0f, windowHeight - 444.0f, rowWidth,
                   labui::Color{0.20f, 0.27f, 0.36f, 0.9f});
    labui::text(14.0f, windowHeight - 466.0f, "VERTEX COORDINATES",
                labui::Color{0.47f, 0.59f, 0.71f, 1.0f});
    std::snprintf(value, sizeof(value), "A  (%.1f, %.1f)",
                  (originalA.x - axisX) / GRID_UNIT,
                  (originalA.y - axisY) / GRID_UNIT);
    labui::text(14.0f, windowHeight - 489.0f, value,
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    std::snprintf(value, sizeof(value), "B  (%.1f, %.1f)",
                  (originalB.x - axisX) / GRID_UNIT,
                  (originalB.y - axisY) / GRID_UNIT);
    labui::text(14.0f, windowHeight - 509.0f, value,
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    std::snprintf(value, sizeof(value), "C  (%.1f, %.1f)",
                  (originalC.x - axisX) / GRID_UNIT,
                  (originalC.y - axisY) / GRID_UNIT);
    labui::text(14.0f, windowHeight - 529.0f, value,
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    labui::rectangle(14.0f, 54.0f, 9.0f, 9.0f,
                     labui::Color{0.82f, 0.88f, 0.94f, 1.0f});
    labui::text(30.0f, 54.0f, "ABC ORIGINAL",
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    labui::rectangle(14.0f, 34.0f, 9.0f, 9.0f,
                     labui::Color{1.0f, 0.36f, 0.39f, 1.0f});
    labui::text(30.0f, 34.0f, "A'B'C' TRANSFORMED",
                labui::Color{0.84f, 0.89f, 0.95f, 1.0f});
    labui::text(14.0f, 14.0f, line,
                labui::Color{0.98f, 0.78f, 0.45f, 1.0f});

    for (int unit = 1; axisX + unit * GRID_UNIT < windowWidth; ++unit) {
        char label[16];
        std::snprintf(label, sizeof(label), "%d", unit);
        labui::centeredText(static_cast<float>(axisX + unit * GRID_UNIT - 10.0),
                            static_cast<float>(axisY - 18.0), 20.0f, label,
                            labui::Color{0.45f, 0.54f, 0.64f, 1.0f});
    }
    for (int unit = 1; axisX - unit * GRID_UNIT >= SIDEBAR_WIDTH; ++unit) {
        char label[16];
        std::snprintf(label, sizeof(label), "%d", -unit);
        labui::centeredText(static_cast<float>(axisX - unit * GRID_UNIT - 10.0),
                            static_cast<float>(axisY - 18.0), 20.0f, label,
                            labui::Color{0.45f, 0.54f, 0.64f, 1.0f});
    }
    for (int unit = 1; axisY + unit * GRID_UNIT < windowHeight; ++unit) {
        char label[16];
        std::snprintf(label, sizeof(label), "%d", unit);
        labui::text(static_cast<float>(axisX + 6.0),
                    static_cast<float>(axisY + unit * GRID_UNIT - 4.0),
                    label, labui::Color{0.45f, 0.54f, 0.64f, 1.0f});
    }
    for (int unit = 1; axisY - unit * GRID_UNIT >= 0; ++unit) {
        char label[16];
        std::snprintf(label, sizeof(label), "%d", -unit);
        labui::text(static_cast<float>(axisX + 6.0),
                    static_cast<float>(axisY - unit * GRID_UNIT - 4.0),
                    label, labui::Color{0.45f, 0.54f, 0.64f, 1.0f});
    }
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
    const int clickY = windowHeight - y;
    const float firstRowY = windowHeight - 126.0f;
    for (int row = 0; row < 4; ++row) {
        const float rowY = firstRowY - 36.0f * row;
        if (x >= 14 && x < SIDEBAR_WIDTH - 14 &&
            clickY >= rowY && clickY <= rowY + 28.0f) {
            mode = static_cast<Mode>(row + 1);
            glutPostRedisplay();
            return;
        }
    }
    if (x < SIDEBAR_WIDTH)
        return;
    // FreeGLUT reports y from the top; convert to Cartesian y from the bottom.
    Point p = { static_cast<double>(x),
                static_cast<double>(clickY) };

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
