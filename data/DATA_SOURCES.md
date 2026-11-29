# Nguồn dữ liệu từ điển / Dictionary data sources

Danh sách này được tổng hợp bằng **Firecrawl** (tìm kiếm web + đọc trang GitHub API / trang tải về)
vào ngày 16/11/2026. Dung lượng file được kiểm tra bằng HTTP `HEAD` (không tải về).

*Compiled with Firecrawl web search on 2026-11-16. File sizes were checked with HTTP HEAD requests.*

## 1. Đang dùng trong ứng dụng / In use

| Nguồn / Source | Nội dung / Content | Giấy phép / License | Trạng thái / Status |
|---|---|---|---|
| [manhminno/English-Vietnamese-Dictionary](https://github.com/manhminno/English-Vietnamese-Dictionary) | ~109.000 từ Anh–Việt (nền của `vocabulary_db.txt`, 104.218 mục sau khi xử lý) | **Không khai báo giấy phép** (GitHub API trả `license: null`) → theo mặc định tác giả giữ bản quyền; chỉ nên dùng cho học tập, hỏi tác giả trước khi phân phối lại / no license declared | Đã nhập / Imported (`scripts/build_github_dictionary.py`) |
| 130 mục từ tuyển chọn / curated entries | Oxford 3000/5000, thuật ngữ CNTT, thành ngữ — đã thêm dấu tiếng Việt và câu ví dụ song ngữ | Biên soạn cho dự án / project content | Đã có / Included |
| **Google Gemini API** (`generateContent`) | Tra từ khi kho không có, kết quả lưu vào `data/gemini_words.json` | [Điều khoản Gemini API](https://ai.google.dev/gemini-api/terms) | Tích hợp sẵn / Built in (menu [7]) |

## 2. Nguồn mở để làm giàu dữ liệu / Open datasets for enrichment

Script `scripts/enrich_dictionary.py` hỗ trợ sẵn **ipa-dict** (en_US hoặc en_UK) và **Tatoeba**.
Hai nguồn kaikki.org chưa được tích hợp (để dành cho tra Việt → Anh sau này).

| Nguồn / Source | Dùng để / Used for | Dung lượng / Size | Giấy phép / License |
|---|---|---|---|
| [ipa-dict — en_US.txt](https://github.com/open-dict-data/ipa-dict) (`open-dict-data`) | Điền phiên âm IPA cho các mục còn `/.../` (đã chạy 16/11/2026: điền 25.517 / 46.646 mục, còn 21.129) | 3.180.267 bytes (~3,0 MB) | **MIT** (dựa trên cmudict-ipa, MIT) |
| ipa-dict — en_UK.txt | Phiên âm giọng Anh (tùy chọn `--ipa-variant uk`) | 1.684.124 bytes (~1,6 MB) | Phái sinh từ ipacards — **GPL-3.0** |
| [Tatoeba qua ManyThings.org — vie-eng.zip](https://www.manythings.org/anki/) | **12.628** cặp câu Anh–Việt: thay câu ví dụ giả bằng câu thật + bản dịch tiếng Việt (đã chạy 16/11/2026: thay 1.700 câu, còn 90.650 câu giả) | 491.769 bytes (~480 KB), cập nhật 13/02/2026 | **CC BY 2.0 FR** — phải ghi nguồn (script tự ghi `data/tatoeba_attribution.tsv`) |
| [kaikki.org — Vietnamese (Wiktextract)](https://kaikki.org/dictionary/Vietnamese/) | Từ tiếng Việt + nghĩa tiếng Anh (62.555 nghĩa) — phù hợp tra **Việt → Anh** | `kaikki.org-dictionary-Vietnamese.jsonl` 83.424.329 bytes (~80 MB) | Nội dung Wiktionary: **CC BY-SA** / GFDL |
| [kaikki.org — raw data](https://kaikki.org/dictionary/rawdata.html) | Bản trích xuất Wiktionary tiếng Việt `vi-extract.jsonl` | 273,1 MB (gz 32,8 MB) | CC BY-SA / GFDL |

### Nguồn tham khảo khác / Other references found

- [OVDP — Open Vietnamese Dictionary Project](https://sourceforge.net/projects/ovdp/) — từ điển Anh–Việt định dạng Babylon (`anhviet.bgl`).
- [Từ điển của Hồ Ngọc Đức (Free Vietnamese Dictionary Project)](https://www.informatik.uni-leipzig.de/~duc/Dict/) — bộ dữ liệu kinh điển; bài viết lưu trữ: [everyhue.me](https://everyhue.me/posts/preservering-ho-ngoc-duc-vietnamese-dictionary-dataset/).
- [yenthanh132/avdict-database-sqlite-converter](https://github.com/yenthanh132/avdict-database-sqlite-converter) — chuyển cơ sở dữ liệu AVDict sang SQLite.
- [vndee/awsome-vietnamese-nlp](https://github.com/vndee/awsome-vietnamese-nlp) (tên kho viết đúng như vậy) — danh sách tài nguyên NLP tiếng Việt.

## 3. Cách làm giàu dữ liệu / How to enrich

```bash
# Tải ipa-dict (MIT) + Tatoeba (CC BY) về data/sources/ rồi cập nhật kho (có sao lưu tự động)
python scripts/enrich_dictionary.py --download

# Chỉ xem thống kê, không ghi file / statistics only
python scripts/enrich_dictionary.py --dry-run
```

Script chỉ điền vào chỗ còn thiếu (phiên âm `/.../`, câu ví dụ giả), **không** sửa dữ liệu thật
và giữ nguyên tiến độ Leitner. Bản sao lưu nằm ở `data/backups/`.

## 4. Định dạng / Formats

- `vocabulary_db.txt` (UTF-8): `TYPE|English|Vietnamese|Pronunciation|Example|Synonyms(;)|LeitnerBox|Correct|Attempts|Extra1|Extra2|ExampleVi`
  - cột 12 `ExampleVi` là tùy chọn — file 11 cột cũ vẫn đọc được.
- `gemini_words.json` (UTF-8): danh sách `words` (mỗi từ kèm tiến độ Leitner và thông tin tra cứu `lookup`)
  và bảng `aliases` (từ khóa đã tra → từ tiếng Anh tương ứng).
