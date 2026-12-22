import { cn } from "@/lib/utils";

type Props = { label: string; checked: boolean; disabled?: boolean; onChange: (checked: boolean) => void };

/** Công tắc cỡ iOS (52×32), vùng chạm cao 44px. */
export function Switch({ label, checked, disabled, onChange }: Props) {
  return (
    <button
      type="button"
      role="switch"
      aria-label={label}
      aria-checked={checked}
      disabled={disabled}
      className="group flex h-11 shrink-0 items-center rounded-full focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring focus-visible:ring-offset-2 focus-visible:ring-offset-card disabled:pointer-events-none disabled:opacity-50"
      onClick={() => onChange(!checked)}
    >
      <span className={cn("h-8 w-[3.25rem] rounded-full p-0.5 transition-colors duration-300", checked ? "bg-green-500 dark:bg-emerald-700" : "bg-slate-300 dark:bg-zinc-600")}>
        <span
          className={cn(
            "block h-7 w-7 rounded-full bg-white shadow transition-[transform,width] duration-300 ease-[cubic-bezier(0.34,1.3,0.64,1)] group-active:w-8 dark:bg-zinc-200",
            checked && "translate-x-5 group-active:translate-x-4",
          )}
        />
      </span>
    </button>
  );
}
