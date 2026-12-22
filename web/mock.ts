import type { Plugin } from "vite";

type State = "IDLE" | "OPENING" | "OPEN" | "CLOSING" | "CLOSED";

/**
 * Giả lập API của mạch cho `npm run dev`. Đổi kịch bản khi đang chạy:
 *   /__mock?offline=1   ngắt kết nối      /__mock?delay=3000   phản hồi chậm
 *   /__mock?move=2000   như khi không đấu DI: 2 giây báo xong, đã mở 3 giây thì về IDLE (mặc định 4 giây, có DI)
 *   /__mock?empty=1     log và I2C trống  /__mock?otaFail=1    OTA thất bại
 *   /__mock?relayFail=1 không điều khiển được relay
 */
export function mockDevice(): Plugin {
  const states: State[] = ["CLOSED", "OPEN", "IDLE", "IDLE"];
  const names = ["", "", "", ""];
  const logs = ["0.512s === ESP32-S3 BARRIER SYSTEM (4 Barrier) ===", "0.514s [BOOT] Ly do reset: POWERON"];
  const started = Date.now();
  let scenario = new URLSearchParams();
  let relays = 0;

  const pulse = (ch: number, ms: number) => {
    relays |= 1 << (ch - 1);
    setTimeout(() => (relays &= ~(1 << (ch - 1))), ms);
  };

  return {
    name: "mock-device",
    configureServer(server) {
      server.middlewares.use(async (req, res, next) => {
        const url = new URL(req.url ?? "/", "http://mock");
        const q = url.searchParams;
        const send = (body: unknown, code = 200) => {
          res.statusCode = code;
          res.setHeader("Content-Type", "application/json");
          res.end(typeof body === "string" ? body : JSON.stringify(body));
        };
        if (url.pathname === "/__mock") {
          scenario = q;
          return send(Object.fromEntries(q));
        }
        if (!url.pathname.startsWith("/api/")) return next();
        if (scenario.has("offline")) return void req.socket.destroy();
        await new Promise((r) => setTimeout(r, Number(scenario.get("delay") ?? 60)));

        if (url.pathname !== "/api/status") logs.push(`${((Date.now() - started) / 1000).toFixed(3)}s [HTTP] ${req.method} ${req.url} HTTP/1.1`);
        if (scenario.has("relayFail") && /^\/api\/(barrier|relay)$/.test(url.pathname)) return send({ result: "error", error: "Khong dieu khien duoc relay (loi I2C)" }, 503);
        switch (url.pathname) {
          case "/api/status":
            return send({
              status: "online", ip: "192.168.1.200", gateway: "192.168.1.1", subnet: "255.255.255.0",
              uptime_s: 93784 + Math.floor((Date.now() - started) / 1000), eth_link: true, tcp_clients: 1, relays_byte: relays,
              ...Object.fromEntries(states.flatMap((s, i) => [[`di${i * 2 + 1}`, +(s === "CLOSED")], [`di${i * 2 + 2}`, +(s === "OPEN")]])),
              ...Object.fromEntries(states.map((s, i) => [`barrier_${i + 1}_state`, s])),
              ...Object.fromEntries(names.map((n, i) => [`barrier_${i + 1}_name`, n])),
              reset_reason: "POWERON",
            });
          case "/api/barrier": {
            const i = Number(q.get("id")) - 1;
            const opening = q.get("action") === "open";
            pulse(i * 2 + (opening ? 1 : 2), 400);
            states[i] = opening ? "OPENING" : "CLOSING";
            const move = scenario.get("move");
            setTimeout(() => (states[i] = opening ? "OPEN" : "CLOSED"), Number(move ?? 4000));
            if (move && opening) setTimeout(() => states[i] === "OPEN" && (states[i] = "IDLE"), Number(move) + 3000);
            return send({ result: "ok" });
          }
          case "/api/config/setname":
            names[Number(q.get("id")) - 1] = q.get("name") ?? "";
            return send({ status: "ok" });
          case "/api/relay": {
            const ch = Number(q.get("ch"));
            if (q.get("action") !== "off") relays &= ~(1 << ((ch - 1) ^ 1)); // Interlock như mạch thật
            if (q.get("action") === "on") relays |= 1 << (ch - 1);
            else if (q.get("action") === "off") relays &= ~(1 << (ch - 1));
            else pulse(ch, Number(q.get("duration")));
            return send({ status: "success" });
          }
          case "/api/i2cscan":
            return send({ results: scenario.has("empty") ? [] : [{ sda: 42, scl: 41, devices: ["0x20", "0x51"] }], current_sda: 42, current_scl: 41 });
          case "/api/logs":
            return send(scenario.has("empty") ? "" : logs.join("\n"));
          case "/api/ota":
            for await (const _ of req);
            return scenario.has("otaFail") ? send({ status: "error", error: "Could Not Activate The Firmware" }, 500) : send({ status: "ok" });
          default:
            return send({ status: "ok" });
        }
      });
    },
  };
}
