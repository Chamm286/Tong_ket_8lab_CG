# Hướng dẫn vấn đáp miệng — Lab 3

> **Tập trung:** biến đổi affine 2D bằng ma trận thuần nhất 3×3, chuột, bàn phím, màu/đường raster hóa.  
> **File nguồn:** `Lab3\main.cpp`.  
> **Cách tra:** dùng `Ctrl+F` với tên hàm trong bảng cuối để mở đúng vị trí.
> Mốc dòng khai báo hàm hiện tại: [bản đồ source chung](../docs/SOURCE_MAP.md).

## Câu mở đầu 60 giây

“Lab 3 của em mô phỏng tịnh tiến, tỉ lệ, quay và đối xứng bằng ma trận thuần nhất 3×3. Giao diện có sidebar điều khiển và mặt phẳng Descartes tối; ban đầu chọn sẵn phép phản xạ qua y=x+1 để so sánh hai tam giác. Tam giác gốc màu sáng, tam giác biến đổi màu san hô. Các cạnh được rasterize phần mềm bằng Bresenham rồi phát `GL_POINTS`, không dùng `GL_LINES`/`GL_POLYGON`. Click trên canvas được đổi từ hệ tọa độ y hướng xuống của GLUT sang y hướng lên.”

## 25 câu hỏi — 25 trả lời

### Q1. Chương trình có những chế độ nào?

**Trả lời:** Enum `Mode` có `TRANSLATE=1`, `SCALE=2`, `ROTATE=3`, `REFLECT=4`. Chế độ khởi đầu là `REFLECT`, với đường phản xạ được đặt sẵn là y=x+1 theo đơn vị trên lưới. Có thể chọn chế độ bằng các phím `1`–`4` hoặc bấm các mục trong sidebar. Mở khai báo `enum Mode` và `mode`.

**Ctrl+F:** `enum Mode`, `keyboard`

### Q2. Tại sao dùng ma trận 3×3?

**Trả lời:** Trong tọa độ thuần nhất, điểm `(x,y)` được biểu diễn như cột `(x,y,1)`. Ma trận 3×3 vừa biểu diễn biến đổi tuyến tính ở hai hàng đầu, vừa biểu diễn phép tịnh tiến ở cột thứ ba. Vì vậy tịnh tiến có thể tích hợp vào cùng dạng ma trận với scale, quay và đối xứng.

**Hàm/dòng:** `Matrix3`, `Point`, `transformPoint` (dòng 10–91).

### Q3. `identity()` làm gì?

**Trả lời:** Tạo ma trận đơn vị: chéo chính bằng 1, các phần tử còn lại bằng 0. Nó là điểm xuất phát cho `translation()`, `scaling()`, `rotation()` và cả hai hàm ma trận đối xứng.

**Ctrl+F:** `identity`

### Q4. Công thức nhân hai ma trận là gì?

**Trả lời:** `r[i][j] = Σ(k=0..2) a[i][k] * b[k][j]`. Hàm `multiply()` ba vòng lặp đúng định nghĩa nhân ma trận. Thứ tự nhân phải giữ nguyên vì nhân ma trận nói chung không giao hoán.

**Hàm/dòng:** `multiply` (dòng 44–52).

### Q5. Viết ma trận tịnh tiến.

**Trả lời:**  
\[
T(tx,ty)=\begin{bmatrix}1&0&tx\\0&1&ty\\0&0&1\end{bmatrix}.
\]
`translation()` đặt đúng `r.v[0][2]=tx`, `r.v[1][2]=ty`.

**Ctrl+F:** `translation`

### Q6. Tịnh tiến được xác định bằng hai click như thế nào?

**Trả lời:** Click thứ nhất lưu điểm đầu, click thứ hai lưu điểm cuối. Vector là `(click2.x-click1.x, click2.y-click1.y)`. Từ vector đó `currentTransform()` gọi `translation()`. Khi đã có hai điểm mà click lần ba, code bắt đầu một bộ hai điểm mới.

**Hàm/dòng:** `mouse` (444–514), `currentTransform` (176–203).

