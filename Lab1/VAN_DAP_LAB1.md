# VẤN ĐÁP LAB 1 — ĐƯỜNG THẲNG VÀ ĐƯỜNG CONG

**Tài liệu:** `Lab1/main.cpp`, FreeGLUT/OpenGL fixed pipeline, C++14.  
**Số câu hỏi — trả lời:** 22.

> Mốc dòng hiện hành: xem [bản đồ source chung](../docs/SOURCE_MAP.md). Các chuỗi Ctrl+F trong
> từng câu là cách tìm ổn định nếu giao diện được cập nhật.

## Mở đầu 40–60 giây

Đề tài dùng điểm ảnh do tự cài đặt, không dùng `GL_LINES`, `GL_POLYGON` hay các hàm vẽ đường cong dựng sẵn. Chương trình có hệ toạ độ canvas; điểm được đưa vào `g_batch`, sau đó `flushPixels()` gọi một lần `glBegin(GL_POINTS)` để raster hoá. Lab có bốn chế độ: đường thẳng, đường tròn, ellipse và đường cong; phím 1–4 chọn nhóm, phím 5–8 chọn parabol, hyperbol, sin và cos. Click trái chọn hai điểm; preview xuất hiện ngay sau điểm thứ nhất. Khi đúng hai điểm, `addPoint` tạo `Shape` và xoá `g_pending`; dữ liệu đã lưu được vẽ lại trong `display`.

## 22 câu hỏi — câu trả lời oral

### Câu 1: Chương trình mở đầu và luồng chạy chính thế nào?
**Trả lời:** `main` khởi tạo FreeGLUT, tạo cửa sổ kích thước 1280×800, gọi `init`, đăng ký `glutDisplayFunc`, `glutReshapeFunc`, `glutKeyboardFunc`, `glutMouseFunc`, hai hàm motion và cuối cùng chạy `glutMainLoop` (`main.cpp:1395-1415`). `init` đặt trạng thái OpenGL và đặt trước bộ đệm 300.000 điểm (`main.cpp:1376-1393`). Mỗi sự kiện có callback tương ứng; callback bàn phím/chuột gọi `glutPostRedisplay` để yêu cầu vẽ lại. **Hàm:** `main`, `init` — **dòng:** 1376-1415 — **Ctrl+F:** `int main(int argc, char** argv)`.

### Câu 2: Kiến trúc putPixel và rendering batch hoạt động ra sao?
**Trả lời:** `putPixel(x,y)` chỉ nhận điểm trong canvas: kiểm tra `0 <= x < canvasW` và `0 <= y < canvasH`, rồi đẩy `PointI` vào `g_batch` (`main.cpp:329-338`). `flushPixels()` mở một khối `glBegin(GL_POINTS)`, gửi toàn bộ điểm bằng `glVertex2i`, đóng khối, rồi `g_batch.clear()` (`main.cpp:340-353`). Kiến trúc này gom nhiều điểm của từng đường cong/đường thẳng, tránh mở-đóng OpenGL cho từng điểm. Hình đã lưu cũng được `flushPixels` sau từng `drawShapeColored` (`main.cpp:724-772`). **Hàm:** `putPixel`, `flushPixels`, `drawShapeColored` — **dòng:** 329-353, 724-770 — **Ctrl+F:** `static void putPixel`.

### Câu 3: Khi nào dùng Bresenham và công thức sai số của nó là gì?
**Trả lời:** `drawLineBresenham` nhận hai đầu mút, tính `dx=|x2-x1|`, `dy=-|y2-y1|`, dấu bước `sx/sy`, rồi khởi tạo `err=dx+dy` (`main.cpp:357-387`). Với mọi điểm, lấy `e2=2*err`; bước x nếu `e2 >= dy`, bước y nếu `e2 <= dx`. Hai điều kiện có thể cùng xảy ra khi đường chéo 45° (do đổi cả hai trục). Dùng sai số nguyên không có toạ độ thực hay phép làm tròn. **Hàm:** `drawLineBresenham` — **dòng:** 357-387 — **Ctrl+F:** `static void drawLineBresenham`.

