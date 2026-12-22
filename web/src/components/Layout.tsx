import { Construction, Cpu, HardDriveUpload, Menu, Settings, Wifi, WifiOff } from "lucide-react";
import { useEffect, useState, type ReactElement } from "react";
import { NavLink, Outlet, useLocation, useNavigationType } from "react-router";
import { useDevice, type Device } from "@/hooks/useDevice";
import { cn, formatUptime } from "@/lib/utils";
import { Button } from "./ui/button";
import { Notice } from "./ui/notice";
import { Sheet } from "./ui/sheet";

const TABS = [
  { to: "/", label: "Điều khiển", icon: Construction },
  { to: "/hardware", label: "Phần cứng", icon: Cpu },
  { to: "/update", label: "Cập nhật", icon: HardDriveUpload },
  { to: "/settings", label: "Cài đặt", icon: Settings },
];

const PIN_KEY = "sidebar-pinned";
const navItem = "transition-colors hover:bg-accent dark:hover:bg-white/[0.06]";
const navItemActive = "bg-blue-100/90 text-blue-800 dark:bg-blue-500/15 dark:text-blue-300";
const focusRing = "focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-inset focus-visible:ring-ring";

export function Layout() {
  const location = useLocation();
  const { pathname, key } = location;
  const [firstLocation] = useState(location); // Lần tải trang đầu tiên thì không chạy hiệu ứng
  const navigationType = useNavigationType();
  // Trang Phần cứng cần DI gần realtime hơn
  const device = useDevice(pathname === "/hardware" ? 500 : 2000);
  const [pinned, setPinned] = useState(() => localStorage.getItem(PIN_KEY) === "1");

  const togglePinned = () => {
    localStorage.setItem(PIN_KEY, pinned ? "0" : "1");
    setPinned(!pinned);
  };

  useEffect(() => {
    if (navigationType !== "POP") window.scrollTo(0, 0);
  }, [key, navigationType]);

  const routeAnimation =
    location === firstLocation
      ? ""
      : navigationType === "POP"
        ? "route-anim-back"
        : TABS.some((tab) => tab.to === pathname)
          ? "route-anim-tab"
          : "route-anim-forward";

  return (
    <div className="lg:flex">
      {/* Sidebar nằm cố định nên cần khoảng trống cùng bề rộng để không đè lên nội dung */}
      <div aria-hidden className={cn("hidden shrink-0 transition-[width] duration-200 lg:block", pinned ? "w-64" : "w-[76px]")} />
      <Sidebar pinned={pinned} onTogglePinned={togglePinned} device={device} />

      <div className="min-w-0 flex-1">
        <header className="sticky top-0 z-30 border-b border-border bg-card pt-safe lg:hidden">
          <div className="flex h-14 items-center justify-between gap-3 px-3.5">
            <Brand />
            <DeviceSheet
              device={device}
              side="bottom"
              trigger={
                <button type="button" className={cn("flex h-11 items-center gap-2 rounded-full px-3 text-sm font-semibold", navItem, focusRing)}>
                  <ConnectionIcon device={device} />
                  {connectionText(device)}
                </button>
              }
            />
          </div>
        </header>

        <main className="mx-auto max-w-6xl overflow-x-clip px-3.5 pb-24 pt-4 sm:px-6 lg:pb-8 lg:pt-8">
          <div key={pathname} className={routeAnimation}>
            <Outlet context={device} />
          </div>
        </main>
      </div>

      <div className="pointer-events-none fixed inset-x-0 bottom-0 z-30 px-3.5 pb-dock lg:hidden">
        <nav aria-label="Điều hướng chính" className="pointer-events-auto mx-auto flex max-w-md gap-1 rounded-full border border-border bg-card p-1.5 shadow-lg">
          {TABS.map(({ to, label, icon: Icon }) => (
            <NavLink
              key={to}
              to={to}
              end={to === "/"}
              className={({ isActive }) =>
                cn("flex h-12 flex-1 flex-col items-center justify-center rounded-full text-xs font-semibold", focusRing, isActive ? navItemActive : navItem)
              }
            >
              <Icon className="size-5" aria-hidden />
              {label}
            </NavLink>
          ))}
        </nav>
      </div>
    </div>
  );
}

