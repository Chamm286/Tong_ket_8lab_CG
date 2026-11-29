# VẤN ĐÁP LAB 2 — CẮT ĐOẠN THẲNG VÀ TÔ VỰNG

**Tài liệu:** `Lab2/main.cpp`, `Lab2/input.txt`, FreeGLUT/OpenGL fixed pipeline, C++14.  
**Số câu hỏi — trả lời:** 22.

> Mốc dòng hiện hành: xem [bản đồ source chung](../docs/SOURCE_MAP.md). Các chuỗi Ctrl+F trong
> từng câu là cách tìm ổn định nếu giao diện được cập nhật.

## Mở đầu 40–60 giây

Lab 2 gồm hai phần. Phần cắt đoạn dùng cửa sổ chữ nhật cố định x∈[300,760], y∈[110,560], mô phỏng bằng hai thuật toán: Cohen-Sutherland và binary subdivision. Người dùng click chuột hai lần để chọn đoạn; đoạn gốc màu trắng và đoạn được nhận màu xanh lá. Phần tô có polygon đọc từ `input.txt`, với ba thuật toán: recursive span, iterative boundary stack và scanline. Phím 3/4/5 chọn, click seed, `L` reload file, `R` reset segment/fill, `C` clear fill. Tất cả raster đều CPU; `putPixel`/batch render bằng `glBegin(GL_POINTS)`.

## 22 câu hỏi — câu trả lời oral

### Câu 1: Cấu trúc cửa sổ, hằng số và file main hoạt động thế nào?
**Trả lời:** Cửa sổ là 900×650, panel trái rộng 220 px, canvas bắt đầu x=220; cửa sổ clip là hình chữ nhật `(300,110)-(760,560)` (`Lab2/main.cpp:48-54`). `gPolygon` lưu đỉnh polygon, `gFillPixels` lưu kết quả tô, `gFillGrid` là mảng kích thước W*H với key `y*W+x`; có thêm `gStatus` để hiện trạng thái nạp file (`main.cpp:39-73`). `main` khởi tạo các đường dẫn nhập tương đối executable, khởi tạo FreeGLUT, gọi `loadPolygon("input.txt")` rồi đăng ký callback (`main.cpp:650-667`). **Hàm:** `main`, `initializeExecutableInputPaths`, `loadPolygon`, hằng số — **dòng:** 48-73, 378-460, 650-667 — **Ctrl+F:** `static const int CLIP_X0`.

### Câu 2: `putPixel`, linePoints và rendering điểm hoạt động thế nào?
**Trả lời:** `putPixel` chỉ đẩy điểm vào `gBatch` khi nằm trong 900×650 (`main.cpp:77-80`). `linePoints` là thuật toán Bresenham: `dx=|dx|`, `dy=-|dy|`, `err=dx+dy`, cập nhật trục theo `e2`, đặt điểm qua `putPixel` (`main.cpp:82-102`). `display` gom điểm cửa sổ, polygon và segment rồi gọi `glBegin(GL_POINTS)` để render từng batch; không dùng GL_LINES cho phần raster (`main.cpp:469-582`). **Hàm:** `putPixel`, `linePoints`, `display` — **dòng:** 77-102, 469-582 — **Ctrl+F:** `static void linePoints`.

### Câu 3: Cửa sổ clip nằm, được vẽ và màu nào?
**Trả lời:** Cửa sổ được khởi tạo bằng hằng số `CLIP_X0=300`, `CLIP_Y0=110`, `CLIP_X1=760`, `CLIP_Y1=560` (`main.cpp:51-54`). `display` vẽ bốn cạnh bằng `linePoints`, sau đó render batch màu cam `(1.0,0.55,0.0)` (`main.cpp:477-490`). Bên trái có panel không thuộc canvas tô; `inCanvas` yêu cầu x>=PANEL_W (`main.cpp:211-213`). **Hàm:** `display`, `inCanvas` — **dòng:** 51-54, 211-213, 477-490 — **Ctrl+F:** `CLIP_X0`.

