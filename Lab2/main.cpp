/*
 * Lab 2 - Line clipping and polygon fill (FreeGLUT, C++14)
 *
 * Input format (input.txt; searched in the current directory, Lab2\input.txt,
 * ..\input.txt, and beside or one directory above the executable):
 *   n
 *   x0 y0
 *   x1 y1
 *   ...
 *   x(n-1) y(n-1)
 * Coordinates are integer pixels.  The polygon is closed automatically.
 *
 * Controls:
 *   1 - Cohen-Sutherland clipping (left mouse: first/second segment endpoint)
 *   2 - Binary-subdivision clipping (left mouse: first/second segment endpoint)
 *   3 - Recursive boundary fill (left mouse: seed point)
 *   4 - Iterative stack boundary fill (left mouse: seed point)
 *   5 - Scanline fill (left mouse: seed is unnecessary)
 *   0 - Return to the geometric submission artwork
 *   L - Reload input.txt
 *   R - Reset segment, seed, and fill
 *   C - Clear fill pixels
 *   ESC - Exit
 *
 * The clipping rectangle is drawn with CPU points.  All clipping and filling
 * rasterization is performed in CPU; putPixel batches points and display()
 * renders them exclusively with glBegin(GL_POINTS).
 */

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <GL/freeglut.h>
#include "../common/lab_ui.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stack>
#include <string>
#include <vector>

struct Pixel {
    int x, y;
};

static const int W = 900;
static const int H = 650;
static const int PANEL_W = 220;
static const int CLIP_X0 = 300;
static const int CLIP_Y0 = 110;
static const int CLIP_X1 = 760;
static const int CLIP_Y1 = 560;

enum ClipMethod { CLIP_COHEN = 0, CLIP_BINARY = 1 };
enum WorkMode { MODE_CLIP = 0, MODE_FILL = 1 };
enum FillMethod { FILL_RECURSIVE = 0, FILL_ITERATIVE = 1, FILL_SCANLINE = 2 };

static WorkMode gMode = MODE_FILL;
static ClipMethod gClipMethod = CLIP_COHEN;
static FillMethod gFillMethod = FILL_SCANLINE;
static bool gShowcase = true;

static Pixel gA = {-1, -1};
static Pixel gB = {-1, -1};
static bool gHaveA = false;
static Pixel gSeed = {520, 330};
static std::vector<Pixel> gPolygon;
static std::vector<Pixel> gFillPixels;
static std::vector<Pixel> gBatch;
static std::string gStatus = "Polygon not loaded";
static std::vector<std::string> gExecutableInputPaths;

// Storage key is y * W + x.  Pixel coordinates are clamped before use.
static std::vector<unsigned char> gFillGrid;

static void putPixel(int x, int y) {
    if (x >= 0 && x < W && y >= 0 && y < H)
        gBatch.push_back(Pixel{x, y});
}

