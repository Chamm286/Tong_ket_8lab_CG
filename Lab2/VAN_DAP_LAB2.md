# VẤN ĐÁP LAB 2 — CẮT ĐOẠN THẲNG VÀ TÔ VỰNG

**Tài liệu:** `Lab2/main.cpp`, `Lab2/input.txt`, FreeGLUT/OpenGL fixed pipeline, C++14.  
**Số câu hỏi — trả lời:** 22.

> Mốc dòng hiện hành: xem [bản đồ source chung](../docs/SOURCE_MAP.md). Các chuỗi Ctrl+F trong
> từng câu là cách tìm ổn định nếu giao diện được cập nhật.

## Mở đầu 40–60 giây

Lab 2 gồm hai phần. Phần cắt đoạn dùng cửa sổ chữ nhật cố định x∈[300,760], y∈[110,560], mô phỏng bằng Cohen-Sutherland và binary subdivision. Phần tô đọc polygon từ `input.txt` và có recursive span, iterative boundary stack, scanline. Khi mở, chương trình trình bày hai hình học trên canvas sáng: vuông–tròn–tam giác và lục giác–tròn–ngôi sao; các vùng được raster hóa bằng cùng hàm scanline CPU dùng cho bài tô. Nhấn `1`/`2` để vào clipping, `3`/`4`/`5` chọn thuật toán tô, `0` trở lại tranh mẫu, `L` reload, `R` reset, `C` clear fill. Tất cả raster đề bài đều do CPU tạo; pixel được hiển thị bằng `glBegin(GL_POINTS)`.

## 22 câu hỏi — câu trả lời oral

### Câu 1: Cấu trúc cửa sổ, hằng số và file main hoạt động thế nào?
**Trả lời:** Cửa sổ logic là 900×650; vùng thuật toán có panel trái rộng 220 px và cửa sổ clip `(300,110)-(760,560)`, còn tranh mẫu ban đầu dùng toàn canvas (`Lab2/main.cpp:48-57`, `640-658`). `gPolygon` lưu polygon từ file, `gFillPixels` lưu kết quả tô, `gFillGrid` dùng khóa `y*W+x`. `main` nạp `input.txt` rồi đăng ký callback; phím `0` bật `gShowcase`, còn phím `1`–`5` chuyển sang workbench thuật toán (`main.cpp:814-857`, `889-916`). **Hàm:** `main`, `loadPolygon`, `drawSubmissionArtwork`, `keyboard` — **Ctrl+F:** `static bool gShowcase`.

### Câu 2: `putPixel`, linePoints và rendering điểm hoạt động thế nào?
**Trả lời:** `putPixel` chỉ đẩy điểm vào `gBatch` khi nằm trong 900×650 (`main.cpp:78-81`). `linePoints` là Bresenham: `dx=|dx|`, `dy=-|dy|`, `err=dx+dy`, cập nhật trục theo `e2` (`main.cpp:83-104`). `display` vẽ các batch bằng `glBegin(GL_POINTS)`; các nét raster bài tập không dùng `GL_LINES` (`main.cpp:640-812`). **Hàm:** `putPixel`, `linePoints`, `display` — **Ctrl+F:** `static void linePoints`.

### Câu 3: Cửa sổ clip nằm, được vẽ và màu nào?
**Trả lời:** Cửa sổ có tọa độ `(300,110)-(760,560)` (`main.cpp:51-57`); trong workbench clipping, `display` vẽ bốn cạnh bằng `linePoints` và tô màu cam. Nó không phủ lên tranh mẫu hoặc chế độ tô. `inCanvas` loại panel trái khi chạy thuật toán tô. **Hàm:** `display`, `inCanvas` — **Ctrl+F:** `// Clipping window, drawn by CPU`.

### Câu 4: Ý nghĩa region code Cohen-Sutherland là gì?
**Trả lời:** `regionCode` dùng 4 bit: bit 1 left, 2 right, 4 bottom, 8 top (`main.cpp:108-115`). Tọa độ cạnh nằm trong thì không set bit tương ứng. Điều kiện `(c1|c2)==0` chứng tỏ cả hai trong cửa sổ; `(c1&c2)!=0` chứng tỏ cả hai cùng nằm ngoài một nửa mặt phẳng nên đoạn bị loại. Giao điểm được tính bằng nội suy đường thẳng. **Hàm:** `regionCode`, `cohenSutherland` — **dòng:** 108-115, 118-153 — **Ctrl+F:** `static unsigned char regionCode`.