### Q7. Công thức scale với scale đồng nhất?

**Trả lời:**  
\[
S(s,s)=\begin{bmatrix}s&0&0\\0&s&0\\0&0&1\end{bmatrix}.
\]
Trong code `scaling(scaleValue, scaleValue)`. Hiện tại mỗi nhấn `+`/`-` thay đổi `scaleValue` ±0.10, không giới hạn âm hoặc tối đa trong source.

**Ctrl+F:** `scaling`, `scaleValue`

### Q8. Ma trận quay quanh gốc tọa độ có công thức nào?

**Trả lời:**  
\[
R(\theta)=\begin{bmatrix}\cos\theta&-\sin\theta\\\sin\theta&\cos\theta\\0&0&1\end{bmatrix}.
\]
Code đổi độ sang radian bằng `angleDegrees * PI / 180.0` trước khi gọi `rotation()`. Quay dương là ngược chiều kim đồng hồ trong hệ tọa độ y hướng lên của bài.

**Hàm/dòng:** `rotation` (73–83), `currentTransform` (176–203).

### Q9. Scale quanh tâm được chọn bằng chuột tính thế nào?

**Trả lời:** Dùng kết hợp
\[
M=T(C)\;S(s,s)\;T(-C).
\]
Đây là dời tâm về gốc, scale, rồi dời tâm trở lại. Chương trình sẽ tạo ma trận identity nếu chưa có `haveCenter`, nghĩa là tam giác chưa dịch khi mới chuyển sang Scale trước khi click.

**Ctrl+F:** `M = T(C)`, `currentTransform`

### Q10. Quay quanh tâm tính thế nào?

**Trả lời:**  
\[
M=T(C)\;R(\theta)\;T(-C).
\]
Nó giữ tâm quay đứng yên. `multiply(translation(C), multiply(R, translation(-C)))` thực hiện đúng thứ tự nhân. Trước khi chọn tâm, ma trận là identity.

**Ctrl+F:** `M = T(C)`, `angleDegrees`

### Q11. `multiply(a,b)` có quy tắc tác động lên điểm ra sao?

**Trả lời:** Ma trận bên phải được áp dụng trước, ma trận bên trái sau: `M(a,b)=a*b`. Trong `T(C)*S*T(-C)`, một điểm phải chạy `T(-C)` trước, rồi `S`, cuối cùng `T(C)`. Đây là trap dễ nhầm thứ tự.

**Hàm/dòng:** `multiply` (44–52).

### Q12. `transformPoint()` triển khai hàng nào của ma trận?

**Trả lời:** Tính `x=m[0][0]*p.x+m[0][1]*p.y+m[0][2]` và `y=m[1][0]*p.x+m[1][1]*p.y+m[1][2]`. Hằng thuần nhất không cần chia vì cột thứ ba đang mô tả affine và `w=1` được giữ nguyên. Hàm chuyển sang `Point{x,y}`.

**Ctrl+F:** `transformPoint`

### Q13. Khi nào tam giác transformed được dựng lại?

**Trả lời:** Mỗi lần `display()` gọi `currentTransform()`, sau đó lần lượt biến đổi `originalA`, `originalB`, `originalC`. Tam giác gốc giữ màu sáng; tam giác biến đổi vẽ màu san hô. Ở trạng thái mặc định, phép phản xạ qua y=x+1 làm hai đường bao tách nhau để dễ so sánh.

**Ctrl+F:** `static void display`, `drawOutline`

### Q14. Bresenham trong code hoạt động thế nào?

**Trả lời:** Tính `dx=|x1-x0|`, `dy=-|y1-y0|`, rồi dùng biến lỗi integer `error=dx+dy`. Nếu `e2>=dy` cập nhật trục x; nếu `e2<=dx` cập nhật trục y. Mỗi bước, nếu điểm nằm trong cửa sổ thì phát `glVertex2i`; vòng lặp dừng khi đạt đỉnh.

**Ctrl+F:** `void bresenham`

### Q15. Vì sao không dùng `GL_LINES` hay `GL_POLYGON`?

