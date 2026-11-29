# Hướng dẫn vấn đáp miệng — Lab 4 (camera/viewing)

> **Đồ án thực tế:** hình chóp S.ABCD đứng yên; camera/quan sát thay đổi bằng toạ độ cầu.  
> **File nguồn:** `Lab4\lab4_advanced.cpp`.  
> **Cách dùng:** `Ctrl+F` theo tên hàm/dòng để thuyết trình hoặc mở nhanh code.
> Mốc dòng khai báo hàm hiện tại: [bản đồ source chung](../../docs/SOURCE_MAP.md).

## Câu mở đầu 60 giây

“Em thực hiện LAB4_CG bằng C++14, FreeGLUT/GLU và fixed pipeline. Nội dung **không phải biến đổi hình chóp**: hình chóp S.ABCD đứng yên tại gốc world, còn camera quanh vật thể thay đổi bởi R, theta, phi và FOV. Camera được tính bằng toạ độ cầu, truyền vào `gluLookAt`; vùng 3D dùng `gluPerspective` hoặc `glOrtho`. Chương trình còn có lưới, trục, cung góc quan sát theta/phi, marker Camera với frustum đại diện, tia chiếu, panel GDI và nhãn 3D bằng `gluProject`. Toàn bộ thuộc pipeline world/object → view → projection. Không có translate/scale/rotate model và không có transparency mode do người dùng bật.”

**Đã sửa scope stale:** source hiện không có biến đổi vật thể, trục quay X/Y/Z của model, đỉnh `S'` sau biến đổi hoặc reset model. Tài liệu cũ mô tả đúng một phiên bản khác; câu trả lời dưới đây chỉ theo source hiện.

## 30 câu hỏi — 30 trả lời

### Q1. Cấu trúc tổng thể của Lab4 là gì?

**Trả lời:** Một file C++ source dùng fixed pipeline. FreeGLUT tạo cửa sổ/callback, GLU tạo viewing và projection, OpenGL vẽ world và giao diện 2D.

**Ctrl+F:** `LAB4_CG - 3D PYRAMID CAMERA`, `int main`

### Q2. Hình chóp được định nghĩa ở đâu?

**Trả lời:** Đáy `A(-1,-1,-1)`, `B(1,-1,-1)`, `C(1,-1,1)`, `D(-1,-1,1)`; đỉnh `S(0,2,0)`. Đáy y=-1, đỉnh cao hơn 3 đơn vị.

**Ctrl+F:** `static const GLfloat A` | dòng 80–83.

### Q3. Hình chóp có bị dịch/scale/quay không?

**Trả lời:** Không. `display()` ghi rõ “Hinh chop: DUNG YEN tai goc, khong co glRotate/Translate/Scale” và chỉ gọi wireframe/solid với tọa độ gốc.

**Ctrl+F:** `Hinh chop: DUNG YEN` | dòng 2129–2180.

### Q4. Pipeline world/object/view/projection gồm bước nào?

**Trả lời:** Tọa độ đỉnh là world/object cố định; `gluLookAt` tạo view; `gluPerspective/glOrtho` tạo projection; viewport 3D bên phải panel; depth/rasterize tạo ảnh. Lớp panel sau đó dùng orthographic 2D.

**Ctrl+F:** `PHEP CHIEU`, `gluLookAt`, `Lop UI 2D` | dòng 2062–2281.

### Q5. Camera được biểu diễn bằng tọa độ cầu thế nào?

**Trả lời:** `x=R*cos(phi)*sin(theta)`, `y=R*sin(phi)`, `z=R*cos(phi)*cos(theta)`. Theta là góc ngang quanh Y, phi là độ cao, R là khoảng cách đến gốc.

**Ctrl+F:** `cameraEyePos` | dòng 227–239.

### Q6. Điểm camera nhìn tới đâu?

**Trả lời:** `cameraTarget()` trả về `(0,0.25,0)`, gần tâm hình chóp và là mục tiêu cố định. Không dùng target là đỉnh S.

**Ctrl+F:** `cameraTarget` | dòng 241–244.

