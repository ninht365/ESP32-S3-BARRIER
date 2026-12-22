import { CircleHelp, LoaderCircle, Lock, LockOpen, ScrollText, type LucideIcon } from "lucide-react";
import { BarrierArm } from "@/components/BarrierArm";
import { BarrierSwitch } from "@/components/BarrierSwitch";
import { Button } from "@/components/ui/button";
import { Card } from "@/components/ui/card";
import { Notice } from "@/components/ui/notice";
import { EmptyState, ErrorState, Skeleton } from "@/components/ui/states";
import { useDeviceContext, type LogKind } from "@/hooks/useDevice";
import { BARRIERS, laneName, type BarrierState } from "@/lib/api";
import { useControlStyle } from "@/lib/appearance";
import { cn, formatUptime } from "@/lib/utils";

const NEUTRAL = "border-border bg-muted text-muted-foreground";
const MOVING = "border-amber-200 bg-amber-50 text-amber-700";
const STATES: Record<BarrierState | "UNKNOWN", { label: string; icon: LucideIcon; className: string }> = {
  IDLE: { label: "Chờ lệnh", icon: CircleHelp, className: NEUTRAL },
  OPENING: { label: "Đang mở", icon: LoaderCircle, className: MOVING },
  OPEN: { label: "Đã mở", icon: LockOpen, className: "border-emerald-200 bg-emerald-50 text-emerald-700" },
  CLOSING: { label: "Đang đóng", icon: LoaderCircle, className: MOVING },
  CLOSED: { label: "Đã đóng", icon: Lock, className: "border-red-200 bg-red-50 text-red-700" },
  UNKNOWN: { label: "Không rõ", icon: CircleHelp, className: NEUTRAL },
};

const LOG_COLORS: Record<LogKind, string> = { ok: "text-emerald-700", error: "text-red-700", info: "text-foreground" };

export function ControlPage() {
  const device = useDeviceContext();
  const { state, offline } = device;

  return (
    <div className="space-y-4">
      <div>
        <h1 className="text-xl font-bold tracking-tight sm:text-2xl">Điều khiển</h1>
        <p className="mt-1 min-h-5 text-sm tabular-nums text-muted-foreground">
          {state.status === "ready" &&
            `${state.data.ip} · Hoạt động ${formatUptime(state.data.uptime_s)} · ${state.data.tcp_clients} TCP client`}
        </p>
      </div>

      {state.status === "ready" && offline && <Notice kind="error">Mất kết nối, đã khoá toàn bộ thao tác. {offline}.</Notice>}

      {state.status === "error" ? (
        <Card>
          <ErrorState message={state.message} onRetry={device.reload} />
        </Card>
      ) : (
        <div className="grid grid-cols-1 gap-3 sm:grid-cols-2 sm:gap-4 xl:grid-cols-4">
          {BARRIERS.map((barrier) =>
            state.status === "ready" ? (
              <BarrierCard key={barrier.id} barrier={barrier} lane={laneName(state.data, barrier)} state={state.data[`barrier_${barrier.id}_state`]} />
            ) : (
              <Card key={barrier.id} className="space-y-4">
                <Skeleton className="h-11 sm:h-14 xl:h-44" />
                <Skeleton className="h-11" />
              </Card>
            ),
          )}
        </div>
      )}
      <EventLog />
    </div>
  );
}

function BarrierCard({ barrier, lane, state }: { barrier: (typeof BARRIERS)[number]; lane: string; state: BarrierState }) {
  const { pending, offline, command } = useDeviceContext();
  const controlStyle = useControlStyle();
  const { label, icon: StateIcon, className } = STATES[offline ? "UNKNOWN" : state] ?? STATES.UNKNOWN;
  // Đang chạy thì khoá cả hai nút để chống dội phím (AGENTS.md mục 3.1)
  const moving = !offline && (state === "OPENING" || state === "CLOSING");
  const locked = moving || pending !== null || offline !== null;
  const isPending = (action: "open" | "close") => pending?.id === barrier.id && pending.action === action;

  return (
    <Card aria-label={`${barrier.name}, ${lane}`} className="flex flex-col gap-4">
      {/* grow: tên dài xuống dòng thì nút của các thẻ cùng hàng vẫn thẳng nhau */}
      <div className="flex grow items-center gap-3 xl:flex-wrap xl:content-start">
        <BarrierArm lane={lane} state={state} className={cn("h-11 w-16 shrink-0 transition-opacity sm:h-14 sm:w-20 xl:h-32 xl:w-full", offline && "opacity-40")} />
        <div className="min-w-0 flex-1">
          <h2 className="truncate text-base font-semibold">{barrier.name}</h2>
          <p className="text-sm text-muted-foreground [overflow-wrap:anywhere]">{lane}</p>
        </div>
        <span role="status" className={cn("inline-flex shrink-0 items-center gap-1.5 rounded-full border px-2.5 py-1.5 text-xs font-semibold transition-colors duration-300", className)}>
          <StateIcon className={cn("size-4", moving && "animate-spin")} aria-hidden />
          {label}
        </span>
      </div>
      {controlStyle === "switch" ? (
        <BarrierSwitch
          label={`Mở ${barrier.name}`}
          // Gạt ngay khi bấm, không đợi mạch trả lời; lệnh lỗi thì tự gạt về
          on={isPending("open") || (!isPending("close") && (state === "IDLE" ? null : state === "OPEN" || state === "OPENING"))}
          busy={moving || isPending("open") || isPending("close")}
          disabled={locked}
          onChange={(open) => command(barrier.id, open ? "open" : "close")}
        />
      ) : (
        <div className="grid grid-cols-2 gap-3">
          <Button disabled={locked || state === "OPEN"} loading={isPending("open")} onClick={() => command(barrier.id, "open")}>
            {!isPending("open") && <LockOpen aria-hidden />}
            Mở
          </Button>
          <Button variant="outline" disabled={locked || state === "CLOSED"} loading={isPending("close")} onClick={() => command(barrier.id, "close")}>
            {!isPending("close") && <Lock aria-hidden />}
            Đóng
          </Button>
        </div>
      )}
    </Card>
  );
}

function EventLog() {
  const { events } = useDeviceContext();
  return (
    <Card>
      <h2 className="text-base font-semibold">Nhật ký thao tác</h2>
      {events.length === 0 ? (
        <EmptyState icon={ScrollText} text="Chưa có thao tác nào trong phiên này." />
      ) : (
        <ul tabIndex={0} aria-label="Nhật ký thao tác" className="mt-2 max-h-80 divide-y divide-border overflow-y-auto rounded-xl focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring">
          {events.map((entry) => (
            <li key={entry.id} className="log-enter flex gap-3 py-2.5 text-sm">
              <time className="shrink-0 tabular-nums text-muted-foreground">{entry.time}</time>
              <span className={cn("min-w-0 [overflow-wrap:anywhere]", LOG_COLORS[entry.kind])}>{entry.text}</span>
            </li>
          ))}
        </ul>
      )}
    </Card>
  );
}