**Trả lời:** Yêu cầu/hướng dẫn source chỉ rasterize bằng phần mềm: comment đầu file ghi rõ không dùng `GL_LINE` hay `GL_POLYGON`. `drawOutline()` gom ba cạnh thành một `glBegin(GL_POINTS)`; `bresenham()` mới tạo từng pixel và ghi `glVertex2i` khi nằm trong biên.

**Hàm/dòng:** comment dòng 4–6, `drawOutline` (118–131).

### Q16. Làm sao điểm trục độ sau biến đổi được làm tròn?

**Trả lời:** `drawOutline()` dùng `std::lround()` trên các tọa độ double rồi ép sang `int`. Nếu không làm tròn, Bresenham nhận thực số không hợp lệ; làm tròn giúp các cạnh gần nhất với vị trí geometry chính xác hơn truncation.

**Ctrl+F:** `std::lround`

### Q17. Bresenham xử lý cạnh điểm trùng nhau ra sao?

**Trả lời:** Vòng lặp vẽ điểm trước, sau đó kiểm tra `x0==x1 && y0==y1` rồi `break`. Vì vậy cạnh suy biến vẫn vẽ đúng một điểm, không tăng vô hạn.

**Ctrl+F:** `if (x0 == x1`

### Q18. Hệ tọa độ chuột được chuyển thế nào?

**Trả lời:** GLUT báo `y` tính từ mép trên xuống. Code tạo `Point(x, windowHeight-y)`, vì cửa sổ đã đặt hệ orthographic từ `y=0` ở dưới đến `windowHeight` ở trên. Nhờ vậy tọa độ chuột khớp với tọa độ vẽ.

**Hàm/dòng:** `reshape` (432–442), `mouse` (444–514).

### Q19. `reshape()` thiết lập camera 2D thế nào?

**Trả lời:** Cập nhật `windowWidth/windowHeight`, đặt `glViewport`, chọn `GL_PROJECTION`, load identity rồi `glOrtho(0,w,0,h,-1,1)`. Sau đó quay về `GL_MODELVIEW` identity. Cờ này giữ các tọa độ pixel tương ứng kích thước cửa sổ mới.

**Ctrl+F:** `reshape`

### Q20. Phản xạ qua đường `y=mx+b` được tính ra sao?

**Trả lời:** Viết đường thành `Ax+By+C=0`, với `A=m`, `B=-1`, `C=b`. Công thức:
\[
(x',y')=(x,y)-{2(Ax+By+C)\over A^2+B^2}(A,B).
\]
Hàm nhập dữ liệu đưa công thức đúng vào các phần tử ma trận 3×3 trong `reflectionMatrixFromLine()`.

**Ctrl+F:** `reflectionMatrixFromLine`

### Q21. Hai click tạo reflection line như thế nào?

**Trả lời:** Click thứ nhất lưu `click1`, click thứ hai tính nếu không thẳng đứng:
\[
m=(y_2-y_1)/(x_2-x_1),\quad b=y_1-mx_1.
\]
Sau đó `haveLine=true`. Khi đã có hai điểm, click thứ ba bắt đầu cặp điểm mới.

**Ctrl+F:** `lineSlope`, `mouse`

### Q22. Phản xạ qua đường thẳng là phép affine nhưng không phải scale/quay quanh gốc?

**Trả lời:** Đó là phép đối xứng tuyến tính cộng dịch: công thức có hạng tử hằng `-2C(A,B)/(A²+B²)` nên cột thứ ba khác 0. Do đó ma trận thuần nhất 3×3 cần được dùng thay vì chỉ hai ma trận 2×2.

**Ctrl+F:** `r.v[0][2]`, `r.v[1][2]`

### Q23. Edge case đường thẳng đứng được xử lý thế nào?

**Trả lời:** Đây là phần extension: nếu `|x2-x1|<0.0001`, code không tính `b` theo công thức m vì không xác định. Nó đặt `verticalLine=true`, `verticalX=x1`, rồi dùng `verticalReflectionMatrix(x)`.

**Ctrl+F:** `verticalLine`, `verticalReflectionMatrix`

