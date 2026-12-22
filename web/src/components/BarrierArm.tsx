import { Car, Fence, Motorbike } from "lucide-react";
import type { BarrierState } from "@/lib/api";
import { cn } from "@/lib/utils";

/** Chọn hình theo tên barrier; tên không nói loại xe thì vẽ hàng rào. */
const laneIcon = (lane: string) => (/xe m[áa]y|moto|mô tô/i.test(lane) ? Motorbike : /[ôo] ?t[ôo]/i.test(lane) ? Car : Fence);

/**
 * Cần barrier, đi hết hành trình trong 4 giây (CAME ghi 2 đến 6 giây cho dòng dùng bo ZL38).
 * Đang mở và đã mở phải cùng một góc, đóng cũng vậy: đổi góc giữa chừng sẽ làm cần khựng lại.
 * Chưa biết vị trí thì cần mờ và lơ lửng, để không bị hiểu nhầm là đang đóng.
 */
const ARM: Record<BarrierState, string> = {
  IDLE: "-rotate-[40deg] text-slate-400 opacity-50",
  OPENING: "-rotate-[80deg] text-amber-600",
  OPEN: "-rotate-[80deg] text-emerald-600",
  CLOSING: "rotate-0 text-amber-600",
  CLOSED: "rotate-0 text-red-600",
};

export function BarrierArm({ lane, state, className }: { lane: string; state: BarrierState; className?: string }) {
  const Lane = laneIcon(lane);
  return (
    <svg viewBox="0 0 160 112" aria-hidden className={cn("rounded-xl bg-muted text-slate-400", className)}>
      <path d="M12 106H148" stroke="currentColor" strokeWidth="2" strokeLinecap="round" />
      <Lane x={78} y={52} width={46} height={46} strokeWidth={1.5} className="text-muted-foreground" />
      <g className={cn("origin-[34px_84px] [transition:transform_4s_cubic-bezier(0.45,0.05,0.55,0.95),opacity_0.3s,color_0.3s]", ARM[state])}>
        <path d="M34 84H113" stroke="currentColor" strokeWidth="9" strokeLinecap="round" />
        <path d="M54 84H111" stroke="white" strokeOpacity="0.85" strokeWidth="5" strokeDasharray="10 12" />
      </g>
      <rect x="26" y="74" width="16" height="32" rx="4" className="fill-slate-700 dark:fill-zinc-300" />
    </svg>
  );
}