static void linePoints(int x0, int y0, int x1, int y1) {
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        putPixel(x0, y0);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

// Encode left/right/bottom/top as four bits for Cohen-Sutherland clipping.
static unsigned char regionCode(int x, int y) {
    unsigned char code = 0;
    if (x < CLIP_X0) code |= 1;
    else if (x > CLIP_X1) code |= 2;
    if (y < CLIP_Y0) code |= 4;
    else if (y > CLIP_Y1) code |= 8;
    return code;
}

// Repeatedly accept, reject, or intersect an outside endpoint with a clip edge.
static bool cohenSutherland(Pixel p1, Pixel p2, Pixel& q1, Pixel& q2) {
    double x1 = p1.x, y1 = p1.y;
    double x2 = p2.x, y2 = p2.y;
    unsigned char c1 = regionCode((int)x1, (int)y1);
    unsigned char c2 = regionCode((int)x2, (int)y2);
    for (;;) {
        if ((c1 | c2) == 0) {
            q1 = Pixel{(int)std::round(x1), (int)std::round(y1)};
            q2 = Pixel{(int)std::round(x2), (int)std::round(y2)};
            return true;
        }
        if ((c1 & c2) != 0)
            return false;

        unsigned char out = c1 ? c1 : c2;
        double x = 0.0, y = 0.0;
        if (out & 8) {
            y = CLIP_Y1;
            x = x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        } else if (out & 4) {
            y = CLIP_Y0;
            x = x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        } else if (out & 2) {
            x = CLIP_X1;
            y = y1 + (y2 - y1) * (x - x1) / (x2 - x1);
        } else if (out & 1) {
            x = CLIP_X0;
            y = y1 + (y2 - y1) * (x - x1) / (x2 - x1);
        }
        if (out == c1) {
            x1 = x; y1 = y; c1 = regionCode((int)std::round(x), (int)std::round(y));
        } else {
            x2 = x; y2 = y; c2 = regionCode((int)std::round(x), (int)std::round(y));
        }
    }
}

static bool binaryVisible(Pixel p) {
    return p.x >= CLIP_X0 && p.x <= CLIP_X1 &&
           p.y >= CLIP_Y0 && p.y <= CLIP_Y1;
}

static bool binaryClip(Pixel p1, Pixel p2, Pixel& q1, Pixel& q2) {
    // Binary subdivision: repeatedly split the segment at its midpoint and
    // discard the half whose endpoints are outside the clipping rectangle.
    Pixel p1s = p1, p2s = p2;
    if (p1s.x == p2s.x && p1s.y == p2s.y)
        return binaryVisible(p1s);

    double dx = (double)p2.x - p1.x;
    double dy = (double)p2.y - p1.y;

    double enter = 0.0;
    if (!binaryVisible(p1)) {
        double lo = 0.0, hi = 1.0;
        for (int i = 0; i < 24; ++i) {
            double mid = (lo + hi) * 0.5;
            Pixel pm = Pixel{(int)std::round(p1.x + mid * dx),
                             (int)std::round(p1.y + mid * dy)};
            if (binaryVisible(pm)) {
                hi = mid;
            } else {
                lo = mid;
            }
        }
        enter = hi;
    }

    double leave = 1.0;
    if (!binaryVisible(p2)) {
        double lo = 0.0, hi = 1.0;
        for (int i = 0; i < 24; ++i) {
            double mid = (lo + hi) * 0.5;
            Pixel pm = Pixel{(int)std::round(p1.x + mid * dx),
                             (int)std::round(p1.y + mid * dy)};
            if (binaryVisible(pm)) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        leave = lo;
    }

    if (enter > leave)
        return false;
    q1 = Pixel{(int)std::round(p1.x + enter * dx),
               (int)std::round(p1.y + enter * dy)};
    q2 = Pixel{(int)std::round(p1.x + leave * dx),
               (int)std::round(p1.y + leave * dy)};
    return binaryVisible(q1) && binaryVisible(q2);
}

static void clearFill() {
    gFillPixels.clear();
    gFillGrid.assign(W * H, 0);
}

static bool inCanvas(int x, int y) {
    return x >= PANEL_W && x < W && y >= 0 && y < H;
}

static void makeBoundaryGrid() {
    gFillGrid.assign(W * H, 0);
    for (std::size_t i = 0; i < gPolygon.size(); ++i) {
        Pixel a = gPolygon[i];
        Pixel b = gPolygon[(i + 1) % gPolygon.size()];
        gBatch.clear();
        linePoints(a.x, a.y, b.x, b.y);
        for (std::size_t k = 0; k < gBatch.size(); ++k) {
            Pixel p = gBatch[k];
            gFillGrid[p.y * W + p.x] = 1;
        }
    }
    gBatch.clear();
}

// Fill horizontal runs with an explicit stack; neighboring rows add new run seeds.
static void iterativeSpanFill(int sx, int sy) {
    std::stack<Pixel> spans;
    spans.push(Pixel{sx, sy});
    while (!spans.empty()) {
        Pixel seed = spans.top();
        spans.pop();
        if (!inCanvas(seed.x, seed.y) ||
            gFillGrid[seed.y * W + seed.x] != 0)
            continue;

        int left = seed.x;
        int right = seed.x;
        while (left > PANEL_W && gFillGrid[seed.y * W + left - 1] == 0)
            --left;
        while (right + 1 < W && gFillGrid[seed.y * W + right + 1] == 0)
            ++right;
        for (int x = left; x <= right; ++x) {
            gFillGrid[seed.y * W + x] = 2;
            gFillPixels.push_back(Pixel{x, seed.y});
        }

        for (int offset = -1; offset <= 1; offset += 2) {
            int adjacentY = seed.y + offset;
            if (adjacentY < 0 || adjacentY >= H)
                continue;
            bool inRun = false;
            for (int x = left; x <= right; ++x) {
                bool unfilled = gFillGrid[adjacentY * W + x] == 0;
                if (unfilled && !inRun)
                    spans.push(Pixel{x, adjacentY});
                inRun = unfilled;
            }
        }
    }
}

// Recursive span fill visits adjacent-row runs, with an iterative fallback at safe depth.
static void recursiveSpanFill(int sx, int sy, int depth) {
    static const int MAX_RECURSION_DEPTH = 128;
    if (!inCanvas(sx, sy) || gFillGrid[sy * W + sx] != 0)
        return;
    if (depth >= MAX_RECURSION_DEPTH) {
        iterativeSpanFill(sx, sy);
        return;
    }

    int left = sx;
    int right = sx;
    while (left > PANEL_W && gFillGrid[sy * W + left - 1] == 0)
        --left;
    while (right + 1 < W && gFillGrid[sy * W + right + 1] == 0)
        ++right;
    for (int x = left; x <= right; ++x) {
        gFillGrid[sy * W + x] = 2;
        gFillPixels.push_back(Pixel{x, sy});
    }

    for (int offset = -1; offset <= 1; offset += 2) {
        int adjacentY = sy + offset;
        if (adjacentY < 0 || adjacentY >= H)
            continue;
        bool inRun = false;
        for (int x = left; x <= right; ++x) {
            bool unfilled = gFillGrid[adjacentY * W + x] == 0;
            if (unfilled && !inRun)
                recursiveSpanFill(x, adjacentY, depth + 1);
            inRun = unfilled;
        }
    }
}

// Four-connected boundary fill marks each reachable interior cell once using a stack.
static void iterativeBoundaryFill(int sx, int sy) {
    std::stack<Pixel> st;
    st.push(Pixel{sx, sy});
    while (!st.empty()) {
        Pixel p = st.top();
        st.pop();
        if (!inCanvas(p.x, p.y)) continue;
        unsigned char& cell = gFillGrid[p.y * W + p.x];
        if (cell != 0) continue;
        cell = 2;
        gFillPixels.push_back(p);
        st.push(Pixel{p.x + 1, p.y});
        st.push(Pixel{p.x - 1, p.y});
        st.push(Pixel{p.x, p.y + 1});
        st.push(Pixel{p.x, p.y - 1});
    }
}

// Intersect scanlines with polygon edges and append the sorted interior spans.
static void appendScanlinePolygon(const std::vector<Pixel>& polygon,
                                  std::vector<Pixel>& pixels,
                                  int minX, int maxX, int minY, int maxY) {
    if (polygon.size() < 3) return;
    int ymin = polygon[0].y, ymax = polygon[0].y;
    for (std::size_t i = 1; i < polygon.size(); ++i) {
        ymin = std::min(ymin, polygon[i].y);
        ymax = std::max(ymax, polygon[i].y);
    }
    ymin = std::max(minY, ymin);
    ymax = std::min(maxY, ymax);
    for (int y = ymin; y <= ymax; ++y) {
        std::vector<int> xs;
        for (std::size_t i = 0, j = polygon.size() - 1;
             i < polygon.size(); j = i++) {
            Pixel a = polygon[j], b = polygon[i];
            if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) {
                double x = (double)a.x +
                           (double)(y - a.y) * (double)(b.x - a.x) /
                           (double)(b.y - a.y);
                xs.push_back((int)std::round(x));
            }
        }
        std::sort(xs.begin(), xs.end());
        for (std::size_t i = 0; i + 1 < xs.size(); i += 2) {
            int x0 = std::max(minX, xs[i]);
            int x1 = std::min(maxX, xs[i + 1]);
            for (int x = x0; x <= x1; ++x)
                pixels.push_back(Pixel{x, y});
        }
    }
}

// Fill each submitted polygon via the same CPU scanline rasterizer.
static void scanlineFill() {
    appendScanlinePolygon(gPolygon, gFillPixels, PANEL_W, W - 1, 0, H - 1);
}

static void runFill() {
    clearFill();
    makeBoundaryGrid();
    if (gFillMethod == FILL_RECURSIVE)
        recursiveSpanFill(gSeed.x, gSeed.y, 0);
    else if (gFillMethod == FILL_ITERATIVE)
        iterativeBoundaryFill(gSeed.x, gSeed.y);
    else
        scanlineFill();
}

static std::string inputBesideExecutable(const std::string& executablePath) {
    std::string::size_type separator = executablePath.find_last_of("\\/");
    if (separator == std::string::npos)
        return std::string();
    return executablePath.substr(0, separator + 1) + "input.txt";
}

static std::string inputAboveExecutableDirectory(
    const std::string& executablePath) {
    std::string::size_type separator = executablePath.find_last_of("\\/");
    if (separator == std::string::npos)
        return std::string();
    std::string directory = executablePath.substr(0, separator);
    std::string::size_type parentSeparator = directory.find_last_of("\\/");
    if (parentSeparator == std::string::npos)
        return std::string();
    return directory.substr(0, parentSeparator + 1) + "input.txt";
}

static void addExecutableInputPaths(const std::string& executablePath) {
    std::string sibling = inputBesideExecutable(executablePath);
    if (!sibling.empty())
        gExecutableInputPaths.push_back(sibling);
    std::string parent = inputAboveExecutableDirectory(executablePath);
    if (!parent.empty())
        gExecutableInputPaths.push_back(parent);
}

static void initializeExecutableInputPaths(const char* argv0) {
    if (argv0 != NULL)
        addExecutableInputPaths(argv0);

    char executablePath[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, executablePath, MAX_PATH);
    if (length > 0 && length < MAX_PATH)
        addExecutableInputPaths(std::string(executablePath, length));
}

static bool loadPolygon(const char* path) {
    std::vector<std::string> candidates;
    candidates.push_back(path);
    if (std::string(path) == "input.txt") {
        candidates.push_back("Lab2\\input.txt");
        candidates.push_back("..\\input.txt");
        candidates.insert(candidates.end(), gExecutableInputPaths.begin(),
                          gExecutableInputPaths.end());
    }

    bool openedFile = false;
    std::string invalidPath;
    for (std::size_t candidateIndex = 0;
         candidateIndex < candidates.size(); ++candidateIndex) {
        std::ifstream in(candidates[candidateIndex].c_str());
        if (!in)
            continue;
        openedFile = true;

        int n = 0;
        if (!(in >> n) || n < 3) {
            invalidPath = candidates[candidateIndex];
            continue;
        }
        std::vector<Pixel> p;
        bool valid = true;
        for (int i = 0; i < n; ++i) {
            int x, y;
            if (!(in >> x >> y)) {
                valid = false;
                break;
            }
            p.push_back(Pixel{x, y});
        }
        if (!valid) {
            invalidPath = candidates[candidateIndex];
            continue;
        }

        gPolygon.swap(p);
        int sx = 0, sy = 0;
        for (std::size_t i = 0; i < gPolygon.size(); ++i) {
            sx += gPolygon[i].x;
            sy += gPolygon[i].y;
        }
        gSeed = Pixel{sx / (int)gPolygon.size(), sy / (int)gPolygon.size()};
        clearFill();
        makeBoundaryGrid();
        gStatus = "Polygon loaded";
        if (gMode == MODE_FILL)
            runFill();
        std::cout << "Loaded polygon from " << candidates[candidateIndex] << std::endl;
        return true;
    }

    if (openedFile) {
        gStatus = "Invalid polygon data";
        std::cerr << "Invalid polygon data in " << invalidPath << "\n";
    } else {
        gStatus = "Polygon file not found";
        std::cerr << "Could not open polygon file; tried";
        for (std::size_t i = 0; i < candidates.size(); ++i)
            std::cerr << (i == 0 ? " " : " and ") << candidates[i];
        std::cerr << "\n";
    }
    return false;
}

static void drawShowcasePolygon(const std::vector<Pixel>& polygon,
                                const labui::Color& fill,
                                float outlineSize = 3.0f) {
    if (polygon.size() < 2)
        return;
    std::vector<Pixel> pixels;
    appendScanlinePolygon(polygon, pixels, 0, W - 1, 0, H - 1);
    glPointSize(1.0f);
    glColor3f(fill.r, fill.g, fill.b);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < pixels.size(); ++i)
        glVertex2i(pixels[i].x, pixels[i].y);
    glEnd();

    gBatch.clear();
    for (std::size_t i = 0; i < polygon.size(); ++i)
        linePoints(polygon[i].x, polygon[i].y,
                   polygon[(i + 1) % polygon.size()].x,
                   polygon[(i + 1) % polygon.size()].y);
    glColor3f(0.055f, 0.075f, 0.12f);
    glPointSize(outlineSize);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < gBatch.size(); ++i)
        glVertex2i(gBatch[i].x, gBatch[i].y);
    glEnd();
    glPointSize(1.0f);
}

