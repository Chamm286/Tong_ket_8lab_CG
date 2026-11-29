# HƯỚNG DẪN VẤN ĐÁP LAB 6 — Cube, CPU Rasterization và Visibility

> Tài liệu áp dụng cho `Lab6\main.cpp`. Mốc dòng theo source hiện tại.
> Bản đồ dòng khai báo hàm mới nhất: [docs/SOURCE_MAP.md](../docs/SOURCE_MAP.md).

## Luồng demo đề nghị
1. Chạy chương trình; mặc định `gMode=1`, tức CPU back-face normal/dot.
2. Xoay bằng mũi tên để thấy chỉ mặt quay về camera mới còn; reset bằng R.
3. Nhấn `2`, quan sát chế độ per-pixel depth; so với số `1`.
4. Nhấn `3`, quan sát painter sort; xoay đủ góc để so với mode 1/2.
5. Dừng ở một góc gây đúng đè nhau; chỉ rõ source dùng stable-sort theo tâm face.
6. Bắt bẫy: hai tam giác của face được raster hóa CPU và phác thẳng bằng `GL_POINTS` cuối frame; không dùng OpenGL depth/cull để quyết định cube.
7. Kết luận limitation: depth buffer và back-face là CPU cho cube; painter depth-sort là trung tâm mặt nên không thể hoàn toàn giải các trường hợp phức tạp.

## 22 câu hỏi — trả lời ngắn, đủ công thức và điểm source

### Câu 1. `kVertices` mô tả cube thế nào?
**Trả lời:** 8 đỉnh trong `[-1,1]^3`, đánh chỉ số 0–7. Khối cube có tâm gần gốc sau rotation. Các mặt được tạo bằng 6 bộ 4 index trong `Display`, mỗi face là quad sau đó chia thành hai tam giác CPU.

**Mốc:** `main.cpp:33-38`, `main.cpp:174-189`.

**Ctrl+F:** `const Vec3 kVertices`

### Câu 2. Cấu trúc dữ liệu chính của Lab 6 là gì?
**Trả lời:** `Face` lưu 4 index, count, face color, CPU normal, depth trung tâm và visible. `ScreenVertex` lưu tọa độ ảnh x/y và inverseDepth. `Pixel` lưu RGB. Hai buffer chính: `gPixels` màu và `gDepth` inverse-depth; `gCovered` đánh dấu pixel đã có dữ liệu.

**Mốc:** `main.cpp:8-27`, `main.cpp:47-53`.

**Ctrl+F:** `struct Face`

### Câu 3. Các hàm vector cơ bản làm gì?
**Trả lời:** `Add/Subtract/Scale` thực hiện cộng, trừ và nhân vô hướng. `Cross(a,b)` trả pháp tuyến `(ay bz-az by, az bx-ax bz, ax by-ay bx)`. `Dot(a,b)` là ax bx+ay by+az bz, dùng cho back-face test.

**Mốc:** `main.cpp:55-77`.

**Ctrl+F:** `Vec3 Cross`

### Câu 4. `Rotate(v)` áp dụng phép quay nào?
**Trả lời:** `ax=gAngleX` độ chuyển rad, `ay=gAngleY` rad. Xây `aroundY={cy vx+sy vz, vy,-sy vx+cy vz}` tương đương quay quanh trục Y. Sau đó quay X: `(aroundY.x,cx aroundY.y-sx aroundY.z,sx aroundY.y+cx aroundY.z-4.5)`. Thành phần `-4.5f` đẩy object vào âm Z, tạo hệ camera.

**Mốc:** `main.cpp:79-87`.

**Ctrl+F:** `Vec3 Rotate`

### Câu 5. Tọa độ Z sau rotation được hiểu thế nào?
**Trả lời:** Camera nằm ở gốc và nhìn theo `-Z`; object được đặt quanh `z=-4.5`. Các `transformed.z` âm. Code chiếu bằng `depth=-v.z`, vì vậy `depth` tăng khi điểm xa hơn camera theo trục nhìn. Ví dụ z=-6 xa hơn z=-3, và `-(-6)=6` lớn hơn `-(-3)=3`. Quy ước này nhất quán trong projection và face sort.

