# HƯỚNG DẪN VẤN ĐÁP LAB 5 — Lưới tham số và Bézier

> Tài liệu áp dụng cho `Lab5\main.cpp`. Mốc dòng dùng theo số dòng hiện tại của source. “Ctrl+F” là chuỗi có thể tìm trực tiếp.
> Bản đồ dòng khai báo hàm mới nhất: [docs/SOURCE_MAP.md](../docs/SOURCE_MAP.md).

## Luồng demo đề nghị
1. Chạy chương trình, xác nhận tiêu đề nhỏ của cảnh và 8 chế độ bằng số `1`–`8`.
2. Mở lần lượt Cylinder, Cone, Sphere, Ellipsoid, Hyperboloid, Toroid.
3. Với từng mặt, xoay chuột trái để quan sát thân, đáy/nắp và pháp tuyến; đổi C; R để reset.
4. Sang Curve: nhấn `7`, mô tả 4 điểm điều khiển, mẫu 641 điểm và De Casteljau.
5. Sang Patch `8`: mô tả lưới 4×4, đánh giá tensor-product và tam giác hóa 30×30.
6. Nhấn `+/-` hoặc lăn chuột để zoom; nhấn `H` mở/ẩn bảng điều khiển, `Esc` thoát.
7. Bắt bẫy: nhấn mạnh “mesh được sinh trên CPU, không dùng GLU cylinder/sphere”; “curve/control net dùng GL_POINTS, không dùng GL_LINE”; “patch và mesh dùng GL_TRIANGLES”.

## 22 câu hỏi — trả lời ngắn, đủ công thức và điểm source

### Câu 1. Chương trình có những chế độ nào?
**Trả lời:** Enum `SceneMode` có 8 mode: Cylinder, Cone, Sphere, Ellipsoid, Hyperboloid, Toroid, Bezier curve, Bezier surface patch. `kModeNames` dùng làm nhãn; `gMode` mặc định Cylinder. Phím `1`–`8`, Space vòng sang mode tiếp theo.

**Mốc:** `main.cpp:61-73`, `main.cpp:561-589`, `main.cpp:463-513`.

**Ctrl+F:** `enum SceneMode`

### Câu 2. `TriangleMesh` lưu lưới thế nào?
**Trả lời:** `triangles` là `vector<Vertex>` theo dạng đỉnh mở rộng tam giác. Mỗi lần `addTriangle(a,b,c)` push liên tiếp ba đỉnh; không lưu index. `drawMesh` gọi `glBegin(GL_TRIANGLES)` rồi duyệt toàn bộ vector. `drawMeshWireframe` duyệt lại từng bộ ba và phủ các cạnh bằng `GL_LINES`; `drawMeshWithWireframe` dùng polygon offset để giảm z-fighting giữa mặt tô và lưới. Đây là lớp thể hiện cạnh, còn lưới mặt vẫn được tự sinh trên CPU.

**Mốc:** `main.cpp:51-61`, `main.cpp:322-362`.

**Ctrl+F:** `struct TriangleMesh`

### Câu 3. Vì sao cần `normalized()` và zero-length guard?
**Trả lời:** Pháp tuyến ánh sáng cần vector đơn vị; hàm tính độ dài Euclid và nhân nghịch độ dài. Với độ dài `< 1e-7`, trả `(0,1,0)` thay vì chia cho không. Hàm này dùng cho pháp tuyến hình học, ellipsoid/hyperboloid và toroid.

**Mốc:** `main.cpp:32-38`.

**Ctrl+F:** `Vec3 normalized`

### Câu 4. `makeVertex` và `addQuad` làm công việc gì?
**Trả lời:** `makeVertex(x,y,z,nx,ny,nz)` gói position và pháp tuyến đã chuẩn hóa. `addQuad(a,b,c,d)` hiện thực theo thứ tự `a,d,c` và `a,c,b`, tương đương hai tam giác hợp thành tứ giác. Thứ tự tam giác được chọn để tương thích định hướng mesh.

**Mốc:** `main.cpp:108-116`.

**Ctrl+F:** `void addQuad`

### Câu 5. Parametrization cylinder được sinh ra thế nào?
**Trả lời:** Với góc `a_i=2πi/48`, bán kính `R=.8`, đáy `y=-1`, đỉnh `y=1`: điểm bên là `(R cos a, y, R sin a)`. Biến thiên góc tạo 48 lát. Pháp tuyến bên là `(cos a,0,sin a)`. Code tạo hai tam giác cạnh cho mỗi lát rồi một tam giác cho mỗi nắp. Tổng: 48×2 mặt bên + 48×2 nắp = 192 tam giác; đây là 48 slice, không đếm đỉnh mesh.