### Câu 4: Ý nghĩa region code Cohen-Sutherland là gì?
**Trả lời:** `regionCode` dùng 4 bit: bit 1 left, 2 right, 4 bottom, 8 top (`main.cpp:104-111`). Tọa độ cạnh nằm trong thì không set bit tương ứng. Điều kiện `(c1|c2)==0` chứng tỏ cả hai trong cửa sổ; `(c1&c2)!=0` chứng tỏ cả hai cùng nằm ngoài một nửa mặt phẳng nên đoạn bị loại. Giao điểm được tính bằng nội suy đường thẳng. **Hàm:** `regionCode`, `cohenSutherland` — **dòng:** 104-111, 113-148 — **Ctrl+F:** `static unsigned char regionCode`.

### Câu 5: Trình tự Cohen-Sutherland trong code?
**Trả lời:** Copy p1/p2 thành tọa độ double `x1,y1,x2,y2`, tính c1/c2 (`main.cpp:113-118`). Vòng lặp: nếu OR=0, làm tròn hai đầu thành Pixel và trả true; nếu AND khác 0 trả false. Nếu không, chọn `out=c1?c1:c2`, cắt lần lượt top/bottom/right/left rồi cập nhật đầu hoặc cuối tương ứng và region code mới (`main.cpp:119-147`). Nó lặp đến khi đoạn được nhận hoặc bị loại. **Hàm:** `cohenSutherland` — **dòng:** 113-148 — **Ctrl+F:** `static bool cohenSutherland`.

### Câu 6: Công thức tọa độ giao điểm Cohen-Sutherland?
**Trả lời:** Với top `y=CLIP_Y1`, code tính `x=x1+(x2-x1)*(y-y1)/(y2-y1)`. Với bottom tương tự y=CLIP_Y0 (`main.cpp:126-129`). Với right `x=CLIP_X1`, `y=y1+(y2-y1)*(x-x1)/(x2-x1)`; left x=CLIP_X0 dùng cùng công thức (`main.cpp:130-133`). Sau nội suy bằng double, đầu/cặp điểm trả về được làm tròn thành Pixel khi hàm nhận đoạn. **Hàm:** `cohenSutherland` — **dòng:** 126-147 — **Ctrl+F:** `double x = 0.0`.

### Câu 7: Trường hợp đoạn nằm hoàn toàn trong, hoàn toàn ngoài và cắt 2 cạnh?
**Trả lời:** Cả đầu đều trong khi `(c1|c2)==0`, hàm làm tròn và trả true. Nếu hai đầu có cùng bit ngoài, AND khác 0 trả false; ví dụ cùng bên trái hoặc cùng phía trên. Khi cắt, hàm thay đầu ngoài bằng giao điểm, cập nhật region code và lặp lại. Một đoạn có thể cần xử lý hai đầu qua các cạnh. **Hàm:** `cohenSutherland`, `regionCode` — **dòng:** 113-148 — **Ctrl+F:** `(c1 | c2) == 0`.

### Câu 8: Đoạn suy biến và chia không trong Cohen-Sutherland?
**Trả lời:** `cohenSutherland` không có nhánh tên riêng zero-length; nếu p1=p2 nằm trong thì OR=0 và trả đoạn trùng làm tròn. Nếu cùng điểm ngoài, c1=c2 khác 0 nên AND khác 0 và đoạn bị loại. Với điểm ngoài/điểm trong, nó chọn out, tính giao cạnh; edge top/bottom/right/left tương ứng được dùng. Không chia zero-length trước khi có cặp cần cắt, vì point trùng trong hoặc ngoài trả ở hai nhánh trên. **Hàm:** `cohenSutherland`, `regionCode` — **dòng:** 113-148 — **Ctrl+F:** `if ((c1 & c2) != 0)`.

### Câu 9: Binary subdivision nhận diện điểm trong cửa sổ thế nào?
**Trả lời:** `binaryVisible(Pixel p)` trả true nếu x∈[300,760] và y∈[110,560] (`main.cpp:150-153`). Đoạn điểm trùng trả trực tiếp kết quả visibility. Thuật toán tham số hóa đoạn `P(t)=P1+t(P2-P1), t∈[0,1]`, rồi tìm khoảng visible ở đầu và cuối bằng 24 lần chia đôi; không dùng region code. **Hàm:** `binaryVisible`, `binaryClip` — **dòng:** 150-197 — **Ctrl+F:** `static bool binaryVisible`.