### Câu 5: Trình tự Cohen-Sutherland trong code?
**Trả lời:** Copy p1/p2 thành tọa độ double `x1,y1,x2,y2`, tính c1/c2 (`main.cpp:118-123`). Vòng lặp: nếu OR=0, làm tròn hai đầu thành Pixel và trả true; nếu AND khác 0 trả false. Nếu không, chọn `out=c1?c1:c2`, cắt lần lượt top/bottom/right/left rồi cập nhật đầu hoặc cuối tương ứng và region code mới (`main.cpp:124-152`). Nó lặp đến khi đoạn được nhận hoặc bị loại. **Hàm:** `cohenSutherland` — **dòng:** 118-153 — **Ctrl+F:** `static bool cohenSutherland`.

### Câu 6: Công thức tọa độ giao điểm Cohen-Sutherland?
**Trả lời:** Với top `y=CLIP_Y1`, code tính `x=x1+(x2-x1)*(y-y1)/(y2-y1)`. Với bottom tương tự y=CLIP_Y0 (`main.cpp:131-134`). Với right `x=CLIP_X1`, `y=y1+(y2-y1)*(x-x1)/(x2-x1)`; left x=CLIP_X0 dùng cùng công thức (`main.cpp:135-138`). Sau nội suy bằng double, đầu/cặp điểm trả về được làm tròn thành Pixel khi hàm nhận đoạn. **Hàm:** `cohenSutherland` — **dòng:** 131-152 — **Ctrl+F:** `double x = 0.0`.

### Câu 7: Trường hợp đoạn nằm hoàn toàn trong, hoàn toàn ngoài và cắt 2 cạnh?
**Trả lời:** Cả đầu đều trong khi `(c1|c2)==0`, hàm làm tròn và trả true. Nếu hai đầu có cùng bit ngoài, AND khác 0 trả false; ví dụ cùng bên trái hoặc cùng phía trên. Khi cắt, hàm thay đầu ngoài bằng giao điểm, cập nhật region code và lặp lại. Một đoạn có thể cần xử lý hai đầu qua các cạnh. **Hàm:** `cohenSutherland`, `regionCode` — **dòng:** 108-153 — **Ctrl+F:** `(c1 | c2) == 0`.

### Câu 8: Đoạn suy biến và chia không trong Cohen-Sutherland?
**Trả lời:** `cohenSutherland` không có nhánh tên riêng zero-length; nếu p1=p2 nằm trong thì OR=0 và trả đoạn trùng làm tròn. Nếu cùng điểm ngoài, c1=c2 khác 0 nên AND khác 0 và đoạn bị loại. Với điểm ngoài/điểm trong, nó chọn out, tính giao cạnh; edge top/bottom/right/left tương ứng được dùng. Không chia zero-length trước khi có cặp cần cắt, vì point trùng trong hoặc ngoài trả ở hai nhánh trên. **Hàm:** `cohenSutherland`, `regionCode` — **dòng:** 108-153 — **Ctrl+F:** `if ((c1 & c2) != 0)`.

### Câu 9: Binary subdivision nhận diện điểm trong cửa sổ thế nào?
**Trả lời:** `binaryVisible(Pixel p)` trả true nếu x∈[300,760] và y∈[110,560] (`main.cpp:155-158`). Đoạn điểm trùng trả trực tiếp kết quả visibility. Thuật toán tham số hóa đoạn `P(t)=P1+t(P2-P1), t∈[0,1]`, rồi tìm khoảng visible ở đầu và cuối bằng 24 lần chia đôi; không dùng region code. **Hàm:** `binaryVisible`, `binaryClip` — **dòng:** 155-209 — **Ctrl+F:** `static bool binaryVisible`.

### Câu 10: Binary tìm điểm “enter” như thế nào?
**Trả lời:** Nếu p1 ngoài, đặt lo=0, hi=1 và 24 lần lấy mid; nếu `binaryVisible(P(mid))` thì hi=mid, ngược lại lo=mid (`main.cpp:167-181`). Sau vòng `enter=hi`. Với dx/dy tính double bằng `P2-P1`, điểm tham số được làm tròn trước kiểm tra. Khoảng tìm ranh giới ngoài→trong có độ phân giải tham số lý thuyết ~1/2²⁴. **Hàm:** `binaryClip` — **dòng:** 160-209 — **Ctrl+F:** `double enter = 0.0`.

### Câu 11: Binary tìm điểm “leave” và giữ segment?
**Trả lời:** Nếu p2 ngoài, đặt lo=0, hi=1, 24 vòng mid; nếu midpoint visible thì lo=mid, nếu không visible thì hi=mid (`main.cpp:183-196`). Sau đó `leave=lo`, tìm transition từ trong sang ngoài. Cuối cùng nếu enter>leave trả false; ngược lại tính q1=P(enter), q2=P(leave) rồi kiểm cả hai visible (`main.cpp:198-209`). **Hàm:** `binaryClip` — **dòng:** 160-209 — **Ctrl+F:** `double leave = 1.0`.

