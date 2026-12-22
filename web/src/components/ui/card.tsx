import type { ComponentProps } from "react";
import { cn } from "@/lib/utils";

export function Card({ className, ...props }: ComponentProps<"section">) {
  return (
    <section
      className={cn(
        "rounded-2xl border border-border bg-card p-4 text-card-foreground shadow-sm dark:border-white/[0.08] dark:shadow-[inset_0_1px_0_rgba(255,255,255,0.03)] sm:p-5",
        className,
      )}
      {...props}
    />
  );
}
