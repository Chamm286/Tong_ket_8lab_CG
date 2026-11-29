# KỸ NĂNG VẤN ĐÁP LAB 7 — SHADING CPU TRÊN MẶT CẦU

> Bản đồ dòng khai báo hàm mới nhất: [docs/SOURCE_MAP.md](../docs/SOURCE_MAP.md).

## Câu 1: Bài Lab 7 mô phỏng ba phương pháp nào?
**Trả lời:** Chương trình có ba chế độ: `(1) FLAT_LAMBERT`, `(2) GOURAUD`, `(3) TESSELLATED_PHONG`. Chế độ 1 dùng một pháp tuyến duy nhất cho mỗi tam giác và tính Lambert; chế độ 2 chiếu sáng tại ba đỉnh rồi nội suy màu; chế độ 3 nội suy pháp tuyến tại từng pixel rồi mới tính ánh sáng bằng CPU. Đây không phải phép rendering Shading của GPU.
**Căn cứ:** hàm `rasterizeTriangle` — dòng 162–223. Ctrl+F: `void rasterizeTriangle` và `if (g_mode == FLAT_LAMBERT)`.

## Câu 2: Các hằng và biến toàn cục quyết định không gian hiển thị ra sao?
**Trả lời:** `kCameraZ = 3.4f`, màu nền cơ sở `{0.20f, 0.56f, 0.92f}`, kích thước cửa sổ ban đầu `800×700` nằm trong namespace. Góc quay X/Y và hai vector lưu depth/pixel là trạng thái hiển thị; `g_mode` bắt đầu ở chế độ Phong-like. Khi đổi mode hoặc xoay, GLUT gọi redisplay để dựng lại toàn bộ frame.
**Căn cứ:** dòng 12–14, 52–58. Ctrl+F: `const float kCameraZ = 3.4f` và `std::vector<float> g_depth`.

## Câu 3: Tại sao cần các hàm `dot`, `cross`, `normalize` và `clamp01`?
**Trả lời:** Dot dùng định luật Lambert và kiểm tra hướng mặt; cross tạo pháp tuyến tam giác; normalize đưa vector về độ dài 1 để cosin/specular có ý nghĩa. `clamp01` ép biên độ màu vào `[0,1]` trước khi chuyển sang byte `[0,255]`. Hàm normalize cũng có fallback khi vector gần bằng 0 để tránh chia cho độ dài nhỏ.
**Căn cứ:** hàm `dot`, `cross`, `normalize`, `clamp01` — dòng 64–86. Ctrl+F: `float dot(const Vec3&` và `float clamp01`.

## Câu 4: Công thức chiếu sáng Lambert trong `illuminate` là gì?
**Trả lời:** Với vector ánh sáng định hướng chuẩn hóa `L`, độ khuếch tán `diffuse = max(0, dot(N,L))`. Cường độ màu là `ambient + 0.78*diffuse`, trong đó ambient là `0.16`; màu cuối là màu nền nhân cường độ rồi cộng specular. Vì ánh sáng là fixed directional light nên vị trí nguồn không cần tính riêng.
**Căn cứ:** hàm `illuminate` — dòng 88–104. Ctrl+F: `const float diffuse = std::max(0.0f, dot(normal, light));`.

## Câu 5: Vector light và view được chọn như thế nào?
**Trả lời:** `light` là `{ -0.45, 0.72, 0.58 }`, được chuẩn hóa. View vector là `normalize((0,0,kCameraZ)-normal)`. Với pháp tuyến trơn của mặt cầu đơn vị trong Gouraud và Phong-like, vị trí sau quay bằng pháp tuyến chuẩn hóa (phép quay không tịnh tiến), nên đây chính là hướng từ bề mặt tới camera `(0,0,kCameraZ)`. Sau đó code tạo `halfVector = normalize(light+view)` và dùng `dot(normal,halfVector)^28` cho highlight kiểu Blinn–Phong. Riêng Flat truyền face normal vào cùng hàm nên đầu vào view ở mode đó dựa trên face normal thay vì vị trí pixel.
**Căn cứ:** hàm `illuminate` — dòng 89–96. Ctrl+F: `const Vec3 light = normalize(Vec3{-0.45f, 0.72f, 0.58f})`.