### Câu 10: Binary tìm điểm “enter” như thế nào?
**Trả lời:** Nếu p1 ngoài, đặt lo=0, hi=1 và 24 lần lấy mid; nếu `binaryVisible(P(mid))` thì hi=mid, ngược lại lo=mid (`main.cpp:162-176`). Sau vòng `enter=hi`. Với dx/dy tính double bằng `P2-P1`, điểm tham số được làm tròn trước kiểm tra. Khoảng tìm ranh giới ngoài→trong có độ phân giải tham số lý thuyết ~1/2²⁴. **Hàm:** `binaryClip` — **dòng:** 155-176 — **Ctrl+F:** `double enter = 0.0`.

### Câu 11: Binary tìm điểm “leave” và giữ segment?
**Trả lời:** Nếu p2 ngoài, đặt lo=0, hi=1, 24 vòng mid; nếu midpoint visible thì lo=mid, nếu không visible thì hi=mid (`main.cpp:178-191`). Sau đó `leave=lo`, tìm transition từ trong sang ngoài. Cuối cùng nếu enter>leave trả false; ngược lại tính q1=P(enter), q2=P(leave) rồi kiểm cả hai visible (`main.cpp:193-197`). **Hàm:** `binaryClip` — **dòng:** 178-197 — **Ctrl+F:** `double leave = 1.0`.

### Câu 12: Binary khác Cohen-Sutherland như thế nào trong implementation này?
**Trả lời:** Cohen dùng region 4 bit và nội suy trực tiếp tới cạnh; binary dùng visibility sampling, tham số hóa và tối đa 24 lần chia đôi cho đầu ngoài. Với endpoint đã visible, enter/leave tương ứng giữ 0/1. Hai thuật toán đều trả đoạn Pixel làm tròn và cùng kết quả theo cửa sổ ở các test hợp lệ. **Hàm:** `cohenSutherland`, `binaryClip` — **dòng:** 113-197 — **Ctrl+F:** `static bool binaryClip`.

### Câu 13: Click chuột clip hoạt động thế nào?
**Trả lời:** `mouse` chuyển toạ độ từ `(x,y GLUT)` sang hệ y tăng lên bằng `py=H-y` (`main.cpp:619-637`). Trong clip mode, nếu chưa có A hoặc B đã có thì click mới đặt A và đặt B=-1; lần hai đặt B=px,py. `display` chọn phương thức theo `gClipMethod`, raster q1-q2 màu xanh lá nếu visible (`main.cpp:529-544`). **Hàm:** `mouse`, `display`, `cohenSutherland`, `binaryClip` — **dòng:** 529-544, 619-637 — **Ctrl+F:** `static void mouse`.

### Câu 14: Làm sao đọc polygon từ input.txt?
**Trả lời:** `loadPolygon("input.txt")` thử lần lượt: `"input.txt"` trong thư mục chạy, `"Lab2\\input.txt"`, `"..\\input.txt"`, rồi các đường dẫn cạnh executable và một thư mục cha executable (`main.cpp:397-410,360-395`). Mỗi candidate mở bằng `ifstream`, đọc n>=3 và đúng n cặp Pixel; khi dữ liệu mở nhưng sai định dạng/n<3, nó đánh dấu invalid và thử candidate kế; chỉ `swap` polygon sau khi toàn bộ dữ liệu hợp lệ (`main.cpp:397-460`). Load thành công tính trung bình đỉnh làm seed, set `gStatus="Polygon loaded"` và rebuild boundary. **Hàm:** `loadPolygon`, `inputBesideExecutable`, `inputAboveExecutableDirectory`, `initializeExecutableInputPaths` — **dòng:** 360-460 — **Ctrl+F:** `static bool loadPolygon`.