### Câu 4: Hàm xử lý bốn trường hợp độ dốc ở đâu?
**Trả lời:** Không tách riêng thành `case`; thuật toán dùng `abs(dx)`/`abs(dy)` và hai dấu `sx, sy`, nên tự xử lý slope dốc hoặc thoải và hướng âm/dương. `dy=-abs(y2-y1)` luôn âm; `sy` cho biết y tăng hay giảm (`main.cpp:357-367`). Sau đó bước x/y được chọn qua `e2`. Vì cho phép một hoặc cả hai trục đổi, nó bao phủ 8 octant. Có thể xem theo cặp: |dx|>=|dy| hoặc ngược lại là 4 trường hợp độ dốc, nhân thêm hướng trục là cả 8 octant. **Hàm:** `drawLineBresenham` — **dòng:** 357-387 — **Ctrl+F:** `int err = dx + dy`.

### Câu 5: Tại sao hai điều kiện `e2 >= dy` và `e2 <= dx` cùng có ý nghĩa 45°?
**Trả lời:** `err=dx+dy` là biến trượt kiểu Bresenham; `e2=2*err` so với sai số âm `dy` và biên dương `dx`. Điều kiện đầu cập nhật x; điều kiện hai cập nhật y. Với đường 45°, dx≈|dy|, cơ chế nguyên có thể làm hai điều kiện thỏa cùng lúc và hàm đổi cả x, y. Điều này chỉ chọn thao tác duy nhất theo từng vệt/điểm, không phải dùng công thức góc. **Hàm:** `drawLineBresenham` — **dòng:** 369-386 — **Ctrl+F:** `int e2 = 2 * err`.

### Câu 6: Đường thẳng suy biến, điểm trùng, và điểm nằm ngoài canvas xử lý thế nào?
**Trả lời:** Nếu `x1==x2 && y1==y2`, vòng `for` vẫn `putPixel` đúng điểm rồi break (`main.cpp:361-365`). Với đầu mút cách nhau một trục, biến còn lại không đổi nhờ dấu/dy/dx. `putPixel` chặn điểm ngoài canvas (`main.cpp:329-338`), nhưng thuật toán vẫn lặp tới đầu mút, nên vừa điểm ngoài bị bỏ vừa điểm trong vẫn nối được theo raster mẫu. **Hàm:** `drawLineBresenham`, `putPixel` — **dòng:** 329-365 — **Ctrl+F:** `if (x1 == x2 && y1 == y2)`.

### Câu 7: Phân biệt dùng đệ quy hay ảnh? Bresenham phức tạp thế nào?
**Trả lời:** Thuật toán lặp từng điểm, không đệ quy. Một đường có số bước O(k), k≈max(|dx|,|dy|), và mỗi bước O(1). Bất chấp dx/dy âm hay lớn, không nhân sai số song độ phức tạp vẫn tuyến tính theo chiều dài đầu ra. Lưu batch làm bộ nhớ tối đa phụ thuộc tổng điểm; hàm hiện tại không giới hạn đoạn theo chiều dài trước khi putPixel lọc. **Hàm:** `drawLineBresenham`, `putPixel` — **dòng:** 357-387 — **Ctrl+F:** `for (;;)`.

### Câu 8: Midpoint circle tính gì và đối xứng 8 điểm ra sao?
**Trả lời:** `drawCircleMidpoint` đặt x=0, y=r, `d=1-r` rồi vòng khi x<=y (`main.cpp:404-433`). Nếu `d<0`, chọn điểm phía trong với `d += 2*x+3`; ngược lại chọn điểm phía ngoài và giảm y bằng `d += 2*(x-y)+5`, `--y`. `plotCircle8` nhân một điểm tham số thành tám điểm đối xứng theo hai trục và hai đường chéo (`main.cpp:391-402`). **Hàm:** `drawCircleMidpoint`, `plotCircle8` — **dòng:** 391-433 — **Ctrl+F:** `static void drawCircleMidpoint`.

