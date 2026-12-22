import { useEffect, useState, type ReactNode } from "react";

/** Đếm ngược rồi gọi onDone một lần, dùng khi chờ thiết bị khởi động lại. */
export function Countdown({ seconds, onDone, children }: { seconds: number; onDone: () => void; children: (left: number) => ReactNode }) {
  const [left, setLeft] = useState(seconds);
  useEffect(() => {
    if (left <= 0) {
      onDone();
      return;
    }
    const timer = setTimeout(() => setLeft(left - 1), 1000);
    return () => clearTimeout(timer);
  }, [left]);
  return children(left);
}