### Câu 15: `gFillGrid` và `makeBoundaryGrid` dùng như thế nào?
**Trả lời:** `clearFill` set gFillGrid toàn 0; `makeBoundaryGrid` cũng cấp phát toàn 0 (`main.cpp:206-213,215-228`). Sau đó nối từng cặp polygon, tự đóng bởi `(i+1)%size`, dùng `linePoints`, lấy gBatch và đặt ô boundary=1. Các ô interior/chưa tô là 0, ô đã tô sau boundary fill là 2. `makeBoundaryGrid` cuối clear gBatch. **Hàm:** `clearFill`, `makeBoundaryGrid`, `linePoints` — **dòng:** 206-228 — **Ctrl+F:** `static void makeBoundaryGrid`.

### Câu 16: Recursive span fill hoạt động như thế nào?
**Trả lời:** `recursiveSpanFill(sx,sy,depth)` kiểm tra canvas và ô có phải 0 (`main.cpp:266-271`). Từ seed, quét trái tới khi gặp boundary hoặc PANEL_W, rồi quét phải tới W-1; toàn run được đặt 2 và đẩy vào gFillPixels (`main.cpp:272-280`). Sau đó duyệt hàng trên/dưới; `inRun` phát hiện các run ngang chưa tô và chỉ gọi seed đầu run (`main.cpp:281-296`). Đây là flood-fill theo span, không tô từng pixel bằng 4-neighbor recursion. **Hàm:** `recursiveSpanFill`, `inCanvas` — **dòng:** 266-298 — **Ctrl+F:** `static void recursiveSpanFill`.

### Câu 17: Recursive có fallback depth 128, vì sao an toàn?
**Trả lời:** Hằng `MAX_RECURSION_DEPTH=128`; nếu `depth>=128`, hàm gọi `iterativeSpanFill(sx,sy)` và return thay vì tự gọi tiếp (`main.cpp:266-271`). `iterativeSpanFill` dùng `std::stack<Pixel>`, pop seed, kiểm boundary, quét run và đẩy seed của các run hàng trên/dưới vào stack (`main.cpp:230-264`). Cơ chế này là fallback tránh đệ quy sâu. Ô đã tô=2 ngăn seed push lại vô hạn. **Hàm:** `recursiveSpanFill`, `iterativeSpanFill` — **dòng:** 230-264, 266-298 — **Ctrl+F:** `MAX_RECURSION_DEPTH`.

### Câu 18: Iterative span và iterative 4-neighbor khác nhau ra sao?
**Trả lời:** `iterativeSpanFill` là stack của seed span: scan trái/phải run trên cùng y, đánh dấu run, rồi phát hiện run trên/dưới (`main.cpp:230-264`). `iterativeBoundaryFill` là stack 4-neighbor: pop điểm, nếu interior 0 set 2; đẩy `p±x` và `p±y` (`main.cpp:300-316`). Khi user chọn Boundary stack, `runFill` gọi hàm 4-neighbor này; iterative span chỉ là fallback của recursive span. **Hàm:** `iterativeSpanFill`, `iterativeBoundaryFill`, `runFill` — **dòng:** 230-264, 300-316, 348-357 — **Ctrl+F:** `static void iterativeBoundaryFill`.

### Câu 19: Điều kiện an toàn iterative boundary stack?
**Trả lời:** `inCanvas` chặn ngoài [PANEL_W,W)×[0,H), và ô grid phải đúng 0 mới tô (`main.cpp:211-213,300-316`). Boundary=1, interior đã tô=2, nên các điểm boundary không bị đẩy. Worst case duyệt O(W*H) điểm ô; stack có thể chứa nhiều seed nhưng mỗi ô chỉ đổi từ 0 sang 2 một lần. **Hàm:** `iterativeBoundaryFill`, `inCanvas`, `clearFill` — **dòng:** 206-213, 300-316 — **Ctrl+F:** `std::stack<Pixel> st`.