### Q7. `gluLookAt` nhận tham số nào?

**Trả lời:** Eye từ `cameraEyePos()`, target từ `cameraTarget()`, up vector `(0,1,0)`. Vì vậy trục Y được xem là trục đứng.

**Ctrl+F:** `MA TRAN HE QUAN SAT` | dòng 2101–2110.

### Q8. Giới hạn R, phi, FOV là bao nhiêu?

**Trả lời:** R `3.0–60.0`, phi `-85°–85°`, FOV `15°–100°`. `clampCamera()` ép giá trị sau khi thay đổi.

**Ctrl+F:** `clampCamera` | dòng 246–256.

### Q9. Perspective và orthographic khác nhau thế nào?

**Trả lời:** Perspective dùng `gluPerspective(fov,aspect,0.1,400)` nên gần lớn xa nhỏ. Ortho dùng `glOrtho(...)` nên vật không hội tụ và kích thước không đổi theo depth.

**Ctrl+F:** `if (isOrtho)` | dòng 2084–2097.

### Q10. FOV ảnh hưởng ortho thế nào?

**Trả lời:** Source tính `halfH=camR*tan(fov*pi/360)`, `halfW=halfH*aspect`. FOV vẫn làm thay đổi khung zoom trong ortho dù không tạo hội tụ phối cảnh.

**Ctrl+F:** `halfH =` | dòng 2090–2093.

### Q11. Phím `P` làm gì?

**Trả lời:** Đảo `isOrtho`, chuyển giữa perspective và orthographic; `display()` gọi hàm chiếu tương ứng ở frame kế.

**Ctrl+F:** `case 'p'` | dòng 2304–2306.

### Q12. Phím Z/X điều khiển cái gì?

**Trả lời:** `Z` tăng FOV 2°, `X` giảm 2°. Đây không phải trục X/Z của phép quay model.

**Ctrl+F:** `case 'z'`, `case 'x'` | dòng 2308–2316.

### Q13. Bàn phím điều khiển camera gồm gì?

**Trả lời:** W/S thay R ±0.8; Left/Right thay theta ±5°; Up/Down thay phi ±4°; `1/2/3` chọn ORBIT/DISTANCE/FOV.

**Ctrl+F:** `keyboard`, `specialKeys` | dòng 2295–2397.

### Q14. Tại sao theta wrap nhưng phi/FOV clamp?

**Trả lời:** Theta hợp lý cho vòng tròn nên `wrapAngle()` đưa về [-180°,180°]. Phi bị kẹp [-85°,85°] để tránh nhìn đảo cực; FOV kẹp 15°–100°.

**Ctrl+F:** `wrapAngle`, `clampCamera`.

### Q15. Chuột trái/phải trong vùng 3D thay gì?

**Trả lời:** Mode ORBIT đổi theta; DISTANCE đổi R, trái gần/phải xa; FOV đổi gốc nhìn. `mouse()` chuyển y top-left sang bottom-left và kiểm tra `mx>=g_viewX`.

**Ctrl+F:** `applyMouseStep`, `mouse` | dòng 2399–2484.

### Q16. `mouseWheel()` hoạt động thế nào?

**Trả lời:** Cuộn lên giảm R 0.8; cuộn xuống tăng R 0.8. `clampCamera()` kẹp R vào 3–60.

**Ctrl+F:** `mouseWheel` | dòng 2420–2436.

### Q17. Ba nút panel chọn mode nào?

**Trả lời:** Click `g_btn[i]` gán mode 0/1/2 tương ứng ORBIT/DISTANCE/FOV. Chip theta/phi chọn ORBIT, chip R chọn DISTANCE.

**Ctrl+F:** `g_btn`, `drawCameraChip` | dòng 2439–2484.

### Q18. `reshape()` ảnh hưởng viewport ra sao?

**Trả lời:** Cập nhật `winW/winH`, gọi `layoutUI()`, panel rộng 342 px với `g_viewX=PANEL_MARGIN+342+14`, rồi post redisplay.

