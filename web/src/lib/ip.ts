/** Bàn phím số tiếng Việt gõ dấu phẩy thay cho dấu chấm. */
export const cleanIPInput = (value: string) => value.replace(/,/g, ".").replace(/[^0-9.]/g, "");

export function isValidIP(value: string): boolean {
  const parts = value.split(".");
  return parts.length === 4 && parts.every((p) => /^\d{1,3}$/.test(p) && Number(p) <= 255);
}

/** Các bit 1 của mask phải liên tục từ bit cao nhất. */
export function isValidSubnet(value: string): boolean {
  if (!isValidIP(value)) return false;
  const mask = value.split(".").reduce((acc, p) => acc * 256 + Number(p), 0);
  const inverted = ~mask >>> 0;
  return (inverted & (inverted + 1)) === 0;
}
