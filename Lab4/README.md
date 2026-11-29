<div align="center">

<img src="docs/banner.svg" alt="Lab4 — 3D Pyramid Camera and Viewing Studio" width="100%"/>

<br/>

**Đồ án Đồ họa máy tính · Camera và phép quan sát 3D**

[![C++](https://img.shields.io/badge/C%2B%2B-14-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![OpenGL](https://img.shields.io/badge/OpenGL-Fixed%20Pipeline-5586A4?style=for-the-badge&logo=opengl&logoColor=white)](https://www.opengl.org/)
[![FreeGLUT](https://img.shields.io/badge/FreeGLUT-3.x-2E8B57?style=for-the-badge)](https://freeglut.sourceforge.net/)
[![Windows](https://img.shields.io/badge/Windows-10%2F11-0078D6?style=for-the-badge&logo=windows&logoColor=white)](#)
[![Build](https://img.shields.io/badge/build-g%2B%2B%20--Wall%20--Wextra%20clean-brightgreen?style=for-the-badge)](#-build--chạy)
[![Release](https://img.shields.io/github/v/release/Chamm286/Cham_8Lab_CG?style=for-the-badge&color=0ea5e9)](https://github.com/Chamm286/Cham_8Lab_CG/releases)

<br/>

**Computer Graphics · 8 OpenGL Labs**

[![GitHub](https://img.shields.io/badge/GitHub-Chamm286-181717?style=flat-square&logo=github)](https://github.com/Chamm286)
[![Repo](https://img.shields.io/badge/Repository-Cham__8Lab__CG-0ea5e9?style=flat-square&logo=git)](https://github.com/Chamm286/Cham_8Lab_CG)

</div>

---

## Mục lục

- [Giới thiệu](#-giới-thiệu)
- [Giao diện](#-giao-diện)
- [Tính năng nổi bật](#-tính-năng-nổi-bật)
- [Công nghệ sử dụng](#-công-nghệ-sử-dụng)
- [Build & chạy](#-build--chạy)
- [Điều khiển](#-điều-khiển)
- [Kiến trúc & thuật toán](#-kiến-trúc--thuật-toán)
- [Bản đồ mã nguồn](#-bản-đồ-mã-nguồn)
- [Tài liệu vấn đáp](#-tài-liệu-vấn-đáp)
- [Cấu trúc repository](#-cấu-trúc-repository)
- [Tác giả & liên hệ](#-tác-giả--liên-hệ)

---

## Giới thiệu

Lab4 minh họa **camera/viewing** trên hình chóp S.ABCD đứng yên. Người dùng thay đổi vị trí
camera bằng bán kính `R`, góc phương vị `theta` và góc nâng `phi`; có thể chuyển giữa phép
chiếu phối cảnh và trực giao, thay FOV, và bật/tắt các tia chiếu phụ trợ.

- Đáy ABCD nằm trên `y=-1`, đỉnh S tại `(0,2,0)`.
- Camera nhìn về target cố định; hình chóp không bị tịnh tiến, scale hay quay theo tương tác.
- Scene bổ sung lưới, trục world, cung theta/phi, marker camera, frustum và nhãn 3D.
- UI panel hiển thị thông số camera; text tiếng Việt được rasterize bằng GDI rồi đưa lên texture.

Chương trình dùng C++14, OpenGL fixed pipeline, FreeGLUT, GLU và GDI trên Windows; không dùng
GLM, GLEW hay shader.

---

## Giao diện

Màn hình gồm panel điều khiển bên trái và viewport 3D bên phải. Các cung góc và marker minh họa
vị trí camera; phép chiếu orthographic/perspective và tia chiếu có thể bật tắt khi chạy.

---

## Tính năng nổi bật

| Nhóm | Chức năng |
|---|---|
| **Camera orbit** | Điều khiển `R`, `theta`, `phi` và giới hạn góc nâng |
| **Projection** | Chuyển `gluPerspective` / `glOrtho`, điều chỉnh FOV |
| **Scene** | Hình chóp gốc, lưới, trục world, marker camera, frustum và tia chiếu |
| **Nhãn 3D** | Chiếu các đỉnh, trục và camera sang 2D bằng `gluProject` |
| **Text** | GDI tạo texture RGBA cho nhãn/UI Unicode |
| **UI** | Panel, gradient, nút, card thông số và trạng thái camera |

---

## Công nghệ sử dụng

<div align="center">

| Thành phần | Vai trò |
|---|---|
| **C++14** | Ngôn ngữ chính, một file nguồn duy nhất `lab4_advanced.cpp` |
| **OpenGL 1.1 Fixed Pipeline** | Ma trận quan sát, projection, ánh sáng, blend, rasterize |
| **FreeGLUT** | Tạo cửa sổ, vòng lặp sự kiện, bàn phím, chuột, reshape |
| **GLU** | `gluPerspective`, `gluLookAt`, `gluProject` |
| **GDI (Win32)** | Rasterize text Unicode tiếng Việt vào bitmap RGBA |
| **MinGW UCRT64 / MSVC** | Toolchain build trên Windows |

</div>

---

## Build & chạy

### Yêu cầu

- Windows 10/11
- MinGW UCRT64 (khuyến nghị) hoặc Visual Studio 2022
- FreeGLUT đã có sẵn trong `third_party/`

### Cách 1 — Dòng lệnh (MinGW UCRT64)

```powershell
cd F:\Cham_8Lab_CG\Lab4

F:\CG\ucrt64\bin\g++.exe -std=c++14 -O2 -Wall -Wextra `
  -I third_party\include -I third_party\include\GL `
  lab4_advanced.cpp -o build\lab4_advanced.exe `
  -L third_party\lib -lfreeglut `
  -lopengl32 -lglu32 -lgdi32 -lwinmm
```

Copy DLL cạnh file chạy:

```powershell
Copy-Item third_party\bin\libfreeglut.dll build -Force
Copy-Item F:\CG\ucrt64\bin\libstdc++-6.dll build -Force
Copy-Item F:\CG\ucrt64\bin\libgcc_s_seh-1.dll build -Force
Copy-Item F:\CG\ucrt64\bin\libwinpthread-1.dll build -Force
```

Chạy:

```powershell
.\build\lab4_advanced.exe
```

### Cách 2 — VS Code

1. Mở thư mục `F:\Cham_8Lab_CG\Lab4` bằng VS Code.
2. `Ctrl + Shift + B` → task **LAB4: build**.
3. `F5` hoặc task **LAB4: run**.

### Cách 3 — Visual Studio 2022 (MSVC)

```powershell
vcpkg install freeglut:x64-windows
vcpkg integrate install
```

Tạo project C++ Console, thêm `lab4_advanced.cpp`, chọn `x64`, build. Source đã có sẵn
`#pragma comment(lib, ...)` cho `freeglut`, `opengl32`, `glu32`, `gdi32`.

> **Lưu ý:** nếu thiếu DLL, copy `libfreeglut.dll` và các DLL MinGW cạnh file `.exe`,
> hoặc thêm `F:\CG\ucrt64\bin` vào `PATH`.

---

## Điều khiển

| Thao tác | Chức năng |
|---|---|
| Trái / Phải | Thay đổi góc phương vị `theta` |
| Lên / Xuống | Thay đổi góc nâng `phi` |
| `W` / `S` hoặc con lăn | Tăng / giảm khoảng cách camera `R` |
| `1` / `2` / `3` | Chọn chế độ chuột: orbit / distance / FOV |
| Chuột trái / phải trong viewport | Tăng / giảm thông số của chế độ chuột đang chọn |
| `P` | Chuyển perspective / orthographic |
| `Z` / `X` | Giảm / tăng FOV |
| `G` | Bật / tắt tia chiếu xuống mặt phẳng `y=-1.6` |
| `0` | Reset camera về giá trị mặc định |
| `ESC` | Thoát |

---

## Kiến trúc & thuật toán

### 1. Pipeline render

```mermaid
flowchart LR
    A[glutMainLoop] --> B[display]
    B --> C[drawBackgroundGradient]
    B --> D[Viewport 3D + projection]
    D --> E[gluLookAt]
    E --> F[drawGrid / drawAxes]
    F --> G[drawProjection / camera arcs / marker]
    G --> H[Hình chóp đứng yên]
    H --> I[computeScreenLabels / gluProject]
    I --> J[Lớp UI 2D: drawPanel + nhãn]
    J --> K[glutSwapBuffers]
```

### 2. Camera và ma trận quan sát

Camera eye được tính từ tọa độ cầu:

```cpp
eye = (R*cos(phi)*sin(theta), R*sin(phi), R*cos(phi)*cos(theta));
```

`cameraTarget()` trả về điểm nhìn cố định. Trong `display()`, `gluLookAt(eye,target,up)` thiết lập
ma trận quan sát; projection được chọn theo trạng thái perspective/orthographic. Không có phép
biến đổi model làm thay đổi vị trí hay kích thước hình chóp.

### 3. Text tiếng Việt trong fixed pipeline

```text
CreateCompatibleDC → CreateFontW → GetTextExtentPoint32W
→ CreateDIBSection (32-bit RGBA) → TextOutW
→ chuyển luminance thành alpha → glTexImage2D
→ vẽ textured quad bằng glBegin(GL_QUADS)
```

GDI không ghi alpha channel, nên chương trình lấy `max(r, g, b)` làm alpha, đặt RGB = trắng,
rồi tô màu bằng `glColor4f`. Texture được cache theo `(text, px, weight)` để tránh tạo lại
mỗi frame.

---

## Bản đồ mã nguồn

Toàn bộ source nằm trong [`lab4_advanced.cpp`](lab4_advanced.cpp). Bản đồ đầy đủ, có số dòng và
từ khóa Ctrl+F, nằm tại [`docs/CODE_MAP.md`](docs/CODE_MAP.md). Các hàm chính:

| Chủ đề | Hàm / symbol |
|---|---|
| Vị trí camera | `cameraEyePos`, `cameraTarget`, `clampCamera` |
| Hình chóp và lưới | `drawSolidPyramid`, `drawGrid`, `drawAxes` |
| Tia chiếu và marker | `drawProjection`, `drawCameraArcs`, `drawCameraMarker` |
| Projection/viewport | `display`, `reshape` |
| Nhãn 3D | `projectPoint`, `computeScreenLabels` |
| Input | `keyboard`, `specialKeys`, `mouse`, `mouseWheel` |
| UI/text | `drawPanel`, `getTextTexture`, `drawTextTL` |

> Xem bảng đầy đủ tại [`docs/CODE_MAP.md`](docs/CODE_MAP.md).

---

## Tài liệu vấn đáp

Bộ tài liệu phục vụ thi vấn đáp được biên soạn riêng cho đồ án này:

| Tài liệu | Nội dung |
|---|---|
| [`docs/VAN_DAP_LAB4_CG.md`](docs/VAN_DAP_LAB4_CG.md) | 30 câu hỏi vấn đáp về camera/viewing, kèm hàm và số dòng |
| [`docs/CODE_MAP.md`](docs/CODE_MAP.md) | Bản đồ symbol/hàm, vai trò và từ khóa Ctrl+F |
| [`docs/CHEATSHEET.md`](docs/CHEATSHEET.md) | Công thức camera, phím điều khiển và các bẫy vấn đáp |

### Các câu hỏi trọng tâm

1. `cameraEyePos()` chuyển `R/theta/phi` thành tọa độ eye như thế nào?
2. `gluLookAt()` khác phép chiếu perspective/orthographic ra sao?
3. Phím `P`, `Z/X` và `G` thay đổi phần nào của camera/scene?
4. Vì sao hình chóp đứng yên dù người dùng orbit camera?
5. `gluProject()` đưa nhãn 3D về tọa độ cửa sổ thế nào?
6. GDI rasterize text Unicode thành texture RGBA ra sao?
7. `drawCameraMarker()` biểu diễn eye, hướng nhìn và frustum thế nào?
8. `drawProjection()` tạo tia chiếu xuống `y=-1.6` ra sao?

---

## Cấu trúc repository

```text
Cham_8Lab_CG/Lab4/
├─ lab4_advanced.cpp          # Toàn bộ mã nguồn (single-file)
├─ README.md                  # Tài liệu chính
├─ preview.png                # Ảnh giao diện
├─ docs/
│  ├─ banner.svg              # Banner động cho README
│  ├─ VAN_DAP_LAB4_CG.md      # Bộ câu hỏi vấn đáp
│  ├─ CHEATSHEET.md           # Tóm tắt nhanh
│  ├─ CODE_MAP.md             # Bản đồ hàm → dòng
│  └─ screenshots/            # Ảnh từng chế độ
├─ build/
│  ├─ lab4_advanced.exe       # File chạy
│  └─ *.dll                   # Runtime DLL
├─ third_party/
│  ├─ include/GL/             # Header FreeGLUT
│  ├─ lib/                    # Thư viện liên kết
│  └─ bin/                    # DLL FreeGLUT
└─ .vscode/                   # Cấu hình build & debug
```

---

## Repository

<div align="center">

Maintainer: [Chamm286](https://github.com/Chamm286) · Computer Graphics

</div>

---

<div align="center">

**Nếu bạn thấy đồ án hữu ích, hãy tặng một ⭐ cho repository nhé!**

<sub>Made with ❤️ and OpenGL Fixed Pipeline · VKU 2026</sub>

</div>
