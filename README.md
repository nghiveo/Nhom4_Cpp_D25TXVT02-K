# Bài tập lớn C++17 – Topic 3: Interactive Multi-Language Vocabulary System

Bộ khung (skeleton) bài tập lớn cho **Nhóm 4 – D25TXVT02-K** (6 thành viên).

- Repository: https://github.com/nghiveo/Nhom4_Cpp_D25TXVT02-K.git
- Nhánh tích hợp: **`dev`**. Mọi thay đổi vào `dev` qua Pull Request, không push thẳng.
- Tài liệu phân tích & phân công chi tiết (Google Docs): [Phan_cong_cong_viec_Topic3](https://docs.google.com/document/d/1ZBAUTKl1wLrfhxpCzdwUmM7k1zW0DeOY/edit?usp=sharing&ouid=105517373607779040670&rtpof=true&sd=true)

**Bộ khung đã xóa:**
- toàn bộ logic trong các hàm;
- toàn bộ **thuộc tính** (biến thành viên);
- **constructor / destructor** và toán tử copy/move.

Mỗi header có 2 mục `TODO [TVx] (1) THUỘC TÍNH` và `TODO [TVx] (2) CONSTRUCTOR`. Sinh viên phải tự khai báo lại **đúng tên, đúng kiểu, đúng chữ ký** như trong 2 mục đó.
Mỗi file `.cpp` có hướng dẫn ở đầu file và chú thích `TODO [TVx]` trên từng hàm.

**Bộ khung giữ lại** (đây là "hợp đồng" chung của nhóm, **KHÔNG được đổi**):
- tên lớp, tên file và khai báo các hàm thành viên;
- các `enum` dùng chung: `WordSource`, `LookupDirection`, `JsonValue::Type`;
- các hằng số public: `MenuRenderer::INNER_WIDTH`, `MenuRenderer::ITEM_WIDTH`, `GeminiClient::DEFAULT_MODEL`…

## 1. Bảng phân công công việc

| Thành viên | Họ tên | Công việc | Nhánh Git |
|---|---|---|---|
| TV1 | Nguyễn Thanh Nghị | Phân loại từ vựng: lớp `Word` và 3 lớp con `GeneralWord`, `TechnicalTerm`, `Idiom` | `feature/word-model` |
| TV2 | Hải Nam | Tra cứu Anh ↔ Việt, từ đồng nghĩa, lịch sử tra cứu (`DictionaryManager`, `StringUtils`) | `feature/dictionary-lookup` |
| TV3 | Dương Nguyễn Trà My | Lưu / đọc file TXT, CSV, JSON (`StorageHandler`, `FileUtils`, `JsonValue`, `GeminiWordStore`) | `feature/storage` |
| TV4 | Phạm Trọng Nhân | Ôn tập Leitner, bài kiểm tra tự chấm điểm, thống kê (`QuizSession`, `AnalyticsDashboard`) | `feature/study-quiz-analytics` |
| TV5 | Ngọc Nguyễn | Tra từ bằng Gemini AI (`HttpClient`, `GeminiClient`, `GeminiConsoleUI`) | `feature/gemini-ai` |
| TV6 | Lê Nhật | Giao diện menu, nhập liệu, hiển thị tiếng Việt, ghép nối chương trình (`ConsoleUI`, `ConsoleInput`, `MenuRenderer`, `ConsoleEncoding`, `main`) | `feature/console-ui` |

## 2. File mỗi thành viên được phép sửa

Mỗi file chỉ có **1 chủ**. Chỉ chủ file được sửa file đó.

| Thành viên | File được phép sửa |
|---|---|
| TV1 – Nguyễn Thanh Nghị | `include/Word.h`, `src/Word.cpp` |
| TV2 – Hải Nam | `include/DictionaryManager.h`, `src/DictionaryManager.cpp`, `include/StringUtils.h` |
| TV3 – Dương Nguyễn Trà My | `include/StorageHandler.h`, `src/StorageHandler.cpp`, `include/FileUtils.h`, `include/JsonValue.h`, `src/JsonValue.cpp`, `include/GeminiWordStore.h`, `src/GeminiWordStore.cpp` |
| TV4 – Phạm Trọng Nhân | `include/QuizSession.h`, `src/QuizSession.cpp`, `include/AnalyticsDashboard.h`, `src/AnalyticsDashboard.cpp` |
| TV5 – Ngọc Nguyễn | `include/HttpClient.h`, `src/HttpClient.cpp`, `include/GeminiClient.h`, `src/GeminiClient.cpp`, `include/GeminiConsoleUI.h`, `src/GeminiConsoleUI.cpp` |
| TV6 – Lê Nhật | `include/ConsoleUI.h`, `src/ConsoleUI.cpp`, `include/ConsoleInput.h`, `src/ConsoleInput.cpp`, `include/MenuRenderer.h`, `src/MenuRenderer.cpp`, `include/ConsoleEncoding.h`, `src/ConsoleEncoding.cpp`, `src/main.cpp` |
| Không ai sửa (file cố định) | `README.md`, `build.bat`, `.gitignore`, `.gitattributes`, `include/SampleVocabulary.h`, toàn bộ thư mục `data/` |

Không có file nào do 2 người cùng sửa, nên khi merge các Pull Request sẽ không xảy ra conflict.
Nếu phát hiện lỗi trong file của bạn khác, hãy báo chủ file hoặc tạo Issue trên GitHub. **Không** tự sửa.

## 3. Hợp đồng constructor (khai báo đúng chữ ký)

Các thành viên gọi constructor của nhau, nên chữ ký phải đúng **y hệt** bảng dưới.

| Lớp | Chữ ký constructor | Chủ | Được gọi bởi |
|---|---|---|---|
| `Word` | `Word(eng, vie, pron, example, syns = {}, box = 1, correct = 0, attempts = 0);` `virtual ~Word();` | TV1 | 3 lớp con |
| `GeneralWord` | `GeneralWord(eng, vie, pron, example, pos, ant = "", syns = {}, box = 1, correct = 0, attempts = 0);` | TV1 | TV3, TV5, TV6 |
| `TechnicalTerm` | `TechnicalTerm(eng, vie, pron, example, domain, acro = "", syns = {}, box = 1, correct = 0, attempts = 0);` | TV1 | TV3, TV5, TV6 |
| `Idiom` | `Idiom(eng, vie, pron, example, literal, context = "Daily Conversation", syns = {}, box = 1, correct = 0, attempts = 0);` | TV1 | TV3, TV5, TV6 |
| `DictionaryManager` | `DictionaryManager();` `~DictionaryManager();` (copy constructor / `operator=` là `= delete`) | TV2 | TV6 |
| `StorageHandler` | `explicit StorageHandler(const std::string& filePath = "data/vocabulary_db.txt");` | TV3 | TV6 |
| `JsonValue` | `JsonValue();` `JsonValue(bool);` `JsonValue(int);` `JsonValue(long long);` `JsonValue(double);` `JsonValue(const char*);` `JsonValue(const std::string&);` (không dùng `explicit`) | TV3 | TV5 |
| `GeminiWordStore` | `explicit GeminiWordStore(const std::string& path = "data/gemini_words.json");` | TV3 | TV5 |
| `QuizSession` | `explicit QuizSession(DictionaryManager& dict);` | TV4 | TV6 |
| `AnalyticsDashboard` | `explicit AnalyticsDashboard(const DictionaryManager& dict);` | TV4 | TV6 |
| `GeminiConsoleUI` | `GeminiConsoleUI(DictionaryManager& dict, const std::string& configPath = "data/gemini_config.json", const std::string& wordsPath = "data/gemini_words.json");` | TV5 | TV6 |
| `ConsoleUI`, `ConsoleEncoding` | `ConsoleUI();` `ConsoleEncoding();` (`ConsoleEncoding` cấm copy) | TV6 | `main.cpp` |

Các lớp nội bộ (`QuizAnswerRecord`, `HttpResponse`, `HttpClient`, `GeminiLookupResult`, `GeminiClient`) chỉ do chủ của chúng dùng.
Chữ ký đầy đủ (tên tham số, kiểu) và bảng thuộc tính của mọi lớp nằm trong mục TODO của từng header.

## 4. Thứ tự merge vào `dev`

Code gọi constructor của người khác chỉ biên dịch được sau khi constructor đó đã có trên `dev`:

| Đợt | Thành viên | Phụ thuộc (gọi constructor của) |
|---|---|---|
| Đợt 1 | TV1 – Nguyễn Thanh Nghị, TV2 – Hải Nam, TV4 – Phạm Trọng Nhân | Không phụ thuộc ai |
| Đợt 2 | TV3 – Dương Nguyễn Trà My | TV1 |
| Đợt 3 | TV5 – Ngọc Nguyễn | TV1, TV3 |
| Đợt 4 (cuối cùng) | TV6 – Lê Nhật | TV1, TV3, TV4, TV5 |

**Khuyến nghị "PR hợp đồng" ngay tuần 1:**
1. Mỗi người mở 1 Pull Request nhỏ chỉ gồm thuộc tính và constructor/destructor (cả khai báo lẫn định nghĩa).
2. Nhóm merge các PR này theo thứ tự đợt ở trên.
3. Mọi người chạy `git merge origin/dev` vào nhánh của mình.

Từ đó cả nhóm biên dịch được toàn bộ dự án trong lúc viết phần logic, không phải chờ nhau.

## 5. Quy trình Git

```bash
git clone https://github.com/nghiveo/Nhom4_Cpp_D25TXVT02-K.git
cd Nhom4_Cpp_D25TXVT02-K
git checkout dev
git checkout -b feature/<ten-nhanh>      # lấy tên nhánh ở bảng mục 1
# ... chỉ sửa file của mình, commit nhỏ & thường xuyên ...
git add <file của mình>                  # KHÔNG dùng "git add ." để tránh commit nhầm file khác
git commit -m "feat(word): add Word constructor"
git fetch origin
git merge origin/dev                     # cập nhật dev mới nhất trước khi push
git push -u origin feature/<ten-nhanh>   # rồi tạo Pull Request: base = dev
```

- Commit bằng tài khoản GitHub của chính mình (giảng viên chấm theo lịch sử commit cá nhân).
- Không push thẳng lên `main` / `dev`. Mỗi Pull Request cần ít nhất 1 bạn khác review.
- Kiểm tra tab "Files changed" của Pull Request: chỉ được có file mình sở hữu.
- Không commit các file đã có trong `.gitignore`:
  - `*.exe`, `*.o`;
  - `data/gemini_config.json` (chứa API key);
  - `data/backups/`, `data/sources/`, `data/vocabulary_export.csv`;
  - thư mục `scratch/` (nơi viết hàm `main` test riêng);
  - `.vscode/`, `.idea/`.
- Không dùng "Format Document / Reformat Code" của IDE lên file người khác. `.gitattributes` đã chuẩn hóa ký tự xuống dòng (LF).

## 6. Biên dịch & chạy

**Windows:** cần MSYS2 UCRT64, có `g++` trong PATH.

```bat
build.bat
vocab_app.exe
```

**Linux / macOS:**

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/*.cpp -o vocab_app
./vocab_app
```

Muốn dùng tính năng Gemini AI (TV5): sao chép `data/gemini_config.example.json` thành `data/gemini_config.json` rồi điền API key.
Cách khác là đặt biến môi trường `GEMINI_API_KEY`.

Bộ khung **biên dịch được ngay từ đầu**, chỉ có cảnh báo `unused parameter` / `unused function`.
Các dòng `(void)tenThamSo;` chỉ để tắt cảnh báo, hãy **xóa** chúng khi hiện thực hàm.

## 7. Cấu trúc thư mục

```
bai_tap_cpp/
├── README.md                     (cố định)
├── build.bat                     (cố định) biên dịch trên Windows
├── .gitignore                    (cố định)
├── .gitattributes                (cố định) chuẩn hóa xuống dòng
├── include/
│   ├── Word.h                    TV1
│   ├── DictionaryManager.h       TV2
│   ├── StringUtils.h             TV2  (header-only)
│   ├── StorageHandler.h          TV3
│   ├── FileUtils.h               TV3  (header-only)
│   ├── JsonValue.h               TV3
│   ├── GeminiWordStore.h         TV3
│   ├── QuizSession.h             TV4
│   ├── AnalyticsDashboard.h      TV4
│   ├── HttpClient.h              TV5
│   ├── GeminiClient.h            TV5
│   ├── GeminiConsoleUI.h         TV5
│   ├── ConsoleUI.h               TV6
│   ├── ConsoleInput.h            TV6
│   ├── MenuRenderer.h            TV6
│   ├── ConsoleEncoding.h         TV6
│   └── SampleVocabulary.h        (cố định) 60 từ mẫu
├── src/
│   ├── Word.cpp                  TV1
│   ├── DictionaryManager.cpp     TV2
│   ├── StorageHandler.cpp        TV3
│   ├── JsonValue.cpp             TV3
│   ├── GeminiWordStore.cpp       TV3
│   ├── QuizSession.cpp           TV4
│   ├── AnalyticsDashboard.cpp    TV4
│   ├── HttpClient.cpp            TV5
│   ├── GeminiClient.cpp          TV5
│   ├── GeminiConsoleUI.cpp       TV5
│   ├── ConsoleUI.cpp             TV6
│   ├── ConsoleInput.cpp          TV6
│   ├── MenuRenderer.cpp          TV6
│   ├── ConsoleEncoding.cpp       TV6
│   └── main.cpp                  TV6
└── data/                         (cố định)
    ├── vocabulary_db.txt         kho ~100.000 từ (định dạng: xem src/StorageHandler.cpp)
    ├── gemini_words.json         ví dụ file từ Gemini (để TV3 test JSON)
    ├── gemini_config.example.json mẫu cấu hình Gemini (copy thành gemini_config.json)
    ├── github_oxford_pack.txt    dữ liệu nguồn Oxford 3000/5000
    ├── tatoeba_attribution.tsv   ghi công câu ví dụ Tatoeba
    └── DATA_SOURCES.md           nguồn & giấy phép dữ liệu
```