static void drawShowcasePolygonOutline(const std::vector<Pixel>& polygon,
                                       float outlineSize) {
    if (polygon.size() < 2)
        return;
    gBatch.clear();
    for (std::size_t i = 0; i < polygon.size(); ++i)
        linePoints(polygon[i].x, polygon[i].y,
                   polygon[(i + 1) % polygon.size()].x,
                   polygon[(i + 1) % polygon.size()].y);
    glColor3f(0.055f, 0.075f, 0.12f);
    glPointSize(outlineSize);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < gBatch.size(); ++i)
        glVertex2i(gBatch[i].x, gBatch[i].y);
    glEnd();
    glPointSize(1.0f);
}

static void drawShowcaseCircle(int cx, int cy, int radius,
                               const labui::Color& fill) {
    glPointSize(1.0f);
    glColor3f(fill.r, fill.g, fill.b);
    glBegin(GL_POINTS);
    for (int dy = -radius; dy <= radius; ++dy) {
        const int halfWidth = static_cast<int>(std::floor(std::sqrt(
            static_cast<double>(radius * radius - dy * dy))));
        for (int dx = -halfWidth; dx <= halfWidth; ++dx)
            glVertex2i(cx + dx, cy + dy);
    }
    glEnd();

    gBatch.clear();
    int x = radius;
    int y = 0;
    int decision = 1 - radius;
    while (x >= y) {
        gBatch.push_back(Pixel{cx + x, cy + y});
        gBatch.push_back(Pixel{cx + y, cy + x});
        gBatch.push_back(Pixel{cx - y, cy + x});
        gBatch.push_back(Pixel{cx - x, cy + y});
        gBatch.push_back(Pixel{cx - x, cy - y});
        gBatch.push_back(Pixel{cx - y, cy - x});
        gBatch.push_back(Pixel{cx + y, cy - x});
        gBatch.push_back(Pixel{cx + x, cy - y});
        ++y;
        if (decision <= 0) {
            decision += 2 * y + 1;
        } else {
            --x;
            decision += 2 * (y - x) + 1;
        }
    }
    glColor3f(0.055f, 0.075f, 0.12f);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < gBatch.size(); ++i)
        glVertex2i(gBatch[i].x, gBatch[i].y);
    glEnd();
    glPointSize(1.0f);
}