### Câu 9: Công thức decision parameter của midpoint circle vì sao thay đổi đó?
**Trả lời:** Khởi tạo `d=1-r` tương ứng sai số tại vị trí (0,r), sau đó vòng octant thứ nhất. Nếu miền sai số nằm trong hình tròn `d<0`, giữ y và tăng x nên `d += 2*x+3`. Nếu ngoài, đồng thời giảm y và `d += 2*(x-y)+5`. Đây là phép cập nhật sai số chỉ dùng số nguyên; vòng kết thúc khi x vượt y, tức đã đi hết 1/8 cung rồi đối xứng. **Hàm:** `drawCircleMidpoint` — **dòng:** 404-433 — **Ctrl+F:** `int d = 1 - r`.

### Câu 10: Bán kính âm, bán kính quá lớn và r=0 xử lý thế nào?
**Trả lời:** `r<0` trả về; bán kính dương >4000 bị kẹp 4000 để tránh lặp quá lớn (`main.cpp:404-433`). Khi r=0, vòng vẫn plot 8 điểm trùng tâm nên `putPixel` ghi một điểm hiệu dụng nhiều lần. Tâm có thể nằm ngoài canvas nhưng điểm đối xứng chỉ từng điểm được lọc. **Hàm:** `drawCircleMidpoint`, `plotCircle8`, `putPixel` — **dòng:** 329-338, 404-433 — **Ctrl+F:** `if (r < 0)`.

### Câu 11: Midpoint ellipse chia hai vùng theo đâu?
**Trả lời:** `drawEllipseMidpoint` chuẩn hoá rx/ry thành dương, kẹp 4000, xử lý riêng hai bán kính bằng 0 (`main.cpp:444-533`). Vùng 1 dùng điều kiện `px < py`, còn px/py là `2*ry²*x` và `2*rx²*y`. P=ry²-rx²*ry+0.25*rx². Khi px vượt py chuyển sang vùng 2. Vùng 2 cập nhật y xuống, sai số cuối được tính bằng công thức ellipse tại x+1/2, y-1 (`main.cpp:491-533`). **Hàm:** `drawEllipseMidpoint`, `plotEllipse4` — **dòng:** 436-533 — **Ctrl+F:** `static void drawEllipseMidpoint`.

### Câu 12: Công thức vùng 1 và vùng 2 ellipse là gì?
**Trả lời:** Sau đổi x: `px += 2*ry²`; nếu `p<0`, `p += ry²+px`, giữ y. Nếu `p>=0`, y--, `py -= 2*rx²`, `p += ry²+px-py` (`main.cpp:463-479`). Vùng 2: trước hết y-- và `py -= 2*rx²`; nếu `p>0`, `p += rx²-py`, giữ x; nếu không, x++, `px += 2*ry²`, `p += rx²-py+px` (`main.cpp:491-531`). `plotEllipse4` tạo 4 điểm đối xứng. **Hàm:** `drawEllipseMidpoint`, `plotEllipse4` — **dòng:** 436-533 — **Ctrl+F:** `// Vung 1`.

### Câu 13: Ellipse suy biến rx=0 hoặc ry=0 thế nào?
**Trả lời:** Nếu cả hai bằng 0, một điểm tâm được vẽ. Nếu rx=0, vẽ đoạn thẳng dọc bằng Bresenham từ `(xc,yc-ry)` tới `(xc,yc+ry)`. Nếu ry=0, vẽ đoạn ngang tương ứng (`main.cpp:444-464`). Khi hai đầu mút ellipse trùng nhau ở `addPoint`, hình bị bỏ vì yêu cầu ellipse suy biến này (`main.cpp:1220-1247`). Đây là edge case rõ. **Hàm:** `drawEllipseMidpoint`, `addPoint` — **dòng:** 444-464, 1220-1247 — **Ctrl+F:** `if (rx == 0 && ry == 0)`.

