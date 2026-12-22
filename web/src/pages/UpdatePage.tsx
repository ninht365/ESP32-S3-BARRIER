import { FileText, HardDriveUpload, Power } from "lucide-react";
import { useEffect, useRef, useState } from "react";
import { Link } from "react-router";
import { Countdown } from "@/components/Countdown";
import { Button } from "@/components/ui/button";
import { Card } from "@/components/ui/card";
import { Dialog } from "@/components/ui/dialog";
import { inputClassName } from "@/components/ui/input";
import { Notice } from "@/components/ui/notice";
import { Skeleton } from "@/components/ui/states";
import { useDeviceContext } from "@/hooks/useDevice";
import { errorMessage, reboot, uploadFirmware } from "@/lib/api";
import { isFirmwareImage } from "@/lib/firmware";
import { cn } from "@/lib/utils";

const RESTART_SECONDS = 12;

export function UpdatePage() {
  return (
    <div className="space-y-4">
      <h1 className="text-xl font-bold tracking-tight sm:text-2xl">Cập nhật</h1>
      <div className="grid grid-cols-1 items-start gap-4 lg:grid-cols-2">
        <FirmwareCard />
        <MaintenanceCard />
      </div>
    </div>
  );
}

type Step = { name: "closed" | "confirm" | "done" } | { name: "uploading"; percent: number } | { name: "failed"; message: string };

function FirmwareCard() {
  const { setPaused } = useDeviceContext();
  const [file, setFile] = useState<File | null>(null);
  const [fileError, setFileError] = useState<string | null>(null);
  const [step, setStep] = useState<Step>({ name: "closed" });
  const upload = useRef<AbortController | null>(null);

  // Rời trang giữa chừng thì huỷ tải: thiết bị bỏ bản dở và chạy tiếp firmware cũ
  useEffect(
    () => () => {
      upload.current?.abort();
      setPaused(false);
    },
    [setPaused],
  );

  const choose = async (next: File | null) => {
    const valid = next !== null && (await isFirmwareImage(next));
    setFile(valid ? next : null);
    setFileError(next && !valid ? "File này không phải firmware.bin của ESP32-S3." : null);
  };

  const start = async () => {
    if (!file) return;
    upload.current = new AbortController();
    setPaused(true);
    setStep({ name: "uploading", percent: 0 });
    try {
      await uploadFirmware(file, (percent) => setStep({ name: "uploading", percent }), upload.current.signal);
      setStep({ name: "done" });
    } catch (e) {
      setPaused(false);
      setStep({ name: "failed", message: errorMessage(e) });
    }
  };

  const busy = step.name === "uploading" || step.name === "done";
  const close = () => !busy && setStep({ name: "closed" });

  return (
    <Card className="space-y-4">
      <div>
        <h2 className="text-base font-semibold">Firmware qua mạng LAN</h2>
        <p className="mt-1 text-sm text-muted-foreground">Cấu hình IP tĩnh được giữ nguyên sau khi cập nhật.</p>
      </div>
      <div>
        <label htmlFor="firmware" className="mb-1.5 block text-sm font-medium">
          File firmware.bin
        </label>
        <input
          id="firmware"
          type="file"
          accept=".bin"
          aria-invalid={fileError !== null}
          aria-describedby={fileError ? "firmware-error" : undefined}
          onChange={(e) => choose(e.target.files?.[0] ?? null)}
          className={cn(inputClassName, "py-1.5 pl-1.5 file:mr-3 file:h-8 file:rounded-lg file:border-0 file:bg-secondary file:px-3 file:text-sm file:font-semibold file:text-foreground")}
        />
        {fileError && (
          <p id="firmware-error" role="alert" className="mt-1.5 text-sm text-red-700">
            {fileError}
          </p>
        )}
      </div>
      <Button className="w-full sm:w-auto" disabled={!file} onClick={() => setStep({ name: "confirm" })}>
        <HardDriveUpload aria-hidden />
        Cập nhật firmware
      </Button>

      <Dialog
        open={step.name !== "closed"}
        onClose={close}
        title={{ closed: "", confirm: "Cập nhật firmware?", uploading: "Đang cập nhật", done: "Cập nhật thành công", failed: "Cập nhật thất bại" }[step.name]}
        description={
          step.name === "confirm" || step.name === "closed" ? (
            <>
              Nạp <strong className="text-foreground">{file?.name}</strong>. Thiết bị sẽ khởi động lại và không điều khiển được barrier trong khoảng 30 giây.
            </>
          ) : step.name === "uploading" ? (
            "Giữ nguyên trang này và không ngắt nguồn thiết bị."
          ) : step.name === "failed" ? (
            "Thiết bị vẫn chạy firmware cũ."
          ) : (
            <Countdown seconds={RESTART_SECONDS} onDone={() => location.reload()}>
              {(left) => `Thiết bị đang khởi động lại. Tải lại trang sau ${left} giây.`}
            </Countdown>
          )
        }
      >
        {step.name === "uploading" && (
          <div className="space-y-2">
            <div role="progressbar" aria-label="Tiến trình cập nhật" aria-valuemin={0} aria-valuemax={100} aria-valuenow={step.percent} className="h-2 overflow-hidden rounded-full bg-slate-200 dark:bg-secondary">
              <div className="h-full rounded-full bg-primary transition-[width]" style={{ width: `${step.percent}%` }} />
            </div>
            <p className="text-sm font-semibold tabular-nums">{step.percent < 100 ? `${step.percent}%` : "Đang kiểm tra firmware..."}</p>
          </div>
        )}
        {step.name === "failed" && <Notice kind="error">{step.message}</Notice>}
        {!busy && (
          <div className="grid grid-cols-2 gap-3">
            <Button variant="outline" onClick={close}>
              {step.name === "failed" ? "Đóng" : "Huỷ"}
            </Button>
            <Button onClick={start}>{step.name === "failed" ? "Thử lại" : "Cập nhật"}</Button>
          </div>
        )}
      </Dialog>
    </Card>
  );
}

