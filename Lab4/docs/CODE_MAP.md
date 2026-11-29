# Bản đồ mã nguồn — `lab4_advanced.cpp`

> File nguồn thực tế: `Lab4\lab4_advanced.cpp`, khoảng 2590 dòng.  
> Mục tiêu Lab4 hiện tại: điều khiển **camera/viewing**, không biến đổi vật thể S.ABCD.  
> Dùng `Ctrl+F` theo tên hàm trong cột tìm kiếm để mở đúng phần code.

---

## 1. Cấu hình cửa sổ và camera

| Dòng | Thành phần / hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 46–53 | `INIT_W`, `INIT_H`, panel | `static const int INIT_W` | Cửa sổ 1280×800; panel trái 342 px; vùng 3D bắt đầu `g_viewX` |
| 59–66 | `enum Mode` | `enum Mode` | `MODE_ORBIT`, `MODE_DISTANCE`, `MODE_FOV` |
| 68–86 | Trạng thái camera | `Mode mode`, `float camR` | `camR`, `camTheta`, `camPhi`, `fov`, `isOrtho`, `showProjection` và giới hạn |
| 92–96 | Hình chóp gốc | `static const GLfloat A` | Tọa độ cố định A, B, C, D, S |
| 123–134 | `axisColor()`, `wrapAngle()` | `axisColor`, `wrapAngle` | Màu trục và chuẩn hóa theta |
| 136–142 | `Rect::contains()` | `struct Rect` | Kiểm tra chuột trong nút/chip/panel |

## 2. Vector và camera spherical

| Dòng | Thành phần / hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 149–176 | `vecSub`, `vecCross`, `vecDot`, `vecNormalize` | `static void vecSub` | Toán vector C-style cho pháp tuyến/camera |
| 183–223 | `Vec3` và các phép toán | `struct Vec3` | Cấu trúc điểm/vector và cộng/trừ/tích/cross/normalize |
| 227–239 | `cameraEyePos()` | `cameraEyePos` | Tính eye `(R cosφ sinθ, R sinφ, R cosφ cosθ)` |
| 241–244 | `cameraTarget()` | `cameraTarget` | Điểm nhìn cố định `(0, 0.25, 0)` |
| 246–256 | `clampCamera()` | `clampCamera` | Kẹp R, phi, FOV |

## 3. Hình chóp và pháp tuyến

| Dòng | Thành phần / hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 259–287 | `setOutwardNormal()` | `setOutwardNormal` | Tích có hướng, chuẩn hóa và lật pháp tuyến hướng ra ngoài |
| 702–730 | `drawSolidPyramid()` | `drawSolidPyramid` | Vẽ 4 mặt bên và đáy bằng tọa độ gốc |
| 732–750 | `drawPyramidWireframe()` | `drawPyramidWireframe` | Vẽ khung đa giác của chính vật đứng yên |

Không có hàm CPU object-transform, model scale/rotate/translate hoặc đỉnh `S'` trong source hiện tại.

## 4. GDI → texture chữ Unicode

| Dòng | Thành phần / hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 289–299 | `TextItem`, `g_textCache` | `struct TextItem` | Mô tả và cache texture chữ |
| 303–433 | `getTextTexture()` | `getTextTexture` | GDI/Unicode → DIBSection → RGBA → `glTexImage2D` |
| 437–462 | `drawTextTL()` | `drawTextTL` | Dán texture chữ bằng textured quad; góc trên-trái |
| 464–471 | `drawTextBoldTL()` | `drawTextBoldTL` | Vẽ lệch 1 pixel để tạo nét đậm |
| 473–490 | `drawTextCenteredShadow()` | `drawTextCenteredShadow` | Chữ canh giữa có bóng |

## 5. Hình học 2D và icon panel