### Câu 14: Circle/ellipse có phức tạp ra sao và tại sao dùng midpoint?
**Trả lời:** Circle chỉ duyệt x tới y ≈ r, nên O(r), ellipse duyệt hai vùng nên tổng bước O(rx+ry) ở mức hiện thực; mỗi bước là số nguyên O(1) và chỉ gọi bốn điểm đối xứng. Midpoint loại phép làm tròn luỹ thừa/điểm thực, cho đường vững trên lưới pixel. Chưa có thời gian phụ thuộc theta vì không dùng sampling góc. **Hàm:** `drawCircleMidpoint`, `drawEllipseMidpoint` — **dòng:** 404-533 — **Ctrl+F:** `while (x <= y)`.

### Câu 15: Parabol được xây dựng bằng công thức nào?
**Trả lời:** Hai click là đỉnh `(h,k)` và điểm `(px,py)`. Hàm tính `a=(py-k)/(px-h)²`, nhưng nếu dx=0 dùng 0.02f để không chia không (`main.cpp:535-583`). Sau đó kẹp `|a|≥0.0005`, `a∈[-4,4]`, duyệt `xf` từ 0 tới canvasW bước 0.5 và tính `yf=k+a(xf-h)²`. Hai điểm mẫu liên tiếp được nối Bresenham để không hụt đoạn. **Hàm:** `drawParabola` — **dòng:** 535-583 — **Ctrl+F:** `static void drawParabola`.

### Câu 16: Vì sao parabol có reset đoạn và giới hạn y?
**Trả lời:** Khi `yf` thấp hơn -2000 hoặc cao hơn canvasH+2000, hàm đặt `hasPrev=false` và bỏ điểm, tránh các đoạn quá xa kéo lệch hình; khi trở lại vùng hợp lệ lấy điểm đầu làm điểm mới (`main.cpp:561-579`). Vì chỉ lấy một nhánh trên/tất cả xf, một đường dài có thể không nằm trong canvas nhưng phần canvas cần có sẽ được giữ. **Hàm:** `drawParabola`, `drawLineBresenham` — **dòng:** 555-580 — **Ctrl+F:** `hasPrev = false`.

### Câu 17: Hyperbol dùng công thức và ý nghĩa hai click?
**Trả lời:** Click 1 là tâm `(h,k)`, click 2 xác định `a=|px-h|`, `b=|py-k|`; hai giá trị này tối thiểu là 1 (`main.cpp:585-656`). Với x thay đổi, hàm tính `t=(x-h)/a`, `v=t²-1`; nếu v>=0 thì `dy=b*sqrt(v)`, hai y là `k±dy`, theo phương trình `(x-h)²/a²-(y-k)²/b²=1`. Vòng `dir=-1/+1` tạo nhánh trái/phải. **Hàm:** `drawHyperbola` — **dòng:** 585-656 — **Ctrl+F:** `static void drawHyperbola`.

### Câu 18: Hyperbol có những cận và biện pháp tránh đứt đường nào?
**Trả lời:** Với nhánh mỗi nhánh bắt x=h±(a+i), i tới 2*canvasW, nhưng dừng khi ra ngoài canvas. `v<0` bỏ qua vùng không thuộc hyperbol giữa hai đỉnh. Giá trị y chỉ được raster nếu trong khoảng -2000 đến canvasH+2000; có `hasUp/hasDown` riêng, mỗi đoạn nối bằng Bresenham từ điểm trước của nhánh (`main.cpp:609-653`). Khi một nhánh mất chuỗi do ra ngoài, reset chỉ nhánh đó. **Hàm:** `drawHyperbola` — **dòng:** 609-653 — **Ctrl+F:** `for (int dir = -1; dir <= 1`.

### Câu 19: Công thức sin/cos trong Lab1 và tham số hai click?
**Trả lời:** Click 1 là gốc `(x0,y0)`, click 2 xác định biên độ `amp=|py-y0|` và chu kỳ `period=2*|px-x0|` (`main.cpp:658-716`). Công thức là `y=y0+amp*sin(2π(x-x0)/period)` hoặc cos. Cả đường được duyệt x từng pixel từ 0 tới canvasW, nối từng cặp bằng Bresenham. Period tối thiểu 8 và amp kẹp canvasH. **Hàm:** `drawWave` — **dòng:** 658-716 — **Ctrl+F:** `static void drawWave`.