**Mốc:** `main.cpp:119-141`.

**Ctrl+F:** `void buildCylinder`

### Câu 6. Thứ tự tam giác nắp cylinder có ý nghĩa gì?
**Trả lời:** Nắp dưới có pháp tuyến `(0,-1,0)` và tam giác tâm-c0-c1. Nắp trên có pháp tuyến `(0,1,0)` và tam giác tâm-c1-c0, tức đảo thứ tự để hướng nắp ra ngoài. Trước khi gửi, fixed pipeline/lighting đọc pháp tuyến đỉnh và pháp tuyến ánh sáng; mesh không bật culling.

**Mốc:** `main.cpp:134-139`, `main.cpp:310-317`.

**Ctrl+F:** `gCylinder.addTriangle`

### Câu 7. Công thức và pháp tuyến cone là gì?
**Trả lời:** Nền tròn có `R=.9, y=-1`; đỉnh `(0,1,0)`. Với tham số góc, code `n0=(cos a0, R/2, sin a0)` rồi chuẩn hóa. Đây là pháp tuyến xấp xỉ đúng mặt nón vì gradient dạng `(x, R/2, z)` tương ứng hệ số y của nón sinh. Ba đỉnh tam giác lấy (đáy c1, đáy c0, đỉnh) và đỉnh tam giác dùng trung bình `normalized(n0+n1)`. Nắp dưới có normal `(0,-1,0)`.

**Mốc:** `main.cpp:143-161`.

**Ctrl+F:** `void buildCone`

### Câu 8. Có thể truy ra công thức nón chính xác không?
**Trả lời:** Code nón dùng đáy `R=.9, y=-1` và apex `y=1`. Mỗi đỉnh bên gán normal `(cos t, R/2=.45, sin t)` rồi chuẩn hóa. Đây là công thức lập pháp tuyến sẵn trong source (xấp xỉ gradient của mặt nón thẳng), không truy ra bằng `GLU` hay cross tam giác. Khi hỏi exact implicit normal, khai báo đó có thể được suy ra từ tham số/đường sinh, còn source không tính gradient bằng hàm implicit; nó lưu formula trên trực tiếp.

**Mốc:** `main.cpp:143-157`.

**Ctrl+F:** `n0 = normalized`

### Câu 9. Sphere/Ellipsoid được tham số hóa ra sao?
**Trả lời:** Stack `p` từ `-π/2` đến `π/2`, slice `t` từ `0` đến `2π`: `(rx cos p cos t, ry sin p, rz cos p sin t)`. Sphere đặt `rx=ry=rz=1`; ellipsoid đặt `(1,.68,.78)`. Với 32 stacks và 48 slices, tạo 32×48×2=3072 tam giác.

**Mốc:** `main.cpp:164-193`, `main.cpp:548-553`.

**Ctrl+F:** `void buildSpheroid`

### Câu 10. Vì sao pháp tuyến ellipsoid khác pháp tuyến đơn giản của điểm?
**Trả lời:** Với ellipsoid `x²/rx²+y²/ry²+z²/rz²=1`, pháp tuyến ngoài là gradient `(x/rx²,y/ry²,z/rz²)`, code dùng `(cp cos t/rx, sp/ry, cp sin t/rz)`. Như vậy không lấy `(position)` rồi chuẩn hóa; pháp tuyến đó không vuông góc ellipsoid có tỉ lệ bán kính khác nhau. `makeVertex` chuẩn hóa lại.

**Mốc:** `main.cpp:175-189`.

**Ctrl+F:** `cp0 * std::cos(t0) / rx`

### Câu 11. Hyperboloid trong code là mặt tham số nào?
**Trả lời:** Code tạo hyperboloid một tầng quanh trục Y: `r(y)=a√(1+(y/b)²)`, `a=.55`, `b=.8`, `y∈[-1.25,1.25]`, với `x=r cos t,z=r sin t`. 36×48 lưới nên có 36×48×2 tam giác. Ở đây đường tròn cổ phần có bán kính `.55` tại y=0.

**Mốc:** `main.cpp:196-225`.

**Ctrl+F:** `void buildHyperboloid`

