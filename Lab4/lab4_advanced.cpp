// ============================================================================
//  LAB4_CG - 3D PYRAMID CAMERA / VIEWING MATRIX STUDIO
//  ----------------------------------------------------------------------------
//  - OpenGL Fixed Pipeline + FreeGLUT + GLU, KHONG dung shader/GLM/GLEW.
//  - Hinh chop S.ABCD DUNG YEN tai goc toa do (khong bien doi vat the).
//  - Dieu khien HE QUAN SAT (Camera) bang ma tran viewing:
//      camR (khoang cach), camTheta (goc ngang), camPhi (goc doc),
//      fov (goc nhin) va isOrtho (phep chieu song song / phoi canh).
//  - Vi tri eye tinh bang toa do cau (spherical coordinates) -> gluLookAt.
//  - Panel ben trai co nut bam bang chuot, gradient, legend, thong so realtime.
//  - Text Unicode tieng Viet duoc render bang GDI ra texture (van la fixed pipeline).
//
//  Build (MinGW UCRT64):
//    g++ -std=c++14 -O2 lab4_advanced.cpp -o lab4_advanced.exe ^
//        -lfreeglut -lopengl32 -lglu32 -lgdi32 -lwinmm
// ============================================================================

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <GL/freeglut.h>
#include <GL/glu.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

#ifdef _MSC_VER
#pragma comment(lib, "freeglut.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

// ============================================================================
//  1. CAU HINH CHUNG
// ============================================================================
static const int INIT_W = 1280;
static const int INIT_H = 800;

int winW = INIT_W;
int winH = INIT_H;

static const int PANEL_MARGIN = 18;
static const int PANEL_W      = 342;
int g_viewX = 372;                 // mep trai cua vung 3D

// ============================================================================
//  2. TRANG THAI CAMERA (HE QUAN SAT)
// ============================================================================
enum Mode
{
    MODE_ORBIT    = 0,   // dieu khien goc quan sat theta / phi
    MODE_DISTANCE = 1,   // dieu khien khoang cach R
    MODE_FOV      = 2    // dieu khien goc nhin FOV
};

Mode mode = MODE_ORBIT;

// ---- Cac bien Camera ----
// Vi tri eye duoc tinh bang toa do cau:
//   x = R * cos(phi) * sin(theta)
//   y = R * sin(phi)
//   z = R * cos(phi) * cos(theta)
float camR     = 14.0f;   // R  : khoang cach tu eye den goc toa do
float camTheta = 35.0f;   // theta: goc ngang (do), quay quanh truc Y
float camPhi   = 24.0f;   // phi  : goc doc (do), tu mat phang XZ len tren
float fov      = 45.0f;   // goc nhin (do) cho gluPerspective / glOrtho
bool  isOrtho  = false;   // false = phoi canh, true = song song

bool showProjection = true;

static const float CAM_R_MIN   =  3.0f;
static const float CAM_R_MAX   = 60.0f;
static const float CAM_PHI_MIN = -85.0f;
static const float CAM_PHI_MAX =  85.0f;
static const float FOV_MIN     = 15.0f;
static const float FOV_MAX     = 100.0f;

// ============================================================================
//  3. DINH HINH CHOP
//     Day ABCD nam tren y = -1, dinh S(0, 2, 0).
// ============================================================================
static const GLfloat A[3] = { -1.0f, -1.0f, -1.0f };
static const GLfloat B[3] = {  1.0f, -1.0f, -1.0f };
static const GLfloat C[3] = {  1.0f, -1.0f,  1.0f };
static const GLfloat D[3] = { -1.0f, -1.0f,  1.0f };
static const GLfloat S[3] = {  0.0f,  2.0f,  0.0f };

// ============================================================================
//  4. MAU SAC & HINH HOC 2D CO BAN
// ============================================================================
struct Color4
{
    float r, g, b, a;
};

static Color4 makeColor(float r, float g, float b, float a = 1.0f)
{
    Color4 c = { r, g, b, a };
    return c;
}

static Color4 lerpColor(const Color4& a, const Color4& b, float t)
{
    Color4 c;
    c.r = a.r + (b.r - a.r) * t;
    c.g = a.g + (b.g - a.g) * t;
    c.b = a.b + (b.b - a.b) * t;
    c.a = a.a + (b.a - a.a) * t;
    return c;
}

// Mau dinh danh cho tung truc: X do, Y xanh la, Z xanh duong.
static Color4 axisColor(int axis)
{
    if (axis == 0) return makeColor(1.00f, 0.18f, 0.20f);
    if (axis == 1) return makeColor(0.20f, 0.95f, 0.35f);
    return makeColor(0.25f, 0.50f, 1.00f);
}

static void wrapAngle(float& a)
{
    while (a > 180.0f) a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
}

struct Rect
{
    float x, y, w, h;

    bool contains(float px, float py) const
    {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

// ============================================================================
//  5. VECTOR TOAN HOC CHO PHAP TUYEN
// ============================================================================
static void vecSub(const GLfloat a[3], const GLfloat b[3], GLfloat out[3])
{
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
}

static void vecCross(const GLfloat a[3], const GLfloat b[3], GLfloat out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static float vecDot(const GLfloat a[3], const GLfloat b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void vecNormalize(GLfloat v[3])
{
    float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > 0.00001f)
    {
        v[0] /= len;
        v[1] /= len;
        v[2] /= len;
    }
}

// ============================================================================
//  TOAN HOC CAMERA (SPHERICAL COORDINATES)
//  Vat the dung yen tai goc O. Chi Camera thay doi vi tri / goc / goc nhin.
// ============================================================================
static const float PI_F = 3.14159265358979f;

struct Vec3
{
    float x, y, z;
};

static Vec3 vec3Make(float x, float y, float z)
{
    Vec3 v = { x, y, z };
    return v;
}

static Vec3 vec3Add(const Vec3& a, const Vec3& b)
{
    return vec3Make(a.x + b.x, a.y + b.y, a.z + b.z);
}

static Vec3 vec3Sub(const Vec3& a, const Vec3& b)
{
    return vec3Make(a.x - b.x, a.y - b.y, a.z - b.z);
}

static Vec3 vec3Scale(const Vec3& a, float s)
{
    return vec3Make(a.x * s, a.y * s, a.z * s);
}

static Vec3 vec3Cross(const Vec3& a, const Vec3& b)
{
    return vec3Make(a.y * b.z - a.z * b.y,
                    a.z * b.x - a.x * b.z,
                    a.x * b.y - a.y * b.x);
}

static Vec3 vec3Normalize(const Vec3& a)
{
    float len = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    if (len < 0.00001f)
        return vec3Make(0.0f, 0.0f, 0.0f);
    return vec3Make(a.x / len, a.y / len, a.z / len);
}

// Vi tri eye cua Camera tu toa do cau (camR, camTheta, camPhi).
static Vec3 cameraEyePos()
{
    float th = camTheta * PI_F / 180.0f;
    float ph = camPhi   * PI_F / 180.0f;
    float cp = std::cos(ph);

    Vec3 e;
    e.x = camR * cp * std::sin(th);
    e.y = camR * std::sin(ph);
    e.z = camR * cp * std::cos(th);
    return e;
}

// Diem nhin: tam khoi chop (day y = -1, dinh y = 2).
static Vec3 cameraTarget()
{
    return vec3Make(0.0f, 0.25f, 0.0f);
}

static void clampCamera()
{
    if (camR < CAM_R_MIN) camR = CAM_R_MIN;
    if (camR > CAM_R_MAX) camR = CAM_R_MAX;

    if (camPhi < CAM_PHI_MIN) camPhi = CAM_PHI_MIN;
    if (camPhi > CAM_PHI_MAX) camPhi = CAM_PHI_MAX;

    if (fov < FOV_MIN) fov = FOV_MIN;
    if (fov > FOV_MAX) fov = FOV_MAX;
}

// Tinh phap tuyen huong ra ngoai khoi hinh chop.
static void setOutwardNormal(const GLfloat p0[3],
                             const GLfloat p1[3],
                             const GLfloat p2[3])
{
    GLfloat u[3], v[3], n[3];

    vecSub(p1, p0, u);
    vecSub(p2, p0, v);
    vecCross(u, v, n);
    vecNormalize(n);

    GLfloat fc[3];
    fc[0] = (p0[0] + p1[0] + p2[0]) / 3.0f;
    fc[1] = (p0[1] + p1[1] + p2[1]) / 3.0f;
    fc[2] = (p0[2] + p1[2] + p2[2]) / 3.0f;

    if (vecDot(n, fc) < 0.0f)
    {
        n[0] = -n[0];
        n[1] = -n[1];
        n[2] = -n[2];
    }

    glNormal3fv(n);
}

// ============================================================================
//  6. TEXT UNICODE BANG GDI -> TEXTURE (FIXED PIPELINE)
// ============================================================================

struct TextItem
{
    std::wstring text;
    int          px;
    int          weight;
    GLuint       tex;
    int          w;
    int          h;
};

static std::vector<TextItem> g_textCache;

// Tao texture RGBA tu mot chuoi Unicode bang GDI.
// Tra ve texture va kich thuoc pixel (da tinh padding).
static GLuint getTextTexture(const std::wstring& text, int px, int weight,
                             int& outW, int& outH)
{
    for (size_t i = 0; i < g_textCache.size(); ++i)
    {
        const TextItem& it = g_textCache[i];
        if (it.px == px && it.weight == weight && it.text == text)
        {
            outW = it.w;
            outH = it.h;
            return it.tex;
        }
    }

    if (text.empty())
    {
        outW = 0;
        outH = 0;
        return 0;
    }

    // Gioi han cache de tranh tang bo nho khi thong so thay doi lien tuc.
    if (g_textCache.size() > 320)
    {
        for (size_t i = 0; i < g_textCache.size(); ++i)
            glDeleteTextures(1, &g_textCache[i].tex);
        g_textCache.clear();
    }

    HDC dc = CreateCompatibleDC(NULL);
    if (!dc)
    {
        outW = 0;
        outH = 0;
        return 0;
    }

    HFONT font = CreateFontW(
        -px, 0, 0, 0, weight,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_TT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY,
        FF_DONTCARE,
        L"Segoe UI");

    HGDIOBJ oldFont = SelectObject(dc, font);

    SIZE sz = { 0, 0 };
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &sz);

    int w = sz.cx + 8;
    int h = sz.cy + 8;
    if (w < 4) w = 4;
    if (h < 4) h = 4;

    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = w;
    bmi.bmiHeader.biHeight      = -h;   // top-down
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = NULL;
    HBITMAP bmp = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits)
    {
        if (bmp) DeleteObject(bmp);
        SelectObject(dc, oldFont);
        DeleteObject(font);
        DeleteDC(dc);
        outW = 0;
        outH = 0;
        return 0;
    }

    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    ZeroMemory(bits, (size_t)w * (size_t)h * 4);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutW(dc, 4, 4, text.c_str(), (int)text.size());

    // GDI khong ghi alpha channel. Chuyen do sang alpha, RGB = trang.
    unsigned char* p = (unsigned char*)bits;
    for (int i = 0; i < w * h; ++i)
    {
        unsigned char rr = p[0];
        unsigned char gg = p[1];
        unsigned char bb = p[2];
        unsigned char aa = (rr > gg) ? ((rr > bb) ? rr : bb)
                                     : ((gg > bb) ? gg : bb);
        p[0] = 255;
        p[1] = 255;
        p[2] = 255;
        p[3] = aa;
        p += 4;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, bits);
    glBindTexture(GL_TEXTURE_2D, 0);

    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    DeleteDC(dc);

    TextItem item;
    item.text   = text;
    item.px     = px;
    item.weight = weight;
    item.tex    = tex;
    item.w      = w;
    item.h      = h;
    g_textCache.push_back(item);

    outW = w;
    outH = h;
    return tex;
}

// Ve text voi goc tren-trai (top-left) trong he toa do 2D.
static void drawTextTL(float x, float top,
                       const std::wstring& text,
                       int px, int weight, const Color4& color)
{
    if (text.empty())
        return;

    int w = 0, h = 0;
    GLuint tex = getTextTexture(text, px, weight, w, h);
    if (!tex)
        return;

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glColor4f(color.r, color.g, color.b, color.a);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x,     top - (float)h);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x + w, top - (float)h);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x + w, top);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x,     top);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