**Mốc:** `main.cpp:79-87`, `main.cpp:146-157`.

**Ctrl+F:** `const float depth = -v.z`

### Câu 6. 6 face được định nghĩa theo thứ tự nào?
**Trả lời:** Mảng `faceIndices`: mặt trước `{0,1,2,3}`, mặt sau `{5,4,7,6}`, trái `{4,0,3,7}`, phải `{1,5,6,2}`, trên `{3,2,6,7}`, dưới `{4,5,1,0}`. Sau transform, code tính lại mỗi normal bằng cross trên 3 đỉnh đầu—như vậy normal là CPU/world-view sau rotation.

**Mốc:** `main.cpp:189-203`.

**Ctrl+F:** `const int faceIndices`

### Câu 7. Back-face test `Dot(normal, -center)` hoạt nhất ra sao?
**Trả lời:** Camera ở gốc và nhìn xuống `-Z`, nên view vector từ face center `center` tới camera là `-center=(-cx,-cy,-cz)`, chính xác bằng `Scale(center,-1.0f)`. Code giữ face khi `Dot(face.normal,-center)>0`; dot âm loại face. Đây là dot-product back-face culling hoàn toàn CPU.

**Mốc:** `main.cpp:204-205`.

**Ctrl+F:** `face.visible = Dot`

### Câu 8. Vì sao culling vẫn phụ thuộc winding?
**Trả lời:** `Cross(p1-p0,p2-p0)` theo thứ tự index xác định hướng normal. Nếu face list đảo thứ tự, normal có thể hướng ngược và test chuyển mặt front/back. Bên trong code, 6 quad đã chọn winding nhất quán để dot hoạt động.

**Mốc:** `main.cpp:198-205`.

**Ctrl+F:** `face.normal = Cross`

### Câu 9. Khi nào mode 1 không vẽ face?
**Trả lời:** Trong vòng kết cuối, `if(gMode==1&&!face.visible) continue`; dot<=0 bỏ face. Chỉ six-face normal dot chứ không kiểm từng pixel; nó không thay thế depth buffer. Mode này là CPU back-face elimination.

**Mốc:** `main.cpp:211-220`.

**Ctrl+F:** `gMode == 1 && !face.visible`

### Câu 10. Projection trong Lab 6 công thức gì?
**Trả lời:** `focal=.88*min(width,height)`, `depth=-v.z`, cặp pixel `x=gWidth/2+focal*x/depth`, `y=gHeight/2+focal*y/depth`. Bởi depth>0.1 mới vẽ. Đây là perspective divide đơn giản `(x/z,y/z)` sau rotation; không dùng matrix OpenGL.

**Mốc:** `main.cpp:146-157`.

**Ctrl+F:** `void DrawFace`

### Câu 11. Vì sao kiểm tra `depth <= 0.1`?
**Trả lời:** Đây là near-plane guard CPU tương tự clip. Nếu object gần/đi qua vùng camera với depth ≤.1, phép chiếu sẽ phát triển hoặc chia gần không. Code return toàn face thay vì cố dự đoán.

**Mốc:** `main.cpp:151-154`.

**Ctrl+F:** `depth <= 0.1f`

### Câu 12. Raster triangle tính edge bằng công thức nào?
**Trả lời:** Tính bounding box pixel trên tọa độ screen, nhưng denominator `den=(b.y-c.y)(a.x-c.x)+(c.x-b.x)(a.y-c.y)`, bằng 2 lần diện tích signed. Với mọi pixel tâm `(x+.5,y+.5)`, code tính barycentric wa/wb/wc; wc=1-wa-wb.

**Mốc:** `main.cpp:110-131`.

**Ctrl+F:** `void RasterizeTriangle`