## Câu 6: Vì sao trừ `normal` trong biểu thức view là đúng với hình cầu này?
**Trả lời:** `makeSphereVertex` tạo `p` trên mặt cầu đơn vị rồi trả vị trí `rotatePoint(p)` và pháp tuyến `normalize(rotatePoint(p))`. Phép quay bảo toàn độ dài và không có phép tịnh tiến, nên hai vector này bằng nhau (ngoại trừ sai số số thực nhỏ). Vì vậy, ở các nhánh dùng pháp tuyến trơn của đỉnh cầu, `(0,0,kCameraZ)-normal` chính là vector từ vị trí bề mặt tới camera, không phải xấp xỉ. Lưu ý nhánh Flat truyền face normal vào `illuminate`, nên không thể đồng nhất đối số đó với vị trí của mọi pixel trên tam giác.
**Căn cứ:** hàm `makeSphereVertex` dòng 123–131 và `illuminate` dòng 92–95. Ctrl+F: `return Vertex{rotatePoint(p), normalize(rotatePoint(p))};`.

## Câu 7: Hai phép quay quanh trục Y và X hoạt động ra sao?
**Trả lời:** `rotatePoint` đổi góc sang radian rồi quay quanh Y bằng công thức nhân `x/z`, sau đó quay quanh X bằng công thức nhân `y/z`. Tọa độ y giữ nguyên ở phép quay Y và tọa độ x giữ nguyên ở phép quay X. Dữ liệu đưa vào phép chiếu đã nằm sau hai phép quay.
**Căn cứ:** hàm `rotatePoint` — dòng 106–121. Ctrl+F: `const Vec3 aroundY{`.

## Câu 8: Tọa độ một điểm cầu được tạo như thế nào?
**Trả lời:** Tham số latitude `lat` và longitude `lon` dùng công thức cầu đơn vị `p.x = cos(lat)cos(lon)`, `p.y = sin(lat)`, `p.z = cos(lat)sin(lon)`. Sau đó điểm được quay và pháp tuyến được lấy bằng `normalize(rotatePoint(p))`. Vì cầu đơn vị nên pháp tuyến chưa quay riêng bằng ma trận pháp tuyến; code lấy lại pháp tuyến bằng tọa độ cầu đã quay.
**Căn cứ:** hàm `makeSphereVertex` — dòng 123–131. Ctrl+F: `Vertex makeSphereVertex(float latitude, float longitude)`.

## Câu 9: Công thức projection perspective của Lab 7 là gì?
**Trả lời:** Với cameraDistance `kCameraZ - z`, focal length `0.92*min(width,height)`, và scale `focal/cameraDistance`, điểm màn hình là `(width/2+x*scale, height/2+y*scale)`. `inverseZ = 1/cameraDistance` dùng cho nội suy phối cảnh. Đây là phép chiếu thám thị đơn giản, không tạo ma trận OpenGL.
**Căn cứ:** hàm `project` — dòng 133–144. Ctrl+F: `const float cameraDistance = kCameraZ - vertex.position.z;`.

## Câu 10: `ScreenVertex` lưu những dữ liệu nào?
**Trả lời:** Nó lưu hai tọa độ màn hình `x,y`, độ sâu nghịch đảo `inverseZ`, pháp tuyến đỉnh và màu đỉnh. `inverseZ` hỗ trợ perspective-correct interpolation; `normal/color` lần lượt phục vụ mode 3 và Gouraud. `project` khởi tạo `inverseZ` bằng `1/cameraDistance` và màu bằng 0 cho tới bước tính chiếu sáng.
**Căn cứ:** cấu trúc `ScreenVertex` dòng 39–44; `project` dòng 137–143. Ctrl+F: `struct ScreenVertex` và `vertex.normal`.

## Câu 11: Tam giác được tính diện tích và định hướng thế nào?
**Trả lời:** Hàm `edge(a,b,c)` bằng `(px-a.x)(b.y-a.y)-(py-a.y)(b.x-a.x)`. Tại tam giác, `area = edge(a,b,c)` cho diện tích có dấu. Nếu gần 0 tam giác bị bỏ; nếu âm, code hoán đổi `b,c` để chắc chắn các edge cùng chiều dương.
**Căn cứ:** hàm `edge` và `rasterizeTriangle` — dòng 146–171. Ctrl+F: `float area = edge(a.x, a.y, b.x, b.y, c.x, c.y);`.

## Câu 12: Bounding box và barycentric test làm gì?
**Trả lời:** Code lấy min/max X/Y của ba đỉnh, ép vào phạm vi cửa sổ rồi chỉ duyệt bounding box. Mỗi pixel dùng tâm ô `(x+0.5,y+0.5)` và tính `wa,wb,wc` bằng edge; nếu một trọng số nhỏ hơn `-1e-6` thì pixel nằm ngoài. epsilon tránh sai số bờ hữu hạn chính xác.
**Căn cứ:** hàm `rasterizeTriangle` — dòng 173–190. Ctrl+F: `const float px = static_cast<float>(x) + 0.5f;`.

