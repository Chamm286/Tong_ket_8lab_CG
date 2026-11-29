# KỸ NĂNG VẤN ĐÁP LAB 8 — HÌNH CHÓP TAM GIÁC S.ABC VÀ CPU VISIBILITY

> Bản đồ dòng khai báo hàm mới nhất: [docs/SOURCE_MAP.md](../docs/SOURCE_MAP.md).

## Câu 1: Bài Lab 8 mô hình và tên hình ra sao?
**Trả lời:** Đây là hình chóp tam giác có đỉnh `S` và đáy `ABC`: ba đỉnh đáy là 0,1,2; đỉnh chóp là 3. Source định nghĩa đúng 4 tam giác `ABC`, `SAB`, `SBC`, `SCA`; không có đỉnh D và không có mặt `S.ABCD`. Do đó Lab không phải kim tự tháp tứ giác.
**Căn cứ:** mảng `kVertices` và `faceIndices` — dòng 33–36, 213–216. Ctrl+F: `{3, 2, 0}`.

## Câu 2: Tọa độ 4 đỉnh là gì và ý nghĩa của chúng?
**Trả lời:** `A=(-1,-0.75,0)`, `B=(1,-0.75,0)`, `C=(0,0.95,0)` tạo đáy trên mặt z=0; `S=(0,0,1.55)` tạo đỉnh chóp. Cả mô hình là cơ sở hình học, trước quay source dịch về phía camera bằng `z-4.5` trong `Rotate`. `kVertices` là dữ liệu immutable trong suốt chương trình.
**Căn cứ:** hàm `kVertices`, `Rotate` — dòng 33–36, 82–90. Ctrl+F: `{-1.0f, -0.75f, 0.0f}`.

## Câu 3: Có 4 mặt vì sao không 5?
**Trả lời:** Hình chóp tam giác gồm 1 mặt đáy tam giác và 3 mặt bên tam giác, tổng 4. Mảng `faceIndices` biểu diễn đúng 4 bộ ba chỉ số tương ứng các mặt. Source không có mặt thứ năm và không gọi hình là `S.ABCD`.
**Căn cứ:** hàm `Display` — dòng 213–217. Ctrl+F: `const int faceIndices[4][3]`.

## Câu 4: Lab có ba chế độ và thay đổi xử lý visibility ra sao?
**Trả lời:** Mode 1 chạy CPU back-face bằng dot normal/view; mode 2 chạy CPU inverse-depth array; mode 3 vừa Gouraud vừa CPU depth. `gMode` bắt đầu bằng 1 và phím 1/2/3 chỉ đổi biến này. Biến `gouraud/useDepth` ở đầu frame quyết định DrawFace có lighting đỉnh hay không và có depth test hay không.
**Căn cứ:** hàm `Display`, `Keyboard` — dòng 268–275, 317–327. Ctrl+F: `const bool gouraud = gMode == 3`.

## Câu 5: Các struct dữ liệu lưu gì?
**Trả lời:** `Vec3` lưu tọa độ/vector; `ScreenVertex` lưu x/y, inverseDepth và màu RGB; `Face` lưu 3 chỉ số, màu mặt, normal, depth và visible; `Pixel` lưu byte RGB. Ba bộ mảng toàn cục tương ứng `gPixels`, `gCovered`, `gDepth` là màu, mask pixel đã phủ và độ sâu nghịch đảo.
**Căn cứ:** dòng 11–30, 43–50. Ctrl+F: `struct ScreenVertex` và `std::vector<float> gDepth`.

## Câu 6: Các phép vector cơ bản hoạt động thế nào?
**Trả lời:** `Add` cộng tọa độ, `Subtract` trừ, `Scale` nhân vô hướng, `Dot` tích vô hướng, `Cross` tích có hướng, `Normalize` chuẩn hóa và trả `{0,0,0}` nếu độ dài ≤1e-6. Normalize cho độ dài 1, còn guard tránh chia cho số 0.
**Căn cứ:** hàm `Add` tới `Normalize` — dòng 52–80. Ctrl+F: `if (length <= 1.0e-6f)`.

