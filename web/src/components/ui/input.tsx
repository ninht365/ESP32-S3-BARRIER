import type { ComponentProps } from "react";
import { cn } from "@/lib/utils";

/** Dùng chung cho <input>, <select>, <textarea>. Chữ 16px để iOS Safari không tự zoom. */
export const inputClassName =
  "h-11 w-full rounded-xl border border-input bg-background px-3 text-base text-foreground placeholder:text-slate-400 focus-visible:border-ring focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring/40 disabled:opacity-50 aria-[invalid=true]:border-red-600 dark:border-white/[0.1] dark:placeholder:text-zinc-600 dark:focus-visible:ring-blue-500/30";

export function Input({ className, ...props }: ComponentProps<"input">) {
  return <input className={cn(inputClassName, className)} {...props} />;
}