static std::vector<Pixel> regularPolygon(int cx, int cy, int radius,
                                         int sides, double startAngle) {
    std::vector<Pixel> polygon;
    for (int i = 0; i < sides; ++i) {
        const double angle = startAngle +
            2.0 * 3.14159265358979323846 * i / sides;
        polygon.push_back(Pixel{
            static_cast<int>(std::lround(cx + radius * std::cos(angle))),
            static_cast<int>(std::lround(cy + radius * std::sin(angle)))
        });
    }
    return polygon;
}

static void drawSubmissionArtwork() {
    const labui::Color ink = {0.055f, 0.075f, 0.12f, 1.0f};
    const std::vector<Pixel> square = {
        Pixel{48, 145}, Pixel{382, 145}, Pixel{382, 479}, Pixel{48, 479}
    };
    const std::vector<Pixel> triangle = {
        Pixel{215, 445}, Pixel{100, 242}, Pixel{330, 242}
    };
    const std::vector<Pixel> hexagon =
        regularPolygon(675, 312, 178, 6, 1.5707963267948966);
    const labui::Color rimColors[6] = {
        {0.96f, 0.22f, 0.36f, 1.0f}, {1.0f, 0.60f, 0.12f, 1.0f},
        {0.13f, 0.76f, 0.49f, 1.0f}, {0.25f, 0.62f, 0.95f, 1.0f},
        {0.92f, 0.37f, 0.73f, 1.0f}, {0.99f, 0.81f, 0.16f, 1.0f}
    };
    const labui::Color white = {1.0f, 1.0f, 1.0f, 1.0f};

    drawShowcasePolygon(square, labui::Color{0.98f, 0.39f, 0.43f, 1.0f}, 4.0f);
    drawShowcaseCircle(215, 312, 133, white);
    drawShowcasePolygon(triangle, labui::Color{1.0f, 0.61f, 0.17f, 1.0f}, 4.0f);

    for (std::size_t i = 0; i < hexagon.size(); ++i) {
        const std::vector<Pixel> wedge = {
            Pixel{675, 312}, hexagon[i],
            hexagon[(i + 1) % hexagon.size()]
        };
        drawShowcasePolygon(wedge, rimColors[i], 1.0f);
    }
    drawShowcaseCircle(675, 312, 139, white);

    const std::vector<Pixel> upTriangle = {
        Pixel{675, 455}, Pixel{548, 236}, Pixel{802, 236}
    };
    const std::vector<Pixel> downTriangle = {
        Pixel{548, 388}, Pixel{802, 388}, Pixel{675, 169}
    };
    drawShowcasePolygon(upTriangle, labui::Color{0.20f, 0.78f, 0.47f, 1.0f}, 5.0f);
    drawShowcasePolygon(downTriangle, labui::Color{0.22f, 0.71f, 0.94f, 1.0f}, 5.0f);
    const std::vector<Pixel> centerHexagon =
        regularPolygon(675, 312, 78, 6, 1.5707963267948966);
    drawShowcasePolygon(centerHexagon, labui::Color{1.0f, 0.69f, 0.34f, 1.0f}, 5.0f);
    drawShowcasePolygonOutline(upTriangle, 5.0f);
    drawShowcasePolygonOutline(downTriangle, 5.0f);
    drawShowcasePolygonOutline(centerHexagon, 5.0f);
    drawShowcasePolygonOutline(hexagon, 4.0f);

    labui::beginOverlay(W, H);
    labui::text(24.0f, H - 30.0f, "LAB 02  /  POLYGON COLOR STUDIES",
                ink, true);
    labui::text(24.0f, 20.0f,
                "0  ARTWORK     1-2  CLIPPING     3-5  FILL input.txt",
                labui::Color{0.24f, 0.29f, 0.36f, 1.0f});
    labui::endOverlay();
}

