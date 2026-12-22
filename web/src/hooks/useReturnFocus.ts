import { useLayoutEffect, useRef } from "react";

/** Trả focus về phần tử đang focus lúc mở, cho Dialog mở bằng state (không có Trigger). */
export function useReturnFocus(open: boolean) {
  const opener = useRef<HTMLElement | null>(null);

  useLayoutEffect(() => {
    if (open) opener.current = document.activeElement as HTMLElement | null;
  }, [open]);

  return (event: Event) => {
    event.preventDefault();
    opener.current?.focus();
  };
}
