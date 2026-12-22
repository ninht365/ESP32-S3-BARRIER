import * as RadixDialog from "@radix-ui/react-dialog";
import type { ReactNode } from "react";
import { useReturnFocus } from "@/hooks/useReturnFocus";

export function Overlay() {
  return <RadixDialog.Overlay className="anim-overlay fixed inset-0 z-50 bg-slate-900/40 dark:bg-black/60" />;
}

type DialogProps = {
  open: boolean;
  onClose: () => void;
  title: string;
  description: ReactNode;
  children: ReactNode;
};

/** Mobile là bottom sheet, từ `sm:` hiện giữa màn. Chạm ra nền không đóng để tránh mất thao tác dở. */
export function Dialog({ open, onClose, title, description, children }: DialogProps) {
  const onCloseAutoFocus = useReturnFocus(open);
  return (
    <RadixDialog.Root open={open} onOpenChange={(next) => !next && onClose()}>
      <RadixDialog.Portal>
        <Overlay />
        <RadixDialog.Content
          onCloseAutoFocus={onCloseAutoFocus}
          onInteractOutside={(e) => e.preventDefault()}
          className="anim-slide fixed border border-border bg-popover shadow-2xl inset-x-0 bottom-0 z-50 grid max-h-[92dvh] grid-cols-1 rounded-t-3xl text-foreground [--slide-from:translate3d(0,100%,0)] focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring sm:inset-0 sm:m-auto sm:h-fit sm:max-w-md sm:rounded-3xl sm:[--slide-from:translate3d(0,12px,0)] sm:[--slide-opacity:0]"
        >
          <div className="grid grid-cols-1 gap-4 overflow-y-auto p-5 pb-safe sm:p-6">
            <div className="space-y-2">
              <RadixDialog.Title className="text-base font-semibold">{title}</RadixDialog.Title>
              <RadixDialog.Description asChild>
                <div className="text-sm leading-relaxed text-muted-foreground [overflow-wrap:anywhere]">{description}</div>
              </RadixDialog.Description>
            </div>
            {children}
          </div>
        </RadixDialog.Content>
      </RadixDialog.Portal>
    </RadixDialog.Root>
  );
}