| Dòng | Hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 492–536 | `roundedRectPoints()` | `roundedRectPoints` | Sinh biên hình chữ nhật bo góc |
| 538–570 | `drawRoundedRectGradient()` | `drawRoundedRectGradient` | Gradient dọc bằng `GL_TRIANGLE_FAN` |
| 572–586 | `drawRoundedRectOutline()` | `drawRoundedRectOutline` | Viền bo góc |
| 588–612 | `drawCircleFill()`, `drawLine2D()` | `drawCircleFill`, `drawLine2D` | Hình tròn và đoạn thẳng 2D |
| 614–635 | `drawArrowHead2D()` | `drawArrowHead2D` | Đầu mũi tên 2D |
| 637–675 | Icon rotate/scale/camera | `drawIconRotate`, `drawIconScale`, `drawIconCamera` | Icon minh họa trên nút panel |

## 6. Lưới, trục world và tia chiếu

| Dòng | Hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 752–806 | `drawGrid()` | `drawGrid` | Lưới phụ/chính/viền tại y=-1.004; không ghi depth |
| 808–833 | `drawAxisLine()` | `drawAxisLine` | Ba lớp glow + nét chính |
| 835–921 | `drawAxes()` | `drawAxes` | Trục X/Y/Z, vạch chia, điểm O và cone; trục world |
| 923–1022 | `drawProjection()` | `drawProjection` | Chiếu A/B/C/D/S xuống mặt y=-1.6; vùng/cạnh/tia/điểm |

## 7. Cung góc camera và marker

| Dòng | Hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 1024–1161 | `drawCameraArcs()` | `drawCameraArcs` | Cung theta trong XZ và cung phi theo azimuth camera |
| 1163–1196 | `cameraMarkerPos()` | `cameraMarkerPos` | Vị trí đại diện marker gần eye |
| 1198–1326 | `drawCameraMarker()` | `drawCameraMarker` | Marker, trục nhìn, đường tới O, frustum/hộp |

`drawCameraArcs()` là cung góc **camera**, không phải cung góc quay object.

## 8. Chiếu 3D sang tọa độ màn hình

| Dòng | Thành phần / hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 1328–1337 | `ScreenLabel`, `g_lbl*` | `struct ScreenLabel` | Lưu sx/sy/visible cho nhãn |
| 1339–1356 | `projectPoint()` | `projectPoint` | Đọc model/projection/viewport và gọi `gluProject` |
| 1358–1421 | `computeScreenLabels()` | `computeScreenLabels` | Tính nhãn O/S/A/B/C/D/X/Y/Z/CAM và θ/φ |

Không có nhãn `S'` từ object-transform; `g_lblS` chiếu trực tiếp đỉnh S gốc.

## 9. Layout và panel UI

| Dòng | Thành phần / hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 1423–1433 | Trạng thái panel/font | `g_panel`, `FONT_NORMAL` | Rect panel/nút/chip, hover, trọng số GDI |
| 1435–1464 | `modeButtonIndex`, status | `modeButtonIndex`, `currentStatusText` | Map nút và chuỗi/màu trạng thái |
| 1466–1478 | `fitTextPx()` | `fitTextPx` | Co chữ cho vừa chiều rộng |
| 1480–1547 | `layoutUI()` | `layoutUI` | Tính panel, ba nút, card, ba chip; gọi lại resize |
| 1549–1604 | `drawBackgroundGradient()` | `drawBackgroundGradient` | Gradient nền và quầng sáng vùng 3D |
| 1606–1628 | `drawSectionLabel()` | `drawSectionLabel` | Tiêu đề mục và đường kẻ |
| 1630–1729 | `drawButton()` | `drawButton` | Bóng, nền, viền, icon, label, shortcut badge |
| 1731–1753 | `drawInfoCard()` | `drawInfoCard` | Thẻ FOV/chiếu |
| 1755–1824 | `drawCameraChip()` | `drawCameraChip` | Chip θ, φ, R |
| 1826–1853 | `drawCameraCard()` | `drawCameraCard` | Card góc quan sát |
| 1855–2023 | `drawPanel()` | `drawPanel` | Toàn bộ panel trái, hint và legend |
| 2025–2060 | `drawLabelPill()` | `drawLabelPill` | Pill nhãn θ/φ trên 3D |

## 10. Render chính, projection và 2D UI