function Sidebar({ pinned, onTogglePinned, device }: { pinned: boolean; onTogglePinned: () => void; device: Device }) {
  const row = "flex h-12 w-full shrink-0 items-center gap-4 overflow-clip whitespace-nowrap rounded-full px-4 text-sm font-semibold";
  return (
    <aside
      className={cn(
        // overflow-clip: overflow-hidden vẫn bị trình duyệt cuộn ngang khi focus, làm lệch nội dung
        "fixed inset-y-0 left-0 z-40 hidden flex-col gap-1 overflow-clip border-r border-border bg-card px-3 py-3 transition-[width] duration-200 ease-out dark:bg-background lg:flex",
        pinned ? "w-64" : "w-[76px]",
      )}
    >
      <div className="mb-3 flex items-center gap-2 overflow-clip">
        <Button
          variant="ghost"
          size="icon"
          className="ml-1 rounded-full"
          aria-pressed={pinned}
          aria-label="Ghim thanh điều hướng"
          title={pinned ? "Thu gọn" : "Mở rộng"}
          onClick={onTogglePinned}
        >
          <Menu aria-hidden />
        </Button>
        <Brand />
      </div>
      <nav aria-label="Điều hướng chính" className="flex flex-1 flex-col gap-1">
        {TABS.map(({ to, label, icon: Icon }) => (
          <NavLink
            key={to}
            to={to}
            end={to === "/"}
            title={pinned ? undefined : label}
            className={({ isActive }) =>
              cn(row, focusRing, isActive ? navItemActive : navItem)
            }
          >
            <Icon className="size-5 shrink-0" aria-hidden />
            {label}
          </NavLink>
        ))}
      </nav>
      <DeviceSheet
        device={device}
        side="right"
        trigger={
          <button type="button" title={pinned ? undefined : connectionText(device)} className={cn(row, navItem, focusRing)}>
            <ConnectionIcon device={device} />
            {connectionText(device)}
          </button>
        }
      />
    </aside>
  );
}

function Brand() {
  return (
    <div className="flex items-center gap-2 whitespace-nowrap">
      <span className="flex size-8 items-center justify-center rounded-xl bg-primary text-primary-foreground">
        <Construction className="size-5" aria-hidden />
      </span>
      <span className="text-base font-bold tracking-tight">Barrier Control</span>
    </div>
  );
}

const connectionText = (device: Device) =>
  device.offline ? "Mất kết nối" : device.state.status === "ready" ? "Trực tuyến" : "Đang kết nối";

function ConnectionIcon({ device }: { device: Device }) {
  if (device.offline) return <WifiOff className="size-5 shrink-0 text-red-600" aria-hidden />;
  return <Wifi className={cn("size-5 shrink-0", device.state.status === "ready" ? "text-emerald-600" : "text-slate-500")} aria-hidden />;
}

function DeviceSheet({ device, side, trigger }: { device: Device; side: "bottom" | "right"; trigger: ReactElement }) {
  const status = device.state.status === "ready" ? device.state.data : null;
  const rows = [
    ["Địa chỉ IP", status?.ip],
    ["Gateway", status?.gateway],
    ["Subnet mask", status?.subnet],
    ["Thời gian hoạt động", status && formatUptime(status.uptime_s)],
    ["TCP client", status?.tcp_clients],
    ["Lý do reset gần nhất", status?.reset_reason],
  ];
  return (
    <Sheet side={side} title="Thiết bị" trigger={trigger}>
      <Notice kind={device.offline ? "error" : "ok"}>{device.offline ?? connectionText(device)}</Notice>
      <dl className="mt-3 divide-y divide-slate-900/10 dark:divide-white/[0.08]">
        {rows.map(([label, value]) => (
          <div key={label} className="flex items-center justify-between gap-4 py-3 text-sm">
            <dt className="text-muted-foreground">{label}</dt>
            <dd className="text-right font-semibold tabular-nums">{value ?? "--"}</dd>
          </div>
        ))}
      </dl>
    </Sheet>
  );
}
