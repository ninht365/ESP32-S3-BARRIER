/** Bàn phím số tiếng Việt gõ dấu phẩy thay cho dấu chấm. */
export const cleanIPInput = (value: string) => value.replace(/,/g, ".").replace(/[^0-9.]/g, "");

export function isValidIP(value: string): boolean {
  const parts = value.split(".");
  return parts.length === 4 && parts.every((p) => /^\d{1,3}$/.test(p) && Number(p) <= 255);
}

const toNumber = (ip: string) => ip.split(".").reduce((acc, p) => acc * 256 + Number(p), 0);

// Ba hàm dưới cùng quy tắc với isValidNetwork() trong src/config_manager.cpp

/** Các bit 1 của mask phải liên tục từ bit cao nhất và còn ít nhất 2 địa chỉ dùng được. */
export function isValidSubnet(value: string): boolean {
  if (!isValidIP(value)) return false;
  const inverted = ~toNumber(value) >>> 0;
  return toNumber(value) !== 0 && inverted >= 3 && (inverted & (inverted + 1)) === 0;
}

/** Loại 0.x, loopback, multicast, địa chỉ mạng và broadcast: đặt vào là không truy cập được mạch nữa. */
export function isUsableIP(ip: string, subnet: string): boolean {
  if (!isValidIP(ip)) return false;
  const first = Number(ip.split(".")[0]);
  if (first === 0 || first === 127 || first >= 224) return false;
  if (!isValidSubnet(subnet)) return true; // Lỗi báo ở ô subnet
  const hostMask = ~toNumber(subnet) >>> 0;
  const host = (toNumber(ip) & hostMask) >>> 0;
  return host !== 0 && host !== hostMask;
}

export const isUsableGateway = (gateway: string, ip: string, subnet: string): boolean =>
  isUsableIP(gateway, subnet) && (!isValidIP(ip) || !isValidSubnet(subnet) || ((toNumber(ip) ^ toNumber(gateway)) & toNumber(subnet)) === 0);
