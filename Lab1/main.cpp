// ============================================================================
//  LAB 1 - VE DUONG THANG & DUONG CONG
//  ----------------------------------------------------------------------------
//  - OpenGL Fixed Pipeline + FreeGLUT + GDI (khong shader, khong GLM/GLEW).
//  - TU CAI DAT cac thuat toan raster:
//      1. Bresenham line (xu ly du 4 truong hop do doc, ca 8 octant).
//      2. Midpoint circle (8 diem doi xung).
//      3. Midpoint ellipse (chia 2 vung).
//      4. Parabol, Hyperbol, Sin(x), Cos(x).
//  - KHONG dung GL_LINES / GL_POLYGON / gluSphere... de ve hinh.
//    Moi diem anh deu di qua ham putPixel(); ham nay gom diem vao batch
//    roi ve bang glBegin(GL_POINTS) trong flushPixels().
//  - Giao dien: click chuot de chon diem, phim 1..4 doi che do,
//    phim 5..8 doi kieu duong cong, C xoa tat ca, Backspace hoan tac.
//
//  Build (MinGW UCRT64, chay trong thu muc Lab1):
//    g++ -std=c++14 -O2 -Wall -Wextra -finput-charset=UTF-8 ^
//        -I third_party/include -I third_party/include/GL ^
//        main.cpp -o Lab1.exe ^
//        -L third_party/lib -lfreeglut -lopengl32 -lgdi32 -lwinmm
// ============================================================================

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

#ifdef _MSC_VER
#pragma comment(lib, "freeglut.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")
#endif

// ============================================================================
//  1. HANG SO & KIEU DU LIEU CO BAN
// ============================================================================
static const int INIT_W  = 1280;
static const int INIT_H  = 800;
static const int MIN_W   = 980;   // kich thuoc toi thieu de panel khong bi cat
static const int MIN_H   = 660;
static const int PANEL_X = 16;
static const int PANEL_Y = 16;
static const int PANEL_W = 310;
static const int PANEL_GAP = 16;

static const float PI_F = 3.14159265358979323846f;

struct Color4
{
    float r, g, b, a;
};

static Color4 makeColor(float r, float g, float b, float a = 1.0f)
{
    Color4 c = { r, g, b, a };
    return c;
}

struct Rect
{
    float x, y, w, h;

    bool contains(float px, float py) const
    {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

struct PointI
{
    int x, y;
};

enum ShapeType
{
    SHAPE_LINE = 0,
    SHAPE_CIRCLE,
    SHAPE_ELLIPSE,
    SHAPE_PARABOLA,
    SHAPE_HYPERBOLA,
    SHAPE_SIN,
    SHAPE_COS
};

struct Shape
{
    ShapeType type;
    int x1, y1;   // diem thu nhat: dau / tam / dinh / goc
    int x2, y2;   // diem thu hai: cuoi / ban kinh / goc hop bao / tham so
};

// ============================================================================
//  2. TRANG THAI CHUONG TRINH
// ============================================================================
static int winW = INIT_W;
static int winH = INIT_H;

static int canvasX = 0;
static int canvasY = 0;
static int canvasW = 1;
static int canvasH = 1;

static Rect g_panel;
static Rect g_modeBtn[4];
static Rect g_curveBtn[4];

static int  mode = 0;        // 0..3: line / circle / ellipse / curve
static int  curveType = 0;   // 0..3: parabola / hyperbola / sin / cos
static bool showGrid = true;

static std::vector<Shape>  g_shapes;
static std::vector<PointI> g_pending;
static std::vector<PointI> g_batch;

static bool g_mouseInCanvas = false;
static int  g_hoverX = 0;
static int  g_hoverY = 0;

// ============================================================================
//  3. TEXT UNICODE BANG GDI -> TEXTURE RGBA (fixed pipeline)
// ============================================================================
struct TextTex
{
    GLuint tex;
    int    w;
    int    h;
};

static std::map<std::wstring, TextTex> g_textCache;

static TextTex* getTextTexture(const std::wstring& text, int px, int weight)
{
    if (text.empty() || px <= 0)
        return nullptr;

    std::wostringstream keyBuilder;
    keyBuilder << text << L"#" << px << L"#" << weight;
    const std::wstring key = keyBuilder.str();

    std::map<std::wstring, TextTex>::iterator it = g_textCache.find(key);
    if (it != g_textCache.end())
        return &it->second;

    HDC hdc = CreateCompatibleDC(NULL);
    if (!hdc)
        return nullptr;

    HFONT font = CreateFontW(-px, 0, 0, 0, weight,
                             FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE,
                             L"Segoe UI");
    if (!font)
    {
        DeleteDC(hdc);
        return nullptr;
    }

    HGDIOBJ oldFont = SelectObject(hdc, font);

    SIZE sz;
    sz.cx = 0;
    sz.cy = 0;
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &sz);

    int tw = std::max(1, (int)sz.cx) + 4;
    int th = std::max(1, (int)sz.cy) + 4;

    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = tw;
    bmi.bmiHeader.biHeight      = -th;   // top-down DIB
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = NULL;
    HBITMAP bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits)
    {
        SelectObject(hdc, oldFont);
        DeleteObject(font);
        DeleteDC(hdc);
        return nullptr;
    }