**Ctrl+F:** `reshape`, `layoutUI` | dòng 2283–2292, 1480–1547.

### Q19. Vì sao đèn đặt trước `gluLookAt()`?

**Trả lời:** `glLightfv` gửi vị trí khi modelview là identity, nên đèn nằm cố định trong world. Sau đó `gluLookAt()` chỉ tạo view; đèn không bám vào camera.

**Ctrl+F:** `Den dat truoc gluLookAt` | dòng 2101–2110.

### Q20. Lưới world được vẽ thế nào?

**Trả lời:** `drawGrid()` vẽ lưới tại y=-1.004 với N=6: lưới phụ, lưới chính, viền vuông. Tắt lighting, bật blend, không ghi depth.

**Ctrl+F:** `drawGrid` | dòng 752–806.

### Q21. Trục OX/OY/OZ được vẽ thế nào?

**Trả lời:** X đỏ, Y xanh lá, Z xanh dương. `drawAxisLine` có glow ba lớp; `drawAxes` thêm vạch chia, điểm O và cone dài 5.2. Đây là trục world.

**Ctrl+F:** `drawAxes`, `axisColor` | dòng 835–921.

### Q22. Tia chiếu vuông góc hoạt động ra sao?

**Trả lời:** `drawProjection()` lấy A/B/C/D/S, chiếu `(x,y,z)->(x,-1.6,z)`, rồi vẽ vùng chiếu, cạnh nét đứt, tia thẳng đứng và điểm. Không dùng tọa độ sau object transform.

**Ctrl+F:** `drawProjection` | dòng 923–1022.

### Q23. Vì sao mặt phẳng là y=-1.6?

**Trả lời:** Đây là mặt phẳng minh họa nằm thấp hơn đáy y=-1 để hình chiếu cách đáy và quan sát rõ hơn. Đây là planeY cố định của drawing aid.

**Ctrl+F:** `const float planeY = -1.6f` | dòng 928.

### Q24. `drawCameraArcs()` minh họa theta/phi thế nào?

**Trả lời:** Cung theta nằm XZ, bắt đầu +Z rồi đi theo camTheta. Cung phi nằm trong mặt đứng theo azimuth camTheta. Có fan phi? Source vẽ fan theta, line glow hai pass và hai tia tham chiếu.

**Ctrl+F:** `drawCameraArcs` | dòng 1024–1161.

### Q25. Marker Camera/frustum đại diện là gì?

**Trả lời:** `cameraMarkerPos()` đặt marker gần eye theo hướng nhìn. `drawCameraMarker()` vẽ marker→O, trục nhìn và frustum: hình chóp cut cho perspective, hộp chữ nhật cho orthographic.

**Ctrl+F:** `cameraMarkerPos`, `drawCameraMarker` | dòng 1163–1337.

### Q26. `gluProject()` làm gì?

**Trả lời:** `projectPoint()` đọc GL_MODELVIEW_MATRIX, GL_PROJECTION_MATRIX và GL_VIEWPORT rồi gọi `gluProject`; kết quả sx/sy dùng cho nhãn 2D. `computeScreenLabels()` chiếu O/S/A/B/C/D/X/Y/Z/CAM và hai góc.

**Ctrl+F:** `projectPoint`, `computeScreenLabels` | dòng 1339–1433.

### Q27. GDI tạo text Unicode thế nào?

**Trả lời:** `getTextTexture()` dùng Segoe UI, đo text, tạo DIBSection, `TextOutW`, chuyển RGB thành alpha RGBA và `glTexImage2D`; kết quả được cache.

**Ctrl+F:** `getTextTexture` | dòng 303–433.

### Q28. Panel UI được vẽ bằng OpenGL 2D thế nào?

**Trả lời:** `drawBackgroundGradient()` và `drawPanel()` đổi sang projection ortho toàn cửa sổ. Rounded rect dùng points + triangle fan; nút/chip/card có gradient, outline, hover, GDI text.

**Ctrl+F:** `drawPanel`, `drawButton`, `drawBackgroundGradient`.

