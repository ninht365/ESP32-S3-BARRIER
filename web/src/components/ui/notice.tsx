import { CircleAlert, CircleCheck, Info, type LucideIcon } from "lucide-react";
import type { ReactNode } from "react";
import { cn } from "@/lib/utils";

const KINDS: Record<"ok" | "error" | "info", { icon: LucideIcon; className: string }> = {
  ok: { icon: CircleCheck, className: "border-emerald-200 bg-emerald-50 text-emerald-700" },
  error: { icon: CircleAlert, className: "border-red-200 bg-red-50 text-red-700" },
  info: { icon: Info, className: "border-blue-200 bg-blue-50 text-blue-800" },
};

/** Dòng thông báo có màu ngữ nghĩa, luôn kèm icon. */
export function Notice({ kind, className, children }: { kind: keyof typeof KINDS; className?: string; children: ReactNode }) {
  const { icon: Icon, className: colors } = KINDS[kind];
  return (
    <div role={kind === "error" ? "alert" : "status"} className={cn("flex items-start gap-2 rounded-xl border p-3 text-sm font-medium", colors, className)}>
      <Icon className="size-5 shrink-0" aria-hidden />
      <div className="min-w-0 [overflow-wrap:anywhere]">{children}</div>
    </div>
  );
}
