# Bản đồ dòng mã nguồn hiện tại

Các mốc dưới đây trỏ tới **dòng khai báo hàm trong source hiện tại**. Một số phần giao diện
được bổ sung sau khi soạn câu trả lời, nên nếu mốc dòng ở thân một câu hỏi không khớp, hãy
dùng bảng này và chuỗi Ctrl+F tương ứng để mở đúng hàm. Bảng này cũng được đưa vào PDF vấn đáp.

## Lab 1 — Raster đường và đường cong

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Pixel và batch | 329, 340 | `static void putPixel` |
| Bresenham | 357 | `static void drawLineBresenham` |
| Midpoint circle | 404 | `static void drawCircleMidpoint` |
| Midpoint ellipse | 444 | `static void drawEllipseMidpoint` |
| Parabol / hyperbol / sin-cos | 535, 585, 658 | `static void drawParabola` |
| Input và callback | 1249, 1303, 1395 | `static void keyboard` |

## Lab 2 — Clipping và fill

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Pixel / Bresenham | 78, 83 | `static void linePoints` |
| Region code / Cohen-Sutherland | 108, 118 | `static bool cohenSutherland` |
| Binary subdivision | 155, 160 | `static bool binaryClip` |
| Boundary grid / stack fill | 220, 236, 308 | `static void iterativeBoundaryFill` |
| Recursive span fill | 273 | `static void recursiveSpanFill` |
| Scanline helper / dispatch | 327, 361, 365 | `static void appendScanlinePolygon` |
| Đọc polygon / showcase art | 414, 585 | `static bool loadPolygon` |
| Display / bàn phím / chuột / main | 640, 814, 858, 889 | `static void display` |

## Lab 3 — Biến đổi 2D

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Identity / phép nhân ma trận | 37, 44 | `static Matrix3 multiply` |
| Tịnh tiến / tỉ lệ / quay | 55, 64, 73 | `static Matrix3 translation` |
| Áp dụng ma trận / Bresenham | 86, 93 | `static Point transformPoint` |
| Đối xứng qua đường thẳng | 146, 516, 556 | `static Matrix3 reflectionMatrixFromLine` |
| Ghép phép biến đổi / render | 176, 205 | `static Matrix3 currentTransform` |
| Chuột / bàn phím / main | 432, 444, 524, 563 | `static void mouse` |

## Lab 4 — Camera và viewing

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Vị trí camera / giới hạn góc | 227, 246 | `static Vec3 cameraEyePos` |
| Vẽ hình chóp / lưới / trục | 702, 752, 835 | `static void drawSolidPyramid` |
| Projection / camera arcs | 923, 1024 | `static void drawProjection` |
| Nhãn / panel / nút | 1358, 1480, 1855 | `static void computeScreenLabels` |
| Display / input / main | 2062, 2295, 2439, 2570 | `static void display` |

## Lab 5 — Mesh và Bézier

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Quad edges / cylinder / cone | 146, 157, 195 | `void addQuad` |
| Sphere / ellipsoid / hyperboloid / toroid | 221, 254, 291 | `void buildHyperboloid` |
| De Casteljau / patch evaluation | 322, 352, 361 | `Vec3 deCasteljau` |
| Mesh / wireframe / curve / patch | 374, 384, 414, 482 | `void drawMeshWireframe` |
| Overlay / callback / main | 513, 565, 611, 690 | `void drawOverlay` |

## Lab 6 — Khử mặt khuất

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Cross / dot / back-face | 71, 78, 225 | `face.visible = Dot` |
| Pixel depth / barycentric raster | 93, 115 | `void RasterizeTriangle` |
| Vẽ từng mặt / sắp xếp sâu | 151, 229 | `void DrawFace` |
| CPU frame / controls | 190, 299, 312, 323 | `void Display` |

## Lab 7 — Shading CPU

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| Vector math / Lambert và specular | 66, 70, 78, 91 | `Color illuminate` |
| Lưu pixel và depth | 154 | `void storePixel` |
| Barycentric shading | 167 | `void rasterizeTriangle` |
| Sphere tessellation / mode UI | 230, 238, 303 | `void drawSphere` |
| Callback / main | 373, 383, 401 | `void keyboard` |

## Lab 8 — Chóp tam giác S.ABC

| Chủ đề | Dòng | Ctrl+F |
|---|---:|---|
| 4 đỉnh / 4 mặt | 33, 229 | `const int faceIndices[4][3]` |
| Vector / rotation / normal | 53, 70, 84, 94 | `Vec3 Rotate` |
| CPU depth / raster hóa tam giác | 114, 136, 183 | `void RasterizeTriangle` |
| Back-face / Gouraud / frame | 222, 282, 285, 319 | `void Display` |
| Input / main | 355, 368, 379 | `void Keyboard` |