// Text in dam: ve 2 lan lech 1 pixel.
static void drawTextBoldTL(float x, float top,
                           const std::wstring& text,
                           int px, int weight, const Color4& color)
{
    drawTextTL(x, top, text, px, weight, color);
    drawTextTL(x + 1.0f, top, text, px, weight, color);
}

// Text canh giua co bong den nhe, dung cho nhan truc 3D.
static void drawTextCenteredShadow(float cx, float cy,
                                   const std::wstring& text,
                                   int px, int weight, const Color4& color)
{
    int w = 0, h = 0;
    getTextTexture(text, px, weight, w, h);

    Color4 shadow = makeColor(0.0f, 0.0f, 0.0f, 0.85f);
    drawTextTL(cx - w * 0.5f + 1.0f, cy + h * 0.5f - 1.0f,
               text, px, weight, shadow);
    drawTextTL(cx - w * 0.5f, cy + h * 0.5f,
               text, px, weight, color);
}

// ============================================================================
//  7. CAC HAM VE 2D CO BAN (ROUNDED RECT, CIRCLE, ICON)
// ============================================================================

// Sinh cac diem vien cua hinh chu nhat bo goc.
static int roundedRectPoints(float x, float y, float w, float h, float r,
                             float out[][2])
{
    const int SEG = 8;
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;

    int n = 0;

    // Goc tren phai
    for (int i = 0; i <= SEG; ++i)
    {
        float a = (float)(3.14159265 * 0.5 * i / SEG);
        out[n][0] = x + w - r + std::cos(a) * r;
        out[n][1] = y + h - r + std::sin(a) * r;
        ++n;
    }
    // Goc tren trai
    for (int i = 0; i <= SEG; ++i)
    {
        float a = (float)(3.14159265 * 0.5 + 3.14159265 * 0.5 * i / SEG);
        out[n][0] = x + r + std::cos(a) * r;
        out[n][1] = y + h - r + std::sin(a) * r;
        ++n;
    }
    // Goc duoi trai
    for (int i = 0; i <= SEG; ++i)
    {
        float a = (float)(3.14159265 + 3.14159265 * 0.5 * i / SEG);
        out[n][0] = x + r + std::cos(a) * r;
        out[n][1] = y + r + std::sin(a) * r;
        ++n;
    }
    // Goc duoi phai
    for (int i = 0; i <= SEG; ++i)
    {
        float a = (float)(3.14159265 * 1.5 + 3.14159265 * 0.5 * i / SEG);
        out[n][0] = x + w - r + std::cos(a) * r;
        out[n][1] = y + r + std::sin(a) * r;
        ++n;
    }

    return n;
}

// Ve rounded rect co gradient doc (bottom -> top).
static void drawRoundedRectGradient(float x, float y, float w, float h,
                                    float radius,
                                    const Color4& bottom,
                                    const Color4& top)
{
    float pts[4 * 9][2];
    int n = roundedRectPoints(x, y, w, h, radius, pts);

    Color4 center = lerpColor(bottom, top, 0.5f);

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(center.r, center.g, center.b, center.a);
    glVertex2f(x + w * 0.5f, y + h * 0.5f);

    for (int i = 0; i < n; ++i)
    {
        float t = (pts[i][1] - y) / h;
        Color4 c = lerpColor(bottom, top, t);
        glColor4f(c.r, c.g, c.b, c.a);
        glVertex2f(pts[i][0], pts[i][1]);
    }

    // Diem cuoi trung voi diem dau de khep kin fan: dung dung mau cua pts[0],
    // neu dung mau bottom se tao mot vet toi o canh phai.
    {
        float t = (pts[0][1] - y) / h;
        Color4 c = lerpColor(bottom, top, t);
        glColor4f(c.r, c.g, c.b, c.a);
        glVertex2f(pts[0][0], pts[0][1]);
    }
    glEnd();
}

// Ve vien rounded rect.
static void drawRoundedRectOutline(float x, float y, float w, float h,
                                   float radius, const Color4& color,
                                   float lineWidth)
{
    float pts[4 * 9][2];
    int n = roundedRectPoints(x, y, w, h, radius, pts);

    glLineWidth(lineWidth);
    glColor4f(color.r, color.g, color.b, color.a);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < n; ++i)
        glVertex2f(pts[i][0], pts[i][1]);
    glEnd();
    glLineWidth(1.0f);
}

static void drawCircleFill(float cx, float cy, float r, const Color4& c)
{
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 20; ++i)
    {
        float a = (float)(2.0 * 3.14159265 * i / 20.0);
        glVertex2f(cx + std::cos(a) * r, cy + std::sin(a) * r);
    }
    glEnd();
}

static void drawLine2D(float x1, float y1, float x2, float y2,
                       const Color4& c, float width)
{
    glLineWidth(width);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
    glLineWidth(1.0f);
}

// Mui ten 2D don gian.
static void drawArrowHead2D(float tipX, float tipY,
                            float dirX, float dirY,
                            float size, const Color4& c)
{
    float len = std::sqrt(dirX * dirX + dirY * dirY);
    if (len < 0.0001f) return;
    dirX /= len;
    dirY /= len;

    float px = -dirY;
    float py = dirX;

    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_TRIANGLES);
    glVertex2f(tipX, tipY);
    glVertex2f(tipX - dirX * size + px * size * 0.55f,
               tipY - dirY * size + py * size * 0.55f);
    glVertex2f(tipX - dirX * size - px * size * 0.55f,
               tipY - dirY * size - py * size * 0.55f);
    glEnd();
}

// Icon: mui ten quay.
static void drawIconRotate(float cx, float cy, float r, const Color4& c)
{
    glLineWidth(1.8f);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 24; ++i)
    {
        float a = (float)(-0.35 + 1.75 * 3.14159265 * i / 24.0);
        glVertex2f(cx + std::cos(a) * r, cy + std::sin(a) * r);
    }
    glEnd();
    glLineWidth(1.0f);

    drawArrowHead2D(cx + std::cos(-0.35f) * r,
                    cy + std::sin(-0.35f) * r,
                    -0.45f, -0.90f, 4.0f, c);
}

// Icon: phong to / thu nho.
static void drawIconScale(float cx, float cy, float s, const Color4& c)
{
    float x0 = cx - s, y0 = cy - s;
    float x1 = cx + s, y1 = cy + s;

    glLineWidth(1.4f);
    glColor4f(c.r, c.g, c.b, c.a);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();
    glLineWidth(1.0f);

    drawLine2D(x0, y0, x1, y1, c, 1.4f);
    drawArrowHead2D(x1, y1, 1.0f, 1.0f, 4.0f, c);
    drawArrowHead2D(x0, y0, -1.0f, -1.0f, 4.0f, c);
}

// Icon: camera / goc nhin (than may anh + ong kinh).
static void drawIconCamera(float cx, float cy, float s, const Color4& c)
{
    glLineWidth(1.4f);
    glColor4f(c.r, c.g, c.b, c.a);

    glBegin(GL_LINE_LOOP);
    glVertex2f(cx - s,          cy - s * 0.55f);
    glVertex2f(cx + s * 0.25f,  cy - s * 0.55f);
    glVertex2f(cx + s * 0.25f,  cy + s * 0.55f);
    glVertex2f(cx - s,          cy + s * 0.55f);
    glEnd();

    glBegin(GL_LINE_LOOP);
    glVertex2f(cx + s * 0.25f,  cy - s * 0.30f);
    glVertex2f(cx + s,          cy - s * 0.62f);
    glVertex2f(cx + s,          cy + s * 0.62f);
    glVertex2f(cx + s * 0.25f,  cy + s * 0.30f);
    glEnd();

    glLineWidth(1.0f);
}

// ============================================================================
//  8. VE HINH CHOP
// ============================================================================
static void drawSolidPyramid()
{
    // 4 mat ben
    glBegin(GL_TRIANGLES);

    setOutwardNormal(A, S, B);
    glVertex3fv(A); glVertex3fv(S); glVertex3fv(B);

    setOutwardNormal(B, S, C);
    glVertex3fv(B); glVertex3fv(S); glVertex3fv(C);

    setOutwardNormal(C, S, D);
    glVertex3fv(C); glVertex3fv(S); glVertex3fv(D);

    setOutwardNormal(D, S, A);
    glVertex3fv(D); glVertex3fv(S); glVertex3fv(A);

    glEnd();

    // Mat day ABCD
    glBegin(GL_QUADS);
    GLfloat n[3] = { 0.0f, -1.0f, 0.0f };
    glNormal3fv(n);
    glVertex3fv(A);
    glVertex3fv(B);
    glVertex3fv(C);
    glVertex3fv(D);
    glEnd();
}

static void drawPyramidWireframe()
{
    glBegin(GL_TRIANGLES);
    glVertex3fv(A); glVertex3fv(S); glVertex3fv(B);
    glVertex3fv(B); glVertex3fv(S); glVertex3fv(C);
    glVertex3fv(C); glVertex3fv(S); glVertex3fv(D);
    glVertex3fv(D); glVertex3fv(S); glVertex3fv(A);
    glEnd();

    glBegin(GL_QUADS);
    glVertex3fv(A);
    glVertex3fv(B);
    glVertex3fv(C);
    glVertex3fv(D);
    glEnd();
}

