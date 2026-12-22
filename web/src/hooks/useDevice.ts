import { useCallback, useEffect, useRef, useState } from "react";
import { useOutletContext } from "react-router";
import { BARRIERS, errorMessage, getStatus, sendBarrier, type BarrierAction, type BarrierId } from "@/lib/api";
import { useAsyncData } from "./useAsyncData";

export type LogKind = "ok" | "error" | "info";
export type LogEntry = { id: number; time: string; kind: LogKind; text: string };

const RESULT_TEXT = {
  ok: "đã nhận lệnh",
  preempted: "đã đảo chiều",
  ignored: "bỏ qua vì đang ở đúng trạng thái",
  busy: "đang bận",
};

/** Trạng thái thiết bị dùng chung cho mọi trang. Gọi một lần trong Layout. */
export function useDevice(pollMs: number) {
  const { state, reload, reloadError: offline } = useAsyncData(getStatus);
  const [pending, setPending] = useState<{ id: BarrierId; action: BarrierAction } | null>(null);
  const [paused, setPaused] = useState(false);
  const [events, setEvents] = useState<LogEntry[]>([]);
  const nextId = useRef(0);

  const log = useCallback((kind: LogKind, text: string) => {
    const entry = { id: nextId.current++, time: new Date().toLocaleTimeString("vi-VN"), kind, text };
    setEvents((list) => [entry, ...list].slice(0, 40));
  }, []);

  // Barrier đang chạy thì hỏi dồn hơn để mở khoá nút ngay khi mạch báo xong
  const moving = !offline && state.status === "ready" && BARRIERS.some(({ id }) => /ING$/.test(state.data[`barrier_${id}_state`]));
  const interval = moving ? 500 : pollMs;

  useEffect(() => {
    if (paused) return;
    let timer: number;
    let stopped = false;
    // Hẹn lượt sau khi lượt trước xong để không dồn request lên mạch
    const schedule = () => {
      timer = window.setTimeout(async () => {
        await reload();
        if (!stopped) schedule();
      }, interval);
    };
    schedule();
    return () => {
      stopped = true;
      clearTimeout(timer);
    };
  }, [interval, paused, reload]);

  const wasOffline = useRef(false);
  useEffect(() => {
    const isOffline = offline !== null;
    if (isOffline === wasOffline.current) return;
    wasOffline.current = isOffline;
    if (isOffline) log("error", `Mất kết nối: ${offline}`);
    else log("ok", "Đã khôi phục kết nối");
  }, [offline, log]);

  const command = async (id: BarrierId, action: BarrierAction) => {
    if (pending || offline) return;
    const label = `Barrier ${id}: ${action === "open" ? "MỞ" : "ĐÓNG"}`;
    setPending({ id, action });
    try {
      const { result } = await sendBarrier(id, action);
      log(result === "ok" || result === "preempted" ? "ok" : "info", `${label}, ${RESULT_TEXT[result] ?? result}`);
    } catch (e) {
      log("error", `${label} thất bại. ${errorMessage(e)}`);
    }
    await reload(); // Giữ khoá nút tới khi có trạng thái mới
    setPending(null);
  };

  return { state, reload, offline, pending, events, command, setPaused };
}

export type Device = ReturnType<typeof useDevice>;
export const useDeviceContext = () => useOutletContext<Device>();
