import { useState } from "react";
import { Button } from "@/components/ui/button";
import { Card } from "@/components/ui/card";
import { Notice } from "@/components/ui/notice";
import { ErrorState, Skeleton } from "@/components/ui/states";
import { Switch } from "@/components/ui/switch";
import { useAsyncData } from "@/hooks/useAsyncData";
import { useDeviceContext } from "@/hooks/useDevice";
import { BARRIERS, errorMessage, laneName, scanI2C, sendRelay, type Channel, type RelayAction } from "@/lib/api";
import { cn } from "@/lib/utils";

export function HardwarePage() {
  const { state, offline, reload } = useDeviceContext();
  return (
    <div className="space-y-4">
      <div>
        <h1 className="text-xl font-bold tracking-tight sm:text-2xl">Phần cứng</h1>
        <p className="mt-1 min-h-5 text-sm tabular-nums text-muted-foreground">
          {state.status === "ready" && `Relay và ngõ vào của mạch ${state.data.ip}`}
        </p>
      </div>
      {state.status === "ready" && offline && <Notice kind="error">Mất kết nối, đã khoá toàn bộ thao tác. {offline}.</Notice>}
      {state.status === "error" ? (
        <Card>
          <ErrorState message={state.message} onRetry={reload} />
        </Card>
      ) : (
        <>
          <ChannelCard />
          <I2cCard />
        </>
      )}
    </div>
  );
}

/** Xanh dương là thao tác, xanh lá là đang có điện / có tín hiệu, còn lại để trung tính. */
function ChannelCard() {
  const { state, offline, reload } = useDeviceContext();
  const [duration, setDuration] = useState(400);
  const [error, setError] = useState<string | null>(null);

  const send = async (ch: Channel, action: RelayAction) => {
    setError(null);
    try {
      await sendRelay(ch, action, duration);
    } catch (e) {
      setError(`CH${ch}: ${errorMessage(e)}`);
    }
    void reload();
  };

  return (
    <Card>
      <div className="flex flex-wrap items-center justify-between gap-x-6">
        <h2 className="text-base font-semibold">Relay và ngõ vào</h2>
        <label className="flex w-full items-center gap-3 text-sm sm:w-auto">
          <span className="shrink-0 text-muted-foreground">Độ dài xung</span>
          <input
            type="range"
            min={100}
            max={2000}
            step={100}
            value={duration}
            onChange={(e) => setDuration(Number(e.target.value))}
            className="h-11 min-w-0 flex-1 accent-primary dark:accent-blue-400 sm:w-48"
          />
          <span className="w-16 shrink-0 text-right font-semibold tabular-nums">{duration} ms</span>
        </label>
      </div>
      {error && <Notice kind="error">{error}</Notice>}

      <ul className="mt-2 divide-y divide-border border-t border-border">
        {BARRIERS.map((barrier) => {
          const { id, name } = barrier;
          if (state.status !== "ready") {
            return (
              <li key={id} className="py-4">
                <Skeleton className="h-44 sm:h-28 xl:h-11" />
              </li>
            );
          }
          // Mỗi barrier dùng 2 kênh liền nhau: lẻ là mở, chẵn là đóng (include/config.h)
          const odd = (id * 2 - 1) as Channel;
          const even = (id * 2) as Channel;
          return (
            <li key={id} className="grid grid-cols-2 items-center gap-x-6 gap-y-3 py-4 xl:grid-cols-[6.5rem_1fr_1fr_8.5rem_8.5rem]">
              <div className="col-span-2 xl:col-span-1">
                <h3 className="text-sm font-semibold">{name}</h3>
                <p className="text-sm text-muted-foreground [overflow-wrap:anywhere]">{laneName(state.data, barrier)}</p>
              </div>
              {([[odd, "Relay mở"], [even, "Relay đóng"]] as const).map(([ch, label]) => {
                const on = ((state.data.relays_byte >> (ch - 1)) & 1) === 1;
                return (
                  <div key={ch} className="col-span-2 flex items-center gap-3 sm:col-span-1">
                    <PinLabel pin={`CH${ch}`} label={label} className="grow sm:w-[4.5rem] sm:grow-0" />
                    <Switch label={`CH${ch} ${label}`} checked={on} disabled={offline !== null} onChange={(next) => send(ch, next ? "on" : "off")} />
                    <Button disabled={offline !== null} onClick={() => send(ch, "pulse")}>
                      <span className="sr-only">CH{ch} </span>
                      Xung
                    </Button>
                  </div>
                );
              })}
              {([[odd, "Chạy/Đóng"], [even, "Mở hoàn toàn"]] as const).map(([di, label]) => {
                const on = state.data[`di${di}`] === 1;
                return (
                  <div key={di} className="flex items-center gap-3">
                    <strong
                      className={cn(
                        "flex size-8 shrink-0 items-center justify-center rounded-lg text-sm font-bold tabular-nums transition-colors",
                        on ? "bg-emerald-700 text-white" : "bg-secondary text-muted-foreground",
                      )}
                    >
                      {on ? 1 : 0}
                    </strong>
                    <PinLabel pin={`DI${di}`} label={label} />
                  </div>
                );
              })}
            </li>
          );
        })}
      </ul>
    </Card>
  );
}