// ============================================================================
//  9. LUOI & HE TRUC TOA DO
// ============================================================================
static void drawGrid()
{
    const float y = -1.004f;
    const int   N = 6;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Luoi khong ghi depth: chi la nen tham chieu, de nhin xuyen qua.
    glDepthMask(GL_FALSE);

    // ---- Luoi phu ----
    glLineWidth(1.0f);
    glColor4f(0.38f, 0.45f, 0.58f, 0.16f);
    glBegin(GL_LINES);
    for (int i = -N; i <= N; ++i)
    {
        if (i % 2 == 0) continue;
        glVertex3f((float)i, y, (float)-N);
        glVertex3f((float)i, y, (float) N);
        glVertex3f((float)-N, y, (float)i);
        glVertex3f((float) N, y, (float)i);
    }
    glEnd();

    // ---- Luoi chinh ----
    glLineWidth(1.2f);
    glColor4f(0.48f, 0.58f, 0.75f, 0.30f);
    glBegin(GL_LINES);
    for (int i = -N; i <= N; i += 2)
    {
        glVertex3f((float)i, y, (float)-N);
        glVertex3f((float)i, y, (float) N);
        glVertex3f((float)-N, y, (float)i);
        glVertex3f((float) N, y, (float)i);
    }
    glEnd();

    // ---- Vien luoi ----
    glLineWidth(1.5f);
    glColor4f(0.35f, 0.55f, 0.75f, 0.40f);
    glBegin(GL_LINE_LOOP);
    glVertex3f((float)-N, y, (float)-N);
    glVertex3f((float) N, y, (float)-N);
    glVertex3f((float) N, y, (float) N);
    glVertex3f((float)-N, y, (float) N);
    glEnd();

    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// Ve 1 truc: glow + net chinh. Khong ghi depth de xuyen qua hinh chop.
static void drawAxisLine(float ex, float ey, float ez, const Color4& c)
{
    // Glow rong
    glLineWidth(7.0f);
    glColor4f(c.r, c.g, c.b, 0.10f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(ex, ey, ez);
    glEnd();

    // Glow giua
    glLineWidth(4.0f);
    glColor4f(c.r, c.g, c.b, 0.22f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(ex, ey, ez);
    glEnd();

    // Net chinh
    glLineWidth(2.2f);
    glColor4f(c.r, c.g, c.b, 1.0f);
    glBegin(GL_LINES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(ex, ey, ez);
    glEnd();
}

static void drawAxes()
{
    const float L = 5.2f;
    Color4 cx = axisColor(0);
    Color4 cy = axisColor(1);
    Color4 cz = axisColor(2);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    drawAxisLine(L, 0.0f, 0.0f, cx);
    drawAxisLine(0.0f, L, 0.0f, cy);
    drawAxisLine(0.0f, 0.0f, L, cz);

    // Vach chia
    glLineWidth(1.2f);
    for (int i = 1; i <= 4; ++i)
    {
        glColor4f(cx.r, cx.g, cx.b, 0.65f);
        glBegin(GL_LINES);
        glVertex3f((float)i, -0.07f, 0.0f);
        glVertex3f((float)i,  0.07f, 0.0f);
        glEnd();

        glColor4f(cy.r, cy.g, cy.b, 0.65f);
        glBegin(GL_LINES);
        glVertex3f(-0.07f, (float)i, 0.0f);
        glVertex3f( 0.07f, (float)i, 0.0f);
        glEnd();

        glColor4f(cz.r, cz.g, cz.b, 0.65f);
        glBegin(GL_LINES);
        glVertex3f(0.0f, -0.07f, (float)i);
        glVertex3f(0.0f,  0.07f, (float)i);
        glEnd();
    }

    // Diem goc O
    glColor4f(1.0f, 0.92f, 0.55f, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    glutSolidSphere(0.065, 16, 10);
    glPopMatrix();

    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);

    // Mui ten cone: vat the duc, co ghi depth
    glEnable(GL_LIGHTING);

    // Khoi phuc specular cho vat lieu kim loai cua cone sau khi ve glass.
    GLfloat coneSpec[4] = { 1.00f, 0.90f, 0.62f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, coneSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    glColor4f(cx.r, cx.g, cx.b, 1.0f);
    glPushMatrix();
    glTranslatef(L, 0.0f, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    glutSolidCone(0.12f, 0.38f, 18, 10);
    glPopMatrix();

    glColor4f(cy.r, cy.g, cy.b, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, L, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.12f, 0.38f, 18, 10);
    glPopMatrix();

    glColor4f(cz.r, cz.g, cz.b, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, L);
    glutSolidCone(0.12f, 0.38f, 18, 10);
    glPopMatrix();

    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// ============================================================================
//  TIA CHIEU: chieu cac dinh cua hinh chop xuong mat phang y = -1.6.
//  - Net dut xanh nhat: tia chieu vuong goc.
//  - Vung mo vang cam: hinh chieu cua day.
//  - Net dut vang: hinh chieu cua cac canh hinh chop.
// ============================================================================
static void drawProjection()
{
    if (!showProjection)
        return;

    const float planeY = -1.6f;

    // Vat the dung yen tai goc => lay truc tiep toa do goc, khong bien doi.
    Vec3 v[5];
    v[0] = vec3Make(A[0], A[1], A[2]);
    v[1] = vec3Make(B[0], B[1], B[2]);
    v[2] = vec3Make(C[0], C[1], C[2]);
    v[3] = vec3Make(D[0], D[1], D[2]);
    v[4] = vec3Make(S[0], S[1], S[2]);

    Vec3 p[5];
    for (int i = 0; i < 5; ++i)
    {
        p[i].x = v[i].x;
        p[i].y = planeY;
        p[i].z = v[i].z;
    }

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    // Hinh chieu cua cac mat ben (noi dinh chieu xuong 4 canh day)
    glColor4f(1.00f, 0.55f, 0.10f, 0.045f);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < 4; ++i)
    {
        int j = (i + 1) % 4;
        glVertex3f(p[4].x, p[4].y, p[4].z);
        glVertex3f(p[i].x, p[i].y, p[i].z);
        glVertex3f(p[j].x, p[j].y, p[j].z);
    }
    glEnd();

    // Hinh chieu cua mat day
    glColor4f(1.00f, 0.55f, 0.10f, 0.08f);
    glBegin(GL_QUADS);
    for (int i = 0; i < 4; ++i)
        glVertex3f(p[i].x, p[i].y, p[i].z);
    glEnd();

    // Hinh chieu cua cac canh (day + tu dinh S' xuong 4 dinh day)
    glLineWidth(1.15f);
    glColor4f(1.00f, 0.72f, 0.20f, 0.32f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0xCCCC);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 4; ++i)
        glVertex3f(p[i].x, p[i].y, p[i].z);
    glEnd();
    glBegin(GL_LINES);
    for (int i = 0; i < 4; ++i)
    {
        glVertex3f(p[4].x, p[4].y, p[4].z);
        glVertex3f(p[i].x, p[i].y, p[i].z);
    }
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    // Tia chieu vuong goc tu cac dinh xuong y = -1
    glLineWidth(1.35f);
    glColor4f(0.50f, 0.82f, 1.00f, 0.42f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0xAAAA);
    glBegin(GL_LINES);
    for (int i = 0; i < 5; ++i)
    {
        glVertex3f(v[i].x, v[i].y, v[i].z);
        glVertex3f(p[i].x, p[i].y, p[i].z);
    }
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    // Diem chieu
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glPointSize(6.0f);
    glColor4f(0.78f, 0.95f, 1.00f, 0.90f);
    glBegin(GL_POINTS);
    for (int i = 0; i < 5; ++i)
        glVertex3f(p[i].x, p[i].y + 0.003f, p[i].z);
    glEnd();
    glDisable(GL_POINT_SMOOTH);
    glPointSize(1.0f);

    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// ============================================================================
//  CUNG GOC QUAN SAT: cung theta (ngang, mat phang XZ) va phi (doc).
//  Day la goc cua Camera quanh goc O, khong phai goc quay vat the.
// ============================================================================
static void drawCameraArcs()
{
    const float R = 2.85f;
    Color4 cTheta = makeColor(0.25f, 0.72f, 1.00f);
    Color4 cPhi   = makeColor(0.25f, 0.95f, 0.45f);

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    // ---- Cung theta tren mat phang XZ, bat dau tu +Z ----
    int segT = (int)(std::fabs(camTheta) / 3.0f) + 2;
    if (segT > 96) segT = 96;

    if (std::fabs(camTheta) > 0.1f)
    {
        glColor4f(cTheta.r, cTheta.g, cTheta.b, 0.08f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0.0f, 0.0f, 0.0f);
        for (int i = 0; i <= segT; ++i)
        {
            float t = camTheta * (float)i / (float)segT;
            float r = t * PI_F / 180.0f;
            glVertex3f(R * std::sin(r), 0.0f, R * std::cos(r));
        }
        glEnd();
    }

    for (int pass = 0; pass < 2; ++pass)
    {
        if (pass == 0)
        {
            glLineWidth(6.0f);
            glColor4f(cTheta.r, cTheta.g, cTheta.b, 0.12f);
        }
        else
        {
            glLineWidth(2.8f);
            glColor4f(cTheta.r, cTheta.g, cTheta.b, 0.95f);
        }

        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= segT; ++i)
        {
            float t = camTheta * (float)i / (float)segT;
            float r = t * PI_F / 180.0f;
            glVertex3f(R * std::sin(r), 0.0f, R * std::cos(r));
        }
        glEnd();
    }

    // Tia tham chieu theta tu O
    {
        float r = camTheta * PI_F / 180.0f;
        glLineWidth(1.4f);
        glColor4f(cTheta.r, cTheta.g, cTheta.b, 0.42f);
        glBegin(GL_LINES);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(R * std::sin(r), 0.0f, R * std::cos(r));
        glEnd();
    }

    // ---- Cung phi trong mat phang dung tai azimuth camTheta ----
    int segP = (int)(std::fabs(camPhi) / 3.0f) + 2;
    if (segP > 96) segP = 96;

    float th = camTheta * PI_F / 180.0f;

    for (int pass = 0; pass < 2; ++pass)
    {
        if (pass == 0)
        {
            glLineWidth(6.0f);
            glColor4f(cPhi.r, cPhi.g, cPhi.b, 0.12f);
        }
        else
        {
            glLineWidth(2.8f);
            glColor4f(cPhi.r, cPhi.g, cPhi.b, 0.95f);
        }

        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= segP; ++i)
        {
            float p = camPhi * (float)i / (float)segP;
            float ph = p * PI_F / 180.0f;
            float cp = std::cos(ph);
            glVertex3f(R * cp * std::sin(th),
                       R * std::sin(ph),
                       R * cp * std::cos(th));
        }
        glEnd();
    }

    // Tia tham chieu phi tu O
    {
        float ph = camPhi * PI_F / 180.0f;
        float cp = std::cos(ph);
        glLineWidth(1.4f);
        glColor4f(cPhi.r, cPhi.g, cPhi.b, 0.42f);
        glBegin(GL_LINES);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(R * cp * std::sin(th),
                   R * std::sin(ph),
                   R * cp * std::cos(th));
        glEnd();
    }

    // Diem dau mut cua 2 cung
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glPointSize(7.0f);

    float thEnd = camTheta * PI_F / 180.0f;
    glColor4f(cTheta.r, cTheta.g, cTheta.b, 0.95f);
    glBegin(GL_POINTS);
    glVertex3f(R * std::sin(thEnd), 0.0f, R * std::cos(thEnd));
    glEnd();

    float phEnd = camPhi * PI_F / 180.0f;
    float cpEnd = std::cos(phEnd);
    glColor4f(cPhi.r, cPhi.g, cPhi.b, 0.95f);
    glBegin(GL_POINTS);
    glVertex3f(R * cpEnd * std::sin(th),
               R * std::sin(phEnd),
               R * cpEnd * std::cos(th));
    glEnd();

    glDisable(GL_POINT_SMOOTH);
    glPointSize(1.0f);
    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// Vi tri hien thi cua Camera: hoi tien ve phia vat the mot chut de
// khong bi mat phang near clip (eye that nam ngay tai Camera).
static Vec3 cameraMarkerPos()
{
    Vec3 eye = cameraEyePos();
    Vec3 f = vec3Normalize(vec3Sub(cameraTarget(), eye));
    Vec3 up = vec3Make(0.0f, 1.0f, 0.0f);
    Vec3 right = vec3Normalize(vec3Cross(f, up));
    Vec3 u = vec3Cross(right, f);

    float off = camR * 0.045f;
    if (off < 0.45f) off = 0.45f;
    if (off > 1.00f) off = 1.00f;

    float L = camR * 0.04f;
    if (!isOrtho)
    {
        if (L < 0.30f) L = 0.30f;
        if (L > 0.65f) L = 0.65f;
    }

    // Day marker ra khoi truc nhin de khong nam dung giua man hinh.
    // Trong glOrtho, do lon khong phu thuoc depth nen dung camR lam moc.
    float refDepth = isOrtho ? camR : (off + L);
    float refHalf  = refDepth * std::tan(fov * PI_F / 360.0f);
    float side     = refHalf * 0.40f;
    float lift     = refHalf * 0.18f;

    Vec3 pos = vec3Add(eye, vec3Scale(f, off));
    pos = vec3Add(pos, vec3Scale(right, side));
    pos = vec3Add(pos, vec3Scale(u, lift));
    return pos;
}

// Ve Camera dai dien trong khong gian 3D:
//  - Diem vang + duong net dut noi Camera -> goc O.
//  - Frustum nho: hinh chop cut neu phoi canh, hinh hop neu song song.
static void drawCameraMarker()
{
    Vec3 eye = cameraEyePos();
    Vec3 pos = cameraMarkerPos();
    Vec3 target = cameraTarget();

    Vec3 f = vec3Normalize(vec3Sub(target, eye));
    Vec3 up = vec3Make(0.0f, 1.0f, 0.0f);
    Vec3 right = vec3Normalize(vec3Cross(f, up));
    Vec3 u = vec3Cross(right, f);

    float L = camR * 0.04f;
    if (!isOrtho)
    {
        if (L < 0.30f) L = 0.30f;
        if (L > 0.65f) L = 0.65f;
    }

    // Trong glOrtho, kich thuoc man hinh khong phu thuoc depth nen can he so lon
    // hon de frustum dai dien Camera van nhin thay ro.
    float sizeFactor = isOrtho ? 0.60f : 0.22f;
    float halfH = L * std::tan(fov * PI_F / 360.0f) * sizeFactor;
    float halfW = halfH * 1.20f;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    // ---- Duong noi Camera -> goc toa do ----
    glLineWidth(1.5f);
    glColor4f(1.00f, 0.80f, 0.30f, 0.55f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1, 0xAAAA);
    glBegin(GL_LINES);
    glVertex3f(pos.x, pos.y, pos.z);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glEnd();
    glDisable(GL_LINE_STIPPLE);

    // ---- Truc nhin cua Camera ----
    Vec3 axisEnd = vec3Add(pos, vec3Scale(f, L));
    glLineWidth(1.2f);
    glColor4f(1.00f, 0.86f, 0.40f, 0.70f);
    glBegin(GL_LINES);
    glVertex3f(pos.x, pos.y, pos.z);
    glVertex3f(axisEnd.x, axisEnd.y, axisEnd.z);
    glEnd();

    // ---- Frustum dai dien ----
    glColor4f(0.45f, 0.92f, 1.00f, 0.72f);
    glLineWidth(1.4f);

    Vec3 rW = vec3Scale(right, halfW);
    Vec3 uH = vec3Scale(u, halfH);

    if (isOrtho)
    {
        // Phep chieu song song: hinh hop chu nhat (cac tia song song).
        Vec3 nearC[4], farC[4];
        nearC[0] = vec3Add(vec3Add(pos, vec3Scale(rW, -1.0f)), vec3Scale(uH, -1.0f));
        nearC[1] = vec3Add(vec3Add(pos, rW), vec3Scale(uH, -1.0f));
        nearC[2] = vec3Add(vec3Add(pos, rW), uH);
        nearC[3] = vec3Add(vec3Add(pos, vec3Scale(rW, -1.0f)), uH);

        for (int i = 0; i < 4; ++i)
            farC[i] = vec3Add(nearC[i], vec3Scale(f, L));

        glBegin(GL_LINES);
        for (int i = 0; i < 4; ++i)
        {
            glVertex3f(nearC[i].x, nearC[i].y, nearC[i].z);
            glVertex3f(farC[i].x, farC[i].y, farC[i].z);
        }
        glEnd();

        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 4; ++i)
            glVertex3f(nearC[i].x, nearC[i].y, nearC[i].z);
        glEnd();

        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 4; ++i)
            glVertex3f(farC[i].x, farC[i].y, farC[i].z);
        glEnd();
    }
    else
    {
        // Phep chieu phoi canh: hinh chop cut tu eye.
        Vec3 c = vec3Add(pos, vec3Scale(f, L));
        Vec3 corner[4];
        corner[0] = vec3Add(vec3Add(c, vec3Scale(rW, -1.0f)), vec3Scale(uH, -1.0f));
        corner[1] = vec3Add(vec3Add(c, rW), vec3Scale(uH, -1.0f));
        corner[2] = vec3Add(vec3Add(c, rW), uH);
        corner[3] = vec3Add(vec3Add(c, vec3Scale(rW, -1.0f)), uH);

        glBegin(GL_LINES);
        for (int i = 0; i < 4; ++i)
        {
            glVertex3f(pos.x, pos.y, pos.z);
            glVertex3f(corner[i].x, corner[i].y, corner[i].z);
        }
        glEnd();

        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 4; ++i)
            glVertex3f(corner[i].x, corner[i].y, corner[i].z);
        glEnd();
    }

    // ---- Diem Camera ----
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glPointSize(10.0f);
    glColor4f(1.00f, 0.86f, 0.30f, 1.00f);
    glBegin(GL_POINTS);
    glVertex3f(pos.x, pos.y, pos.z);
    glEnd();
    glDisable(GL_POINT_SMOOTH);

    glPointSize(1.0f);
    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// ============================================================================
//  10. NHAN 3D -> TOA DO MAN HINH (VE TRONG LOP UI)
// ============================================================================
struct ScreenLabel
{
    float x, y;
    bool  visible;
};

static ScreenLabel g_lblO, g_lblS, g_lblA, g_lblB, g_lblC, g_lblD;
static ScreenLabel g_lblX, g_lblY, g_lblZ;
static ScreenLabel g_lblTheta, g_lblPhi, g_lblCam;
static std::wstring g_thetaLabelText, g_phiLabelText;

static bool projectPoint(float x, float y, float z, ScreenLabel& out)
{
    GLdouble model[16];
    GLdouble proj[16];
    GLint    view[4];

    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, proj);
    glGetIntegerv(GL_VIEWPORT, view);

    GLdouble sx = 0.0, sy = 0.0, sz = 0.0;
    GLint ok = gluProject(x, y, z, model, proj, view, &sx, &sy, &sz);

    out.visible = (ok == GLU_TRUE) && (sz >= 0.0 && sz <= 1.0);
    out.x = (float)sx;
    out.y = (float)sy;
    return out.visible;
}

static void computeScreenLabels()
{
    const float L = 5.9f;

    // Vat the dung yen: cac dinh luon o toa do goc.
    projectPoint(0.0f, 0.0f, 0.0f, g_lblO);
    projectPoint(S[0], S[1], S[2], g_lblS);
    projectPoint(A[0], A[1], A[2], g_lblA);
    projectPoint(B[0], B[1], B[2], g_lblB);
    projectPoint(C[0], C[1], C[2], g_lblC);
    projectPoint(D[0], D[1], D[2], g_lblD);

    projectPoint(L, 0.0f, 0.0f, g_lblX);
    projectPoint(0.0f, L, 0.0f, g_lblY);
    projectPoint(0.0f, 0.0f, L, g_lblZ);

    // Nhan Camera tai vi tri dai dien (hoi tien ve phia vat the).
    Vec3 camPos = cameraMarkerPos();
    projectPoint(camPos.x, camPos.y, camPos.z, g_lblCam);

    // Nhan theta: giua cung ngang tren mat phang XZ.
    g_lblTheta.visible = false;
    g_thetaLabelText.clear();
    {
        float mid = camTheta * 0.5f;
        float r = mid * PI_F / 180.0f;
        const float RL = 3.35f;
        projectPoint(RL * std::sin(r), 0.0f, RL * std::cos(r), g_lblTheta);

        wchar_t num[32];
        std::swprintf(num, 32, L"%.0f", camTheta);
        g_thetaLabelText = L"\u03B8 = ";
        g_thetaLabelText += num;
        g_thetaLabelText += L"\u00B0";
    }

    // Nhan phi: hoi lech ve phia dau mut cung doc de khong de len hinh chop.
    g_lblPhi.visible = false;
    g_phiLabelText.clear();
    {
        float mid = camPhi * 0.78f;
        float th  = camTheta * PI_F / 180.0f;
        float ph  = mid * PI_F / 180.0f;
        float cp  = std::cos(ph);
        const float RL = 3.60f;

        // Day nhan sang ben theo phuong vuong goc voi azimuth de khong
        // nam de len than hinh chop (cung phi luon huong ve Camera).
        Vec3 p;
        p.x = RL * cp * std::sin(th) + 1.10f * std::cos(th);
        p.y = RL * std::sin(ph);
        p.z = RL * cp * std::cos(th) - 1.10f * std::sin(th);
        projectPoint(p.x, p.y, p.z, g_lblPhi);

        wchar_t num[32];
        std::swprintf(num, 32, L"%.0f", camPhi);
        g_phiLabelText = L"\u03C6 = ";
        g_phiLabelText += num;
        g_phiLabelText += L"\u00B0";
    }
}

// ============================================================================
//  11. TRANG THAI UI & LAYOUT PANEL
// ============================================================================
static Rect  g_panel;
static Rect  g_btn[3];
static Rect  g_chip[3];
static float g_cardY[3] = { 0.0f, 0.0f, 0.0f };
static float g_cardH[3] = { 60.0f, 38.0f, 38.0f };
static int   g_hoverButton = -1;
static int   g_hoverChip = -1;

// Font weights theo chuan GDI
static const int FONT_NORMAL   = 400;
static const int FONT_SEMIBOLD = 600;

static int modeButtonIndex(Mode m)
{
    if (m == MODE_ORBIT)    return 0;
    if (m == MODE_DISTANCE) return 1;
    return 2;
}

static std::wstring currentStatusText()
{
    std::wstring t;

    if (mode == MODE_ORBIT)
        t = L"XOAY CAMERA";
    else if (mode == MODE_DISTANCE)
        t = L"KHO\u1EA2NG C\u00C1CH R";
    else
        t = L"G\u00D3C NH\u00CCN FOV";

    t += isOrtho ? L"  \u2022  SONG SONG" : L"  \u2022  PH\u1ED0I C\u1EA2NH";
    return t;
}

static Color4 currentStatusColor()
{
    if (mode == MODE_ORBIT)
        return makeColor(0.25f, 0.72f, 1.00f);
    if (mode == MODE_DISTANCE)
        return makeColor(0.25f, 0.92f, 0.52f);
    return makeColor(1.00f, 0.58f, 0.15f);
}

static int fitTextPx(const std::wstring& text, int maxWidth,
                     int startPx, int minPx, int weight)
{
    for (int px = startPx; px >= minPx; --px)
    {
        int w = 0, h = 0;
        getTextTexture(text, px, weight, w, h);
        if (w <= maxWidth)
            return px;
    }
    return minPx;
}

// Tinh vi tri panel va 3 nut. Goi lai moi khi resize.
static void layoutUI()
{
    g_panel.x = (float)PANEL_MARGIN;
    g_panel.y = (float)PANEL_MARGIN;
    g_panel.w = (float)PANEL_W;
    g_panel.h = (float)winH - 2.0f * (float)PANEL_MARGIN;

    g_viewX = PANEL_MARGIN + PANEL_W + 14;

    float left  = g_panel.x + 22.0f;
    float right = g_panel.x + g_panel.w - 22.0f;
    float w     = right - left;

    float titleTop    = g_panel.y + g_panel.h - 20.0f;
    float subtitleTop = titleTop - 36.0f;
    float dividerY    = subtitleTop - 22.0f;
    float statusY     = dividerY - 14.0f - 36.0f;
    float modeLabel   = statusY - 14.0f;
    float btnTop      = modeLabel - 22.0f;

    const float bh = 44.0f;
    const float gap = 8.0f;

    g_btn[0].x = left;
    g_btn[0].w = w;
    g_btn[0].h = bh;
    g_btn[0].y = btnTop - bh;

    g_btn[1].x = left;
    g_btn[1].w = w;
    g_btn[1].h = bh;
    g_btn[1].y = g_btn[0].y - gap - bh;

    g_btn[2].x = left;
    g_btn[2].w = w;
    g_btn[2].h = bh;
    g_btn[2].y = g_btn[1].y - gap - bh;

    // ---- The thong so: the goc quan sat cao hon de chua 3 chip theta/phi/R ----
    float paramsLabelTop = g_btn[2].y - 22.0f;
    float cardTop = paramsLabelTop - 22.0f;

    g_cardH[0] = 54.0f;
    g_cardH[1] = 38.0f;
    g_cardH[2] = 38.0f;

    g_cardY[0] = cardTop - g_cardH[0];
    g_cardY[1] = g_cardY[0] - 6.0f - g_cardH[1];
    g_cardY[2] = g_cardY[1] - 6.0f - g_cardH[2];

    const float chipW = 76.0f;
    const float chipH = 24.0f;
    const float chipGap = 6.0f;
    float chipTotal = 3.0f * chipW + 2.0f * chipGap;
    float chipX0 = left + (w - chipTotal) * 0.5f;
    float chipY = g_cardY[0] + 8.0f;

    for (int i = 0; i < 3; ++i)
    {
        g_chip[i].x = chipX0 + (float)i * (chipW + chipGap);
        g_chip[i].y = chipY;
        g_chip[i].w = chipW;
        g_chip[i].h = chipH;
    }
}

// ============================================================================
//  12. NEN GRADIENT & CAC THANH PHAN PANEL
// ============================================================================
static void drawBackgroundGradient()
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, (double)winW, 0.0, (double)winH, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_BLEND);

    // Gradient doc: toi o duoi, sang nhe o tren.
    glBegin(GL_QUADS);
    glColor3f(0.018f, 0.024f, 0.045f);
    glVertex2f(0.0f, 0.0f);
    glVertex2f((float)winW, 0.0f);

    glColor3f(0.070f, 0.095f, 0.150f);
    glVertex2f((float)winW, (float)winH);
    glVertex2f(0.0f, (float)winH);
    glEnd();

    // Quang sang nhe phia sau vung 3D.
    float cx = (float)g_viewX + (float)(winW - g_viewX) * 0.52f;
    float cy = (float)winH * 0.55f;
    float rr = (float)winH * 0.62f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.10f, 0.18f, 0.30f, 0.16f);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 48; ++i)
    {
        float a = (float)(2.0 * 3.14159265 * i / 48.0);
        glColor4f(0.04f, 0.06f, 0.11f, 0.0f);
        glVertex2f(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
    }
    glEnd();

    glDisable(GL_BLEND);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

static void drawSectionLabel(float left, float right, float top,
                             const std::wstring& text)
{
    int w = 0, h = 0;
    getTextTexture(text, 12, FONT_SEMIBOLD, w, h);

    drawTextTL(left, top, text, 12, FONT_SEMIBOLD,
               makeColor(0.38f, 0.66f, 0.82f));

    float lineY = top - h * 0.5f;
    if (left + w + 10.0f < right)
    {
        drawLine2D(left + w + 10.0f, lineY, right, lineY,
                   makeColor(0.25f, 0.45f, 0.58f, 0.30f), 1.0f);
    }
}

// ============================================================================
//  drawButton: ve mot nut bam theo 3 lop
//  1. Bong do + quang glow (neu nut dang duoc chon).
//  2. Nen gradient bo goc + vien (cyan neu chon, xam neu khong chon).
//  3. Icon ben trai, label o giua, shortcut badge ben phai.
//  selected = mode hien tai; hovered = chuot dang di qua nut.
// ============================================================================
static void drawButton(const Rect& r, int index,
                       const std::wstring& label,
                       const std::wstring& shortcut,
                       int iconType)
{
    bool selected = (modeButtonIndex(mode) == index);
    bool hovered  = (g_hoverButton == index);

    Color4 textColor = selected
        ? makeColor(1.0f, 1.0f, 1.0f)
        : makeColor(0.76f, 0.82f, 0.90f);

    // Bong do
    drawRoundedRectGradient(r.x + 1.0f, r.y - 4.0f, r.w, r.h, 12.0f,
                            makeColor(0.0f, 0.0f, 0.0f, 0.35f),
                            makeColor(0.0f, 0.0f, 0.0f, 0.20f));

    if (selected)
    {
        drawRoundedRectGradient(r.x - 2.0f, r.y - 2.0f, r.w + 4.0f, r.h + 4.0f,
                                14.0f,
                                makeColor(0.0f, 0.70f, 1.0f, 0.10f),
                                makeColor(0.0f, 0.90f, 1.0f, 0.16f));

        drawRoundedRectGradient(r.x, r.y, r.w, r.h, 12.0f,
                                makeColor(0.00f, 0.30f, 0.80f, 1.0f),
                                makeColor(0.00f, 0.74f, 1.00f, 1.0f));

        drawRoundedRectOutline(r.x, r.y, r.w, r.h, 12.0f,
                               makeColor(0.55f, 0.95f, 1.0f, 0.90f), 1.6f);
    }
    else
    {
        Color4 bot = hovered ? makeColor(0.10f, 0.13f, 0.19f, 1.0f)
                             : makeColor(0.065f, 0.080f, 0.115f, 1.0f);
        Color4 top = hovered ? makeColor(0.16f, 0.20f, 0.28f, 1.0f)
                             : makeColor(0.105f, 0.125f, 0.175f, 1.0f);

        drawRoundedRectGradient(r.x, r.y, r.w, r.h, 12.0f, bot, top);

        Color4 border = hovered
            ? makeColor(0.35f, 0.75f, 0.90f, 0.75f)
            : makeColor(0.24f, 0.32f, 0.43f, 0.65f);
        drawRoundedRectOutline(r.x, r.y, r.w, r.h, 12.0f, border, 1.2f);
    }

    // Duong highlight tren cung
    drawLine2D(r.x + 14.0f, r.y + r.h - 3.0f,
               r.x + r.w - 14.0f, r.y + r.h - 3.0f,
               makeColor(1.0f, 1.0f, 1.0f, selected ? 0.28f : 0.10f),
               1.0f);

    // Vong tron icon
    float icx = r.x + 25.0f;
    float icy = r.y + r.h * 0.5f;
    drawCircleFill(icx, icy, 14.0f,
                   selected ? makeColor(1.0f, 1.0f, 1.0f, 0.14f)
                            : makeColor(1.0f, 1.0f, 1.0f, 0.055f));

    Color4 iconColor = selected
        ? makeColor(1.0f, 1.0f, 1.0f, 0.95f)
        : makeColor(0.58f, 0.70f, 0.82f, 0.85f);

    if (iconType == 0)
        drawIconRotate(icx, icy, 8.0f, iconColor);
    else if (iconType == 1)
        drawIconScale(icx, icy, 7.0f, iconColor);
    else
        drawIconCamera(icx, icy, 7.5f, iconColor);

    // Label
    int labelPx = fitTextPx(label, (int)r.w - 118, 17, 13, FONT_SEMIBOLD);
    int lw = 0, lh = 0;
    getTextTexture(label, labelPx, FONT_SEMIBOLD, lw, lh);
    drawTextTL(r.x + 46.0f, r.y + (r.h + (float)lh) * 0.5f,
               label, labelPx, FONT_SEMIBOLD, textColor);

    // Shortcut badge ben phai
    float bw = 32.0f, bh = 22.0f;
    float bx = r.x + r.w - bw - 11.0f;
    float by = r.y + (r.h - bh) * 0.5f;

    drawRoundedRectGradient(bx, by, bw, bh, 6.0f,
                            selected ? makeColor(1.0f, 1.0f, 1.0f, 0.10f)
                                     : makeColor(1.0f, 1.0f, 1.0f, 0.035f),
                            selected ? makeColor(1.0f, 1.0f, 1.0f, 0.20f)
                                     : makeColor(1.0f, 1.0f, 1.0f, 0.070f));
    drawRoundedRectOutline(bx, by, bw, bh, 6.0f,
                           selected ? makeColor(1.0f, 1.0f, 1.0f, 0.35f)
                                    : makeColor(1.0f, 1.0f, 1.0f, 0.16f),
                           1.0f);

    int sw = 0, sh = 0;
    getTextTexture(shortcut, 12, FONT_SEMIBOLD, sw, sh);
    drawTextTL(bx + (bw - sw) * 0.5f, by + (bh + sh) * 0.5f,
               shortcut, 12, FONT_SEMIBOLD,
               selected ? makeColor(1.0f, 1.0f, 1.0f, 0.95f)
                        : makeColor(0.70f, 0.78f, 0.88f, 0.85f));
}

// The thong so nho trong panel.
static void drawInfoCard(float x, float y, float w, float h,
                         const std::wstring& label,
                         const std::wstring& value,
                         const Color4& accent)
{
    drawRoundedRectGradient(x, y, w, h, 8.0f,
                            makeColor(0.035f, 0.045f, 0.070f, 0.72f),
                            makeColor(0.060f, 0.078f, 0.110f, 0.82f));
    drawRoundedRectOutline(x, y, w, h, 8.0f,
                           makeColor(0.20f, 0.30f, 0.40f, 0.45f), 1.0f);

    // Thanh accent ben trai
    drawRoundedRectGradient(x + 8.0f, y + 8.0f, 3.0f, h - 16.0f, 1.5f,
                            accent, accent);

    drawTextTL(x + 20.0f, y + h - 5.0f, label, 10, FONT_SEMIBOLD,
               makeColor(0.46f, 0.58f, 0.70f, 0.90f));

    int vpx = fitTextPx(value, (int)w - 34, 15, 11, FONT_SEMIBOLD);
    drawTextTL(x + 20.0f, y + 21.0f, value, vpx, FONT_SEMIBOLD,
               makeColor(0.92f, 0.95f, 1.0f));
}

// Chip hien thi / chon nhanh tham so Camera: theta, phi, R.
static void drawCameraChip(const Rect& r, int index)
{
    Color4 ac;
    std::wstring t;
    bool active = false;

    if (index == 0)
    {
        ac = makeColor(0.25f, 0.72f, 1.00f);
        wchar_t num[32];
        std::swprintf(num, 32, L"\u03B8 %.0f\u00B0", camTheta);
        t = num;
        active = (mode == MODE_ORBIT);
    }
    else if (index == 1)
    {
        ac = makeColor(0.25f, 0.95f, 0.45f);
        wchar_t num[32];
        std::swprintf(num, 32, L"\u03C6 %.0f\u00B0", camPhi);
        t = num;
        active = (mode == MODE_ORBIT);
    }
    else
    {
        ac = makeColor(1.00f, 0.58f, 0.15f);
        wchar_t num[32];
        std::swprintf(num, 32, L"R %.1f", camR);
        t = num;
        active = (mode == MODE_DISTANCE);
    }

    bool hovered = (g_hoverChip == index);

    if (active)
    {
        // Quang sang theo mau tham so
        drawRoundedRectGradient(r.x - 1.5f, r.y - 1.5f, r.w + 3.0f, r.h + 3.0f,
                                7.0f,
                                makeColor(ac.r, ac.g, ac.b, 0.10f),
                                makeColor(ac.r, ac.g, ac.b, 0.18f));

        Color4 dark = makeColor(ac.r * 0.28f, ac.g * 0.28f, ac.b * 0.28f, 1.0f);
        drawRoundedRectGradient(r.x, r.y, r.w, r.h, 5.0f, dark, ac);
        drawRoundedRectOutline(r.x, r.y, r.w, r.h, 5.0f,
                               makeColor(1.0f, 1.0f, 1.0f, 0.58f), 1.1f);
    }
    else
    {
        Color4 bot = hovered ? makeColor(0.10f, 0.13f, 0.19f, 1.0f)
                             : makeColor(0.045f, 0.058f, 0.082f, 1.0f);
        Color4 top = hovered ? makeColor(0.16f, 0.20f, 0.28f, 1.0f)
                             : makeColor(0.075f, 0.092f, 0.122f, 1.0f);

        drawRoundedRectGradient(r.x, r.y, r.w, r.h, 5.0f, bot, top);
        drawRoundedRectOutline(r.x, r.y, r.w, r.h, 5.0f,
                               makeColor(ac.r, ac.g, ac.b, hovered ? 0.70f : 0.30f),
                               1.0f);
    }

    int tw = 0, th = 0;
    getTextTexture(t, 11, FONT_SEMIBOLD, tw, th);

    Color4 tc = active ? makeColor(1.0f, 1.0f, 1.0f, 0.98f)
                       : makeColor(ac.r, ac.g, ac.b, 0.88f);

    drawTextTL(r.x + (r.w - (float)tw) * 0.5f,
               r.y + (r.h + (float)th) * 0.5f,
               t, 11, FONT_SEMIBOLD, tc);
}

// The GOC QUAN SAT: hien thi theta, phi, R va 3 chip tuong ung.
static void drawCameraCard(float x, float y, float w, float h)
{
    Color4 ac = currentStatusColor();

    drawRoundedRectGradient(x, y, w, h, 8.0f,
                            makeColor(0.035f, 0.045f, 0.070f, 0.72f),
                            makeColor(0.060f, 0.078f, 0.110f, 0.82f));
    drawRoundedRectOutline(x, y, w, h, 8.0f,
                           makeColor(0.20f, 0.30f, 0.40f, 0.45f), 1.0f);

    drawRoundedRectGradient(x + 8.0f, y + 8.0f, 3.0f, h - 16.0f, 1.5f,
                            ac, ac);

    drawTextTL(x + 20.0f, y + h - 5.0f, L"G\u00D3C QUAN S\u00C1T", 10,
               FONT_SEMIBOLD, makeColor(0.46f, 0.58f, 0.70f, 0.90f));

    std::wstring rightLbl = L"CAMERA";
    int aw = 0, ah = 0;
    getTextTexture(rightLbl, 9, FONT_SEMIBOLD, aw, ah);
    drawTextTL(x + w - 20.0f - (float)aw, y + h - 5.0f, rightLbl,
               9, FONT_SEMIBOLD, ac);

    for (int i = 0; i < 3; ++i)
        drawCameraChip(g_chip[i], i);
}

// ============================================================================
//  13. VE PANEL UI
// ============================================================================
static void drawPanel()
{
    const float left  = g_panel.x + 22.0f;
    const float right = g_panel.x + g_panel.w - 22.0f;
    const float w     = right - left;

    const float titleTop    = g_panel.y + g_panel.h - 20.0f;
    const float subtitleTop = titleTop - 36.0f;
    const float dividerY    = subtitleTop - 22.0f;

    const float statusY     = dividerY - 14.0f - 36.0f;
    const float modeLabel   = statusY - 14.0f;

    // ---- Glow quanh panel ----
    drawRoundedRectGradient(g_panel.x - 7.0f, g_panel.y - 7.0f,
                            g_panel.w + 14.0f, g_panel.h + 14.0f, 24.0f,
                            makeColor(0.00f, 0.45f, 0.75f, 0.035f),
                            makeColor(0.00f, 0.80f, 1.00f, 0.045f));

    drawRoundedRectGradient(g_panel.x - 3.0f, g_panel.y - 3.0f,
                            g_panel.w + 6.0f, g_panel.h + 6.0f, 20.0f,
                            makeColor(0.00f, 0.55f, 0.85f, 0.060f),
                            makeColor(0.00f, 0.85f, 1.00f, 0.080f));

    // ---- Nen panel ----
    drawRoundedRectGradient(g_panel.x, g_panel.y, g_panel.w, g_panel.h, 17.0f,
                            makeColor(0.022f, 0.032f, 0.060f, 0.985f),
                            makeColor(0.060f, 0.080f, 0.130f, 0.985f));

    drawRoundedRectOutline(g_panel.x, g_panel.y, g_panel.w, g_panel.h, 17.0f,
                           makeColor(0.10f, 0.72f, 0.95f, 0.78f), 1.5f);

    // ---- Logo + title ----
    float logoX = left;
    float logoY = titleTop - 26.0f;

    drawRoundedRectGradient(logoX, logoY, 27.0f, 26.0f, 7.0f,
                            makeColor(0.00f, 0.30f, 0.80f, 1.0f),
                            makeColor(0.00f, 0.75f, 1.00f, 1.0f));
    drawRoundedRectOutline(logoX, logoY, 27.0f, 26.0f, 7.0f,
                           makeColor(0.65f, 0.95f, 1.0f, 0.55f), 1.0f);

    glLineWidth(1.7f);
    glColor4f(1.0f, 1.0f, 1.0f, 0.95f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(logoX + 13.5f, logoY + 21.0f);
    glVertex2f(logoX + 5.0f,  logoY + 6.0f);
    glVertex2f(logoX + 22.0f, logoY + 6.0f);
    glEnd();
    glLineWidth(1.0f);

    drawTextTL(left + 38.0f, titleTop, L"LAB4_CG", 24,
               FONT_SEMIBOLD, makeColor(0.88f, 0.96f, 1.00f));

    drawTextTL(left, subtitleTop,
               L"H\u00CCNH CH\u00D3P S.ABCD  \u2022  CAMERA STUDIO",
               13, FONT_NORMAL, makeColor(0.45f, 0.66f, 0.78f));

    // ---- Divider ----
    drawLine2D(left, dividerY, right, dividerY,
               makeColor(0.22f, 0.42f, 0.55f, 0.32f), 1.0f);

    // ---- Status pill ----
    Color4 sc = currentStatusColor();
    std::wstring status = currentStatusText();

    drawRoundedRectGradient(left, statusY, w, 36.0f, 10.0f,
                            makeColor(sc.r, sc.g, sc.b, 0.08f),
                            makeColor(sc.r, sc.g, sc.b, 0.16f));
    drawRoundedRectOutline(left, statusY, w, 36.0f, 10.0f,
                           makeColor(sc.r, sc.g, sc.b, 0.42f), 1.2f);

    drawCircleFill(left + 15.0f, statusY + 18.0f, 4.0f,
                   makeColor(sc.r, sc.g, sc.b, 0.95f));

    int statusPx = fitTextPx(status, (int)w - 42, 14, 10, FONT_NORMAL);
    int stw = 0, sth = 0;
    getTextTexture(status, statusPx, FONT_NORMAL, stw, sth);
    drawTextBoldTL(left + 27.0f, statusY + (36.0f + (float)sth) * 0.5f,
                   status, statusPx, FONT_NORMAL, sc);

    // ---- Section: camera control ----
    drawSectionLabel(left, right, modeLabel, L"\u0110I\u1EC0U KHI\u1EC2N CAMERA");

    // ---- Buttons ----
    drawButton(g_btn[0], 0, L"XOAY CAMERA", L"\u2190\u2192", 0);
    drawButton(g_btn[1], 1, L"KHO\u1EA2NG C\u00C1CH", L"W/S", 1);
    drawButton(g_btn[2], 2, L"G\u00D3C NH\u00CCN", L"Z/X", 2);

    // ---- Section: camera parameters ----
    float paramsLabelTop = g_btn[2].y - 22.0f;
    drawSectionLabel(left, right, paramsLabelTop, L"TH\u00D4NG S\u1ED0 CAMERA");

    drawCameraCard(left, g_cardY[0], w, g_cardH[0]);

    wchar_t buf[256];

    std::swprintf(buf, 256, L"%.0f\u00B0", fov);
    drawInfoCard(left, g_cardY[1], w, g_cardH[1],
                 L"G\u00D3C NH\u00CCN (FOV)", buf,
                 makeColor(1.00f, 0.58f, 0.15f, 0.95f));

    drawInfoCard(left, g_cardY[2], w, g_cardH[2],
                 L"PH\u00C9P CHI\u1EBEU",
                 isOrtho ? L"SONG SONG (ORTHO)" : L"PH\u1ED0I C\u1EA2NH (PERSP)",
                 isOrtho ? makeColor(0.25f, 0.92f, 0.52f, 0.95f)
                         : makeColor(0.25f, 0.72f, 1.00f, 0.95f));

    // ---- Hints + legend: chi ve khi panel con du chieu cao ----
    float hintTop = g_cardY[2] - 26.0f;
    float minHintTop = g_panel.y + 179.0f;   // vua du cho 3 hint + 3 legend + footer
    bool showBottom = (hintTop >= minHintTop) || (g_cardY[2] >= minHintTop);

    if (showBottom)
    {
        if (hintTop < minHintTop)
            hintTop = minHintTop;

        std::wstring hint1 = L"\u2190/\u2192: g\u00F3c ngang \u03B8  \u2022  \u2191/\u2193: g\u00F3c d\u1ECDc \u03C6";
        std::wstring hint2 = L"W/S ho\u1EB7c cu\u1ED9n chu\u1ED9t: kho\u1EA3ng c\u00E1ch R";
        std::wstring hint3 = L"P: ph\u00E9p chi\u1EBFu  \u2022  Z/X: FOV  \u2022  G: tia chi\u1EBFu";

        int h1px = fitTextPx(hint1, (int)w, 11, 9, FONT_NORMAL);
        int h2px = fitTextPx(hint2, (int)w, 11, 9, FONT_NORMAL);
        int h3px = fitTextPx(hint3, (int)w, 11, 9, FONT_NORMAL);

        drawTextTL(left, hintTop, hint1, h1px, FONT_NORMAL,
                   makeColor(0.46f, 0.58f, 0.70f));
        drawTextTL(left, hintTop - 20.0f, hint2, h2px, FONT_NORMAL,
                   makeColor(0.46f, 0.58f, 0.70f));
        drawTextTL(left, hintTop - 40.0f, hint3, h3px, FONT_NORMAL,
                   makeColor(0.46f, 0.58f, 0.70f));

        // ---- Legend ----
        float legTop = hintTop - 40.0f - 24.0f;
        drawSectionLabel(left, right, legTop, L"B\u1EA2NG CH\u00DA TH\u00CDCH");

        float ly1 = legTop - 24.0f;
        float ly2 = ly1 - 22.0f;
        float ly3 = ly2 - 22.0f;

        drawCircleFill(left + 4.0f, ly1 - 6.0f, 3.2f,
                       makeColor(1.00f, 0.86f, 0.30f));
        drawTextTL(left + 14.0f, ly1,
                   L"Camera: \u0111i\u1EC3m v\u00E0ng + \u0111\u01B0\u1EDDng n\u1ED1i t\u1EDBi g\u1ED1c O",
                   11, FONT_NORMAL, makeColor(0.88f, 0.78f, 0.46f));

        drawCircleFill(left + 4.0f, ly2 - 6.0f, 3.2f,
                       makeColor(0.25f, 0.95f, 0.45f));
        drawTextTL(left + 14.0f, ly2,
                   L"Cung \u03B8 (ngang) v\u00E0 \u03C6 (d\u1ECDc) quanh g\u1ED1c",
                   11, FONT_NORMAL, makeColor(0.55f, 0.90f, 0.66f));

        drawCircleFill(left + 4.0f, ly3 - 6.0f, 3.2f,
                       makeColor(1.00f, 0.60f, 0.15f));
        drawTextTL(left + 14.0f, ly3,
                   L"H\u00ECnh ch\u00F3p \u0111\u1EE9ng y\u00EAn; tia chi\u1EBFu xu\u1ED1ng y = -1.6",
                   11, FONT_NORMAL, makeColor(0.88f, 0.68f, 0.42f));
    }

    // ---- Footer ----
    std::wstring footer = showProjection
        ? L"P: chi\u1EBFu \u2022 G: tia B\u1EACT \u2022 0: reset \u2022 ESC: tho\u00E1t"
        : L"P: chi\u1EBFu \u2022 G: tia T\u1EAET \u2022 0: reset \u2022 ESC: tho\u00E1t";

    drawTextTL(left, g_panel.y + 22.0f, footer,
               10, FONT_NORMAL, makeColor(0.34f, 0.44f, 0.56f));
}

// Nhan co nen mo cho theta / phi (vi tri da duoc gluProject sang man hinh).
static void drawLabelPill(const ScreenLabel& lbl, const std::wstring& text,
                          const Color4& color)
{
    if (!lbl.visible || text.empty())
        return;
    if (lbl.x <= g_viewX + 2.0f || lbl.x >= winW - 2.0f)
        return;

    int tw = 0, th = 0;
    getTextTexture(text, 14, FONT_SEMIBOLD, tw, th);

    float bx = lbl.x;
    float by = lbl.y + 12.0f;

    float minX = g_viewX + (float)tw * 0.5f + 12.0f;
    float maxX = (float)winW - (float)tw * 0.5f - 12.0f;
    if (bx < minX) bx = minX;
    if (bx > maxX) bx = maxX;

    drawRoundedRectGradient(bx - (float)tw * 0.5f - 7.0f,
                            by - (float)th * 0.5f - 3.0f,
                            (float)tw + 14.0f, (float)th + 6.0f,
                            7.0f,
                            makeColor(0.020f, 0.035f, 0.060f, 0.82f),
                            makeColor(0.045f, 0.065f, 0.095f, 0.88f));
    drawRoundedRectOutline(bx - (float)tw * 0.5f - 7.0f,
                           by - (float)th * 0.5f - 3.0f,
                           (float)tw + 14.0f, (float)th + 6.0f,
                           7.0f,
                           makeColor(color.r, color.g, color.b, 0.55f), 1.0f);

    drawTextCenteredShadow(bx, by, text, 14, FONT_SEMIBOLD, color);
}

// ============================================================================
//  14. DISPLAY
// ============================================================================
static void display()
{
    glViewport(0, 0, winW, winH);
    glClearColor(0.018f, 0.024f, 0.045f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ---- Nen gradient toan cua so ----
    drawBackgroundGradient();

    // ---- Viewport 3D nam ben phai panel ----
    int vw = winW - g_viewX;
    if (vw < 120) vw = 120;

    glViewport(g_viewX, 0, vw, winH);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);

    // ---- PHEP CHIEU: song song (glOrtho) hoac phoi canh (gluPerspective) ----
    double aspect = (double)vw / (double)winH;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if (isOrtho)
    {
        // The tich quan sat song song bam theo FOV va R de van zoom duoc.
        double halfH = (double)camR * std::tan((double)fov * 3.14159265358979 / 360.0);
        double halfW = halfH * aspect;
        glOrtho(-halfW, halfW, -halfH, halfH, 0.1, (double)camR + 400.0);
    }
    else
    {
        gluPerspective((double)fov, aspect, 0.1, 400.0);
    }

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Den dat truoc gluLookAt => den co dinh trong world
    GLfloat light0Pos[4] = {  7.0f, 11.0f,  8.0f, 1.0f };
    GLfloat light1Pos[4] = { -8.0f,  5.0f, -7.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);

    // ---- MA TRAN HE QUAN SAT: eye tinh tu toa do cau ----
    Vec3 eye    = cameraEyePos();
    Vec3 target = cameraTarget();

    gluLookAt(eye.x, eye.y, eye.z,
              target.x, target.y, target.z,
              0.0, 1.0, 0.0);

    // ---- Luoi + tia chieu + truc + cung goc quan sat ----
    drawGrid();
    drawProjection();
    drawAxes();
    drawCameraArcs();
    drawCameraMarker();

    // ---- Hinh chop: DUNG YEN tai goc, khong co glRotate/Translate/Scale ----
    // Vien net dut xanh lo (cung mot vat the, chi de tao hieu ung thi giac).
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glColor4f(0.12f, 0.90f, 1.00f, 0.55f);
    glLineWidth(1.6f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(2, 0xAAAA);

    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    drawPyramidWireframe();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glDisable(GL_LINE_STIPPLE);
    glLineWidth(1.0f);

    // ---- Khoi trong suot vang cam ----
    glEnable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);

    // Disable color material de dat alpha vao diffuse material cho chac chan.
    glDisable(GL_COLOR_MATERIAL);

    GLfloat glassAmb[4]  = { 0.14f, 0.06f, 0.015f, 0.25f };
    GLfloat glassDiff[4] = { 1.00f, 0.50f, 0.07f,  0.25f };
    GLfloat glassSpec[4] = { 0.55f, 0.42f, 0.18f,  0.25f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,  glassAmb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,  glassDiff);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, glassSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    // Hai pass: mat sau truoc, mat truoc sau => trong suot dep hon.
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    drawSolidPyramid();

    glCullFace(GL_BACK);
    drawSolidPyramid();

    glDisable(GL_CULL_FACE);

    // Vien vang sang
    glDisable(GL_LIGHTING);
    glColor4f(1.00f, 0.90f, 0.28f, 1.00f);
    glLineWidth(2.4f);

    glEnable(GL_POLYGON_OFFSET_LINE);
    glPolygonOffset(-1.0f, -1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    drawPyramidWireframe();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_POLYGON_OFFSET_LINE);

    glLineWidth(1.0f);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_LIGHTING);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    // ---- Tinh vi tri nhan 3D truoc khi doi sang 2D ----
    computeScreenLabels();

    // ---- Lop UI 2D ----
    glViewport(0, 0, winW, winH);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, (double)winW, 0.0, (double)winH, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    drawPanel();

    // Nhan truc / diem / dinh / camera
    Color4 cX = axisColor(0);
    Color4 cY = axisColor(1);
    Color4 cZ = axisColor(2);
    Color4 cO = makeColor(1.00f, 0.92f, 0.55f);
    Color4 cS = makeColor(1.00f, 0.78f, 0.30f);
    Color4 cV = makeColor(1.00f, 0.86f, 0.55f);
    Color4 cTheta = makeColor(0.25f, 0.72f, 1.00f);
    Color4 cPhi   = makeColor(0.25f, 0.95f, 0.45f);
    Color4 cCam   = makeColor(1.00f, 0.86f, 0.30f);

    if (g_lblO.visible && g_lblO.x > g_viewX + 2.0f && g_lblO.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblO.x + 10.0f, g_lblO.y - 10.0f,
                               L"O", 15, FONT_SEMIBOLD, cO);

    if (g_lblS.visible && g_lblS.x > g_viewX + 2.0f && g_lblS.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblS.x - 12.0f, g_lblS.y + 10.0f,
                               L"S", 16, FONT_SEMIBOLD, cS);

    if (g_lblA.visible && g_lblA.x > g_viewX + 2.0f && g_lblA.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblA.x - 10.0f, g_lblA.y - 10.0f,
                               L"A", 13, FONT_SEMIBOLD, cV);

    if (g_lblB.visible && g_lblB.x > g_viewX + 2.0f && g_lblB.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblB.x + 10.0f, g_lblB.y - 10.0f,
                               L"B", 13, FONT_SEMIBOLD, cV);

    if (g_lblC.visible && g_lblC.x > g_viewX + 2.0f && g_lblC.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblC.x + 10.0f, g_lblC.y + 10.0f,
                               L"C", 13, FONT_SEMIBOLD, cV);

    if (g_lblD.visible && g_lblD.x > g_viewX + 2.0f && g_lblD.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblD.x - 10.0f, g_lblD.y + 10.0f,
                               L"D", 13, FONT_SEMIBOLD, cV);

    if (g_lblX.visible && g_lblX.x > g_viewX + 2.0f && g_lblX.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblX.x, g_lblX.y,
                               L"X", 16, FONT_SEMIBOLD, cX);

    if (g_lblY.visible && g_lblY.x > g_viewX + 2.0f && g_lblY.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblY.x, g_lblY.y,
                               L"Y", 16, FONT_SEMIBOLD, cY);

    if (g_lblZ.visible && g_lblZ.x > g_viewX + 2.0f && g_lblZ.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblZ.x, g_lblZ.y,
                               L"Z", 16, FONT_SEMIBOLD, cZ);

    // Nhan Camera + goc quan sat theta / phi
    if (g_lblCam.visible &&
        g_lblCam.x > g_viewX + 2.0f && g_lblCam.x < winW - 2.0f)
        drawTextCenteredShadow(g_lblCam.x, g_lblCam.y + 16.0f,
                               L"CAM", 14, FONT_SEMIBOLD, cCam);

    drawLabelPill(g_lblTheta, g_thetaLabelText, cTheta);
    drawLabelPill(g_lblPhi, g_phiLabelText, cPhi);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glutSwapBuffers();
}

// ============================================================================
//  15. RESHAPE
// ============================================================================
static void reshape(int w, int h)
{
    winW = (w > 0) ? w : 1;
    winH = (h > 0) ? h : 1;

    layoutUI();
    glutPostRedisplay();
}

// ============================================================================
//  16. BAN PHIM: DIEU KHIEN CAMERA
// ============================================================================
static void keyboard(unsigned char key, int, int)
{
    switch (key)
    {
    // ---- W/S: thay doi khoang cach Camera R ----
    case 'w': case 'W':
        camR -= 0.8f;
        clampCamera();
        break;

    case 's': case 'S':
        camR += 0.8f;
        clampCamera();
        break;

    // ---- P: doi phep chieu song song / phoi canh ----
    case 'p': case 'P':
        isOrtho = !isOrtho;
        break;

    // ---- Z/X: tang/giam goc nhin FOV ----
    case 'z': case 'Z':
        fov += 2.0f;
        clampCamera();
        break;

    case 'x': case 'X':
        fov -= 2.0f;
        clampCamera();
        break;

    // ---- G: bat/tat hieu ung tia chieu ----
    case 'g': case 'G':
        showProjection = !showProjection;
        break;

    // ---- Chon nhanh che do dieu khien bang chuot ----
    case '1':
        mode = MODE_ORBIT;
        break;

    case '2':
        mode = MODE_DISTANCE;
        break;

    case '3':
        mode = MODE_FOV;
        break;

    // ---- 0: dua Camera ve mac dinh ----
    case '0':
        camR = 14.0f;
        camTheta = 35.0f;
        camPhi = 24.0f;
        fov = 45.0f;
        isOrtho = false;
        clampCamera();
        break;

    case 27:
        std::exit(0);
        break;
    }

    glutPostRedisplay();
}

// ============================================================================
//  17. PHIM MUI TEN: XOAY CAMERA (theta / phi)
// ============================================================================
static void specialKeys(int key, int, int)
{
    const float thetaStep = 5.0f;
    const float phiStep   = 4.0f;

    switch (key)
    {
    case GLUT_KEY_LEFT:
        camTheta -= thetaStep;
        wrapAngle(camTheta);
        break;

    case GLUT_KEY_RIGHT:
        camTheta += thetaStep;
        wrapAngle(camTheta);
        break;

    case GLUT_KEY_UP:
        camPhi += phiStep;
        clampCamera();
        break;

    case GLUT_KEY_DOWN:
        camPhi -= phiStep;
        clampCamera();
        break;
    }

    glutPostRedisplay();
}

// ============================================================================
//  18. CHUOT: CLICK NUT PANEL + TANG/GIAM THAM SO CAMERA
// ============================================================================
static void applyMouseStep(bool positive)
{
    if (mode == MODE_ORBIT)
    {
        camTheta += positive ? 4.0f : -4.0f;
        wrapAngle(camTheta);
    }
    else if (mode == MODE_DISTANCE)
    {
        // Click trai = lai gan (zoom in), click phai = ra xa.
        camR += positive ? -0.6f : 0.6f;
        clampCamera();
    }
    else
    {
        fov += positive ? 2.0f : -2.0f;
        clampCamera();
    }
}

// Lan chuot: zoom Camera bang cach thay doi R.
static void mouseWheel(int wheel, int direction, int, int)
{
    (void)wheel;

    if (direction > 0)
        camR -= 0.8f;   // lan len: zoom in
    else
        camR += 0.8f;   // lan xuong: zoom out

    clampCamera();
    glutPostRedisplay();
}

// ============================================================================
//  mouse: xu ly click chuot (glutMouseFunc)
//  - GLUT tra toa do goc tren-trai; doi sang goc duoi-trai: my = winH - y.
//  - Click trai vao 1 trong 3 Rect cua nut => doi mode tuong ung.
//  - Click trai/phai trong vung 3D (x >= g_viewX) => tang/giam tham so Camera.
// ============================================================================
static void mouse(int button, int state, int x, int y)
{
    if (state != GLUT_DOWN)
        return;

    // GLUT: goc tren-trai. OpenGL/UI: goc duoi-trai.
    float mx = (float)x;
    float my = (float)(winH - y);

    // ---- Click vao 3 nut tren panel ----
    if (button == GLUT_LEFT_BUTTON)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (g_btn[i].contains(mx, my))
            {
                mode = (Mode)i;
                glutPostRedisplay();
                return;
            }
        }

        // ---- Click chip theta / phi / R trong the GOC QUAN SAT ----
        for (int i = 0; i < 3; ++i)
        {
            if (g_chip[i].contains(mx, my))
            {
                mode = (i == 2) ? MODE_DISTANCE : MODE_ORBIT;
                glutPostRedisplay();
                return;
            }
        }
    }

    // ---- Click trong vung 3D ----
    if (mx >= (float)g_viewX)
    {
        if (button == GLUT_LEFT_BUTTON)
            applyMouseStep(true);
        else if (button == GLUT_RIGHT_BUTTON)
            applyMouseStep(false);

        glutPostRedisplay();
    }
}