function MaintenanceCard() {
  const { state, setPaused } = useDeviceContext();
  const [step, setStep] = useState<"closed" | "confirm" | "sending" | "done">("closed");
  const [error, setError] = useState<string | null>(null);

  const restart = async () => {
    setError(null);
    setStep("sending");
    setPaused(true);
    try {
      await reboot();
      setStep("done");
    } catch (e) {
      setPaused(false);
      setError(errorMessage(e));
      setStep("confirm");
    }
  };

  const close = () => {
    if (step !== "confirm") return;
    setError(null);
    setStep("closed");
  };

  return (
    <Card className="space-y-4">
      <div>
        <h2 className="text-base font-semibold">Bảo trì</h2>
        <div className="mt-2 flex items-center justify-between gap-3 text-sm">
          <span className="text-muted-foreground">Lý do reset gần nhất</span>
          {state.status === "loading" ? <Skeleton className="h-5 w-24" /> : <strong>{state.status === "ready" ? state.data.reset_reason : "--"}</strong>}
        </div>
      </div>
      <div className="grid grid-cols-1 gap-3 sm:grid-cols-2">
        <Button asChild variant="outline">
          <Link to="/update/logs">
            <FileText aria-hidden />
            Xem log
          </Link>
        </Button>
        <Button variant="outline" onClick={() => setStep("confirm")}>
          <Power aria-hidden />
          Khởi động lại
        </Button>
      </div>

      <Dialog
        open={step !== "closed"}
        onClose={close}
        title={step === "done" ? "Đang khởi động lại" : "Khởi động lại thiết bị?"}
        description={
          step === "done" ? (
            <Countdown seconds={RESTART_SECONDS} onDone={() => location.reload()}>
              {(left) => `Tải lại trang sau ${left} giây.`}
            </Countdown>
          ) : (
            "Không điều khiển được barrier cho tới khi thiết bị chạy lại."
          )
        }
      >
        {error && <Notice kind="error">{error}</Notice>}
        {step !== "done" && (
          <div className="grid grid-cols-2 gap-3">
            <Button variant="outline" disabled={step === "sending"} onClick={close}>
              Huỷ
            </Button>
            <Button variant="destructive" loading={step === "sending"} onClick={restart}>
              Khởi động lại
            </Button>
          </div>
        )}
      </Dialog>
    </Card>
  );
}