## Câu 13: Tại sao nội suy dùng reciprocal camera depth thay cho độ sâu tuyến tính?
**Trả lời:** Phép nội suy trực tiếp theo tọa độ màn hình không đúng sau phép chiếu phối cảnh. Code biến tọa độ theo mặt phẳng camera thành nghịch đảo depth, cộng theo barycentric `inverseZ`, rồi suy ra `depth = 1/inverseZ`. Tiếp đó `pa = wa*a.inverseZ/inverseZ` là hệ số perspective-correct cho đỉnh A, tương tự B/C.
**Căn cứ:** hàm `rasterizeTriangle` — dòng 193–218. Ctrl+F: `Perspective-correct interpolation uses reciprocal camera depth`.

## Câu 14: Dữ liệu depth buffer trong Lab 7 hoạt động như thế nào?
**Trả lời:** `g_depth` được cấp mới với giá trị vô cùng ở đầu mỗi frame. `storePixel` tính index 1D `(y*width+x)`; nếu `depth >= g_depth[index]`, pixel mới bị bỏ. Nếu gần hơn, depth và RGB được ghi. Khi depth bằng nhau, pixel tới sau bị loại do phép so sánh `>=`, nên pixel ghi trước được giữ.
**Căn cứ:** hàm `storePixel` và `display` — dòng 150–159; 286–292. Ctrl+F: `if (depth >= g_depth[index])`.

## Câu 15: RGB được chuyển đổi sang 8-bit ra sao?
**Trả lời:** Trước ghi, `clamp01` ép mỗi channel RGB trong `[0,1]`, sau đó nhân `255` và ép sang `unsigned char`. Phép chuyển từ float sang kiểu nguyên cắt phần thập phân theo hướng về 0 (ở đây giá trị không âm), không làm tròn tới số gần nhất. Dữ liệu cuối được đưa thành điểm OpenGL `glVertex2i` sau khi set `glColor3ub`.
**Căn cứ:** hàm `storePixel` dòng 157–159; `display` dòng 309–311. Ctrl+F: `static_cast<unsigned char>(clamp01(color.r) * 255.0f)`.

## Câu 16: Chế độ Flat Lambert tính màu cho toàn tam giác thế nào?
**Trả lời:** Code lấy `flatNormal` đã tính từ ba đỉnh tam giác và với mỗi pixel raster gọi `illuminate(flatNormal)`, nhưng cùng pháp tuyến cho toàn tam giác. Vì đầu vào của `illuminate` không đổi trong tam giác, màu kết quả giống nhau trên các pixel của mặt; mode tạo hiệu ứng mặt phẳng, không nội suy pháp tuyến. Riêng thành phần view trong `illuminate` của nhánh này được suy ra từ face normal, không phải vị trí từng pixel như ở pháp tuyến trơn cầu.
**Căn cứ:** hàm `rasterizeTriangle` — dòng 200–202. Ctrl+F: `if (g_mode == FLAT_LAMBERT)`.

## Câu 17: Chế độ Gouraud lưu và nội suy dữ liệu gì?
**Trả lời:** Đối với ba đỉnh tam giác, code gọi `illuminate(a.normal)`, `b.normal`, `c.normal` để lưu màu trong `a.color,b.color,c.color`. Mỗi pixel tính hệ số perspective-correct `pa,pb,pc`, rồi nội suy RGB riêng từng channel. Như vậy nó nội suy kết quả chiếu sáng cuối, không nội suy pháp tuyến sau đó.
**Căn cứ:** hàm `drawSphere` dòng 268–272; `rasterizeTriangle` dòng 203–211. Ctrl+F: `pa * a.color.r + pb * b.color.r + pc * c.color.r`.

## Câu 18: Chế độ Tessellated Phong-like thực hiện chuẩn xác ra sao?
**Trả lời:** Pixel nhận ba hệ số `pa,pb,pc` dựa trên `inverseZ`, pháp tuyến ba đỉnh được nhân trọng số rồi cộng vector. `normalize` được gọi để kết quả là pháp tuyến đơn vị trước `illuminate`. Do vậy, chiếu sáng Lambert/specular được thực hiện lại cho từng pixel trên CPU. Đây là xấp xỉ Phong-like, không phải phong shader/GPU.
**Căn cứ:** hàm `rasterizeTriangle` — dòng 212–219. Ctrl+F: `const Vec3 interpolatedNormal = normalize`.

## Câu 19: Tại sao đáp án phải dùng từ “tessellated/CPU approximation”?
**Trả lời:** Bề mặt sử dụng lưới tam giác dày chứ không chạy fragment shader. Khi nội suy pháp tuyến và gọi `illuminate` trong vòng lặp pixel, CPU làm việc per-pixel; khi lời dẫn đề cập “Phong” cần nêu đó chỉ là xấp xỉ bởi mesh và công thức Blinn–Phong rút gọn. Không được gọi là OpenGL lighting hay hardware Phong shader.
**Căn cứ:** dòng 225–235 và 324–328. Ctrl+F: `not GPU per-pixel Phong`.