### Câu 13. Pixel trong tam giác được chọn thế nào?
**Trả lời:** Wa,wb,wc không âm trong sai số `-1e-5` thì pixel nằm trong/điểm biên. Pixel ngoài bbox hoặc weights âm bị continue. Nói đó là point-in-triangle bằng barycentric, không phải scanline hay edge list.

**Mốc:** `main.cpp:131-142`.

**Ctrl+F:** `wa < -1.0e-5f`

### Câu 14. Inverse-depth được tính và sử dụng thế nào?
**Trả lời:** `DrawFace` đặt `inverseDepth=1/depth`; RasterTriangle nội suy `wa*a.inverseDepth+wb*b.inverseDepth+wc*c.inverseDepth`. `PutPixel` trong mode depth chỉ ghi nếu inverseDepth > gDepth[index]; `gDepth` khởi tạo 0. Vì 1/depth lớn hơn là gần hơn.

**Mốc:** `main.cpp:156-158`, `main.cpp:89-107`, `main.cpp:174-178`.

**Ctrl+F:** `inverseDepth`

### Câu 15. Dùng 1/depth thay vì depth trực tiếp có lợi gì?
**Trả lời:** Interpolating inverse depth theo barycentric là xấp xỉ/chuẩn perspective-correct hơn interpolating distance tuyến tính trong screen. Với phép chiếu perspective, inverse-depth biến thiên đúng theo không gian screen đối với tam giác, và con số lớn = gần. Nếu dùng depth gốc trong array thì điều kiện phải khác chiều.

**Mốc:** `main.cpp:135-141`, `main.cpp:89-107`.

**Ctrl+F:** `1.0f / depth`

### Câu 16. `PutPixel` làm đầy đủ những bước nào?
**Trả lời:** Kiểm x/y trong viewport. Tính index `y*width+x`. Nếu depth mode và inverseDepth ≤ gDepth thì từ chối. Nếu pass, cập nhật gDepth rồi clamp RGB 0–1 và nhân 255, ghi `gPixels`, đánh dấu `gCovered=1`. Mode painter/depth cũ không cập nhật depth.

**Mốc:** `main.cpp:89-107`.

**Ctrl+F:** `void PutPixel`

### Câu 17. Mỗi face được chia thành mấy tam giác?
**Trả lời:** `DrawFace` luôn vẽ 2 tam giác `(0,1,2)` và `(0,2,3)`. Nó dựa `face.count` nhưng cube có count=4. Tổng tối đa 6×2=12 tam giác raster hóa mỗi frame; back-face mode có thể loại trước.

**Mốc:** `main.cpp:158-160`.

**Ctrl+F:** `RasterizeTriangle(projected[0]`

### Câu 18. Mode 2: CPU depth buffer thực hiện ra sao?
**Trả lời:** Mỗi frame gán `gDepth`=0, không back-face cull vì mode 2 chỉ gọi `DrawFace(...,useDepth=true)`. Mỗi pixel tam giác nội suy inverse depth và chỉ ghi nếu lớn hơn mẫu đã lưu. Có thể vẽ cả mặt front/back, depth buffer loại mặt bị che ở pixel.

**Mốc:** `main.cpp:174-178`, `main.cpp:216-220`.

**Ctrl+F:** `gMode == 2`

### Câu 19. Mode 3 painter/depth-sort hoạt động thế nào?
**Trả lời:** Mode 3 stable-sort 6 faces theo `face.depth` giảm dần. Vì `face.depth=-center.z` và camera nhìn `-Z`, z càng âm thì càng xa; do đó `-z` càng lớn. Comparator descending vẽ trước face có depth lớn, tức face xa, rồi mới đến face gần: **far-to-near**. Mode này gọi `DrawFace(...,useDepth=false)`, vì vậy mỗi pixel gần được ghi đè trực tiếp vì face gần xuất hiện sau.

**Mốc:** `main.cpp:196-213`.

**Ctrl+F:** `std::stable_sort`