static void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    if (gShowcase) {
        drawSubmissionArtwork();
        glutSwapBuffers();
        return;
    }

    // A light plotting grid recalls the submitted clipping/fill exercises.
    glPointSize(1.0f);
    glColor3f(0.91f, 0.93f, 0.96f);
    glBegin(GL_POINTS);
    for (int x = PANEL_W + 16; x < W; x += 32) {
        for (int y = 16; y < H; y += 32) {
            glVertex2i(x, y);
        }
    }
    glColor3f(0.73f, 0.78f, 0.84f);
    for (int x = PANEL_W + 16; x < W; ++x) {
        glVertex2i(x, H / 2);
    }
    for (int y = 0; y < H; ++y) {
        glVertex2i((PANEL_W + W) / 2, y);
    }
    glEnd();

    const labui::Color accent = {1.0f, 0.40f, 0.66f, 1.0f};
    labui::beginOverlay(W, H);
    labui::panel(8.0f, 8.0f, PANEL_W - 16.0f, H - 16.0f, accent);
    labui::text(20.0f, H - 42.0f, "LAB 02  /  CLIP + FILL",
                labui::Color{0.95f, 0.97f, 1.0f, 1.0f}, true);
    labui::text(20.0f, H - 62.0f, "FLOWER POLYGON STUDY",
                labui::Color{0.70f, 0.78f, 0.90f, 1.0f});

    labui::pill(18.0f, H - 112.0f, 86.0f, 25.0f, "1 COHEN",
        gMode == MODE_CLIP && gClipMethod == CLIP_COHEN, accent);
    labui::pill(110.0f, H - 112.0f, 86.0f, 25.0f, "2 BINARY",
        gMode == MODE_CLIP && gClipMethod == CLIP_BINARY, accent);
    labui::pill(18.0f, H - 144.0f, 86.0f, 25.0f, "3 RECURSIVE",
        gMode == MODE_FILL && gFillMethod == FILL_RECURSIVE, accent);
    labui::pill(110.0f, H - 144.0f, 86.0f, 25.0f, "4 STACK",
        gMode == MODE_FILL && gFillMethod == FILL_ITERATIVE, accent);
    labui::pill(18.0f, H - 176.0f, 178.0f, 25.0f, "5 SCANLINE",
        gMode == MODE_FILL && gFillMethod == FILL_SCANLINE, accent);

    labui::divider(20.0f, H - 194.0f, 176.0f,
                   labui::Color{0.20f, 0.28f, 0.38f, 0.8f});
    labui::text(20.0f, H - 218.0f, "ACTIVE ALGORITHM",
                labui::Color{0.55f, 0.68f, 0.82f, 1.0f});
    const char* activeMode = gMode == MODE_CLIP
        ? (gClipMethod == CLIP_COHEN ? "Cohen-Sutherland" : "Binary subdivision")
        : (gFillMethod == FILL_RECURSIVE ? "Recursive boundary fill"
           : gFillMethod == FILL_ITERATIVE ? "Iterative stack fill"
                                           : "Scanline polygon fill");
    labui::text(20.0f, H - 240.0f, activeMode,
                labui::Color{1.0f, 0.78f, 0.40f, 1.0f});
    labui::text(20.0f, H - 274.0f, "MOUSE WORKFLOW",
                labui::Color{0.55f, 0.68f, 0.82f, 1.0f});
    labui::text(20.0f, H - 296.0f, "Clip: click 2 endpoints",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::text(20.0f, H - 316.0f, "Fill: click a seed point",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::text(20.0f, H - 338.0f, "L reload  C clear  R reset",
                labui::Color{0.66f, 0.75f, 0.87f, 1.0f});

    labui::divider(20.0f, H - 356.0f, 176.0f,
                   labui::Color{0.20f, 0.28f, 0.38f, 0.8f});
    labui::text(20.0f, H - 380.0f, "COLOR KEY",
                labui::Color{0.55f, 0.68f, 0.82f, 1.0f});
    labui::rectangle(20.0f, H - 400.0f, 9.0f, 9.0f,
                     labui::Color{0.08f, 0.11f, 0.17f, 1.0f});
    labui::text(38.0f, H - 400.0f, "Polygon outline",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::rectangle(20.0f, H - 422.0f, 9.0f, 9.0f,
                     labui::Color{0.20f, 0.78f, 0.91f, 1.0f});
    labui::text(38.0f, H - 422.0f, "Fill pixels",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::rectangle(20.0f, H - 444.0f, 9.0f, 9.0f,
                     labui::Color{1.0f, 0.78f, 0.40f, 1.0f});
    labui::text(38.0f, H - 444.0f, "Clip window",
                labui::Color{0.86f, 0.90f, 0.96f, 1.0f});
    labui::roundedRectangle(PANEL_W + 16.0f, H - 42.0f, 238.0f, 26.0f,
                            12.0f, labui::Color{0.035f, 0.055f, 0.085f, 0.86f});
    labui::text(PANEL_W + 29.0f, H - 34.0f,
                "FLOWER SAMPLE  /  input.txt",
                labui::Color{0.94f, 0.72f, 0.86f, 1.0f});

    if (gMode == MODE_CLIP) {
        gBatch.clear();
        // Clipping window, drawn by CPU Bresenham-style points.
        linePoints(CLIP_X0, CLIP_Y0, CLIP_X1, CLIP_Y0);
        linePoints(CLIP_X1, CLIP_Y0, CLIP_X1, CLIP_Y1);
        linePoints(CLIP_X1, CLIP_Y1, CLIP_X0, CLIP_Y1);
        linePoints(CLIP_X0, CLIP_Y1, CLIP_X0, CLIP_Y0);
        glColor3f(1.0f, 0.55f, 0.0f);
        glBegin(GL_POINTS);
        for (std::size_t i = 0; i < gBatch.size(); ++i)
            glVertex2i(gBatch[i].x, gBatch[i].y);
        glEnd();
    }

    // Polygon boundary.
    gBatch.clear();
    for (std::size_t i = 0; i < gPolygon.size(); ++i)
        linePoints(gPolygon[i].x, gPolygon[i].y,
                   gPolygon[(i + 1) % gPolygon.size()].x,
                   gPolygon[(i + 1) % gPolygon.size()].y);
    glColor3f(0.08f, 0.11f, 0.17f);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < gBatch.size(); ++i)
        glVertex2i(gBatch[i].x, gBatch[i].y);
    glEnd();

    // Fill result.
    glPointSize(1.0f);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < gFillPixels.size(); ++i) {
        const float t = std::max(0.0f, std::min(1.0f,
            static_cast<float>(gFillPixels[i].y - 210) / 250.0f));
        glColor3f(0.92f + 0.08f * t, 0.30f + 0.36f * t, 0.57f + 0.25f * t);
        glVertex2i(gFillPixels[i].x, gFillPixels[i].y);
    }
    glEnd();

    // Original clipping segment.
    gBatch.clear();
    if (gHaveA) {
        if (gB.x >= 0)
            linePoints(gA.x, gA.y, gB.x, gB.y);
        else
            putPixel(gA.x, gA.y);
    }
    glColor3f(0.18f, 0.26f, 0.36f);
    glBegin(GL_POINTS);
    for (std::size_t i = 0; i < gBatch.size(); ++i)
        glVertex2i(gBatch[i].x, gBatch[i].y);
    glEnd();

    // Accepted segment.
    if (gHaveA && gB.x >= 0) {
        Pixel q1 = Pixel{-1, -1};
        Pixel q2 = Pixel{-1, -1};
        bool visible = gClipMethod == CLIP_COHEN
            ? cohenSutherland(gA, gB, q1, q2)
            : binaryClip(gA, gB, q1, q2);
        if (visible) {
            gBatch.clear();
            linePoints(q1.x, q1.y, q2.x, q2.y);
            glColor3f(0.05f, 0.58f, 0.38f);
            glBegin(GL_POINTS);
            for (std::size_t i = 0; i < gBatch.size(); ++i)
                glVertex2i(gBatch[i].x, gBatch[i].y);
            glEnd();
        }
    }

    // Seed marker (points only).
    if (gMode == MODE_FILL) {
        glColor3f(1.0f, 0.2f, 0.2f);
        glBegin(GL_POINTS);
        for (int dy = -3; dy <= 3; ++dy)
            for (int dx = -3; dx <= 3; ++dx)
                if (dx * dx + dy * dy <= 9)
                    glVertex2i(gSeed.x + dx, gSeed.y + dy);
        glEnd();
    }

    labui::text(20.0f, H - 478.0f, gStatus.c_str(),
                labui::Color{0.98f, 0.80f, 0.47f, 1.0f});
    labui::endOverlay();
    glutSwapBuffers();
}

static void keyboard(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(0);
    } else if (key == '1') {
        gShowcase = false;
        gMode = MODE_CLIP;
        gClipMethod = CLIP_COHEN;
        clearFill();
    } else if (key == '2') {
        gShowcase = false;
        gMode = MODE_CLIP;
        gClipMethod = CLIP_BINARY;
        clearFill();
    } else if (key == '3') {
        gShowcase = false;
        gMode = MODE_FILL;
        gFillMethod = FILL_RECURSIVE;
        runFill();
    } else if (key == '4') {
        gShowcase = false;
        gMode = MODE_FILL;
        gFillMethod = FILL_ITERATIVE;
        runFill();
    } else if (key == '5') {
        gShowcase = false;
        gMode = MODE_FILL;
        gFillMethod = FILL_SCANLINE;
        runFill();
    } else if (key == '0') {
        gShowcase = true;
    } else if (key == 'l' || key == 'L') {
        gShowcase = false;
        loadPolygon("input.txt");
    } else if (key == 'c' || key == 'C') {
        clearFill();
    } else if (key == 'r' || key == 'R') {
        gHaveA = false;
        gA = Pixel{-1, -1};
        gB = Pixel{-1, -1};
        clearFill();
    }
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y) {
    if (gShowcase || button != GLUT_LEFT_BUTTON || state != GLUT_DOWN)
        return;
    int px = x;
    int py = H - y;
    if (gMode == MODE_CLIP) {
        if (!gHaveA || gB.x >= 0) {
            gA = Pixel{px, py};
            gB = Pixel{-1, -1};
            gHaveA = true;
        } else {
            gB = Pixel{px, py};
        }
    } else {
        if (inCanvas(px, py)) {
            gSeed = Pixel{px, py};
            runFill();
        }
    }
    glutPostRedisplay();
}

static void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, W, 0, H, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv) {
    initializeExecutableInputPaths(argc > 0 ? argv[0] : NULL);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(W, H);
    glutCreateWindow("Lab 2 - Clipping and Fill");
    glClearColor(0.985f, 0.990f, 0.997f, 1.0f);
    glDisable(GL_DEPTH_TEST);

    gFillGrid.assign(W * H, 0);
    loadPolygon("input.txt");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMainLoop();
    return 0;
}