## Câu 7: Công thức ánh sáng tại đỉnh trong Lab 8 là gì?
**Trả lời:** Light định hướng là vector `{-0.45,0.72,0.9}` được chuẩn hóa. `diffuse=max(0,dot(normal,light))`, còn cường độ `0.20+0.80*diffuse`. Màu vật liệu cố định `{0.22,0.72,0.94}` nhân cường độ từng channel. Mô hình không có specular; không phải Blinn–Phong đầy đủ.
**Căn cứ:** hàm `Illuminate` — dòng 102–109. Ctrl+F: `const float intensity = 0.20f + 0.80f * diffuse`.

## Câu 8: `Normalize` và chế độ lighting ảnh hưởng edge case ra sao?
**Trả lời:** Khi pháp tuyến rỗng hoặc gần rỗng, Normalize trả zero; dot với light bằng zero nên diffuse bằng zero và intensity giảm còn ambient 0.20. Trong Gouraud, các đỉnh được chiếu sáng theo pháp tuyến đỉnh nên một đỉnh chỉ nhận ambient nếu pháp tuyến zero hoặc tích vô hướng với light âm.
**Căn cứ:** hàm `Normalize`, `Illuminate` — dòng 74–80, 102–109. Ctrl+F: `return {0.0f, 0.0f, 0.0f};`.

## Câu 9: Phép quay của điểm khác phép quay của direction thế nào?
**Trả lời:** Cả hai xoay Y trước X sau theo cùng công thức góc radian. `Rotate(v)` sau phép xoay còn trừ `4.5f` ở z để đặt mô hình trước camera; `RotateDirection(v)` không dịch z. Vì vậy pháp tuyến không bị dịch vị trí, chỉ quay hướng.
**Căn cứ:** hàm `Rotate` và `RotateDirection` — dòng 82–100. Ctrl+F: `sx * aroundY.y + cx * aroundY.z - 4.5f`.

## Câu 10: Công thức sinh ma trận quay Y/X là gì?
**Trả lời:** Dữ liệu Y: `aroundY = {cy*x+sy*z, y, -sy*x+cy*z}`. Dữ liệu X: `{aroundY.x, cx*aroundY.y-sx*aroundY.z, sx*aroundY.y+cx*aroundY.z}`. Đây là phép quay hai trục tuần tự, dùng góc `gAngleX/gAngleY` trong `kPi/180`.
**Căn cứ:** hàm `Rotate` — dòng 82–89. Ctrl+F: `const Vec3 aroundY =`.

## Câu 11: Buffer CPU được reset mỗi frame thế nào?
**Trả lời:** `Display` tính `pixelCount=width*height`, gán nền Pixel `{15,19,29}` cho `gPixels`, `gCovered` bằng 0 và `gDepth` bằng 0. `gCovered` phân biệt vùng nền/vùng đã raster; `gDepth` lưu inverseDepth; giá trị 0 là baseline và được xử lý qua quy tắc inverseDepth.
**Căn cứ:** hàm `Display` — dòng 207–211. Ctrl+F: `gDepth.assign(pixelCount, 0.0f)`.

## Câu 12: Inverse depth được dùng ở projection và test ra sao?
**Trả lời:** Sau rotate, `depth=-v.z`, projection kiểm tra `depth>0.1`, x/y dùng `focal*v.x/depth` và `inverseDepth=1/depth`. Vì càng gần thì cameraDepth nhỏ, inverseDepth càng lớn. Mode 2/3 dùng mảng depth CPU để giữ pixel có inverseDepth lớn hơn; mode 1 không chạy phép thử depth theo pixel, nhưng vẫn dùng depth để chiếu và bỏ toàn bộ mặt nếu có đỉnh với depth `<=0.1`.
**Căn cứ:** hàm `DrawFace` dòng 179–196; `PutPixel` dòng 111–122. Ctrl+F: `projected[i].inverseDepth = 1.0f / depth`.

## Câu 13: Quy tắc CPU depth test lớn hoặc nhỏ?
**Trả lời:** Trong `PutPixel`, nếu `useDepth && inverseDepth <= gDepth[index]` thì màu mới bị bỏ. Do đó pixel có inverseDepth lớn hơn được ghi trước; đây tương ứng pixel gần hơn. Khi equal hoặc mới nông hơn, pixel đến sau không ghi. Quy tắc này là opposite nếu buffer lưu camera depth thuần.
**Căn cứ:** hàm `PutPixel` — dòng 111–122. Ctrl+F: `inverseDepth <= gDepth[index]`.