### Câu 20. “far faces first” trong code phải giải thích chính xác thế nào?
**Trả lời:** `face.depth=-center.z` là độ xa dương theo trục nhìn, không phải khoảng Euclid tổng hợp. Với z=-6 (xa) và z=-3 (gần), depth lần lượt là 6 và 3. `a.depth>b.depth` làm descending sort tạo thứ tự 6→3, nên xa được vẽ trước, gần sau. Đây là painter far-to-near; nhãn “far faces first” trong source/overlay phù hợp quy ước này. Không bật per-pixel depth trong mode 3.

**Mốc:** `main.cpp:196-213`, `main.cpp:246-249`.

**Ctrl+F:** `return a.depth > b.depth`

### Câu 21. Phòng vấn trap: sorting limit và overlap là gì?
**Trả lời:** Sort theo depth của tâm face không tạo thứ tự cho mọi tam giác. Hai face có tâm gần nhau có thể cắt/chéo nhau; intersections, cyclic overlap và concave/polyhedral overlap có thể không có thứ tự hai chiều. Stable-sort giữ thứ tự ban đầu nếu depth bằng nhau nhưng không giải được overlap; painter chỉ đúng khi mặt không giao và thứ tự mặt tách rời rõ ràng.

**Mốc:** `main.cpp:211-220`.

**Ctrl+F:** `stable_sort(faces.begin`

### Câu 22. Rendering cuối frame dùng OpenGL để làm gì?
**Trả lời:** Sau CPU raster, code disable depth/cull, clear buffer RGB, set orthographic 0..width/0..height, rồi duyệt gCovered và dùng `glBegin(GL_POINTS); glVertex2i` từng pixel. Màu lấy từ gPixels. Đây là cách hiển thị frame buffer CPU lên fixed-pipeline; không dùng GL_TRIANGLES/GL_DEPTH_TEST cho cube.

**Mốc:** `main.cpp:222-244`, `main.cpp:255-260`.

**Ctrl+F:** `glBegin(GL_POINTS)`

## Bẫy phòng vấn — câu trả lời sai thường gặp
- Không nói mode 1 là depth buffer OpenGL; normal/dot và face culling hoàn toàn CPU.
- Không nói mode 2 dùng OpenGL depth test; OpenGL chỉ `glPoints` frame cuối.
- Không nói stable_sort painter là triangle-level/per-pixel; nó sort 6 face theo center.depth.
- Không nói barycentric depth 1/depth là OpenGL perspective-correct interpolation tự động; code tự tính.
- Không nói 1/depth lớn là xa; trong source, lớn hơn chính là gần.
- Không nói sort descending là near-first: camera nhìn `-Z`, z xa hơn âm hơn nên `-z` lớn hơn và descending sort vẽ far-to-near.
- Không nói cube có back-face culling hardware `GL_CULL_FACE`; code chỉ disable cull cuối frame.
- Không nói cube vertices được tạo by `glutSolidCube` hoặc GLU helpers; source có `kVertices` tĩnh.
- Không nói mode 1/2/3 có thể swap bằng keyboard biến `gMode` đúng.

## Demo theo từng bước
1. Mở mode 1 và quay Y.
2. Chỉ code Dot: `face.normal` cross và view vector `-center`.
3. Nhấn 2 và giải thích gDepth; inverseDepth.
4. Nhấn 3 và giải thích stable sort center depth.
5. Xoay để tìm sai phạm painter nếu nhìn thấy mặt sai thứ tự—đó là limitation, không phải bug.
6. Reset R; Esc thoát.

## Tra cứu hàm nhanh
- `kVertices/kFaceColors`: dòng 33,40
- `Add/Subtract/Scale/Cross/Dot`: dòng 55–77
- `Rotate`: dòng 79
- `PutPixel`: dòng 89
- `RasterizeTriangle`: dòng 110
- `DrawFace`: dòng 146
- `Display`: dòng 174
- `stable_sort`: dòng 211
- `glBegin(GL_POINTS)`: dòng 232
- `Reshape`: dòng 255
- `Keyboard/Special`: dòng 262,275
- `main`: dòng 286
