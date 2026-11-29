# Cham_8Lab_CG — Computer Graphics Labs

Tập hợp 8 bài lab Đồ họa Máy tính viết bằng C++ và OpenGL fixed pipeline. Mỗi lab là một
chương trình FreeGLUT độc lập; các thuật toán raster, clipping, biến đổi, visibility và
shading được cài đặt trong mã nguồn CPU theo yêu cầu bài tập. `common/lab_ui.h` chỉ cung cấp
các thành phần giao diện 2D, không thay thế thuật toán của từng lab.

## Nội dung

| Lab | Chủ đề | Mã nguồn / hướng dẫn vấn đáp |
|---|---|---|
| 1 | Bresenham, Midpoint, đường cong cơ bản | [main.cpp](./Lab1/main.cpp) · [Vấn đáp](./Lab1/VAN_DAP_LAB1.md) |
| 2 | Cohen–Sutherland, chia nhị phân, boundary fill, scanline | [main.cpp](./Lab2/main.cpp) · [input.txt](./Lab2/input.txt) · [Vấn đáp](./Lab2/VAN_DAP_LAB2.md) |
| 3 | Ma trận biến đổi 2D đồng nhất | [main.cpp](./Lab3/main.cpp) · [Vấn đáp](./Lab3/VAN_DAP_LAB3.md) |
| 4 | Camera và phép quan sát 3D | [lab4_advanced.cpp](./Lab4/lab4_advanced.cpp) · [README Lab4](./Lab4/README.md) · [Vấn đáp](./Lab4/docs/VAN_DAP_LAB4_CG.md) |
| 5 | Lưới đa giác, mặt cong và Bezier | [main.cpp](./Lab5/main.cpp) · [Vấn đáp](./Lab5/VAN_DAP_LAB5.md) |
| 6 | Back-face, Z-buffer CPU và depth sorting | [main.cpp](./Lab6/main.cpp) · [Vấn đáp](./Lab6/VAN_DAP_LAB6.md) |
| 7 | Lambert, Gouraud và Phong-like CPU | [main.cpp](./Lab7/main.cpp) · [Vấn đáp](./Lab7/VAN_DAP_LAB7.md) |
| 8 | Chóp tam giác S.ABC: back-face, deep-buffer, Gouraud | [main.cpp](./Lab8/main.cpp) · [Vấn đáp](./Lab8/VAN_DAP_LAB8.md) |

Tài liệu vấn đáp gộp: [docs/VAN_DAP_8_LABS.pdf](./docs/VAN_DAP_8_LABS.pdf) ·
[Bản đồ dòng source hiện tại](./docs/SOURCE_MAP.md).

## Công nghệ và nguyên tắc

- C++, FreeGLUT, OpenGL legacy fixed pipeline; không dùng GLEW hay GLM.
- Lab 1–3 và phần visibility/shading CPU phát pixel bằng `GL_POINTS`; không dùng primitive
  dựng sẵn thay cho thuật toán được yêu cầu.
- Lab 5 tự sinh lưới tam giác cho các vật thể và mặt Bezier.
- Lab 6–8 quản lý depth/shading trong các bộ đệm CPU; không bật OpenGL depth test hay culling
  để giả lập các thuật toán này.
- Lab2 mở đầu bằng hai hình nghiên cứu hình học trên canvas sáng; nhấn `1`/`2` để vào clipping,
  `3`–`5` để chọn thuật toán tô và `0` để trở lại tranh mẫu. Lab3 dùng sidebar tối cùng mặt
  phẳng Descartes có nhãn; Lab5–8 dùng viewport 3D với tiêu đề/chú thích gọn, Lab5 lưới mesh
  không vẽ đường chéo tam giác. Lab5 có thể nhấn `H` để mở bảng điều khiển. Lưới/trục tham
  chiếu dùng chung có mũi tên và nhãn XYZ, không thay thế thuật toán của từng lab.
- Giao diện và lưới tham chiếu dùng chung nằm trong [common/lab_ui.h](./common/lab_ui.h);
  chúng không thay thế thuật toán hình học, raster, khử khuất hay tô bóng.

## Build trên Windows

Yêu cầu MinGW-w64/UCRT64, FreeGLUT, OpenGL và GLU. Bản FreeGLUT dùng để build cần có header,
import library và runtime DLL phù hợp với toolchain. Nếu dùng bộ FreeGLUT đi kèm Lab4, các
đường dẫn include/library được minh họa dưới đây; `libfreeglut.dll` cần được cài riêng hoặc
đặt cạnh file chạy (các binary build/runtime không được commit).

Mở PowerShell tại thư mục repository, sau đó build một lab, ví dụ Lab2:

```powershell
$cxx = 'F:\CG\ucrt64\bin\g++.exe'
$include = '.\Lab4\third_party\include'
$lib = '.\Lab4\third_party\lib'
New-Item -ItemType Directory -Force '.\Lab2\build' | Out-Null
& $cxx -std=c++14 -O2 -Wall -Wextra "-I$include" '.\Lab2\main.cpp' `
  -o '.\Lab2\build\Lab2.exe' "-L$lib" -lfreeglut `
  -lopengl32 -lglu32 -lgdi32 -lwinmm
```

Chạy ứng dụng từ thư mục repository hoặc thư mục build. Lab2 đọc `Lab2\input.txt` theo đường
dẫn dự phòng; nhấn `L` để nạp lại file sau khi thay đổi.

Lab4 có hướng dẫn build riêng trong [Lab4/README.md](./Lab4/README.md). Các lab còn lại dùng
cùng linker flags; thay `Lab2` trong lệnh trên bằng `Lab1`, `Lab3`, `Lab5`, `Lab6`, `Lab7`
hoặc `Lab8`.

## Tài liệu vấn đáp

Mỗi file `VAN_DAP_LAB*.md` gồm câu hỏi, trả lời trọng tâm, thuật ngữ Ctrl+F và vị trí hàm/dòng
trong mã nguồn. [Bản đồ dòng hiện hành](./docs/SOURCE_MAP.md) là mốc ưu tiên nếu source thay đổi.

Tạo lại PDF sau khi cập nhật câu trả lời:

```powershell
python -m pip install -r requirements-docs.txt
python scripts\build_qa_pdf.py
```

## Bố cục

```text
Cham_8Lab_CG/
├── common/                 # Thành phần UI dùng chung
├── Lab1/ ... Lab8/          # Mã nguồn, input và hướng dẫn từng lab
└── docs/                    # Tài liệu dùng chung và PDF vấn đáp
```

## Giấy phép

Các thành phần bên thứ ba giữ nguyên giấy phép tương ứng; xem [Lab4/LICENSE](./Lab4/LICENSE)
cho nội dung giấy phép vốn có trong thư mục Lab4. Kiểm tra yêu cầu môn học và giấy phép phụ
thuộc trước khi tái phân phối toàn bộ repository.