### Q29. Luồng double buffer/callback là gì?

**Trả lời:** `main()` mở double RGB/depth, đăng ký display/reshape/keyboard/special/mouse/wheel/passive motion rồi `glutMainLoop()`. `display()` kết thúc bằng `glutSwapBuffers()`.

**Ctrl+F:** `glutInitDisplayMode`, `glutDisplayFunc` | dòng 2570–2590.

### Q30. Reset `0` reset những gì?

**Trả lời:** R=14, theta=35°, phi=24°, FOV=45°, isOrtho=false. Không đổi showProjection hay mode; đây là reset camera, không có reset model.

**Ctrl+F:** `case '0'` | dòng 2328–2338.

## Câu trap

- **Không gọi hình chóp là hình sau biến đổi:** không có ma trận model.
- **Không gọi `S'`:** source không có đỉnh sau transform; nhãn chỉ là `S`.
- **Không giải thích model bằng translate/scale/rotate:** những phần đó không tồn tại trong Lab4 hiện tại.
- **Tia chiếu ≠ ray camera:** tia chiếu là vuông góc xuống mặt y=-1.6.
- **P chỉ đổi projection:** vật và view target không đổi.
- **Cung theta/phi là cung camera:** không phải cung quay object.
- **Trong suốt vẫn có thể có:** đó là material glass của vật đứng yên, không phải mode điều khiển camera.

## Demo 90 giây

1. Chỉ hình chóp đứng yên, panel trái và 3D viewport bên phải.
2. Left/Right: đổi theta, quan sát cung theta và marker.
3. Up/Down: đổi phi, tránh vượt ±85°.
4. W/S hoặc con lăn: đổi R.
5. P: so sánh `gluPerspective` với `glOrtho`; marker đổi hình.
6. Z/X: đổi FOV trong 15°–100°.
7. G: ẩn/hiện tia chiếu y=-1.6.
8. `0`: reset camera; nhấn mạnh đây không reset object.

## Bảng tra cứu nhanh

| Chủ đề | Ctrl+F chính xác | Dòng |
|---|---|---|
| Camera R/theta/phi/FOV | `float camR`, `enum Mode` | 49–75 |
| Đỉnh hình chóp | `static const GLfloat A` | 80–83 |
| Eye từ tọa độ cầu | `cameraEyePos` | 227–239 |
| Target | `cameraTarget` | 241–244 |
| Clamp camera | `clampCamera` | 246–256 |
| GDI text texture | `getTextTexture` | 303–433 |
| Dán text GDI | `drawTextTL` | 437–462 |
| Hình chóp polygonal | `drawSolidPyramid` | 702–730 |
| Lưới world | `drawGrid` | 752–806 |
| Trục world | `drawAxes` | 835–921 |
| Tia chiếu y=-1.6 | `drawProjection` | 923–1022 |
| Cung camera theta/phi | `drawCameraArcs` | 1024–1161 |
| Marker/frustum | `cameraMarkerPos`, `drawCameraMarker` | 1163–1337 |
| 3D→screen | `projectPoint`, `computeScreenLabels` | 1339–1433 |
| Layout panel | `layoutUI` | 1480–1547 |
| Nền gradient | `drawBackgroundGradient` | 1549–1604 |
| Nút/chip panel | `drawButton`, `drawCameraChip` | 1630, 1755 |
| Vẽ panel | `drawPanel` | 1855–2023 |
| Projection/view/display | `static void display` | 2062–2281 |
| Hình đứng yên | `Hinh chop: DUNG YEN` | 2128–2180 |
| Resize | `reshape` | 2283–2292 |
| Bàn phím/reset | `keyboard` | 2295–2363 |
| Theta/phi | `specialKeys` | 2365–2397 |
| Chuột trái/phải | `applyMouseStep`, `mouse` | 2399–2484 |
| Con lăn | `mouseWheel` | 2420–2436 |
| Hover | `passiveMotion` | 2486–2520 |
| Khởi tạo/light | `init` | 2522–2565 |
| Main/callback | `int main` | 2570–2590 |
