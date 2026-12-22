/** Cùng phép kiểm tra với isValidAppImage() trong src/web_server.cpp: magic, chip ESP32-S3, app descriptor. */
export async function isFirmwareImage(file: Blob): Promise<boolean> {
  const head = new DataView(await file.slice(0, 36).arrayBuffer());
  return (
    head.byteLength === 36 &&
    head.getUint8(0) === 0xe9 &&
    head.getUint16(12, true) === 9 &&
    head.getUint32(32, true) === 0xabcd5432
  );
}
