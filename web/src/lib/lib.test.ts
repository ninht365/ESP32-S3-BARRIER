import assert from "node:assert/strict";
import { test } from "node:test";
import { isFirmwareImage } from "./firmware.ts";
import { cleanIPInput, isUsableGateway, isUsableIP, isValidIP, isValidSubnet } from "./ip.ts";

test("kiểm tra IP và subnet", () => {
  for (const ip of ["192.168.1.200", "0.0.0.0"]) assert.ok(isValidIP(ip), ip);
  for (const ip of ["", "192.168.1", "192.168.1.256", "1.2.3.", "1.2.3.4.5"]) assert.ok(!isValidIP(ip), ip);
  for (const sn of ["255.255.255.0", "255.255.255.252", "255.0.0.0"]) assert.ok(isValidSubnet(sn), sn);
  for (const sn of ["255.0.255.0", "0.0.0.255", "255.255.255", "0.0.0.0", "255.255.255.255"]) assert.ok(!isValidSubnet(sn), sn);
  const mask = "255.255.255.0";
  assert.ok(isUsableIP("192.168.1.200", mask) && isUsableIP("10.0.5.255", "255.255.0.0"));
  for (const ip of ["0.0.0.0", "127.0.0.1", "224.0.0.5", "255.255.255.255", "192.168.1.0", "192.168.1.255"]) assert.ok(!isUsableIP(ip, mask), ip);
  assert.ok(isUsableGateway("192.168.1.1", "192.168.1.200", mask) && isUsableGateway("10.0.0.1", "10.0.5.8", "255.255.0.0"));
  for (const gw of ["192.168.2.1", "0.0.0.0", "192.168.1.255"]) assert.ok(!isUsableGateway(gw, "192.168.1.200", mask), gw);
  assert.equal(cleanIPInput("192,168.1a.5"), "192.168.1.5");
});

test("chỉ nhận firmware.bin của ESP32-S3", async () => {
  const image = new DataView(new ArrayBuffer(64));
  image.setUint8(0, 0xe9);
  image.setUint16(12, 9, true);
  image.setUint32(32, 0xabcd5432, true);
  assert.ok(await isFirmwareImage(new Blob([image.buffer as ArrayBuffer])));
  assert.ok(!(await isFirmwareImage(new Blob([image.buffer.slice(0, 20) as ArrayBuffer]))));
  image.setUint16(12, 0, true); // ESP32 thường
  assert.ok(!(await isFirmwareImage(new Blob([image.buffer as ArrayBuffer]))));
});
