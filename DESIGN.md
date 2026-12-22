# Design System — Liquid Glass & Neutral Zinc Dark Mode

Tài liệu quy chuẩn giao diện cho ứng dụng web/PWA (ưu tiên thiết bị di động, đọc lâu không mỏi mắt, hỗ trợ Light Mode kiểu iOS 26 Liquid Glass và Dark Mode Neutral Zinc kiểu Linear/Vercel).

> **Quy tắc cốt lõi (Do / Don't)**
> - **Do:** Dùng CSS variable token (`bg-card`, `bg-primary`, `text-foreground`, `text-muted-foreground`, `border-border`); nút bấm cao ≥ 44px (`h-11` / `size-11`); ô nhập luôn 16px (`text-base`) để tránh iOS Safari tự zoom.
> - **Do:** Mọi khối tải dữ liệu đều có đủ 3 trạng thái `loading` (`Skeleton` đúng bố cục) / `empty` (`EmptyState`) / `error` (`ErrorState` + nút Thử lại).
> - **Do:** Chỉ dùng **Liquid Glass** cho lớp điều hướng nổi (`.glass-header`, `.glass-dock`, `.glass-sidebar`, `.glass-toolbar`, `.glass-modal`). Nội dung chính luôn nằm trên nền đặc độ tương phản cao.
> - **Don't:** Không dùng nền xanh đen (navy) hoặc gradient xanh loang ở Dark Mode; không dùng `indigo-*`, `rose-*`, mã hex tuỳ ý khi đã có token; không dùng cỡ chữ < 12px (`text-[9-11px]`).
> - **Don't:** Không chồng kính lên kính; không gắn `backdrop-filter` lên từng thẻ trong danh sách cuộn (tối đa ~3 lớp `backdrop-filter` cùng lúc trên mỗi màn để giữ 60fps trên iPhone).
> - **Don't:** Không dùng `alert()` / `confirm()` cho luồng mới; không viết `outline-none` mà thiếu `focus-visible:ring-*`.

---

## 1. Triết lý 2 lớp bề mặt

| Lớp | Thành phần | Chất liệu |
|---|---|---|
| **Nội dung (Content)** | Thẻ (`Card`), danh sách, bảng, biểu mẫu, bài đọc, chi tiết | **Nền đặc**: thẻ trắng `#FFFFFF` có viền mảnh trên nền `#F1F5FB` (Light), hoặc `#141417` viền `white/8%` trên nền `#09090B` (Dark). Tương phản cao, không nhiễu mắt. |
| **Điều hướng nổi (Floating Chrome)** | Thanh trên mobile, floating dock đáy 4–5 tab, sidebar desktop, bottom sheet / modal, thanh công cụ dính (sticky toolbar) | **Liquid Glass**: kính quang học trong mờ làm nhoè nội dung trượt bên dưới (riêng `.glass-sidebar` ở Dark Mode tắt kính, dùng nền phẳng `#0C0C0E` sắc nét). |

**Nguyên tắc thao tác:** Tối giản, ít chữ thừa, **mỗi màn một nút hành động chính** (`bg-primary`), việc chính trên điện thoại làm trong 1–2 chạm.

---

## 2. Hệ màu & Token (Tailwind CSS 3.4)

Dùng biến CSS dạng kênh RGB (`248 250 252`) ánh xạ trong `tailwind.config.ts` với `rgb(var(--token) / <alpha-value>)` và `darkMode: "class"` (`html.dark`).

### 2.1 Light Mode — Clean & Airy

| Vai trò | Giá trị | Token / Class | Ghi chú |
|---|---|---|---|
| Nền trang (Canvas) | `#F1F5FB` + 3 đốm sáng xanh dịu cố định (`body::before`, `z-index: -1`) | `--page-canvas` | Tắt `body::before` khi in (`@media print`) |
| Nền thẻ / Popover | `#FFFFFF` | `bg-card`, `bg-popover` | Luôn kèm `border border-border shadow-sm` |
| Viền thẻ / Đường chia | `#E2E8F0` (`slate-200`) | `border-border`, `divide-border` | |
| Viền ô nhập | `#CBD5E1` (`slate-300`) | `border-input` | Đậm hơn viền thẻ để nhận diện rõ ô nhập |
| Chữ chính | `#0F172A` (`slate-900`) | `text-foreground` | Tương phản ~17.9:1 trên trắng |
| Chữ phụ | `#475569` (`slate-600`) | `text-muted-foreground` | ~7.6:1; dùng được trực tiếp trên `#F1F5FB` |
| Chữ mờ (metadata) | `#64748B` (`slate-500`) | `text-slate-500` | Chỉ dùng trên thẻ trắng `bg-card`, không đặt trực tiếp trên `#F1F5FB` |
| Trang trí / Placeholder | `#94A3B8` (`slate-400`) | `text-slate-400` | Không dùng cho chữ mang thông tin |
| Nền hover / Muted | `#F1F5F9` (`slate-100`) | `bg-muted`, `bg-accent`, `bg-secondary` | |

### 2.2 Dark Mode — Modern Neutral Zinc (Linear / Vercel)

Tuyệt đối **không dùng tông xanh đen (navy)**, tắt hoàn toàn `body::before` (`background-image: none`), phân tầng bằng thang than chì Neutral Zinc thuần:

| Tầng | Hex | Token / Class | Ghi chú |
|---|---|---|---|
| Cấp 0 — Nền trang & ô nhập | `#09090B` (`zinc-950`) | `--background`, `--page-canvas` | Phẳng, sạch, không gradient |
| Cấp 1 — Sidebar desktop | `#0C0C0E` | `.glass-sidebar` (tắt `backdrop-filter`) | Viền phải `1px solid rgba(255,255,255,0.08)` |
| Cấp 1.5 — Surface phụ | `#111113` | `bg-slate-50` ánh xạ trong CSS | |
| Cấp 2 — Thẻ / Modal | `#141417` | `--card`, `--popover` | Viền `dark:border-white/[0.08]`, inset highlight đỉnh `rgba(255,255,255,0.03)` |
| Cấp 3 — Muted | `#18181B` (`zinc-900`) | `--muted` | |
| Cấp 4 — Nút phụ / Hover / Viền | `#27272A` (`zinc-800`) | `--secondary`, `--accent`, `--border` | Hover nhẹ trong suốt dùng `rgba(255,255,255,0.06)` |
| Viền ô nhập | `#2D2D32` / `white/10%` | `--input` / `dark:border-white/[0.1]` | Focus ring `dark:focus-visible:ring-blue-500/30` |
| Chữ chính | `#FAFAFA` (`zinc-50`) | `--foreground` | Tiêu đề dùng `font-semibold tracking-tight` |
| Chữ phụ đọc được | `#A1A1AA` (`zinc-400`) | `--muted-foreground` | Ngưỡng tối thiểu cho mọi chữ đọc được ở Dark Mode |
| Placeholder / Trang trí | `#71717A` / `#52525B` | `zinc-500` / `dark:placeholder:text-zinc-600` | Không dùng cho chữ có nghĩa |

### 2.3 Màu chính (Primary) & Màu ngữ nghĩa (Semantic)

- **Primary:** `#2563EB` (`blue-600`, `--primary`), hover `blue-700`, chữ trắng (`--primary-foreground`). Điểm nhấn tối (ring, icon, chữ link trên nền tối): `#3B82F6` (`--ring`) / `#60A5FA` (`blue-400`). Không tô gradient cho nút chính.
- **Màu ngữ nghĩa (luôn đi kèm icon hoặc chữ, không truyền đạt chỉ bằng màu):**

| Ngữ nghĩa | Light (icon/viền · chữ nhỏ · nền) | Dark (nền mờ · viền · chữ sáng) |
|---|---|---|
| Thành công | `emerald-600` · `text-emerald-700` · `bg-emerald-50 border-emerald-200` | `rgba(16,185,129,0.12)` · `0.28` · `#6EE7B7` |
| Cảnh báo | `amber-600` · `text-amber-700` · `bg-amber-50 border-amber-200` | `rgba(245,158,11,0.12)` · `0.28` · `#FCD34D` |
| Lỗi / Nguy hiểm | `red-600` (`destructive`) · `text-red-700` · `bg-red-50 border-red-200` | `rgba(239,68,68,0.12)` · `0.26` · `#FCA5A5` |
| Thông tin / Đang chọn | `blue-600` · `text-blue-800` · `bg-blue-50 border-blue-200` | `rgba(59,130,246,0.12)` · `0.28` · `#60A5FA` |

> Chữ nhỏ (< 18px) hoặc nút đặc nền xanh lá / vàng cam phải dùng bậc **700** ở Light Mode để đạt chuẩn tương phản ≥ 4.5:1. Lỗi dùng `red-*`, không dùng `rose-*`.

---

## 3. Cơ chế Liquid Glass & Tùy chỉnh độ trong suốt

### 3.1 Thông số kỹ thuật

- Đặt mọi class `.glass-*` trong `@layer components` để Tailwind utility (`bg-*`, `border-*`, `shadow-*`) ghi đè được.
- Luôn khai báo cả `-webkit-backdrop-filter` và `backdrop-filter` (Safari). Không dùng SVG `feDisplacementMap` (Safari iOS không hỗ trợ).
- **Viền specular 2 góc chéo kiểu Apple** dùng pseudo-element `::before` với `padding: 1.25px`, `border-radius: inherit`, `pointer-events: none` và `mask-composite: exclude` (`-webkit-mask-composite: xor`).
- **Fallback bắt buộc** cho `@supports not (backdrop-filter: blur(1px))` và `@media (prefers-reduced-transparency: reduce)`: nền đặc `rgba(255,255,255,0.96)` (Light) / `rgba(20,20,23,0.96)` (Dark).

### 3.2 Thanh kéo độ trong suốt (`glassClarity`: 0–100%, mặc định `80%`)

Cho phép người dùng chọn **Chế độ màu (`system` / `light` / `dark`)** và **Độ trong kính (`45% Mờ nhẹ` / `80% Kiểu iOS` / `96% Siêu trong` hoặc kéo 0–100%)**, lưu `localStorage`, đồng bộ qua `useSyncExternalStore` và cập nhật `<meta name="theme-color">` (`#f1f5fb` ↔ `#09090b`):

```ts
// Công thức tính CSS variables động theo clarity (0..100) và resolvedTheme
const t = clarity / 100;
const blurPx = 16 - 13.5 * t; // 16px (0%) -> 5.2px (80%) -> 2.5px (100%)
// --glass-blur: blurPx | --glass-header-blur: blurPx + 2.5 | --glass-sidebar-blur: blurPx + 4
// Light alpha: top = 0.58 - 0.49*t, mid = 0.38 - 0.36*t, bot = 0.48 - 0.41*t (trắng 255,255,255)
// Dark alpha:  top = 0.72 - 0.50*t, mid = 0.62 - 0.52*t, bot = 0.68 - 0.50*t (zinc 28,28,32 -> 14,14,17 -> 24,24,27)
```

### 3.3 Chống nhấp nháy giao diện khi tải trang (FOUC-free)

Chèn 1 inline `<script>` ngắn ngay trong `<head>` của `index.html` (trước khi React mount) để đọc `localStorage` / `prefers-color-scheme: dark`, gắn ngay class `dark` lên `<html>` và cập nhật `meta[name="theme-color"]`.

---

## 4. Kiểu chữ (Typography)

- **Font:** `Be Vietnam Pro` (tối ưu dấu tiếng Việt), tự host qua `@fontsource/be-vietnam-pro` (import `400.css`, `500.css`, `600.css`, `700.css` trong `main.tsx` — dùng file gộp có `unicode-range`, không dùng CDN hay file tách theo subset).
- **Thang cỡ chữ:**
  - Tiêu đề trang: `text-xl font-bold tracking-tight sm:text-2xl` (20 / 24px)
  - Tiêu đề thẻ/mục: `text-base font-semibold` (16px)
  - Nội dung đọc dài: `text-base leading-relaxed` (16px, line-height 1.625), bọc trong `max-w-3xl mx-auto`
  - UI / Nút: `text-sm` (14px), nút `font-semibold`
  - Nhãn phụ: `text-xs` (12px — **cỡ nhỏ nhất được phép**)
  - Ô nhập / Select / Textarea: **luôn `text-base` (16px)**
- Số liệu, tiền tệ, mã ID, ngày giờ dạng bảng: luôn dùng `tabular-nums`.

---

## 5. Bố cục, Điều hướng & Chuyển động

### 5.1 Responsive & Safe Area

- **Mobile-first** từ `375px` (`sm: 640`, `md: 768`, `lg: 1024`). Khung nội dung `max-w-6xl mx-auto px-3.5 sm:px-6`, chừa đáy `pb-24 lg:pb-8` cho dock mobile.
- **Bo góc nhất quán:** Nút & ô nhập `rounded-xl`, thẻ `rounded-2xl`, modal/sheet `rounded-t-3xl sm:rounded-3xl`, pill/chip/dock `rounded-full`.
- **Safe Area iPhone:** `viewport-fit=cover` + tiện ích `.pt-safe`, `.pb-safe`, `.pb-dock` (`padding-bottom: max(0.5rem, calc(env(safe-area-inset-bottom, 0px) - 1rem))`).

### 5.2 Điều hướng thích ứng

- **Desktop (`lg:` trở lên):** Sidebar trái kiểu Google Classroom:
  - Mặc định thu gọn thành thanh icon `w-[76px]` (`--sidebar-offset: 4.75rem`).
  - Di chuột hoặc focus vào sẽ trượt mở rộng nổi (`w-64`, `z-40`) **không làm giật layout** nhờ một spacer cố định phía sau.
  - Có nút `☰` để ghim mở cố định (`w-64`, lưu `localStorage`).
  - Mục đang chọn dạng pill bo tròn `rounded-full bg-blue-100/90 text-blue-800 dark:bg-blue-500/15 dark:text-blue-300`.
- **Mobile (`< lg`):**
  - Thanh trên sticky `.glass-header` (`z-30`, `.pt-safe`) gọn gàng (logo / ô tìm kiếm nhanh / avatar mở Sheet tài khoản).
  - Dock nổi dưới đáy `.glass-dock` (`z-30`, `rounded-full`, `max-w-md`, 4–5 tab chính). Tab đang chọn dùng `.glass-active-pill`, tab thường dùng `.glass-item`.

### 5.3 Hiệu ứng chuyển trang & Modal

- **Route transition 60fps** (`cubic-bezier(0.22, 1, 0.36, 1)`):
  - Đi sâu vào chi tiết (`forward`): trượt `translate3d(20px, 0, 0) → 0` (200ms).
  - Quay lại (`back` / `POP`): trượt `translate3d(-20px, 0, 0) → 0` (200ms).
  - Đổi tab chính (`tab`): đẩy nhẹ `translate3d(0, 6px, 0) → 0` (160ms).
  - **Quan trọng:** Dùng `animation-fill-mode: backwards` (**không** dùng `both`) để xoá hẳn `transform` sau khi xong, tránh phá vỡ `position: fixed` của thanh công cụ con bên trong trang.
- **Tôn trọng `prefers-reduced-motion: reduce`:** Tắt animation/transition về `0.01ms`.

### 5.4 Thang `z-index`

| Bậc | Class | Thành phần |
|---|---|---|
| `-1` | `z-index: -1` | `body::before` (ánh sáng nền Light Mode) |
| `auto` | mặc định | Nội dung, `Card`, bảng, form |
| `20` | `z-20` | `.glass-toolbar` (thanh công cụ sticky/floating trong trang) |
| `30` | `z-30` | `.glass-header`, `.glass-dock` (mobile) |
| `40` | `z-40` | `.glass-sidebar` (desktop, luôn đè lên toolbar khi hover mở rộng) |
| `50` | `z-50` | `Dialog` / `Sheet` (overlay + content trong Portal) |
| `60` | `z-[60]` | Toast / Thông báo hoàn tác |

---

## 6. Component nền tảng (`src/components/ui/`)

Dùng **Radix UI** + **Tailwind 3.4** + **`lucide-react`** + **`clsx` / `tailwind-merge` v2** + **`class-variance-authority`**:

- **`Button`**: `variant` (`default` | `outline` | `ghost` | `destructive`), `size` (`default`: `h-11 px-4` | `icon`: `size-11`), prop `loading` (khoá bấm đúp + hiện `Loader2` xoay), hỗ trợ `asChild`.
- **`Card`**: `rounded-2xl border border-border bg-card text-card-foreground shadow-sm dark:border-white/[0.08]`.
- **`Input` & `inputClassName`**: cao `h-11`, chữ `text-base`, `rounded-xl`, `dark:bg-[#09090B] dark:border-white/[0.1]`; export thêm `inputClassName` để dùng chung cho `<select>` và `<textarea>`.
- **`Dialog`**: dùng `@radix-ui/react-dialog` với `.glass-modal`. Mobile tự trượt từ đáy như **bottom sheet** (`rounded-t-3xl`, `max-h-[92dvh]`, padding safe-area), từ `sm:` hiện giữa màn (`rounded-3xl`). Luôn có `grid-cols-1` và hook `useReturnFocus` để trả focus khi mở bằng state. Form đang nhập dở chặn chạm nền (`onInteractOutside={(e) => e.preventDefault()}`).
- **`Sheet`**: tấm trượt cạnh (`bottom` | `right` | `left` | `top`) dùng `.glass-modal`.
- **`Skeleton`**, **`EmptyState`** (icon + 1 câu + 1 nút), **`ErrorState`** (`role="alert"` + câu lỗi thân thiện + nút Thử lại).
- **Hook `useAsyncData`**: trả về discriminated union `{ status: "loading" } | { status: "error"; message: string } | { status: "ready"; data: T }`; khi `reload()` đã có dữ liệu thì giữ nguyên UI cũ, không chớp lại Skeleton toàn trang.

---

## 7. Checklist kiểm thử giao diện trước khi hoàn tất

1. Kiểm tra ở khổ **375×812** (mobile) và **≥ 1280px** (desktop), cả **Light Mode** và **Dark Mode**.
2. Kiểm đủ 4 trạng thái: đang tải (`Skeleton`), trống (`EmptyState`), lỗi mạng (`ErrorState`), dữ liệu dài (tên dài, danh sách nhiều mục, không tràn ngang).
3. Kiểm bàn phím: `Tab` đến được mọi nút, thấy rõ focus ring, `Esc` đóng modal và trả focus về nút mở.
4. Rà soát: không có mã hex tuỳ ý thay cho token, không `text-[≤11px]`, không kính trên thẻ nội dung, không `outline-none` thiếu ring.