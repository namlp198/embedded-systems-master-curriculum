# Handoff (Bàn giao Ngữ cảnh giữa các Phiên & Nhiều Máy)

Thư mục này lưu tóm tắt trạng thái sau mỗi phiên làm việc lớn (đã làm gì, đang dở gì, bước tiếp theo là gì, lệnh cần chạy) để khi chuyển sang máy tính khác chỉ cần `git pull` và đọc tệp handoff mới nhất là có thể tiếp tục ngay.

## Quy ước đặt tên
`YYYY-MM-DD-<chu-de-phien>.md` (ví dụ: `2026-12-19-lessons-p0-p1-p2-upgrade.md`).

## Mẫu bàn giao phiên
```markdown
# Handoff: <Chủ đề phiên làm việc>

- **Ngày:** YYYY-MM-DD
- **Nhánh Git:** `main` / `develop`
- **Trạng thái:** Hoàn tất | Đang dang dở

## 1. Đã hoàn thành
- ...

## 2. Đang dang dở / Chưa làm
- ...

## 3. Bước tiếp theo ưu tiên
- ...

## 4. Lệnh kiểm chứng / tái lập nhanh
- ...
```