### Câu 12. Nêu pháp tuyến hyperboloid theo code.
**Trả lời:** Surface implicit là `x²/a²+z²/a²-y²/b²=1`. Gradient là `(2x/a²,-2y/b²,2z/a²)`. Với `x=r cos t`, `z=r sin t`, gradient chính xác theo tham số là `(r cos t/a²,-y/b²,r sin t/a²)`. Code hiện tại gán đúng bộ ba này cho mỗi đỉnh: `r0/r1` tương ứng y0/y1, còn thành phần Y là `-y/b²`. Hai mesh vertex có t1 khác nhau cũng dùng `r cos(t1)/a²` và `r sin(t1)/a²`; `makeVertex` chuẩn hóa sau cùng. Không còn dùng `(cos t/a, sin t/a)`.

**Mốc:** `main.cpp:211-220`; công thức implicit đúng tại `main.cpp:196-205`.

**Ctrl+F:** `r0 * std::cos(t0) / (a * a)`

### Câu 13. Lưới toroid có công thức nào?
**Trả lời:** Với major `R=.68`, minor `r=.30`, `u,v∈[0,2π]`: radial `ρ=R+r cos v`; point `(ρ cos u, r sin v, ρ sin u)`. 48 vòng ×20 cạnh, mỗi ô là một quad chia hai tam giác, tổng 48×20×2=1920 tam giác.

**Mốc:** `main.cpp:228-252`.

**Ctrl+F:** `void buildToroid`

### Câu 14. Công thức pháp tuyến toroid tại sao đơn giản?
**Trả lời:** Normal đặt `normalized((cos v cos u, sin v, cos v sin u))`. Đây là vector hướng từ trục tròn tại tâm vòng sang điểm mặt ngoài. Nó vuông góc mặt toroid theo tọa độ tham số. `point(u,v)` dùng `cos v` trong radial nên chênh lệch chỉ còn hướng từ tâm ống.

**Mốc:** `main.cpp:239-246`.

**Ctrl+F:** `const auto normal`

### Câu 15. De Casteljau hoạt động thế nào với 4 điểm?
**Trả lời:** Khởi tạo cấp 0 `P0,P1,P2,P3`. Với `L_i=(1-t)L_i+tL_{i+1}` lặp ba lần: `P01,P12,P23`; rồi `P012,P123`; cuối `P0123`. Đây là điểm B(t)=Σ C(3,i)(1-t)^(3-i)t^i P_i. Code cho phép `0≤t≤1`; sau ba lần remaining 3,2,1 kết quả duy nhất.

**Mốc:** `main.cpp:259-266`.

**Ctrl+F:** `Vec3 deCasteljau`

### Câu 16. Các điểm điều khiển curve là gì?
**Trả lời:** `kCurveControl` là 4 điểm: `(-1.35,-.85,0)`, `(-.65,1.25,0)`, `(.55,-1.25,0)`, `(1.35,.75,0)`. Curve nằm phẳng z=0. Các endpoint trùng P0 và P3 khi t=0 hoặc 1; curve không nhất thiết đi qua hai điểm nội suy P1/P2.

**Mốc:** `main.cpp:269-274`.

**Ctrl+F:** `kCurveControl`

### Câu 17. Curve được raster hóa như thế nào?
**Trả lời:** Vòng `i=0..640`, t=i/640, gọi De Casteljau và gửi từng điểm bằng `GL_POINTS`, `glPointSize(3)`. Control polygon cũng được lấy mẫu 81 điểm trên mỗi đoạn (3×81) bằng linear interpolation và gửi `GL_POINTS`, rồi 4 control point lớn. Không sử dụng built-in GL line rasterizer.

**Mốc:** `main.cpp:364-398`.

**Ctrl+F:** `void drawCurve`

### Câu 18. Patch tensor-product được đánh giá thế nào?
**Trả lời:** Mảng 4×4 `kPatchControl`. Với parameter u và v, code trước De Casteljau từng hàng 4 điểm theo u, thu được 4 điểm `acrossRows`; sau gọi De Casteljau trên 4 điểm theo v. Công thức hợp: `S(u,v)=Σ_iΣ_j B_i^3(u)B_j^3(v)P_{ij}`. Đây là tích tensor, không phải tam giác hóa control points trước.

**Mốc:** `main.cpp:276-287`, `main.cpp:289-295`.

**Ctrl+F:** `Vec3 evaluatePatch`

