# CHEATSHEET — Lab4 Camera / Viewing

> Lab4 hiện tại là bài camera và phép quan sát; hình chóp S.ABCD đứng yên, không có object transform.
> Tài liệu đầy đủ: [`VAN_DAP_LAB4_CG.md`](VAN_DAP_LAB4_CG.md) · Bản đồ hàm: [`CODE_MAP.md`](CODE_MAP.md)

## 1. Camera spherical

Trạng thái chính: `camR`, `camTheta`, `camPhi`, `fov`, `isOrtho` (`lab4_advanced.cpp:68–86`).

```text
eye.x = R cos(phi) sin(theta)
eye.y = R sin(phi)
eye.z = R cos(phi) cos(theta)
```

- `cameraEyePos()` tính eye: dòng 227–239.
- `cameraTarget()` trả về điểm nhìn cố định: dòng 241–244.
- `clampCamera()` giới hạn R/phi/FOV: dòng 246–256.
- `gluLookAt(eye,target,up)` tạo ma trận view; không làm thay đổi model.

## 2. Projection và input

| Thao tác | Tác dụng |
|---|---|
| Trái / Phải | Thay đổi `theta` |
| Lên / Xuống | Thay đổi `phi` |
| `W` / `S` hoặc con lăn | Tăng / giảm `R` |
| `1` / `2` / `3` | Chọn chế độ chuột: orbit / distance / FOV |
| Chuột trái / phải trong viewport | Tăng / giảm thông số chế độ chuột |
| `P` | Chuyển perspective / orthographic |
| `Z` / `X` | Giảm / tăng FOV |
| `G` | Bật / tắt tia chiếu phụ xuống `y=-1.6` |
| `0` | Reset camera |

- Chọn `gluPerspective` hay `glOrtho`: `display()` dòng 2084–2097.
- `gluLookAt`: `display()` dòng 2101–2110.
- Bàn phím: `keyboard()` dòng 2295–2363.
- Mũi tên: `specialKeys()` dòng 2365–2397.
- Con lăn: `mouseWheel()` dòng 2420–2436.

## 3. Scene và các hàm cần nhớ

| Chức năng | Hàm | Dòng |
|---|---|---:|
| Tọa độ các đỉnh A/B/C/D/S | hằng hình học | 92–96 |
| Vẽ hình chóp đứng yên | `drawSolidPyramid` | 702–730 |
| Lưới và trục world | `drawGrid`, `drawAxes` | 752–921 |
| Tia chiếu xuống `y=-1.6` | `drawProjection` | 923–1022 |
| Cung theta/phi | `drawCameraArcs` | 1024–1161 |
| Marker/frustum camera | `cameraMarkerPos`, `drawCameraMarker` | 1163–1326 |
| 3D sang tọa độ màn hình | `projectPoint`, `computeScreenLabels` | 1339–1421 |
| Panel và text GDI | `drawPanel`, `getTextTexture` | 1855–2023, 303–433 |
| Render frame | `display` | 2062–2281 |
| Khởi tạo/callback | `init`, `main` | 2522–2590 |

## 4. Luồng một frame

```text
display
→ thiết lập projection (gluPerspective hoặc glOrtho)
→ gluLookAt(cameraEye, cameraTarget, up)
→ lưới, trục, tia chiếu, cung và marker camera
→ hình chóp S.ABCD cố định
→ gluProject cho nhãn 3D
→ panel 2D và glutSwapBuffers
```

Text Unicode được rasterize qua GDI/DIBSection, chuyển thành RGBA texture rồi vẽ bằng fixed pipeline.
Các điểm chiếu và nhãn được tính từ camera hiện hành; source không tạo S' hay model matrix mới.

## 5. Bẫy vấn đáp

- **Orbit camera không quay vật thể:** eye thay đổi, target và các đỉnh S.ABCD giữ nguyên.
- **`P` khác `G`:** `P` đổi phép chiếu; `G` chỉ bật/tắt các tia chiếu phụ trợ.
- **`gluLookAt` khác projection:** view xác định camera; projection xác định cách chiếu lên mặt phẳng ảnh.
- **Không mô tả Lab4 bằng tịnh tiến/scale/quay model:** các tính năng đó không tồn tại trong phiên bản source hiện tại.
- **Tia chiếu xuống `y=-1.6` không phải tia camera.**
- **`gluProject` chỉ dùng để định vị nhãn 2D;** không thay đổi hình học 3D.