function PinLabel({ pin, label, className }: { pin: string; label: string; className?: string }) {
  return (
    <div className={cn("min-w-0", className)}>
      <p className="text-sm font-semibold tabular-nums">{pin}</p>
      <p className="whitespace-nowrap text-xs text-muted-foreground">{label}</p>
    </div>
  );
}

function I2cCard() {
  const [started, setStarted] = useState(false);
  return (
    <Card>
      {started ? (
        <I2cResult />
      ) : (
        <div className="flex items-center justify-between gap-4">
          <I2cTitle text="Tìm chip điều khiển relay trên mạch." />
          <Button onClick={() => setStarted(true)}>Bắt đầu quét</Button>
        </div>
      )}
    </Card>
  );
}

function I2cTitle({ text }: { text: string }) {
  return (
    <div className="min-w-0">
      <h2 className="text-base font-semibold">Quét I2C</h2>
      <p className="text-sm tabular-nums text-muted-foreground">{text}</p>
    </div>
  );
}

function I2cResult() {
  const { state, reload, reloading, reloadError } = useAsyncData(scanI2C);
  if (state.status === "loading") return <Skeleton className="h-24" />;
  if (state.status === "error") return <ErrorState message={state.message} onRetry={reload} retrying={reloading} />;

  const { results, current_sda, current_scl } = state.data;
  return (
    <div className="space-y-3">
      <div className="flex items-center justify-between gap-4">
        <I2cTitle text={`Đang dùng SDA ${current_sda}, SCL ${current_scl}`} />
        <Button onClick={reload} loading={reloading}>
          Quét lại
        </Button>
      </div>
      {reloadError && <Notice kind="error">{reloadError}</Notice>}
      {results.length === 0 ? (
        <Notice kind="error">Không tìm thấy thiết bị I2C. Kiểm tra dây SDA/SCL và nguồn cấp.</Notice>
      ) : (
        <ul className="divide-y divide-border border-t border-border text-sm tabular-nums">
          {results.flatMap((r) =>
            r.devices.map((address) => (
              <li key={`${r.sda}-${r.scl}-${address}`} className="flex gap-4 py-2.5">
                <strong className="w-12 font-semibold">{address}</strong>
                <span className="grow">{address === "0x20" && "TCA9554, điều khiển 8 relay"}</span>
                <span className="text-muted-foreground">
                  SDA {r.sda}, SCL {r.scl}
                </span>
              </li>
            )),
          )}
        </ul>
      )}
    </div>
  );
}