### Câu 12: Binary khác Cohen-Sutherland như thế nào trong implementation này?
**Trả lời:** Cohen dùng region 4 bit và nội suy trực tiếp tới cạnh; binary dùng visibility sampling, tham số hóa và tối đa 24 lần chia đôi cho đầu ngoài. Với endpoint đã visible, enter/leave tương ứng giữ 0/1. Hai thuật toán đều trả đoạn Pixel làm tròn và cùng kết quả theo cửa sổ ở các test hợp lệ. **Hàm:** `cohenSutherland`, `binaryClip` — **dòng:** 118-209 — **Ctrl+F:** `static bool binaryClip`.

### Câu 13: Click chuột clip hoạt động thế nào?
**Trả lời:** `mouse` chuyển tọa độ GLUT sang hệ y tăng lên bằng `py=H-y`; trong clip mode, click thứ nhất đặt A, click thứ hai đặt B (`main.cpp:858-879`). `display` chọn phương thức theo `gClipMethod`, raster q1-q2 màu xanh lá nếu visible (`main.cpp:779-801`). **Hàm:** `mouse`, `display`, `cohenSutherland`, `binaryClip` — **Ctrl+F:** `static void mouse`.

### Câu 14: Làm sao đọc polygon từ input.txt?
**Trả lời:** `loadPolygon("input.txt")` thử đường dẫn hiện tại, `Lab2\\input.txt`, `..\\input.txt`, rồi cạnh executable và thư mục cha executable. Mỗi candidate mở bằng `ifstream`, đọc n>=3 và đúng n cặp Pixel; chỉ thay `gPolygon` sau khi dữ liệu hợp lệ. Load thành công tính trung bình đỉnh làm seed, rebuild boundary và chạy fill nếu đang ở chế độ fill. **Hàm:** `loadPolygon`, `initializeExecutableInputPaths` — **Ctrl+F:** `static bool loadPolygon`.

### Câu 15: `gFillGrid` và `makeBoundaryGrid` dùng như thế nào?
**Trả lời:** `clearFill` set gFillGrid toàn 0; `makeBoundaryGrid` cũng cấp phát toàn 0 (`main.cpp:211-214,220-234`). Sau đó nối từng cặp polygon, tự đóng bởi `(i+1)%size`, dùng `linePoints`, lấy gBatch và đặt ô boundary=1. Các ô interior/chưa tô là 0, ô đã tô sau boundary fill là 2. `makeBoundaryGrid` cuối clear gBatch. **Hàm:** `clearFill`, `makeBoundaryGrid`, `linePoints` — **dòng:** 211-234 — **Ctrl+F:** `static void makeBoundaryGrid`.

### Câu 16: Recursive span fill hoạt động như thế nào?
**Trả lời:** `recursiveSpanFill(sx,sy,depth)` kiểm tra canvas và ô có phải 0 (`main.cpp:273-281`). Từ seed, quét trái/phải tới boundary hoặc mép vùng; toàn run được đặt 2 và đẩy vào gFillPixels, sau đó duyệt hàng trên/dưới và chỉ đệ quy ở đầu mỗi run chưa tô (`main.cpp:282-306`). Đây là flood-fill theo span, không tô từng pixel bằng 4-neighbor recursion. **Hàm:** `recursiveSpanFill`, `inCanvas` — **dòng:** 273-306 — **Ctrl+F:** `static void recursiveSpanFill`.

### Câu 17: Recursive có fallback depth 128, vì sao an toàn?
**Trả lời:** Hằng `MAX_RECURSION_DEPTH=128`; nếu `depth>=128`, hàm gọi `iterativeSpanFill(sx,sy)` và return thay vì tự gọi tiếp (`main.cpp:273-281`). `iterativeSpanFill` dùng `std::stack<Pixel>`, pop seed, kiểm boundary, quét run và đẩy seed của các run hàng trên/dưới vào stack (`main.cpp:236-271`). Cơ chế này là fallback tránh đệ quy sâu. Ô đã tô=2 ngăn seed push lại vô hạn. **Hàm:** `recursiveSpanFill`, `iterativeSpanFill` — **dòng:** 236-271, 273-306 — **Ctrl+F:** `MAX_RECURSION_DEPTH`.

### Câu 18: Iterative span và iterative 4-neighbor khác nhau ra sao?
**Trả lời:** `iterativeSpanFill` là stack của seed span: scan trái/phải run trên cùng y, đánh dấu run, rồi phát hiện run trên/dưới (`main.cpp:236-271`). `iterativeBoundaryFill` là stack 4-neighbor: pop điểm, nếu interior 0 set 2; đẩy `p±x` và `p±y` (`main.cpp:308-325`). Khi user chọn Boundary stack, `runFill` gọi hàm 4-neighbor này; iterative span chỉ là fallback của recursive span. **Hàm:** `iterativeSpanFill`, `iterativeBoundaryFill`, `runFill` — **Ctrl+F:** `static void iterativeBoundaryFill`.

