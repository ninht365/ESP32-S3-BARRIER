import { useCallback, useEffect, useRef, useState } from "react";
import { errorMessage } from "@/lib/api";

export type AsyncState<T> =
  | { status: "loading" }
  | { status: "error"; message: string }
  | { status: "ready"; data: T };

/**
 * Tải dữ liệu khi mount. `reload()` giữ nguyên dữ liệu cũ trên màn hình; nếu lần tải lại
 * bị lỗi thì `state` vẫn là "ready" và lỗi nằm ở `reloadError`.
 * `fetcher` phải là hàm có tham chiếu cố định.
 */
export function useAsyncData<T>(fetcher: () => Promise<T>) {
  const [state, setState] = useState<AsyncState<T>>({ status: "loading" });
  const [reloading, setReloading] = useState(false);
  const [reloadError, setReloadError] = useState<string | null>(null);
  const latestRun = useRef(0);

  const reload = useCallback(async () => {
    const run = ++latestRun.current;
    setReloading(true);
    try {
      const data = await fetcher();
      if (run !== latestRun.current) return;
      setState({ status: "ready", data });
      setReloadError(null);
    } catch (e) {
      if (run !== latestRun.current) return;
      const message = errorMessage(e);
      setState((s) => (s.status === "ready" ? s : { status: "error", message }));
      setReloadError(message);
    }
    setReloading(false);
  }, [fetcher]);

  useEffect(() => {
    void reload();
    return () => {
      latestRun.current++; // Bỏ kết quả về sau khi unmount
    };
  }, [reload]);

  return { state, reload, reloading, reloadError };
}