### Câu 20: Bàn phím và chuột tương tác như thế nào?
**Trả lời:** Phím 1–4 đặt `mode=0..3`; phím 5–8 đặt mode cong và `curveType=0..3`; khi đổi lựa chọn, `g_pending.clear()` (`main.cpp:1249-1284`). C=0 xóa hình, Backspace xoá điểm chờ hoặc hình cuối, G đổi lưới, ESC thoát. Chuột trái xử lý nút trước, rồi canvas; chuột phải xóa pending. `motion` đổi tọa độ cửa sổ sang toạ độ canvas. **Hàm:** `keyboard`, `mouse`, `motion`, `addPoint` — **dòng:** 1220-1359 — **Ctrl+F:** `static void keyboard`.

### Câu 21: Quy trình click tạo shape và preview?
**Trả lời:** `addPoint` thêm điểm vào `g_pending`; tới khi đủ hai điểm nó lấy `(p0,p1)`, chọn type hiện tại và đẩy `Shape` vào `g_shapes`, rồi xóa pending (`main.cpp:1220-1247`). Khi chỉ có một pending, `drawPreview` tạo một shape tạm với điểm chuột hiện tại và vẽ màu nhạt (`main.cpp:791-819`). Ellipse trùng tâm bị từ chối. Right click hoặc đổi chế độ xóa pending. **Hàm:** `addPoint`, `drawPreview` — **dòng:** 791-819, 1220-1247 — **Ctrl+F:** `static void addPoint`.

### Câu 22: Trình tự demo và trap quan trọng trước hội đồng?
**Trả lời:** Demo: chọn 1, click hai đầu mút; thử đoạn ngang, dọc, ngược, 45° để chứng minh 8 octant. Chọn 2, click tâm/r; chọn 3 cho ellipse suy biến hoặc thường; chọn 5–8 cho parabol/hyperbol/sin/cos. Cuối dùng Backspace/C/G và resize. Trap hay gặp: không gọi algorithm 8 hàm riêng—Bresenham một hàm duy nhất; circle không dùng sin/cos; ellipse có hai miền; parabol/hyperbol/sin/cos cũng nối Bresenham thay vì dùng primitive cong. Trên source, tất cả sample đều batch và putPixel. **Hàm:** `drawShapeColored`, `drawShapes`, `keyboard`, `mouse` — **dòng:** 724-772, 1220-1359 — **Ctrl+F:** `static void drawShapeColored`.

## Bảng Ctrl+F tra cứu nhanh

| Chủ đề | Tên hàm/symbol | Dòng | Ctrl+F |
|---|---|---:|---|
| Đường thẳng Bresenham | `drawLineBresenham` | 357 | `static void drawLineBresenham` |
| putPixel/batch | `putPixel`, `flushPixels` | 329–353 | `static void putPixel` |
| Circle 8 điểm | `plotCircle8`, `drawCircleMidpoint` | 391–433 | `static void drawCircleMidpoint` |
| Ellipse 2 vùng | `drawEllipseMidpoint` | 444–533 | `static void drawEllipseMidpoint` |
| Parabol | `drawParabola` | 535–583 | `static void drawParabola` |
| Hyperbol | `drawHyperbola` | 585–656 | `static void drawHyperbola` |
| Sin/Cos | `drawWave` | 658–716 | `static void drawWave` |
| Dispatch hình | `drawShapeColored` | 724–770 | `static void drawShapeColored` |
| Preview | `drawPreview` | 791–819 | `static void drawPreview` |
| Click thêm điểm | `addPoint` | 1220–1247 | `static void addPoint` |
| Phím | `keyboard` | 1249–1284 | `static void keyboard` |
| Chuột/motion | `mouse`, `motion` | 1286–1359 | `static void mouse` |
| Main/khởi tạo | `main`, `init` | 1376–1415 | `int main(int argc, char** argv)` |
