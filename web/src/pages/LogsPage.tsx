import { ArrowLeft, FileText, RefreshCw } from "lucide-react";
import { useNavigate } from "react-router";
import { Button } from "@/components/ui/button";
import { Card } from "@/components/ui/card";
import { Notice } from "@/components/ui/notice";
import { EmptyState, ErrorState, Skeleton } from "@/components/ui/states";
import { useAsyncData } from "@/hooks/useAsyncData";
import { getLogs } from "@/lib/api";

export function LogsPage() {
  const navigate = useNavigate();
  const { state, reload, reloading, reloadError } = useAsyncData(getLogs);
  const lines = state.status === "ready" ? state.data.split("\n").filter(Boolean).reverse() : [];
  // Mở thẳng bằng đường dẫn thì không có trang trước để quay lại
  const back = () => (window.history.state?.idx > 0 ? navigate(-1) : navigate("/update"));

  return (
    <div className="space-y-4">
      <div
        className="sticky top-[calc(4rem+env(safe-area-inset-top,0px))] z-20 flex items-center justify-between gap-2 rounded-full border border-border bg-card p-1.5 shadow-sm lg:top-4"
      >
        <Button variant="ghost" size="icon" className="rounded-full" aria-label="Quay lại" onClick={back}>
          <ArrowLeft aria-hidden />
        </Button>
        <h1 className="truncate text-base font-semibold">Log thiết bị</h1>
        <Button variant="ghost" size="icon" className="rounded-full" aria-label="Tải lại log" loading={reloading} onClick={reload}>
          {!reloading && <RefreshCw aria-hidden />}
        </Button>
      </div>

      {state.status === "ready" && reloadError && <Notice kind="error">{reloadError}</Notice>}
      <Card>
        {state.status === "loading" ? (
          <div className="space-y-3">
            {Array.from({ length: 8 }, (_, i) => (
              <Skeleton key={i} className="h-5" />
            ))}
          </div>
        ) : state.status === "error" ? (
          <ErrorState message={state.message} onRetry={reload} retrying={reloading} />
        ) : lines.length === 0 ? (
          <EmptyState icon={FileText} text="Thiết bị chưa có log nào." />
        ) : (
          <>
            <p className="mb-2 text-sm text-muted-foreground">{lines.length} dòng, mới nhất ở trên</p>
            <ol className="divide-y divide-border text-sm tabular-nums">
              {lines.map((line, i) => (
                <li key={i} className="py-2 [overflow-wrap:anywhere]">
                  {line}
                </li>
              ))}
            </ol>
          </>
        )}
      </Card>
    </div>
  );
}