    HGDIOBJ oldBmp = SelectObject(hdc, bmp);
    std::memset(bits, 0, (size_t)tw * (size_t)th * 4);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    TextOutW(hdc, 2, 2, text.c_str(), (int)text.size());

    // GDI ghi BGR, alpha = 0. Lay do sang lam alpha, RGB = trang.
    unsigned char* p = (unsigned char*)bits;
    for (int i = 0; i < tw * th; ++i)
    {
        unsigned char b = p[i * 4 + 0];
        unsigned char g = p[i * 4 + 1];
        unsigned char r = p[i * 4 + 2];
        unsigned char a = std::max(r, std::max(g, b));
        p[i * 4 + 0] = 255;
        p[i * 4 + 1] = 255;
        p[i * 4 + 2] = 255;
        p[i * 4 + 3] = a;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    if (tex)
    {
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, bits);
    }

    SelectObject(hdc, oldBmp);
    DeleteObject(bmp);
    SelectObject(hdc, oldFont);
    DeleteObject(font);
    DeleteDC(hdc);

    if (!tex)
        return nullptr;

    TextTex t;
    t.tex = tex;
    t.w = tw;
    t.h = th;

    std::pair<std::map<std::wstring, TextTex>::iterator, bool> ins =
        g_textCache.insert(std::make_pair(key, t));

    return &ins.first->second;
}

static void drawTextTL(float x, float top, const std::wstring& text,
                       int px, int weight, const Color4& color)
{
    TextTex* t = getTextTexture(text, px, weight);
    if (!t || !t->tex)
        return;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glColor4f(color.r, color.g, color.b, color.a);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x, top - (float)t->h);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x + (float)t->w, top - (float)t->h);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x + (float)t->w, top);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x, top);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

static void drawTextCentered(float cx, float top, const std::wstring& text,
                             int px, int weight, const Color4& color)
{
    TextTex* t = getTextTexture(text, px, weight);
    if (!t || !t->tex)
        return;

    drawTextTL(cx - (float)t->w * 0.5f, top, text, px, weight, color);
}

// ============================================================================
//  4. HINH 2D CO BAN CHO UI (chi dung GL_QUADS, khong dung cho thuat toan)
// ============================================================================
static void fillRect(float x, float y, float w, float h, const Color4& c)
{
    if (w <= 0.0f || h <= 0.0f)
        return;

    glDisable(GL_TEXTURE_2D);
    glColor4f(c.r, c.g, c.b, c.a);

    glBegin(GL_QUADS);
    glVertex2f(x,     y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x,     y + h);
    glEnd();
}

static void strokeRect(float x, float y, float w, float h,
                       const Color4& c, float t)
{
    if (t <= 0.0f)
        return;

    fillRect(x, y, w, t, c);
    fillRect(x, y + h - t, w, t, c);
    fillRect(x, y, t, h, c);
    fillRect(x + w - t, y, t, h, c);
}

// ============================================================================
//  5. PUTPIXEL & CAC THUAT TOAN RASTER
// ============================================================================
// putPixel: chi nhan diem nam trong canvas. Diem duoc gom vao batch de
// giam so lan glBegin/glEnd, sau do flushPixels() ve tat ca bang GL_POINTS.
static void putPixel(int x, int y)
{
    if (x < 0 || y < 0 || x >= canvasW || y >= canvasH)
        return;

    PointI p;
    p.x = x;
    p.y = y;
    g_batch.push_back(p);
}

static void flushPixels()
{
    if (g_batch.empty())
        return;

    glBegin(GL_POINTS);
    for (size_t i = 0; i < g_batch.size(); ++i)
        glVertex2i(g_batch[i].x, g_batch[i].y);
    glEnd();

    g_batch.clear();
}