| Dòng | Hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 2062–2281 | `display()` | `static void display` | Frame hoàn chỉnh: clear, viewport, projection, lookAt, 3D, labels, UI, swap |
| 2084–2097 | Phép chiếu trong `display()` | `PHEP CHIEU` | `glOrtho` theo R/FOV/aspect hoặc `gluPerspective` |
| 2101–2110 | View camera | `MA TRAN HE QUAN SAT` | Đặt đèn trước, gọi `gluLookAt(eye,target,up)` |
| 2128–2180 | Vật đứng yên | `Hinh chop: DUNG YEN` | Vẽ khung + khối kính cố định, không có `glTranslate/glScale/glRotate` |
| 2201–2276 | UI 2D | `Lop UI 2D` | Chuyển viewport toàn cửa sổ, ortho 2D, vẽ panel và nhãn |
| 2283–2292 | `reshape()` | `reshape` | Cập nhật winW/winH và layout |

## 11. Sự kiện camera

| Dòng | Hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 2295–2363 | `keyboard()` | `keyboard` | W/S R, P projection, Z/X FOV, G projection, 1/2/3 mode, 0 reset, ESC |
| 2365–2397 | `specialKeys()` | `specialKeys` | Left/Right theta ±5°, Up/Down phi ±4° |
| 2399–2418 | `applyMouseStep()` | `applyMouseStep` | Orbit: theta ±4; distance: R ±0.6; FOV ±2 |
| 2420–2437 | `mouseWheel()` | `mouseWheel` | Cuộn lên/xuống thay R ±0.8 |
| 2439–2484 | `mouse()` | `static void mouse` | Click panel/chip và trái/phải trong vùng 3D |
| 2486–2520 | `passiveMotion()` | `passiveMotion` | Cập nhật hover nút/chip |

## 12. Khởi tạo và main

| Dòng | Hàm | Ctrl+F | Vai trò |
|---:|---|---|---|
| 2522–2565 | `init()` | `static void init` | Depth test, lighting, normalize, two lights, material, pixel alignment, layout |
| 2570–2590 | `main()` | `int main` | Khởi tạo GLUT, cửa sổ/depth/double, gọi init, đăng ký callbacks, vòng lặp |

Các callback đăng ký trong `main()`:

```text
glutDisplayFunc(display)
glutReshapeFunc(reshape)
glutKeyboardFunc(keyboard)
glutSpecialFunc(specialKeys)
glutMouseFunc(mouse)
glutMouseWheelFunc(mouseWheel)
glutPassiveMotionFunc(passiveMotion)
```

---

## 13. Các lệnh OpenGL/GLU quan trọng

| Lệnh / trạng thái | Dòng gần đúng | Ctrl+F / ngữ cảnh | Vai trò |
|---|---:|---|---|
| `glDepthFunc(GL_LEQUAL)`, depth | 2526–2528 | `glDepthFunc` | Kiểm tra depth |
| `glEnable(GL_BLEND)` | 2062–2281 | `glEnable(GL_BLEND)` | Bật alpha blend |
| `glDepthMask(GL_FALSE)` | 752–806; 923–1022; 2062–2180 | `glDepthMask(GL_FALSE)` | Grid/tia/marker không ghi depth |
| `glCullFace(GL_FRONT/BACK)` | 2138–2169 | `glCullFace` | Hai pass cull mặt cho khối kính |
| `glLineStipple()` | 923–1022; 1024–1161 | `glLineStipple` | Nét đứt tia chiếu/đường camera |
| `gluPerspective()` | 2094–2097 | `gluPerspective` | Phối cảnh |
| `glOrtho()` | 2090–2093 | `glOrtho` | Chiếu song song |
| `gluLookAt()` | 2106–2108 | `gluLookAt` | Ma trận view từ spherical camera |
| `gluProject()` | 1350 | `gluProject` | 3D → 2D |
| `glTexImage2D()` | 412 | `glTexImage2D` | Upload texture chữ GDI |
| `glutSwapBuffers()` | 2277 | `glutSwapBuffers` | Hoàn tất double buffer |