### Câu 19: Điều kiện an toàn iterative boundary stack?
**Trả lời:** `inCanvas` chặn ngoài [PANEL_W,W)×[0,H), và ô grid phải đúng 0 mới tô (`main.cpp:216-218,308-325`). Boundary=1, interior đã tô=2, nên các điểm boundary không bị đẩy. Worst case duyệt O(W*H) điểm ô; stack có thể chứa nhiều seed nhưng mỗi ô chỉ đổi từ 0 sang 2 một lần. **Hàm:** `iterativeBoundaryFill`, `inCanvas`, `clearFill` — **dòng:** 211-218, 308-325 — **Ctrl+F:** `std::stack<Pixel> st`.

### Câu 20: Scanline fill tính giao tuyến và tô cặp nào?
**Trả lời:** `appendScanlinePolygon` lấy ymin/ymax, kẹp vào biên canvas, rồi xét các cạnh cắt ngang scanline theo quy tắc nửa kín để tránh đếm hai lần đỉnh. Nó tính hoành độ giao, sắp xếp các giao điểm và tô theo từng cặp x sau khi kẹp biên (`main.cpp:327-359`). `scanlineFill` gọi helper này với polygon input và giới hạn canvas workbench (`main.cpp:361-363`); tranh mẫu cũng gọi cùng helper cho từng hình. **Hàm:** `appendScanlinePolygon`, `scanlineFill` — **Ctrl+F:** `static void appendScanlinePolygon`.

### Câu 21: `runFill`, các chế độ và load/reload/reset khác nhau thế nào?
**Trả lời:** `runFill` xóa grid, dựng lại biên, rồi theo `gFillMethod` gọi recursive span, iterative boundary hoặc scanline (`main.cpp:365-376`). Phím `3`/`4`/`5` chọn chế độ rồi chạy fill; `L` reload, `C` clear fill, `R` reset segment và fill, `0` về tranh mẫu (`main.cpp:814-857`). Scanline không dùng seed; boundary modes dùng seed. **Hàm:** `runFill`, `keyboard`, `loadPolygon` — **Ctrl+F:** `static void runFill`.

### Câu 22: Trình tự demo và trap likely trước hội đồng?
**Trả lời:** Demo hình học ban đầu, nhấn `1` rồi click hai đầu để thử clipping; `2` để đổi sang chia nhị phân. Nhấn `3`/`4`/`5` để thử ba thuật toán tô; với boundary fill, click seed bên trong polygon. Dùng `L` reload, `C` clear fill, `R` reset, `0` trở lại tranh mẫu. Trap: recursive là span fill có fallback iterative span; Boundary stack phím4 là 4-neighbor stack khác; scanline không lấy seed. **Hàm:** `mouse`, `keyboard`, `runFill`, `loadPolygon` — **Ctrl+F:** `static void keyboard`.

## Bảng Ctrl+F tra cứu nhanh

| Chủ đề | Tên hàm/symbol | Dòng | Ctrl+F |
|---|---|---:|---|
| Cửa sổ clip | `CLIP_X0...CLIP_Y1` | 48–57 | `static const int CLIP_X0` |
| Pixel/line | `putPixel`, `linePoints` | 78–103 | `static void linePoints` |
| Region code / Cohen | `regionCode`, `cohenSutherland` | 108, 118 | `static bool cohenSutherland` |
| Binary visible / clip | `binaryVisible`, `binaryClip` | 155, 160 | `static bool binaryClip` |
| Clear grid / canvas | `clearFill`, `inCanvas` | 211, 216 | `static void clearFill` |
| Boundary grid | `makeBoundaryGrid` | 220 | `static void makeBoundaryGrid` |
| Iterative span fallback | `iterativeSpanFill` | 236 | `static void iterativeSpanFill` |
| Recursive span/fallback | `recursiveSpanFill` | 273 | `MAX_RECURSION_DEPTH` |
| Iterative boundary 4-neighbor | `iterativeBoundaryFill` | 308 | `static void iterativeBoundaryFill` |
| Scanline helper / dispatch | `appendScanlinePolygon`, `scanlineFill`, `runFill` | 327, 361, 365 | `static void appendScanlinePolygon` |
| Load input/status | `loadPolygon` | 414 | `static bool loadPolygon` |
| Showcase art | `drawSubmissionArtwork` | 585 | `static void drawSubmissionArtwork` |
| Display/status | `display` | 640 | `static void display` |
| Keyboard / mouse / main | `keyboard`, `mouse`, `main` | 814, 858, 889 | `static void keyboard` |
