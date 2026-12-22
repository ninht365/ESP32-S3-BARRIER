import { CircleAlert, type LucideIcon } from "lucide-react";
import type { ComponentProps, ReactNode } from "react";
import { cn } from "@/lib/utils";
import { Button } from "./button";

export function Skeleton({ className, ...props }: ComponentProps<"div">) {
  return <div aria-hidden className={cn("animate-pulse rounded-xl bg-slate-200 dark:bg-secondary", className)} {...props} />;
}

export function EmptyState({ icon: Icon, text, action }: { icon: LucideIcon; text: string; action?: ReactNode }) {
  return (
    <div className="flex flex-col items-center gap-3 py-8 text-center">
      <Icon className="size-8 text-slate-400" aria-hidden />
      <p className="text-sm text-muted-foreground">{text}</p>
      {action}
    </div>
  );
}

type ErrorStateProps = { message: string; onRetry: () => void; retrying?: boolean };

export function ErrorState({ message, onRetry, retrying }: ErrorStateProps) {
  return (
    <div role="alert" className="flex flex-col items-center gap-3 py-8 text-center">
      <CircleAlert className="size-8 text-red-600" aria-hidden />
      <p className="text-sm text-foreground [overflow-wrap:anywhere]">{message}</p>
      <Button variant="outline" onClick={onRetry} loading={retrying}>
        Thử lại
      </Button>
    </div>
  );
}
