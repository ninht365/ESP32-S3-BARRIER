import { Monitor, Moon, RectangleHorizontal, Save, Sun, ToggleRight, type LucideIcon } from "lucide-react";
import { useState, type FormEvent } from "react";
import { Countdown } from "@/components/Countdown";
import { Button } from "@/components/ui/button";
import { Card } from "@/components/ui/card";
import { Input } from "@/components/ui/input";
import { Notice } from "@/components/ui/notice";
import { ErrorState, Skeleton } from "@/components/ui/states";
import { useDeviceContext } from "@/hooks/useDevice";
import { BARRIERS, errorMessage, laneName, setBarrierName, setNetwork, type BarrierId, type DeviceStatus } from "@/lib/api";
import { setControlStyle, setTheme, useControlStyle, useTheme } from "@/lib/appearance";
import { cleanIPInput, isUsableGateway, isUsableIP, isValidSubnet } from "@/lib/ip";
import { cn } from "@/lib/utils";

export function SettingsPage() {
  const { state, reload } = useDeviceContext();
  return (
    <div className="space-y-4">
      <h1 className="text-xl font-bold tracking-tight sm:text-2xl">Cài đặt</h1>
      <div className="grid grid-cols-1 items-start gap-4 lg:grid-cols-2">
        <Card className="space-y-4">
          <h2 className="text-base font-semibold">Địa chỉ mạng</h2>
          {state.status === "loading" ? (
            <div className="space-y-4">
              {[1, 2, 3].map((i) => (
                <Skeleton key={i} className="h-[4.5rem]" />
              ))}
            </div>
          ) : state.status === "error" ? (
            <ErrorState message={state.message} onRetry={reload} />
          ) : (
            <NetworkForm initial={state.data} />
          )}
        </Card>
        <div className="grid grid-cols-1 gap-4">
          {state.status === "ready" && <BarrierNamesCard initial={state.data} />}
          <AppearanceCard />
          <Card>
            <h2 className="text-base font-semibold">TCP Push</h2>
            <p className="mt-1 text-sm leading-relaxed text-muted-foreground">
              Kết nối tới{" "}
              <strong className="tabular-nums text-foreground">{state.status === "ready" ? state.data.ip : "--"}:8080</strong> để nhận sự kiện
              JSON, mỗi dòng một sự kiện: connected, barrier_cmd, barrier_state, relay_off.
            </p>
          </Card>
        </div>
      </div>
    </div>
  );
}

type Network = Pick<DeviceStatus, "ip" | "gateway" | "subnet">;
const FIELDS: { name: keyof Network; label: string; valid: (n: Network) => boolean; error: string }[] = [
  { name: "ip", label: "Địa chỉ IP", valid: (n) => isUsableIP(n.ip, n.subnet), error: "IP không dùng được, ví dụ đúng: 192.168.1.200" },
  { name: "gateway", label: "Default gateway", valid: (n) => isUsableGateway(n.gateway, n.ip, n.subnet), error: "Gateway phải hợp lệ và cùng dải mạng với IP" },
  { name: "subnet", label: "Subnet mask", valid: (n) => isValidSubnet(n.subnet), error: "Subnet mask không hợp lệ, ví dụ 255.255.255.0" },
];

function NetworkForm({ initial }: { initial: DeviceStatus }) {
  const { offline, setPaused } = useDeviceContext();
  const [values, setValues] = useState<Network>({ ip: initial.ip, gateway: initial.gateway, subnet: initial.subnet });
  const [status, setStatus] = useState<"editing" | "saving" | "saved">("editing");
  const [error, setError] = useState<string | null>(null);
  const allValid = FIELDS.every((f) => f.valid(values));

  const save = async (e: FormEvent) => {
    e.preventDefault();
    if (!allValid) return;
    setError(null);
    setStatus("saving");
    setPaused(true);
    try {
      await setNetwork(values.ip, values.gateway, values.subnet);
      setStatus("saved");
    } catch (err) {
      setPaused(false);
      setError(errorMessage(err));
      setStatus("editing");
    }
  };

  return (
    <form onSubmit={save} className="space-y-4" noValidate>
      {FIELDS.map(({ name, label, valid, error: hint }) => {
        const invalid = !valid(values);
        return (
          <div key={name}>
            <label htmlFor={name} className="mb-1.5 block text-sm font-medium">
              {label}
            </label>
            <Input
              id={name}
              inputMode="decimal"
              autoComplete="off"
              maxLength={15}
              className="tabular-nums"
              disabled={status !== "editing"}
              value={values[name]}
              aria-invalid={invalid}
              aria-describedby={invalid ? `${name}-error` : undefined}
              onChange={(e) => setValues({ ...values, [name]: cleanIPInput(e.target.value) })}
            />
            {invalid && (
              <p id={`${name}-error`} className="mt-1.5 text-sm text-red-700">
                {hint}
              </p>
            )}
          </div>
        );
      })}
      {error && <Notice kind="error">{error}</Notice>}
      {status === "saved" ? (
        <Notice kind="ok">
          <Countdown seconds={5} onDone={() => location.assign(`http://${values.ip}`)}>
            {(left) => `Đã lưu. Chuyển tới ${values.ip} sau ${left} giây.`}
          </Countdown>
        </Notice>
      ) : (
        <Button type="submit" className="w-full sm:w-auto" disabled={!allValid || offline !== null} loading={status === "saving"}>
          {status !== "saving" && <Save aria-hidden />}
          Lưu và khởi động lại
        </Button>
      )}
    </form>
  );
}