### Câu 20: Scanline fill tính giao tuyến và tô cặp nào?
**Trả lời:** Lấy ymin/ymax polygon, kẹp vào [0,H-1], duyệt từng y (`main.cpp:318-345`). Với mỗi edge j-i, nếu `(a.y<=y && b.y>y)||(b.y<=y&&a.y>y)`, tính `x=a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y)` làm tròn; thu các xs rồi sort. Tô các cặp liên tiếp `i,i+1` sau khi kẹp x vào [PANEL_W,W-1]. **Hàm:** `scanlineFill` — **dòng:** 318-345 — **Ctrl+F:** `static void scanlineFill`.

### Câu 21: `runFill`, các chế độ và load/reload/reset khác nhau thế nào?
**Trả lời:** `runFill` clear grid, rebuild boundary grid, rồi theo `gFillMethod` gọi span recursive, iterative boundary hoặc scanline (`main.cpp:348-357`). Phím 3/4/5 set mode+method rồi chạy fill; phím L gọi lại `loadPolygon("input.txt")`, C clear fill, R reset segment và fill (`main.cpp:585-616`). Scanline không dùng seed; boundary modes dùng seed. **Hàm:** `runFill`, `keyboard`, `loadPolygon` — **dòng:** 348-357, 397-460, 585-616 — **Ctrl+F:** `static void runFill`.

### Câu 22: Trình tự demo và trap likely trước hội đồng?
**Trả lời:** Demo clip: phím1, click hai điểm trong/ngoài/cùng ngoài, chú ý trắng/xanh lá/cửa sổ cam. Phím2 lặp hai trường hợp tương tự. Demo fill: `L` reload polygon, phím3/4/5, click seed trong polygon. Dùng C chỉ clear kết quả fill; R reset thêm hai endpoint và clear fill. Trap: recursive là span fill có fallback iterative span; Boundary stack phím4 là 4-neighbor stack khác; scanline không lấy seed. `input.txt` nạp candidate theo thư mục hiện tại, `Lab2`, thư mục cha, rồi cạnh executable/cha executable; trạng thái hiện ở panel dưới cùng. **Hàm:** `mouse`, `keyboard`, `runFill`, `loadPolygon` — **dòng:** 397-460, 585-637 — **Ctrl+F:** `L Reload input.txt`.

## Bảng Ctrl+F tra cứu nhanh

| Chủ đề | Tên hàm/symbol | Dòng | Ctrl+F |
|---|---|---:|---|
| Cửa sổ clip | `CLIP_X0...CLIP_Y1` | 48–54 | `static const int CLIP_X0` |
| Pixel/line | `putPixel`, `linePoints` | 77–102 | `static void linePoints` |
| Region code | `regionCode` | 104–111 | `static unsigned char regionCode` |
| Cohen-Sutherland | `cohenSutherland` | 113–148 | `static bool cohenSutherland` |
| Binary visible | `binaryVisible` | 150–153 | `static bool binaryVisible` |
| Binary clip | `binaryClip` | 155–197 | `static bool binaryClip` |
| Clear grid | `clearFill` | 206–209 | `static void clearFill` |
| Canvas check | `inCanvas` | 211–213 | `static bool inCanvas` |
| Boundary grid | `makeBoundaryGrid` | 215–228 | `static void makeBoundaryGrid` |
| Iterative span fallback | `iterativeSpanFill` | 230–264 | `static void iterativeSpanFill` |
| Recursive span/fallback | `recursiveSpanFill` | 266–298 | `MAX_RECURSION_DEPTH` |
| Iterative boundary 4-neighbor | `iterativeBoundaryFill` | 300–316 | `static void iterativeBoundaryFill` |
| Scanline | `scanlineFill` | 318–345 | `static void scanlineFill` |
| Dispatch fill | `runFill` | 348–357 | `static void runFill` |
| Executable-relative input | `inputBesideExecutable`, `inputAboveExecutableDirectory`, `initializeExecutableInputPaths` | 360–395 | `initializeExecutableInputPaths` |
| Load input/status | `loadPolygon` | 397–460 | `static bool loadPolygon` |
| Display/status | `display` | 469–582 | `static void display` |
| Keyboard | `keyboard` | 585–616 | `static void keyboard` |
| Mouse | `mouse` | 619–637 | `static void mouse` |
| Main/load start | `main` | 650–667 | `int main(int argc, char** argv)` |