// ----------------------------------------------------------------------------
//  5.1. Bresenham line - tong quat cho ca 8 octant / 4 truong hop do doc.
//  dx > 0, dy co the am; sx/sy la huong tang theo tung truc.
// ----------------------------------------------------------------------------
static void drawLineBresenham(int x1, int y1, int x2, int y2)
{
    int dx = std::abs(x2 - x1);
    int sx = (x1 < x2) ? 1 : -1;

    int dy = -std::abs(y2 - y1);
    int sy = (y1 < y2) ? 1 : -1;

    int err = dx + dy;

    for (;;)
    {
        putPixel(x1, y1);

        if (x1 == x2 && y1 == y2)
            break;

        int e2 = 2 * err;
        if (e2 >= dy)
        {
            err += dy;
            x1 += sx;
        }
        if (e2 <= dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}

// ----------------------------------------------------------------------------
//  5.2. Midpoint circle - 8 diem doi xung.
// ----------------------------------------------------------------------------
static void plotCircle8(int xc, int yc, int x, int y)
{
    putPixel(xc + x, yc + y);
    putPixel(xc - x, yc + y);
    putPixel(xc + x, yc - y);
    putPixel(xc - x, yc - y);

    putPixel(xc + y, yc + x);
    putPixel(xc - y, yc + x);
    putPixel(xc + y, yc - x);
    putPixel(xc - y, yc - x);
}

static void drawCircleMidpoint(int xc, int yc, int r)
{
    if (r < 0)
        return;

    if (r > 4000)
        r = 4000;

    int x = 0;
    int y = r;
    int d = 1 - r;

    while (x <= y)
    {
        plotCircle8(xc, yc, x, y);

        if (d < 0)
        {
            d += 2 * x + 3;
        }
        else
        {
            d += 2 * (x - y) + 5;
            --y;
        }
        ++x;
    }
}

// ----------------------------------------------------------------------------
//  5.3. Midpoint ellipse - chia 2 vung theo tiep tuyen.
// ----------------------------------------------------------------------------
static void plotEllipse4(int xc, int yc, int x, int y)
{
    putPixel(xc + x, yc + y);
    putPixel(xc - x, yc + y);
    putPixel(xc + x, yc - y);
    putPixel(xc - x, yc - y);
}

static void drawEllipseMidpoint(int xc, int yc, int rx, int ry)
{
    if (rx < 0) rx = -rx;
    if (ry < 0) ry = -ry;

    if (rx > 4000) rx = 4000;
    if (ry > 4000) ry = 4000;

    if (rx == 0 && ry == 0)
    {
        putPixel(xc, yc);
        return;
    }
    if (rx == 0)
    {
        drawLineBresenham(xc, yc - ry, xc, yc + ry);
        return;
    }
    if (ry == 0)
    {
        drawLineBresenham(xc - rx, yc, xc + rx, yc);
        return;
    }

    long long rx2  = (long long)rx * rx;
    long long ry2  = (long long)ry * ry;
    long long twoRx2 = 2 * rx2;
    long long twoRy2 = 2 * ry2;

    long long x = 0;
    long long y = ry;
    long long px = 0;
    long long py = twoRx2 * y;

    // Vung 1: |dy/dx| < 1
    long long p = (long long)std::llround((double)ry2
                  - (double)rx2 * ry
                  + 0.25 * (double)rx2);

    plotEllipse4(xc, yc, (int)x, (int)y);

    while (px < py)
    {
        ++x;
        px += twoRy2;

        if (p < 0)
        {
            p += ry2 + px;
        }
        else
        {
            --y;
            py -= twoRx2;
            p += ry2 + px - py;
        }

        plotEllipse4(xc, yc, (int)x, (int)y);
    }

    // Vung 2: |dy/dx| >= 1
    p = (long long)std::llround(
            (double)ry2 * (x + 0.5) * (x + 0.5)
          + (double)rx2 * (y - 1.0) * (y - 1.0)
          - (double)rx2 * (double)ry2);

    while (y > 0)
    {
        --y;
        py -= twoRx2;

        if (p > 0)
        {
            p += rx2 - py;
        }
        else
        {
            ++x;
            px += twoRy2;
            p += rx2 - py + px;
        }

        plotEllipse4(xc, yc, (int)x, (int)y);
    }
}

// ----------------------------------------------------------------------------
//  5.4. Parabol: y = k + a(x - h)^2.
//  Click 1 = dinh (h,k), click 2 = diem xac dinh a.
//  Cac diem mau duoc noi bang Bresenham de duong cong khong bi dut.
// ----------------------------------------------------------------------------
static void drawParabola(int h, int k, int px, int py)
{
    int dx = px - h;

    float a;
    if (dx != 0)
        a = (float)(py - k) / (float)(dx * dx);
    else
        a = 0.02f;

    if (std::fabs(a) < 0.0005f)
        a = (a < 0.0f) ? -0.0005f : 0.0005f;

    if (a > 4.0f)  a = 4.0f;
    if (a < -4.0f) a = -4.0f;

    bool  hasPrev = false;
    PointI prev;
    prev.x = 0;
    prev.y = 0;

    for (float xf = 0.0f; xf < (float)canvasW; xf += 0.5f)
    {
        float d = xf - (float)h;
        float yf = (float)k + a * d * d;

        if (yf < -2000.0f || yf > (float)canvasH + 2000.0f)
        {
            hasPrev = false;
            continue;
        }

        int xi = (int)std::lround(xf);
        int yi = (int)std::lround(yf);

        if (hasPrev)
            drawLineBresenham(prev.x, prev.y, xi, yi);
        else
            putPixel(xi, yi);

        prev.x = xi;
        prev.y = yi;
        hasPrev = true;
    }
}

// ----------------------------------------------------------------------------
//  5.5. Hyperbol: (x-h)^2/a^2 - (y-k)^2/b^2 = 1.
//  Click 1 = tam (h,k), click 2 = diem xac dinh a, b.
// ----------------------------------------------------------------------------
static void drawHyperbola(int h, int k, int px, int py)
{
    int a = std::abs(px - h);
    int b = std::abs(py - k);

    if (a < 1) a = 1;
    if (b < 1) b = 1;

    // Ve mot nhanh (dir = +1: phai, dir = -1: trai).
    for (int dir = -1; dir <= 1; dir += 2)
    {
        bool   hasUp = false;
        bool   hasDown = false;
        PointI upPrev;
        PointI downPrev;
        upPrev.x = downPrev.x = 0;
        upPrev.y = downPrev.y = 0;

        for (int i = 0; i < canvasW * 2; ++i)
        {
            int x = h + dir * (a + i);
            if (x < 0 || x >= canvasW)
                break;

            double t = (double)(x - h) / (double)a;
            double v = t * t - 1.0;
            if (v < 0.0)
                continue;

            double dy = (double)b * std::sqrt(v);

            double yu = (double)k + dy;
            if (yu > -2000.0 && yu < (double)canvasH + 2000.0)
            {
                int yi = (int)std::lround(yu);
                if (hasUp)
                    drawLineBresenham(upPrev.x, upPrev.y, x, yi);
                else
                    putPixel(x, yi);
                upPrev.x = x;
                upPrev.y = yi;
                hasUp = true;
            }
            else
            {
                hasUp = false;
            }

            double yd = (double)k - dy;
            if (yd > -2000.0 && yd < (double)canvasH + 2000.0)
            {
                int yi = (int)std::lround(yd);
                if (hasDown)
                    drawLineBresenham(downPrev.x, downPrev.y, x, yi);
                else
                    putPixel(x, yi);
                downPrev.x = x;
                downPrev.y = yi;
                hasDown = true;
            }
            else
            {
                hasDown = false;
            }
        }
    }
}

// ----------------------------------------------------------------------------
//  5.6. Sin(x) / Cos(x):
//  y = y0 + A*sin(2*pi*(x-x0)/T)  (hoac cos).
//  Click 1 = goc (x0,y0), click 2 = diem xac dinh A va T.
// ----------------------------------------------------------------------------
static void drawWave(int x0, int y0, int px, int py, bool isCos)
{
    float amp = std::fabs((float)(py - y0));
    float period = 2.0f * std::fabs((float)(px - x0));

    if (period < 8.0f)
        period = 8.0f;

    if (amp > (float)canvasH)
        amp = (float)canvasH;

    bool   hasPrev = false;
    PointI prev;
    prev.x = 0;
    prev.y = 0;

    for (float xf = 0.0f; xf < (float)canvasW; xf += 1.0f)
    {
        float t = 2.0f * PI_F * (xf - (float)x0) / period;
        float yf = (float)y0 + amp * (isCos ? std::cos(t) : std::sin(t));

        int xi = (int)std::lround(xf);
        int yi = (int)std::lround(yf);

        if (hasPrev)
            drawLineBresenham(prev.x, prev.y, xi, yi);
        else
            putPixel(xi, yi);

        prev.x = xi;
        prev.y = yi;
        hasPrev = true;
    }
}

// ============================================================================
//  6. MAU & VE CAC HINH DA LUU
// ============================================================================
static ShapeType currentShapeType()
{
    if (mode == 0) return SHAPE_LINE;
    if (mode == 1) return SHAPE_CIRCLE;
    if (mode == 2) return SHAPE_ELLIPSE;

    if (curveType == 0) return SHAPE_PARABOLA;
    if (curveType == 1) return SHAPE_HYPERBOLA;
    if (curveType == 2) return SHAPE_SIN;
    return SHAPE_COS;
}

static Color4 shapeColor(ShapeType t)
{
    switch (t)
    {
    case SHAPE_LINE:      return makeColor(0.20f, 0.85f, 1.00f);
    case SHAPE_CIRCLE:    return makeColor(0.35f, 1.00f, 0.55f);
    case SHAPE_ELLIPSE:   return makeColor(1.00f, 0.68f, 0.22f);
    case SHAPE_PARABOLA:  return makeColor(1.00f, 0.40f, 0.80f);
    case SHAPE_HYPERBOLA: return makeColor(0.75f, 0.55f, 1.00f);
    case SHAPE_SIN:       return makeColor(1.00f, 0.90f, 0.30f);
    case SHAPE_COS:       return makeColor(0.40f, 0.72f, 1.00f);
    }

    return makeColor(1.0f, 1.0f, 1.0f);
}

static void drawShapeColored(const Shape& s, const Color4& c, float pointSize)
{
    glColor4f(c.r, c.g, c.b, c.a);
    glPointSize(pointSize);

    switch (s.type)
    {
    case SHAPE_LINE:
        drawLineBresenham(s.x1, s.y1, s.x2, s.y2);
        break;

    case SHAPE_CIRCLE:
    {
        int dx = s.x2 - s.x1;
        int dy = s.y2 - s.y1;
        int r = (int)std::lround(std::sqrt((double)dx * dx + (double)dy * dy));
        drawCircleMidpoint(s.x1, s.y1, r);
        break;
    }

    case SHAPE_ELLIPSE:
    {
        int rx = std::abs(s.x2 - s.x1);
        int ry = std::abs(s.y2 - s.y1);
        drawEllipseMidpoint(s.x1, s.y1, rx, ry);
        break;
    }

    case SHAPE_PARABOLA:
        drawParabola(s.x1, s.y1, s.x2, s.y2);
        break;

    case SHAPE_HYPERBOLA:
        drawHyperbola(s.x1, s.y1, s.x2, s.y2);
        break;

    case SHAPE_SIN:
        drawWave(s.x1, s.y1, s.x2, s.y2, false);
        break;

    case SHAPE_COS:
        drawWave(s.x1, s.y1, s.x2, s.y2, true);
        break;
    }

    flushPixels();
}

static void drawShapes()
{
    for (size_t i = 0; i < g_shapes.size(); ++i)
        drawShapeColored(g_shapes[i], shapeColor(g_shapes[i].type), 2.0f);
}

static void drawMarker(int x, int y, const Color4& c)
{
    glColor4f(c.r, c.g, c.b, c.a);
    glPointSize(2.0f);

    for (int dy = -3; dy <= 3; ++dy)
        for (int dx = -3; dx <= 3; ++dx)
            if (std::abs(dx) + std::abs(dy) <= 4)
                putPixel(x + dx, y + dy);

    flushPixels();
}

static void drawPreview()
{
    for (size_t i = 0; i < g_pending.size(); ++i)
        drawMarker(g_pending[i].x, g_pending[i].y,
                   makeColor(1.00f, 0.90f, 0.30f, 0.95f));

    if (g_pending.size() != 1 || !g_mouseInCanvas)
        return;

    Shape s;
    s.type = currentShapeType();
    s.x1 = g_pending[0].x;
    s.y1 = g_pending[0].y;
    s.x2 = g_hoverX;
    s.y2 = g_hoverY;

    drawShapeColored(s, makeColor(0.12f, 0.32f, 0.52f, 0.70f), 1.5f);

    if (s.type == SHAPE_CIRCLE || s.type == SHAPE_ELLIPSE)
    {
        glColor4f(0.25f, 0.40f, 0.56f, 0.45f);
        glPointSize(1.0f);
        drawLineBresenham(s.x1, s.y1, s.x2, s.y2);
        flushPixels();
    }
}

// ============================================================================
//  7. LUOI TOA DO (ve bang chinh Bresenham, khong dung GL_LINES)
// ============================================================================
static void drawGrid()
{
    if (!showGrid)
        return;

    glPointSize(1.0f);
    glColor4f(0.86f, 0.89f, 0.93f, 0.82f);

    for (int x = 0; x < canvasW; x += 40)
        drawLineBresenham(x, 0, x, canvasH - 1);

    for (int y = 0; y < canvasH; y += 40)
        drawLineBresenham(0, y, canvasW - 1, y);

    flushPixels();

    int ax = canvasW / 2;
    int ay = canvasH / 2;

    glColor4f(0.48f, 0.57f, 0.67f, 0.90f);
    drawLineBresenham(ax, 0, ax, canvasH - 1);
    drawLineBresenham(0, ay, canvasW - 1, ay);
    flushPixels();
}

// ============================================================================
//  8. GIAO DIEN PANEL
// ============================================================================
static std::wstring curveName()
{
    switch (curveType)
    {
    case 0: return L"Parabol";
    case 1: return L"Hyperbol";
    case 2: return L"Sin(x)";
    default: return L"Cos(x)";
    }
}

static std::wstring modeName()
{
    switch (mode)
    {
    case 0: return L"Đoạn thẳng (Bresenham)";
    case 1: return L"Đường tròn (Midpoint)";
    case 2: return L"Ellipse (Midpoint)";
    default: return L"Đường cong: " + curveName();
    }
}

static void drawModeButton(const Rect& r, int idx)
{
    bool active = (mode == idx);

    Color4 bg = active ? makeColor(0.06f, 0.34f, 0.58f, 0.98f)
                       : makeColor(0.045f, 0.065f, 0.095f, 0.98f);
    Color4 bd = active ? makeColor(0.30f, 0.85f, 1.00f, 0.95f)
                       : makeColor(0.14f, 0.22f, 0.32f, 0.85f);

    fillRect(r.x, r.y, r.w, r.h, bg);
    strokeRect(r.x, r.y, r.w, r.h, bd, 1.0f);
    fillRect(r.x, r.y, 4.0f, r.h,
             active ? makeColor(0.30f, 0.85f, 1.00f)
                    : makeColor(0.20f, 0.30f, 0.42f));

    static const wchar_t* labels[4] =
    {
        L"1   Đoạn thẳng (Bresenham)",
        L"2   Đường tròn (Midpoint)",
        L"3   Ellipse (Midpoint)",
        L"4   Đường cong"
    };

    TextTex* t = getTextTexture(labels[idx], 13, FW_SEMIBOLD);
    if (!t)
        return;

    drawTextTL(r.x + 14.0f, r.y + (r.h + (float)t->h) * 0.5f,
               labels[idx], 13, FW_SEMIBOLD,
               active ? makeColor(1.0f, 1.0f, 1.0f, 0.98f)
                      : makeColor(0.78f, 0.88f, 0.96f));
}

static void drawCurveButton(const Rect& r, int idx)
{
    bool active = (mode == 3 && curveType == idx);

    Color4 bg = active ? makeColor(0.10f, 0.30f, 0.22f, 0.98f)
                       : makeColor(0.040f, 0.060f, 0.085f, 0.98f);
    Color4 bd = active ? makeColor(0.35f, 1.00f, 0.55f, 0.95f)
                       : makeColor(0.14f, 0.22f, 0.30f, 0.80f);

    fillRect(r.x, r.y, r.w, r.h, bg);
    strokeRect(r.x, r.y, r.w, r.h, bd, 1.0f);

    static const wchar_t* labels[4] =
    {
        L"5  Parabol",
        L"6  Hyperbol",
        L"7  Sin(x)",
        L"8  Cos(x)"
    };

    TextTex* t = getTextTexture(labels[idx], 12, FW_SEMIBOLD);
    if (!t)
        return;

    drawTextTL(r.x + 10.0f, r.y + (r.h + (float)t->h) * 0.5f,
               labels[idx], 12, FW_SEMIBOLD,
               active ? makeColor(0.85f, 1.00f, 0.90f)
                      : makeColor(0.70f, 0.82f, 0.90f));
}

static void drawLegendItem(float x, float top,
                           const Color4& color, const std::wstring& text)
{
    fillRect(x, top - 9.0f, 9.0f, 9.0f, color);
    drawTextTL(x + 16.0f, top, text, 11, FW_NORMAL,
               makeColor(0.70f, 0.80f, 0.88f));
}

static void drawPanel()
{
    fillRect(g_panel.x, g_panel.y, g_panel.w, g_panel.h,
             makeColor(0.030f, 0.045f, 0.070f, 0.98f));
    strokeRect(g_panel.x, g_panel.y, g_panel.w, g_panel.h,
               makeColor(0.16f, 0.34f, 0.48f, 0.80f), 1.0f);

    float left  = g_panel.x + 18.0f;
    float right = g_panel.x + g_panel.w - 18.0f;
    float w     = right - left;
    float top   = g_panel.y + g_panel.h;

    drawTextTL(left, top - 28.0f, L"LAB 1 — VẼ ĐƯỜNG",
               20, FW_SEMIBOLD, makeColor(0.88f, 0.96f, 1.00f));
    drawTextTL(left, top - 50.0f,
               L"Bresenham • Midpoint • Đường cong",
               11, FW_NORMAL, makeColor(0.45f, 0.62f, 0.75f));

    fillRect(left, top - 64.0f, w, 1.0f,
             makeColor(0.18f, 0.36f, 0.50f, 0.45f));

    drawTextTL(left, top - 80.0f, L"CHẾ ĐỘ VẼ",
               11, FW_SEMIBOLD, makeColor(0.30f, 0.80f, 1.00f));

    for (int i = 0; i < 4; ++i)
        drawModeButton(g_modeBtn[i], i);

    float curveLabelTop = g_modeBtn[3].y - 16.0f;
    drawTextTL(left, curveLabelTop, L"KIỂU ĐƯỜNG CONG",
               11, FW_SEMIBOLD, makeColor(0.55f, 0.75f, 0.95f));

    for (int i = 0; i < 4; ++i)
        drawCurveButton(g_curveBtn[i], i);

    float infoTop = g_curveBtn[2].y - 16.0f;
    drawTextTL(left, infoTop, L"HƯỚNG DẪN",
               11, FW_SEMIBOLD, makeColor(0.30f, 0.80f, 1.00f));

    std::wstring l1, l2, l3;

    switch (currentShapeType())
    {
    case SHAPE_LINE:
        l1 = L"Click điểm đầu và điểm cuối.";
        l2 = L"Bresenham xử lý đủ 4 trường hợp độ dốc.";
        l3 = L"Điểm thứ 2 xác định hướng và độ dài.";
        break;

    case SHAPE_CIRCLE:
        l1 = L"Click tâm, rồi click một điểm trên vòng tròn.";
        l2 = L"Bán kính = khoảng cách giữa 2 điểm.";
        l3 = L"Midpoint + 8 điểm đối xứng.";
        break;

    case SHAPE_ELLIPSE:
        l1 = L"Click tâm, rồi click góc hộp bao.";
        l2 = L"rx = |x2-x1|, ry = |y2-y1|.";
        l3 = L"Midpoint chia 2 vùng theo tiếp tuyến.";
        break;

    case SHAPE_PARABOLA:
        l1 = L"Click đỉnh, rồi click điểm hệ số a.";
        l2 = L"y = k + a(x-h)^2, a = dy/dx^2.";
        l3 = L"Đường cong mở lên/xuống tùy dấu a.";
        break;

    case SHAPE_HYPERBOLA:
        l1 = L"Click tâm, rồi click để đặt a và b.";
        l2 = L"(x-h)^2/a^2 - (y-k)^2/b^2 = 1.";
        l3 = L"Vẽ cả hai nhánh trái và phải.";
        break;

    case SHAPE_SIN:
        l1 = L"Click gốc, rồi click biên độ/chu kỳ.";
        l2 = L"y = y0 + A.sin(2π(x-x0)/T).";
        l3 = L"T = 2.|x2-x0|, A = |y2-y0|.";
        break;

    case SHAPE_COS:
        l1 = L"Click gốc, rồi click biên độ/chu kỳ.";
        l2 = L"y = y0 + A.cos(2π(x-x0)/T).";
        l3 = L"T = 2.|x2-x0|, A = |y2-y0|.";
        break;
    }

    drawTextTL(left, infoTop - 20.0f, l1, 11, FW_NORMAL,
               makeColor(0.72f, 0.82f, 0.90f));
    drawTextTL(left, infoTop - 40.0f, l2, 11, FW_NORMAL,
               makeColor(0.60f, 0.72f, 0.82f));
    drawTextTL(left, infoTop - 60.0f, l3, 11, FW_NORMAL,
               makeColor(0.60f, 0.72f, 0.82f));

    std::wostringstream status;
    status << L"Điểm chờ: " << g_pending.size() << L"/2   •   Đã vẽ: "
           << g_shapes.size();
    drawTextTL(left, infoTop - 88.0f, status.str(), 11, FW_NORMAL,
               makeColor(0.55f, 0.68f, 0.80f));

    status.str(L"");
    status.clear();
    if (g_mouseInCanvas)
        status << L"Chuột: (" << g_hoverX << L", " << g_hoverY << L")";
    else
        status << L"Chuột: ngoài vùng vẽ";

    drawTextTL(left, infoTop - 108.0f, status.str(), 11, FW_NORMAL,
               makeColor(0.50f, 0.62f, 0.74f));

    float legTop = infoTop - 136.0f;
    drawTextTL(left, legTop, L"CHÚ THÍCH",
               11, FW_SEMIBOLD, makeColor(0.30f, 0.80f, 1.00f));

    drawLegendItem(left, legTop - 24.0f,
                   makeColor(0.20f, 0.85f, 1.00f),
                   L"Đoạn thẳng (Bresenham)");
    drawLegendItem(left, legTop - 46.0f,
                   makeColor(0.35f, 1.00f, 0.55f),
                   L"Đường tròn (Midpoint)");
    drawLegendItem(left, legTop - 68.0f,
                   makeColor(1.00f, 0.68f, 0.22f),
                   L"Ellipse (Midpoint)");
    drawLegendItem(left, legTop - 90.0f,
                   makeColor(1.00f, 0.40f, 0.80f),
                   L"Parabol / Hyperbol / Sin / Cos");

    drawTextTL(left, g_panel.y + 22.0f,
               L"C: xóa tất cả • Backspace: hoàn tác • ESC: thoát",
               10, FW_NORMAL, makeColor(0.40f, 0.52f, 0.64f));
}

// ============================================================================
//  9. OVERLAY TREN CANVAS
// ============================================================================
static void drawCanvasOverlay()
{
    std::wstring title = L"Chế độ: " + modeName();
    TextTex* tt = getTextTexture(title, 14, FW_SEMIBOLD);
    if (tt)
    {
        float bx = 12.0f;
        float by = (float)canvasH - 12.0f;
        fillRect(bx, by - (float)tt->h - 8.0f,
                 (float)tt->w + 16.0f, (float)tt->h + 10.0f,
                 makeColor(0.02f, 0.03f, 0.06f, 0.78f));
        drawTextTL(bx + 8.0f, by - 4.0f, title, 14, FW_SEMIBOLD,
                   makeColor(0.30f, 0.85f, 1.00f));
    }

    std::wstring hint = L"Click trái: chọn điểm  •  Click phải: hủy điểm chờ";
    TextTex* ht = getTextTexture(hint, 11, FW_NORMAL);
    if (ht)
    {
        fillRect(12.0f, 8.0f,
                 (float)ht->w + 16.0f, (float)ht->h + 8.0f,
                 makeColor(0.02f, 0.03f, 0.06f, 0.72f));
        drawTextTL(20.0f, 12.0f + (float)ht->h, hint, 11, FW_NORMAL,
                   makeColor(0.55f, 0.70f, 0.85f));
    }
}

// ============================================================================
//  10. LAYOUT & DISPLAY
// ============================================================================
static void layoutUI()
{
    g_panel.x = (float)PANEL_X;
    g_panel.y = (float)PANEL_Y;
    g_panel.w = (float)PANEL_W;
    g_panel.h = (float)winH - 2.0f * (float)PANEL_Y;

    canvasX = PANEL_X + PANEL_W + PANEL_GAP;
    canvasY = PANEL_Y;
    canvasW = winW - canvasX - PANEL_GAP;
    canvasH = winH - 2 * PANEL_Y;

    if (canvasW < 100) canvasW = 100;
    if (canvasH < 100) canvasH = 100;

    float left  = g_panel.x + 18.0f;
    float right = g_panel.x + g_panel.w - 18.0f;
    float w     = right - left;
    float top   = g_panel.y + g_panel.h;

    float y = top - 104.0f;

    for (int i = 0; i < 4; ++i)
    {
        g_modeBtn[i].x = left;
        g_modeBtn[i].y = y - 40.0f;
        g_modeBtn[i].w = w;
        g_modeBtn[i].h = 40.0f;
        y -= 46.0f;
    }

    float curveTop = y - 8.0f;
    float bw = (w - 8.0f) * 0.5f;

    g_curveBtn[0].x = left;
    g_curveBtn[0].y = curveTop - 36.0f;
    g_curveBtn[0].w = bw;
    g_curveBtn[0].h = 32.0f;

    g_curveBtn[1].x = left + bw + 8.0f;
    g_curveBtn[1].y = curveTop - 36.0f;
    g_curveBtn[1].w = bw;
    g_curveBtn[1].h = 32.0f;

    g_curveBtn[2].x = left;
    g_curveBtn[2].y = curveTop - 74.0f;
    g_curveBtn[2].w = bw;
    g_curveBtn[2].h = 32.0f;

    g_curveBtn[3].x = left + bw + 8.0f;
    g_curveBtn[3].y = curveTop - 74.0f;
    g_curveBtn[3].w = bw;
    g_curveBtn[3].h = 32.0f;
}

static void display()
{
    glViewport(0, 0, winW, winH);
    glClearColor(0.025f, 0.035f, 0.055f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ---- Viewport canvas ----
    glViewport(canvasX, canvasY, canvasW, canvasH);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)canvasW, 0.0, (double)canvasH, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    fillRect(0.0f, 0.0f, (float)canvasW, (float)canvasH,
             makeColor(0.985f, 0.990f, 0.997f, 1.0f));

    drawGrid();
    drawShapes();

    if (g_shapes.empty() && g_pending.empty())
    {
        drawTextCentered((float)canvasW * 0.5f,
                         (float)canvasH * 0.5f + 12.0f,
                         L"Click chuột để bắt đầu vẽ",
                         18, FW_SEMIBOLD,
                         makeColor(0.35f, 0.48f, 0.62f, 0.85f));
    }

    drawPreview();
    drawCanvasOverlay();

    strokeRect(0.0f, 0.0f, (float)canvasW, (float)canvasH,
               makeColor(0.16f, 0.34f, 0.48f, 0.75f), 1.0f);

    // ---- Lop UI 2D ----
    glViewport(0, 0, winW, winH);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)winW, 0.0, (double)winH, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawPanel();

    glutSwapBuffers();
}

// ============================================================================
//  11. SU KIEN BAN PHIM / CHUOT
// ============================================================================
static void addPoint(int x, int y)
{
    PointI p;
    p.x = x;
    p.y = y;
    g_pending.push_back(p);

    if (g_pending.size() < 2)
        return;

    Shape s;
    s.type = currentShapeType();
    s.x1 = g_pending[0].x;
    s.y1 = g_pending[0].y;
    s.x2 = g_pending[1].x;
    s.y2 = g_pending[1].y;

    bool ok = true;

    // Ellipse suy bien ca 2 ban kinh = 0 thi bo qua.
    if (s.type == SHAPE_ELLIPSE && s.x1 == s.x2 && s.y1 == s.y2)
        ok = false;

    if (ok)
        g_shapes.push_back(s);

    g_pending.clear();
}

static void keyboard(unsigned char key, int, int)
{
    if (key >= '1' && key <= '4')
    {
        mode = key - '1';
        g_pending.clear();
    }
    else if (key >= '5' && key <= '8')
    {
        mode = 3;
        curveType = key - '5';
        g_pending.clear();
    }
    else if (key == 'c' || key == 'C' || key == '0')
    {
        g_shapes.clear();
        g_pending.clear();
    }
    else if (key == 8)   // Backspace
    {
        if (!g_pending.empty())
            g_pending.pop_back();
        else if (!g_shapes.empty())
            g_shapes.pop_back();
    }
    else if (key == 'g' || key == 'G')
    {
        showGrid = !showGrid;
    }
    else if (key == 27)  // ESC
    {
        std::exit(0);
    }

    glutPostRedisplay();
}

static void motion(int x, int y)
{
    int cx = x - canvasX;
    int cy = (winH - y) - canvasY;

    bool inside = (cx >= 0 && cx < canvasW && cy >= 0 && cy < canvasH);

    if (inside)
    {
        g_hoverX = cx;
        g_hoverY = cy;
    }

    g_mouseInCanvas = inside;
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y)
{
    if (state != GLUT_DOWN)
        return;

    float mx = (float)x;
    float my = (float)(winH - y);

    if (button == GLUT_LEFT_BUTTON)
    {
        // 1) Click nut chon che do
        for (int i = 0; i < 4; ++i)
        {
            if (g_modeBtn[i].contains(mx, my))
            {
                mode = i;
                g_pending.clear();
                glutPostRedisplay();
                return;
            }
        }

        // 2) Click nut chon kieu duong cong
        for (int i = 0; i < 4; ++i)
        {
            if (g_curveBtn[i].contains(mx, my))
            {
                mode = 3;
                curveType = i;
                g_pending.clear();
                glutPostRedisplay();
                return;
            }
        }

        // 3) Click trong canvas -> chon diem
        int cx = x - canvasX;
        int cy = (winH - y) - canvasY;

        if (cx >= 0 && cx < canvasW && cy >= 0 && cy < canvasH)
            addPoint(cx, cy);
    }
    else if (button == GLUT_RIGHT_BUTTON)
    {
        // Click phai trong canvas: huy diem dang cho
        int cx = x - canvasX;
        int cy = (winH - y) - canvasY;

        if (cx >= 0 && cx < canvasW && cy >= 0 && cy < canvasH)
            g_pending.clear();
    }

    glutPostRedisplay();
}

// ============================================================================
//  12. RESHAPE, KHOI TAO, MAIN
// ============================================================================
static void reshape(int w, int h)
{
    if (w < MIN_W || h < MIN_H)
    {
        glutReshapeWindow(std::max(w, MIN_W), std::max(h, MIN_H));
        return;
    }

    winW = w;
    winH = h;

    layoutUI();
    glutPostRedisplay();
}

static void init()
{
    glClearColor(0.010f, 0.015f, 0.030f, 1.0f);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_TEXTURE_2D);
    glPointSize(2.0f);

    g_batch.reserve(300000);

    layoutUI();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(INIT_W, INIT_H);
    glutInitWindowPosition(60, 40);

    glutCreateWindow("LAB 1 - Bresenham & Midpoint");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutPassiveMotionFunc(motion);
    glutMotionFunc(motion);

    glutMainLoop();
    return 0;
}