### Câu 19. Normal patch được tính bằng phương pháp nào?
**Trả lời:** Với epsilon `.001`, code lấy điểm tại `u±epsilon` (clamp 0/1) và `v±epsilon`, suy ra gần đúng `du=S(u1,v)-S(u0,v)`, `dv=S(u,v1)-S(u,v0)`. `dv×du` tạo vector pháp tuyến rồi `normalized()`. Cũng có thể ký hiệu `Su×Sv`; code đảo thứ tự cross theo `dv×du`, nên dễ bị đảo hướng nhưng không làm thay đổi tính vuông góc.

**Mốc:** `main.cpp:309-320`.

**Ctrl+F:** `patchNormal`

### Câu 20. Patch được chia tam giác như thế nào?
**Trả lời:** `divisions=30`, u,v chia đều; mỗi ô có p00,p10,p11,p01. Code vẽ hai tam giác `(p00,p01,p11)` và `(p00,p11,p10)`, tổng 30×30×2=1800 tam giác. Mỗi đỉnh lấy một normal finite-difference riêng; tần số 30 là độ mịn sampling, không gọi tessellation GPU.

**Mốc:** `main.cpp:432-460`.

**Ctrl+F:** `void drawBezierPatch`

### Câu 21. Fixed-pipeline/lighting trong Lab 5 cấu hình ra sao?
**Trả lời:** OpenGL bật DEPTH_TEST, NORMALIZE, LIGHTING, LIGHT0, COLOR_MATERIAL. Ánh sáng ambient/diffuse/specular được đặt, shininess 28. `glShadeModel(GL_SMOOTH)`, normal `glNormal3f` gửi cùng đỉnh. `glColorMaterial(FRONT_AND_BACK,AMBIENT_AND_DIFFUSE)` đồng bộ diffuse với `glColor3f`.

**Mốc:** `main.cpp:613-638`.

**Ctrl+F:** `void initialize`

### Câu 22. Điều khiển camera, màu, chuột và reset hoạt động thế nào?
**Trả lời:** `display` trước áp `glTranslate(0,0,-gZoom)`, rồi X/Y rotation. `reshape` đặt perspective 45°, near .1, far 100. Zoom gZoom clamp 2–12. `+/-`, wheel đổi zoom; drag trái cộng yaw X/Y; C đổi 5 màu; R reset góc `(22,-30)` và zoom `4.5`; 1–8 chọn mode.

**Mốc:** `main.cpp:515-548`, `main.cpp:550-611`.

**Ctrl+F:** `glTranslatef`

## Bẫy phòng vấn — câu trả lời sai thường gặp
- Không nói source dùng `gluCylinder`, `gluSphere`, `glutSolid*` hoặc bất kỳ GLU shape helper.
- Không nói “curve là đường line”; source vẽ `GL_POINTS`, 641 mẫu curve.
- Không nói control net được vẽ bằng built-in `GL_LINES`; source dùng điểm trên đoạn.
- Không nói patch được evaluate bằng GPU; mọi position/normal CPU được tính trước `glVertex`.
- Không nói mesh được tải vào GPU buffer; source có CPU `vector<Triangle>` rồi glBegin/glVertex mỗi frame.
- Không nói normal hyperboloid/toroid được tính cross của tam giác; code gán tham số/surface normal.
- Hyperboloid có normal chính xác `(r cos(t)/a², -y/b², r sin(t)/a²)`; tại code hiện tại không còn dùng `(cos(t)/a, sin(t)/a)`.
- Không nói ellipsoid normal là unit của position — cần công thức gradient.
- Không nói số tam giác sphere là 32×48 (thiếu nhân 2); là 3072.
- Không nói clip/depth buffer là CPU; Lab5 dùng depth buffer fixed-pipeline OpenGL.

## Tra cứu hàm nhanh
- `normalized`: dòng 32
- `TriangleMesh/addQuad/makeVertex`: dòng 51,109,115
- `buildCylinder/buildCone/buildSpheroid`: dòng 122,147,169
- `buildHyperboloid/buildToroid`: dòng 202,239
- `deCasteljau/kCurveControl`: dòng 270,280
- `evaluatePatch/kPatchControl/patchNormal`: dòng 300,287,309
- `drawMesh/drawMeshWireframe/drawCurve`: dòng 322,332,364
- `drawPatchControlNet/drawBezierPatch`: dòng 400,432
- `display/reshape/keyboard`: dòng 515,550,561
- `mouse/motion/initialize/main`: dòng 590,603,613,640