## Câu 14: Pixel cuối được clamp và convert như thế nào?
**Trả lời:** Mỗi channel color lấy `max(0,min(1,c))`, nhân 255 rồi cast sang `unsigned char` cho RGB. Phép chuyển float sang số nguyên cắt phần thập phân về 0 (không làm tròn tới số gần nhất). `gCovered[index]=1` đánh dấu pixel đã được ghi. Trước frame toàn bộ `gCovered` reset về zero nên vùng nền không bị vẽ đè lên màu nền.
**Căn cứ:** hàm `PutPixel` — dòng 123–129. Ctrl+F: `static_cast<unsigned char>(r * 255.0f)`.

## Câu 15: Barycentric rasterization được xây dựng thế nào?
**Trả lời:** `denominator=(b.y-c.y)(a.x-c.x)+(c.x-b.x)(a.y-c.y)`. `wa`, `wb` tính theo công thức edge, `wc=1-wa-wb`; epsilon `1e-5` cho phép sai số nhỏ. Bounding box clip theo cửa sổ và chỉ duyệt ô quanh tam giác; mỗi pixel dùng tâm ô `(x+0.5,y+0.5)`.
**Căn cứ:** hàm `RasterizeTriangle` — dòng 132–159. Ctrl+F: `const float wc = 1.0f - wa - wb;`.

## Câu 16: Tam giác suy biến và trọng số ngoài tam giác được xử lý ra sao?
**Trả lời:** Nếu `fabs(denominator)<1e-6`, tam giác được bỏ vì diện tích quá nhỏ hoặc suy biến. Trong vòng lặp, nếu `wa/wb/wc < -1e-5`, pixel bị loại khỏi tam giác. Do đó code không tạo division cho tam giác suy biến.
**Căn cứ:** hàm `RasterizeTriangle` — dòng 134–137, 156–159. Ctrl+F: `if (std::fabs(denominator) < 1.0e-6f)`.

## Câu 17: Nội suy Gouraud trong Lab 8 đúng công thức perspective nào?
**Trả lời:** Code tính `inverseDepth=wa*a.inverseDepth+wb*b.inverseDepth+wc*c.inverseDepth`; rồi weight A=`wa*a.inverseDepth/inverseDepth`, tương tự B/C. Mỗi channel màu cộng weight×màu đỉnh. Đây là nội suy phối cảnh bằng nghịch đảo depth, không dùng `wa/wb/wc` thẳng mà chưa hiệu chỉnh.
**Căn cứ:** hàm `RasterizeTriangle` — dòng 160–173. Ctrl+F: `const float weightA = wa * a.inverseDepth / inverseDepth`.

## Câu 18: Mode 2 dùng chế độ Gouraud hay depth-only?
**Trả lời:** `gouraud = gMode == 3`, vì thế mode 2 không tính nội suy vertex-color và `DrawFace` gán màu mặt `face.color` cho ba đỉnh của mỗi tam giác. `useDepth=true` nên mode 2 vẫn chạy CPU depth test. Chế độ 1 và 2 khác nhau ở back-face vs depth; mode 2 không back-face loại trừ.
**Căn cứ:** hàm `DrawFace` dòng 193–196; `Display` dòng 268–275. Ctrl+F: `projected[i].color = gouraud`.

## Câu 19: Mode 1 loại back-face bằng công thức nào?
**Trả lời:** Sau phép quay, normal và tam giác được chuẩn hóa/tính từ transformed vertices. `face.visible = dot(face.normal, Scale(center,-1)) > 0`. Vì các đỉnh đã được dịch z về phía âm, `-center` hướng từ tâm tam giác về camera tại gốc tọa độ nhìn của chương trình. Nếu dot dương, mặt được xem là visible; mode 1 bỏ mặt visible=false.
**Căn cứ:** hàm `Display` — dòng 258–265. Ctrl+F: `face.visible = Dot(face.normal, Scale(center, -1.0f)) > 0.0f`.