function BarrierNamesCard({ initial }: { initial: DeviceStatus }) {
  const { offline, reload } = useDeviceContext();
  const [saved, setSaved] = useState(() => Object.fromEntries(BARRIERS.map((b) => [b.id, laneName(initial, b)])) as Record<BarrierId, string>);
  const [names, setNames] = useState(saved);
  const [status, setStatus] = useState<"editing" | "saving" | "saved">("editing");
  const [error, setError] = useState<string | null>(null);
  const changed = BARRIERS.filter(({ id }) => names[id].trim() !== saved[id]);

  const save = async (e: FormEvent) => {
    e.preventDefault();
    setError(null);
    setStatus("saving");
    try {
      for (const { id, lane } of changed) {
        const name = names[id].trim();
        await setBarrierName(id, name);
        // Để trống là về tên mặc định
        setSaved((s) => ({ ...s, [id]: name || lane }));
        setNames((s) => ({ ...s, [id]: name || lane }));
      }
      setStatus("saved");
    } catch (err) {
      setError(errorMessage(err));
      setStatus("editing");
    }
    void reload();
  };

  return (
    <Card>
      <form onSubmit={save} className="space-y-4">
        <div>
          <h2 className="text-base font-semibold">Tên barrier</h2>
          <p className="mt-1 text-sm text-muted-foreground">Máy nào mở trang cũng thấy tên này. Để trống để về tên mặc định.</p>
        </div>
        <div className="grid grid-cols-1 gap-4 sm:grid-cols-2">
          {BARRIERS.map(({ id, name, lane }) => (
            <div key={id}>
              <label htmlFor={`name-${id}`} className="mb-1.5 block text-sm font-medium">
                {name}
              </label>
              <Input
                id={`name-${id}`}
                autoComplete="off"
                maxLength={20}
                placeholder={lane}
                disabled={status === "saving"}
                value={names[id]}
                onChange={(e) => {
                  setNames({ ...names, [id]: e.target.value.replace(/["\\]/g, "") });
                  setStatus("editing");
                }}
              />
            </div>
          ))}
        </div>
        {error && <Notice kind="error">{error}</Notice>}
        {status === "saved" && <Notice kind="ok">Đã lưu tên barrier.</Notice>}
        <Button type="submit" variant="outline" className="w-full sm:w-auto" disabled={changed.length === 0 || offline !== null} loading={status === "saving"}>
          {status !== "saving" && <Save aria-hidden />}
          Lưu tên
        </Button>
      </form>
    </Card>
  );
}

const MODES = [
  { mode: "light", label: "Sáng", icon: Sun },
  { mode: "dark", label: "Tối", icon: Moon },
  { mode: "system", label: "Theo máy", icon: Monitor },
] as const;

const CONTROLS = [
  { style: "buttons", label: "Nút Mở / Đóng", icon: RectangleHorizontal },
  { style: "switch", label: "Thanh gạt", icon: ToggleRight },
] as const;

function AppearanceCard() {
  const theme = useTheme();
  const control = useControlStyle();
  return (
    <Card className="space-y-4">
      <h2 className="text-base font-semibold">Giao diện</h2>
      <div role="group" aria-label="Chế độ màu" className="grid grid-cols-3 gap-2">
        {MODES.map(({ mode, label, icon }) => (
          <Choice key={mode} label={label} icon={icon} selected={theme === mode} onSelect={() => setTheme(mode)} />
        ))}
      </div>
      <h3 className="text-sm font-medium">Kiểu điều khiển barrier</h3>
      <div role="group" aria-label="Kiểu điều khiển barrier" className="grid grid-cols-2 gap-2">
        {CONTROLS.map(({ style, label, icon }) => (
          <Choice key={style} label={label} icon={icon} selected={control === style} onSelect={() => setControlStyle(style)} />
        ))}
      </div>
    </Card>
  );
}

function Choice({ label, icon: Icon, selected, onSelect }: { label: string; icon: LucideIcon; selected: boolean; onSelect: () => void }) {
  return (
    <Button
      variant="outline"
      aria-pressed={selected}
      className={cn(
        "h-16 flex-col gap-1 px-2 sm:h-11 sm:flex-row sm:gap-2",
        selected && "border-blue-200 bg-blue-50 text-blue-800 hover:bg-blue-50 dark:border-blue-500/30 dark:hover:bg-blue-500/15",
      )}
      onClick={onSelect}
    >
      <Icon aria-hidden />
      {label}
    </Button>
  );
}
