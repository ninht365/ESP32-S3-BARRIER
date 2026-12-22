import * as RadixDialog from "@radix-ui/react-dialog";
import { X } from "lucide-react";
import type { ReactNode } from "react";
import { cn } from "@/lib/utils";
import { Button } from "./button";
import { Overlay } from "./dialog";

const SIDES = {
  bottom: "inset-x-0 bottom-0 max-h-[92dvh] rounded-t-3xl [--slide-from:translate3d(0,100%,0)]",
  top: "inset-x-0 top-0 max-h-[92dvh] rounded-b-3xl pt-safe [--slide-from:translate3d(0,-100%,0)]",
  left: "inset-y-0 left-0 w-80 max-w-[85vw] rounded-r-3xl pt-safe [--slide-from:translate3d(-100%,0,0)]",
  right: "inset-y-0 right-0 w-80 max-w-[85vw] rounded-l-3xl pt-safe [--slide-from:translate3d(100%,0,0)]",
};

type SheetProps = { side: keyof typeof SIDES; title: string; trigger: ReactNode; children: ReactNode };

export function Sheet({ side, title, trigger, children }: SheetProps) {
  return (
    <RadixDialog.Root>
      <RadixDialog.Trigger asChild>{trigger}</RadixDialog.Trigger>
      <RadixDialog.Portal>
        <Overlay />
        <RadixDialog.Content
          aria-describedby={undefined}
          className={cn("anim-slide fixed border border-border bg-popover shadow-2xl z-50 grid grid-cols-1 text-foreground focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring", SIDES[side])}
        >
          <div className="overflow-y-auto p-5 pb-safe">
            <div className="mb-3 flex items-center justify-between gap-3">
              <RadixDialog.Title className="text-base font-semibold">{title}</RadixDialog.Title>
              <RadixDialog.Close asChild>
                <Button variant="ghost" size="icon" aria-label="Đóng">
                  <X aria-hidden />
                </Button>
              </RadixDialog.Close>
            </div>
            {children}
          </div>
        </RadixDialog.Content>
      </RadixDialog.Portal>
    </RadixDialog.Root>
  );
}
