export const BARRIERS = [
  { id: 1, name: "Barrier 1", lane: "Ô tô 1" },
  { id: 2, name: "Barrier 2", lane: "Xe máy 1" },
  { id: 3, name: "Barrier 3", lane: "Xe máy 2" },
  { id: 4, name: "Barrier 4", lane: "Dự phòng" },
] as const;

export type BarrierId = (typeof BARRIERS)[number]["id"];
export type Channel = 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8;
export type BarrierState = "IDLE" | "OPENING" | "OPEN" | "CLOSING" | "CLOSED";
export type BarrierAction = "open" | "close";
export type RelayAction = "pulse" | "on" | "off";

export type DeviceStatus = {
  ip: string;
  gateway: string;
  subnet: string;
  uptime_s: number;
  eth_link: boolean;
  tcp_clients: number;
  relays_byte: number;
  reset_reason: string;
} & Record<`di${Channel}`, 0 | 1> &
  Record<`barrier_${BarrierId}_state`, BarrierState> &
  Partial<Record<`barrier_${BarrierId}_name`, string>>; // Rỗng khi chưa đặt, firmware cũ không có

/** Tên người dùng đặt trong Cài đặt, chưa đặt thì dùng tên mặc định. */
export const laneName = (status: DeviceStatus, { id, lane }: (typeof BARRIERS)[number]): string => status[`barrier_${id}_name`] || lane;

export type I2cScan = {
  results: { sda: number; scl: number; devices: string[] }[];
  current_sda: number;
  current_scl: number;
};

export function errorMessage(e: unknown): string {
  if (e instanceof DOMException && e.name === "TimeoutError") return "Hết thời gian chờ thiết bị phản hồi";
  if (e instanceof TypeError) return "Không kết nối được thiết bị";
  return e instanceof Error ? e.message : String(e);
}

const deviceError = (error: string | undefined, httpStatus: number) =>
  error === "eth_link_off" ? "Dây mạng bị ngắt" : `Thiết bị báo lỗi: ${error ?? `HTTP ${httpStatus}`}`;

async function request(path: string, init: RequestInit = {}): Promise<Response> {
  const res = await fetch(path, init);
  if (!res.ok) {
    const body = (await res.json().catch(() => ({}))) as { error?: string };
    throw new Error(deviceError(body.error, res.status));
  }
  return res;
}

const getJSON = async <T,>(path: string, timeoutMs?: number) =>
  (await (await request(path, timeoutMs ? { signal: AbortSignal.timeout(timeoutMs) } : {})).json()) as T;

export async function getStatus(): Promise<DeviceStatus> {
  const status = await getJSON<DeviceStatus>("/api/status", 1800);
  if (!status.eth_link) throw new Error("Dây mạng Ethernet bị ngắt");
  return status;
}

export const sendBarrier = (id: BarrierId, action: BarrierAction) =>
  getJSON<{ result: "ok" | "preempted" | "ignored" | "busy" }>(`/api/barrier?id=${id}&action=${action}`, 2000);

export const sendRelay = (ch: Channel, action: RelayAction, durationMs: number) =>
  getJSON<unknown>(`/api/relay?ch=${ch}&action=${action}&duration=${durationMs}`, 2000);

export const scanI2C = () => getJSON<I2cScan>("/api/i2cscan");
export const getLogs = async () => (await request("/api/logs", { signal: AbortSignal.timeout(5000) })).text();
export const reboot = () => request("/api/reboot", { method: "POST", signal: AbortSignal.timeout(5000) });

/** Tên lưu trên mạch nên máy nào mở trang cũng thấy. Chuẩn NFC để 20 ký tự tiếng Việt vừa giới hạn của firmware. */
export const setBarrierName = (id: BarrierId, name: string) =>
  getJSON<{ status: string }>(`/api/config/setname?${new URLSearchParams({ id: String(id), name: name.normalize("NFC") })}`, 5000);

export const setNetwork = (ip: string, gw: string, sn: string) =>
  getJSON<{ status: string }>(`/api/config/setip?${new URLSearchParams({ ip, gw, sn })}`, 5000);

/** Dùng XMLHttpRequest vì fetch không báo tiến trình tải lên. */
export function uploadFirmware(file: File, onProgress: (percent: number) => void, signal: AbortSignal): Promise<void> {
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    xhr.open("POST", "/api/ota");
    xhr.upload.onprogress = (e) => onProgress(Math.round((e.loaded / e.total) * 100));
    xhr.onload = () => {
      let body: { status?: string; error?: string } = {};
      try {
        body = JSON.parse(xhr.responseText);
      } catch {
        // Phản hồi không phải JSON: báo theo mã HTTP
      }
      if (body.status === "ok") resolve();
      else reject(new Error(deviceError(body.error, xhr.status)));
    };
    xhr.onerror = () => reject(new Error("Mất kết nối khi đang tải lên. Mở log thiết bị để xem nguyên nhân."));
    signal.addEventListener("abort", () => xhr.abort());
    xhr.send(file);
  });
}