### Q24. Ma trận đối xứng dọc đứng có dạng nào?

**Trả lời:** Với `x=c`:
\[
M=\begin{bmatrix}-1&0&2c\\0&1&0\\0&0&1\end{bmatrix}.
\]
Hàm `verticalReflectionMatrix()` đặt `r.v[0][0]=-1` và `r.v[0][2]=2*x`; tọa độ y giữ nguyên.

**Ctrl+F:** `verticalReflectionMatrix`

### Q25. Phím và reset hoạt động ra sao?

**Trả lời:** `1`→translate, `2`→scale, `3`→rotate, `4`→reflect; có thể bấm các mục tương ứng ở sidebar. `+`/`=` tăng scale 0.10 hoặc góc 5°, `-`/`_` giảm tương ứng. `R/r` reset scale về `1.25` và góc về `45.0°`; ESC gọi `glutLeaveMainLoop()`. Các giá trị này không giới hạn trong keyboard().

**Ctrl+F:** `keyboard`, `Esc`

## Câu trap và cách trả lời

- **“Ma trận cột thứ ba có phải luôn là dịch chuyển?”** Không; trong affine 3×3, cột thứ ba chứa thành phần dịch nhưng đối xứng của đường không qua gốc cũng dùng nó.
- **“Scale/quay có mất tâm khi đổi mode?”** Source cố ý giữ `center` khi chuyển giữa SCALE và ROTATE; `keyboard()` chỉ ghi chú, không reset.
- **“Reflection có thể dùng `y=mx+b` cho mọi đường?”** Không. Vì đường đứng không viết được trong dạng đó nên extension dùng matrix riêng.
- **“Tam giác đỏ có thể là tam giác gốc đổi vị trí?”** Không. Source tạo các điểm mới, ba đỉnh gốc giữ nguyên. Vẽ song song để so sánh.
- **“Chương trình dùng OpenGL để rasterize cạnh?”** Không; chỉ dùng `GL_POINTS` và Bresenham tự viết.

## Trình tự demo đề xuất

1. Chạy, giải thích sidebar/lưới, trạng thái phản xạ y=x+1 mặc định, hai màu và cách đổi chế độ.
2. Nhấn `1`, click start/destination và đọc vector trên màn hình.
3. Nhấn `2`, click tâm, nhấn `+` vài lần để thấy scale quanh tâm.
4. Nhấn `3`, click tâm mới, nhấn `+` để quay quanh tâm; dùng `R` reset giá trị.
5. Nhấn `4`, tạo đường ngang/nghiêng bằng hai click, quan sát phản xạ.
6. Extension: tạo hai click có cùng x để minh họa đường đứng `x=c`.
7. Resize cửa sổ, giải thích chuyển đổi y và `glOrtho`.

## Bảng tra cứu nhanh

| Chủ đề | Ctrl+F | Dòng |
|---|---|---|
| Enum/chế độ, tam giác gốc | `enum Mode` | 29–34 |
| Ma trận đơn vị/nhân | `identity`, `multiply` | 37–52 |
| Ma trận đơn vị/nhân | `identity`, `multiply` | 37–52 |
| Tịnh tiến/scale/quay | `translation`, `scaling`, `rotation` | 55–83 |
| Áp ma trận lên điểm | `transformPoint` | 86–91 |
| Raster Bresenham | `void bresenham` | 93–116 |
| Vẽ outline bằng điểm | `drawOutline` | 118–131 |
| Reflection thường | `reflectionMatrixFromLine` | 146–170 |
| Chọn ma trận hiện tại | `currentTransform` | 176–203 |
| Vẽ gốc, transformed và sidebar | `static void display` | 205–430 |
| Resize/orthographic | `reshape` | 432–442 |
| Workflow chuột/y conversion | `mouse` | 444–514 |
| Reflection đứng | `verticalReflectionMatrix` | 516–522 |
| Phím, reset, ESC | `keyboard` | 524–554 |
| Chọn reflection cuối | `lineReflectionTransform` | 556–560 |
| Callback đăng ký | `int main` | 563–580 |
