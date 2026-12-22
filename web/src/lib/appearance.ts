import { useSyncExternalStore } from "react";

export type ThemeMode = "system" | "light" | "dark";
export type ControlStyle = "buttons" | "switch";

const THEME_KEY = "theme"; // index.html đọc cùng khoá này để chống nháy
const CONTROL_KEY = "control";

let current: ThemeMode = "system";
let control: ControlStyle = "buttons";
const listeners = new Set<() => void>();

function apply() {
  const dark = current === "dark" || (current === "system" && matchMedia("(prefers-color-scheme: dark)").matches);
  document.documentElement.classList.toggle("dark", dark);
  document.querySelector('meta[name="theme-color"]')?.setAttribute("content", dark ? "#09090b" : "#f1f5fb");
  listeners.forEach((notify) => notify());
}

function load() {
  current = "system";
  control = "buttons";
  try {
    const saved = localStorage.getItem(THEME_KEY);
    if (saved === "light" || saved === "dark") current = saved;
    if (localStorage.getItem(CONTROL_KEY) === "switch") control = "switch";
  } catch {
    // Trình duyệt chặn localStorage: dùng mặc định
  }
  apply();
}

export function initTheme() {
  load();
  matchMedia("(prefers-color-scheme: dark)").addEventListener("change", apply);
  window.addEventListener("storage", (e) => {
    if (e.key === THEME_KEY || e.key === CONTROL_KEY || e.key === null) load();
  });
}

function save(key: string, value: string) {
  try {
    localStorage.setItem(key, value);
  } catch {
    // Vẫn áp dụng cho phiên hiện tại
  }
  apply();
}

export function setTheme(mode: ThemeMode) {
  current = mode;
  save(THEME_KEY, mode);
}

export function setControlStyle(style: ControlStyle) {
  control = style;
  save(CONTROL_KEY, style);
}

function subscribe(notify: () => void) {
  listeners.add(notify);
  return () => listeners.delete(notify);
}

export const useTheme = () => useSyncExternalStore(subscribe, () => current);
export const useControlStyle = () => useSyncExternalStore(subscribe, () => control);
