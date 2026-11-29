#ifndef CHAM_8LABS_LAB_UI_H
#define CHAM_8LABS_LAB_UI_H

#include <GL/freeglut.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace labui {

struct Color {
    float r;
    float g;
    float b;
    float a;
};

inline void setColor(const Color& color) {
    glColor4f(color.r, color.g, color.b, color.a);
}

inline void rectangle(float x, float y, float width, float height,
                      const Color& color) {
    setColor(color);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

inline void roundedRectangle(float x, float y, float width, float height,
                             float radius, const Color& color) {
    const float r = std::max(0.0f, std::min(radius,
        std::min(width, height) * 0.5f));
    const float centerX = x + width * 0.5f;
    const float centerY = y + height * 0.5f;
    const float cornerX[4] = {x + r, x + width - r,
                              x + width - r, x + r};
    const float cornerY[4] = {y + r, y + r,
                              y + height - r, y + height - r};
    const float startAngle[4] = {180.0f, 270.0f, 0.0f, 90.0f};
    const float pi = 3.14159265358979323846f;

    setColor(color);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(centerX, centerY);
    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step <= 8; ++step) {
            const float angle = (startAngle[corner] +
                90.0f * static_cast<float>(step) / 8.0f) * pi / 180.0f;
            glVertex2f(cornerX[corner] + r * std::cos(angle),
                       cornerY[corner] + r * std::sin(angle));
        }
    }
    glVertex2f(x, y + r);
    glEnd();
}

inline void panel(float x, float y, float width, float height,
                  const Color& accent) {
    roundedRectangle(x, y, width, height, 14.0f,
                     Color{0.035f, 0.055f, 0.085f, 0.94f});
    rectangle(x + 16.0f, y + height - 4.0f, width - 32.0f, 2.0f, accent);
}

inline void divider(float x, float y, float width, const Color& color) {
    rectangle(x, y, width, 1.0f, color);
}

inline int textWidth(const char* text, void* font) {
    int width = 0;
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(text); *p != '\0'; ++p) {
        width += glutBitmapWidth(font, *p);
    }
    return width;
}

inline void text(float x, float y, const char* value,
                 const Color& color, bool large = false) {
    void* font = large ? GLUT_BITMAP_HELVETICA_18 : GLUT_BITMAP_HELVETICA_12;
    setColor(color);
    glRasterPos2f(x, y);
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(value); *p != '\0'; ++p) {
        glutBitmapCharacter(font, *p);
    }
}

inline void centeredText(float x, float y, float width, const char* value,
                         const Color& color, bool large = false) {
    void* font = large ? GLUT_BITMAP_HELVETICA_18 : GLUT_BITMAP_HELVETICA_12;
    const float textX = x + std::max(0.0f,
        (width - static_cast<float>(textWidth(value, font))) * 0.5f);
    text(textX, y, value, color, large);
}

inline void pill(float x, float y, float width, float height,
                 const char* label, bool active, const Color& accent) {
    const Color fill = active
        ? Color{accent.r * 0.72f, accent.g * 0.72f, accent.b * 0.72f, 0.96f}
        : Color{0.075f, 0.10f, 0.15f, 0.92f};
    const Color labelColor = active
        ? Color{1.0f, 1.0f, 1.0f, 1.0f}
        : Color{0.66f, 0.73f, 0.83f, 1.0f};
    roundedRectangle(x, y, width, height, height * 0.5f, fill);
    centeredText(x, y + (height - 10.0f) * 0.5f, width, label, labelColor);
}

// Draw a restrained graph-paper floor and RGB coordinate axes in the current
// 3D view; this is viewport decoration, independent of each lab's algorithm.
inline void referenceGrid(float extent = 6.0f, float planeY = -1.15f,
                          float spacing = 0.5f) {
    if (extent <= 0.0f || spacing <= 0.0f) {
        return;
    }

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glLineWidth(1.0f);

    const int steps = static_cast<int>(std::floor(extent / spacing));
    const float axisExtent = std::min(extent * 0.72f, 1.45f);
    const float axisTop = std::min(extent * 0.72f, 1.2f);
    glBegin(GL_LINES);
    for (int i = -steps; i <= steps; ++i) {
        if (i == 0) {
            continue;
        }
        const float position = static_cast<float>(i) * spacing;
        const bool major = (i % 2) == 0;
        const float shade = major ? 0.20f : 0.12f;
        glColor3f(shade, shade + 0.025f, shade + 0.055f);

        glVertex3f(position, planeY, -extent);
        glVertex3f(position, planeY, extent);
        glVertex3f(-extent, planeY, position);
        glVertex3f(extent, planeY, position);
    }

    glColor3f(0.90f, 0.25f, 0.30f);
    glVertex3f(-axisExtent, planeY + 0.002f, 0.0f);
    glVertex3f(axisExtent, planeY + 0.002f, 0.0f);
    glColor3f(0.25f, 0.84f, 0.40f);
    glVertex3f(0.0f, planeY, 0.0f);
    glVertex3f(0.0f, axisTop, 0.0f);
    glColor3f(0.25f, 0.48f, 0.96f);
    glVertex3f(0.0f, planeY + 0.002f, -axisExtent);
    glVertex3f(0.0f, planeY + 0.002f, axisExtent);
    glEnd();

    const float arrowLength = std::max(0.12f, spacing * 0.45f);
    const float arrowWidth = arrowLength * 0.62f;
    glDisable(GL_DEPTH_TEST);
    glBegin(GL_LINES);
    glColor3f(0.90f, 0.25f, 0.30f);
    glVertex3f(axisExtent - arrowLength, planeY, arrowWidth);
    glVertex3f(axisExtent, planeY, 0.0f);
    glVertex3f(axisExtent - arrowLength, planeY, -arrowWidth);
    glVertex3f(axisExtent, planeY, 0.0f);
    glColor3f(0.25f, 0.84f, 0.40f);
    glVertex3f(-arrowWidth, axisTop - arrowLength, 0.0f);
    glVertex3f(0.0f, axisTop, 0.0f);
    glVertex3f(arrowWidth, axisTop - arrowLength, 0.0f);
    glVertex3f(0.0f, axisTop, 0.0f);
    glColor3f(0.25f, 0.48f, 0.96f);
    glVertex3f(arrowWidth, planeY, axisExtent - arrowLength);
    glVertex3f(0.0f, planeY, axisExtent);
    glVertex3f(-arrowWidth, planeY, axisExtent - arrowLength);
    glVertex3f(0.0f, planeY, axisExtent);
    glEnd();

    glColor3f(0.90f, 0.25f, 0.30f);
    glRasterPos3f(axisExtent + arrowLength * 0.35f, planeY, 0.0f);
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, 'X');
    glColor3f(0.25f, 0.84f, 0.40f);
    glRasterPos3f(0.0f, axisTop + arrowLength * 0.25f, 0.0f);
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, 'Y');
    glColor3f(0.25f, 0.48f, 0.96f);
    glRasterPos3f(0.0f, planeY, axisExtent + arrowLength * 0.35f);
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, 'Z');

    glPopAttrib();
}

// Draw a Lab4-inspired 2D overlay without changing the lab's raster algorithms.
inline void beginOverlay(int width, int height) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(width), 0.0,
            static_cast<double>(height), -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

inline void endOverlay() {
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
    glMatrixMode(GL_MODELVIEW);
}

}  // namespace labui

#endif