## Câu 20: Mode 1 có phải hardware back-face culling không?
**Trả lời:** Không. Phép kiểm tra này chạy trong `Display` trên 4 face trước raster và được kích hoạt thủ công bởi `if(gMode==1 && !face.visible) continue`. `main` còn `glDisable(GL_CULL_FACE)`, nên không có hardware cull.
**Căn cứ:** hàm `Display` dòng 270–274; hàm `main` dòng 341–349. Ctrl+F: `glDisable(GL_CULL_FACE)` và `if (gMode == 1 && !face.visible)`.

## Câu 21: Face normal và face index được chuẩn hóa hướng ra ngoài thế nào?
**Trả lời:** Với local vertices, code tính cross `p1-p0 × p2-p0`, tìm center face và objectCenter; nếu dot(normal, center-objectCenter)<0 thì swap chỉ số 1/2 và nhân normal -1. Điều này đổi winding và bảo đảm normal face hướng ra ngoài tương đối tâm hình chóp.
**Căn cứ:** hàm `Display` — dòng 224–233. Ctrl+F: `if (Dot(normal, Subtract(center, objectCenter)) < 0.0f)`.

## Câu 22: Vertex normal dùng 4 mặt lân cận được tính thế nào?
**Trả lời:** Ban đầu 4 vector đỉnh bằng zero. Với mỗi face, mỗi chỉ số đỉnh cộng face normal tương ứng vào vector. Sau đó toàn vector được chuẩn hóa sau khi chuỗi `Normalize(normal)` rồi `RotateDirection(...)`. Đây là averaged face normals: đáy/đỉnh chóp nhận tổng các mặt có chung đỉnh.
**Căn cứ:** hàm `Display` — dòng 237–252. Ctrl+F: `vertexNormals[index] = Add(vertexNormals[index],`.

## Câu 23: Mode 3 tính vertex lighting ở đâu và nội suy ở đâu?
**Trả lời:** Trong `DrawFace`, khi gouraud=true, mỗi `projected[i].color` gọi `Illuminate(normals[index])`, tức lighting tại đỉnh trên CPU. Sau đó `RasterizeTriangle` nội suy màu theo 3 weight perspective-correct qua channel RGB. Như vậy là Gouraud, không tính lighting trong pixel loop của Lab.
**Căn cứ:** hàm `DrawFace` dòng 193–196; hàm `RasterizeTriangle` dòng 160–173. Ctrl+F: `? Illuminate(normals[...])`.

## Câu 24: Điều khiển quay/reset và điều khiển cửa sổ hoạt động ra sao?
**Trả lời:** Key `r/R` reset góc X=18°, Y=-24°. Mũi tên trái/phải đổi Y ±5°, mũi tên lên/xuống đổi X ±5°; Esc thoát. Mỗi thay đổi gọi `glutPostRedisplay`. `Reshape` cập nhật width/height tối thiểu 1 và viewport. Keyboard mode 1/2/3 đặt `gMode` rồi redisplay.
**Căn cứ:** hàm `Keyboard`, `Special`, `Reshape` — dòng 310–337. Ctrl+F: `gAngleX = 18.0f`.

## Câu 25: Hãy trình bày luồng demo và nhắc trap hình chóp?
**Trả lời:** Bắt đầu mode 1, xoay để thấy back-face CPU; nhấn 2 để thấy các mặt không bị loại bằng back-face test được đưa tới rasterizer (trừ mặt có đỉnh depth `<=0.1`), nơi CPU depth test quyết định pixel gần nhất; nhấn 3 để thấy Gouraud lighting tại đỉnh và CPU depth. Luôn xoay và reset R để kiểm soát. Khi chứng minh, nhắc 4 tam giác `ABC/SAB/SBC/SCA`, không có hardware depth/cull/shader. Cuối cùng giải thích CPU arrays được convert thành `GL_POINTS` và overlay text.
**Căn cứ:** mode label và face indices dòng 213–216, 301–306; disable depth/cull dòng 277–280; data upload điểm dòng 287–299. Ctrl+F: `Lab 8 - Triangular pyramid S.ABC (4 triangles)`.
