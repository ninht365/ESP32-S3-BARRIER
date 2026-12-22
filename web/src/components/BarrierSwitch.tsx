import { LoaderCircle } from "lucide-react";
import { cn } from "@/lib/utils";

type Props = { label: string; on: boolean | null; busy: boolean; disabled: boolean; onChange: (on: boolean) => void };

/** Thanh gạt kiểu iPhone: gạt phải là mở, trái là đóng. `on = null` khi chưa biết vị trí, núm nằm giữa. */
export function BarrierSwitch({ label, on, busy, disabled, onChange }: Props) {
  return (
    <button
      type="button"
      role="switch"
      aria-label={label}
      aria-checked={on === true}
      aria-busy={busy || undefined}
      disabled={disabled}
      className="group flex h-11 w-full items-center justify-center gap-3 rounded-xl text-sm font-semibold transition-opacity focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring focus-visible:ring-offset-2 focus-visible:ring-offset-card disabled:pointer-events-none"
      onClick={(e) => {
        // Chưa biết vị trí thì bấm phía nào đi về phía đó; bàn phím (detail = 0) là mở
        const { left, width } = e.currentTarget.getBoundingClientRect();
        onChange(on === null ? e.detail === 0 || e.clientX >= left + width / 2 : !on);
      }}
    >
      <span aria-hidden className={cn("w-11 text-right transition-colors duration-300", on === false ? "text-foreground" : "text-muted-foreground")}>
        Đóng
      </span>
      <span
        aria-hidden
        className={cn(
          "h-11 w-[4.5rem] rounded-full p-0.5 transition-[background-color,opacity] duration-300",
          on ? "bg-green-500 dark:bg-emerald-700" : "bg-slate-300 dark:bg-zinc-600",
          disabled && !busy && "opacity-50",
        )}
      >
        {/* Đang nhấn thì núm dài ra về phía sắp gạt tới, như iOS */}
        <span
          className={cn(
            "flex h-10 w-10 items-center justify-center rounded-full bg-white shadow-md dark:bg-zinc-200 transition-[transform,width] duration-[400ms] ease-[cubic-bezier(0.34,1.3,0.64,1)] group-active:w-12",
            on === null ? "translate-x-3.5 group-active:translate-x-2.5" : on && "translate-x-7 group-active:translate-x-5",
          )}
        >
          {busy && <LoaderCircle className={cn("size-5 animate-spin", on ? "text-green-600" : "text-slate-500")} />}
        </span>
      </span>
      <span aria-hidden className={cn("w-11 text-left transition-colors duration-300", on ? "text-foreground" : "text-muted-foreground")}>
        Mở
      </span>
    </button>
  );
}