## Câu 20: Độ dày tessellation thay đổi theo chế độ như thế nào?
**Trả lời:** Mặc định là `20×32`; Gouraud nâng lên `30×48`; Tessellated Phong-like nâng lên `56×88`. Mỗi grid tạo `lat × lon × 2` tam giác. Vì Flat mặc định cũng dùng 20×32 nên nó là cơ sở thưa hơn; mode 3 dùng lưới dày hơn, giảm biểu hiện faceting của mặt cầu.
**Căn cứ:** hàm `drawSphere` — dòng 225–252. Ctrl+F: `latitudeSteps = 56`.

## Câu 21: `drawSphere` tạo hai tam giác trong mỗi ô tessellation ra sao?
**Trả lời:** Với `lat0,lat1,lon0,lon1`, code tạo 4 đỉnh `{(lat0,lon0),(lat1,lon0),(lat1,lon1),(lat0,lon1)}` và dùng chỉ số tam giác `{{0,1,2},{0,2,3}}`. Hai tam giác này phủ ô kinh-vĩ, sau đó mỗi tam giác tính pháp tuyến mặt bằng cross.
**Căn cứ:** hàm `drawSphere` — dòng 240–258. Ctrl+F: `const int triangles[2][3] = {{0, 1, 2}, {0, 2, 3}};`.

## Câu 22: Pháp tuyến tam giác được “định hướng ra ngoài” bằng cách nào?
**Trả lời:** Sau cross, code tính trung tâm tam giác là tổng ba đỉnh nhân `1/3`. Nếu `dot(faceNormal,center)<0`, pháp tuyến được nhân `-1`. Vì tâm tam giác của mặt cầu hướng ra ngoài gần đúng, dot âm cho biết pháp tuyến đang quay vào trong và cần đảo. Tâm này được kiểm tra sau phép quay nên cùng frame.
**Căn cứ:** hàm `drawSphere` — dòng 257–263. Ctrl+F: `if (dot(faceNormal, center) < 0.0f)`.

## Câu 23: Trình tự một frame CPU rendering diễn ra thế nào?
**Trả lời:** `display` xóa buffer OpenGL, reset `g_depth` vô cùng và `g_pixels`, gọi `drawSphere`; `drawSphere` tạo các tam giác, chiếu và raster. Raster ghi pixel/depth trong CPU vào mảng, rồi `display` quét mảng và dùng `glPointSize(1)`, `glBegin(GL_POINTS)` vẽ từng điểm đã tính. Sau đó overlay text bằng GLUT bitmap.
**Căn cứ:** hàm `display` — dòng 286–331. Ctrl+F: `g_depth.assign(pixelCount, std::numeric_limits<float>::infinity())`.

## Câu 24: Điều khiển bàn phím, resize và các trap GPU được xử lý thế nào?
**Trả lời:** Phím `1/2/3` đặt `g_mode`, phím Esc thoát. Mũi tên trái/phải thay `g_rotateY ±5°`, mũi tên lên/xuống thay `g_rotateX ±5°`; mọi trường hợp hợp lệ gọi `glutPostRedisplay`. `reshape` cập nhật kích thước tối thiểu 1, đặt viewport và redisplay. Dù `glShadeModel` được đặt, code vô hiệu depth test và cull, và source raster/lighting/depth là CPU; việc cuối chỉ vẽ `GL_POINTS`, nên không được nói dùng GPU depth/cull/shader.
**Căn cứ:** hàm `keyboard`, `specialKeys`, `reshape` — dòng 334–364. Ctrl+F: `const float step = 5.0f;`.
**Căn cứ bổ sung:** hàm `main` — dòng 375–379. Ctrl+F: `All visibility and lighting are computed by the CPU rasterizer`.

## Câu 25: Hãy trình bày luồng demo 2 phút
**Trả lời:** Nên demo: 1) chạy mặc định ở mode 3, quay bằng mũi tên và chỉ highlight nội suy pháp tuyến; 2) nhấn 1 để thấy mặt tam giác/flat Lambert; 3) nhấn 2 để thấy màu tại đỉnh trơn hơn nhưng rõ vùng mesh; 4) quay lại mode 3 và giải thích vì sao dày tessellation và CPU per-pixel; 5) resize cửa sổ để cập nhật viewport và dựng lại buffer, rồi nhấn 1/2/3 để so sánh ba bước: projection, raster depth, shading. Mỗi demo phải chốt đúng ngữ cảnh CPU.
**Căn cứ:** overlay mode dòng 316–330; input dòng 341–364; comment dòng 375–378.