// Hover cho nut bam va chip tham so Camera.
static void passiveMotion(int x, int y)
{
    float mx = (float)x;
    float my = (float)(winH - y);

    int oldButton = g_hoverButton;
    int oldChip = g_hoverChip;

    g_hoverButton = -1;
    g_hoverChip = -1;

    for (int i = 0; i < 3; ++i)
    {
        if (g_btn[i].contains(mx, my))
        {
            g_hoverButton = i;
            break;
        }
    }

    for (int i = 0; i < 3; ++i)
    {
        if (g_chip[i].contains(mx, my))
        {
            g_hoverChip = i;
            break;
        }
    }

    if (oldButton != g_hoverButton || oldChip != g_hoverChip)
        glutPostRedisplay();
}

// ============================================================================
//  19. KHOI TAO
// ============================================================================
static void init()
{
    glClearColor(0.018f, 0.024f, 0.045f, 1.0f);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearDepth(1.0);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_NORMALIZE);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
    glShadeModel(GL_SMOOTH);

    GLfloat amb0[4]  = { 0.20f, 0.20f, 0.24f, 1.0f };
    GLfloat dif0[4]  = { 1.00f, 0.96f, 0.88f, 1.0f };
    GLfloat spec0[4] = { 1.00f, 1.00f, 1.00f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT,  amb0);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  dif0);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec0);

    GLfloat amb1[4]  = { 0.00f, 0.00f, 0.00f, 1.0f };
    GLfloat dif1[4]  = { 0.30f, 0.42f, 0.62f, 1.0f };
    GLfloat spec1[4] = { 0.20f, 0.30f, 0.50f, 1.0f };
    glLightfv(GL_LIGHT1, GL_AMBIENT,  amb1);
    glLightfv(GL_LIGHT1, GL_DIFFUSE,  dif1);
    glLightfv(GL_LIGHT1, GL_SPECULAR, spec1);

    GLfloat globalAmb[4] = { 0.22f, 0.24f, 0.30f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);

    GLfloat matSpec[4] = { 1.00f, 0.90f, 0.62f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    layoutUI();
}

// ============================================================================
//  20. MAIN
// ============================================================================
int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(INIT_W, INIT_H);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("LAB4_CG - 3D Pyramid Camera / Viewing Matrix Studio");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMouseWheelFunc(mouseWheel);
    glutPassiveMotionFunc(passiveMotion);

    glutMainLoop();
    return 0;
}

