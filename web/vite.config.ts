import { writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { gzipSync } from "node:zlib";
import react from "@vitejs/plugin-react";
import { defineConfig, type Plugin } from "vite";
import { mockDevice } from "./mock.ts";

const FIRMWARE_PAGE = fileURLToPath(new URL("../include/web_index.html.gz", import.meta.url));

/** Mỗi byte nằm trong flash của mạch: bỏ font .woff cũ và bộ latin-ext mà tiếng Việt không dùng. */
function trimFonts(): Plugin {
  return {
    name: "trim-fonts",
    enforce: "pre",
    apply: "build",
    transform(code, id) {
      if (!id.includes("@fontsource") || !id.endsWith(".css")) return;
      return code
        .replace(/\/\* [\w-]+-latin-ext-\d+-normal \*\/\s*@font-face \{[^}]*\}/g, "")
        .replace(/, url\([^)]*\.woff\) format\('woff'\)/g, "");
    },
  };
}

/** Gộp JS và CSS vào HTML rồi nén: mạch chỉ giữ được 1 kết nối HTTP chờ nên trang phải là 1 file. */
function singleFile(): Plugin {
  return {
    name: "single-file",
    enforce: "post",
    apply: "build",
    generateBundle(_, bundle) {
      const page = bundle["index.html"];
      if (page?.type !== "asset") throw new Error("Không thấy index.html trong bundle");
      let html = String(page.source);
      for (const [name, file] of Object.entries(bundle)) {
        if (file === page) continue;
        const tag = new RegExp(`<(script|link)[^>]*"[^"]*${name.replaceAll(".", "\\.")}"[^>]*>(</script>)?`);
        if (!tag.test(html)) throw new Error(`Không gộp được ${name} vào index.html`);
        const inline =
          file.type === "chunk"
            ? `<script type="module">${file.code.replaceAll("</script", "<\\/script").replaceAll("<!--", "<\\!--")}</script>`
            : `<style>${file.source}</style>`;
        html = html.replace(tag, () => inline);
        delete bundle[name];
      }
      page.source = html;
      const gz = gzipSync(html, { level: 9 });
      writeFileSync(FIRMWARE_PAGE, gz);
      console.log(`\ninclude/web_index.html.gz: ${(gz.length / 1024).toFixed(1)} KB`);
    },
  };
}

// DEVICE=http://192.168.1.200 npm run dev  -> dùng mạch thật thay cho API giả lập
const device = process.env.DEVICE;

export default defineConfig({
  plugins: [react(), trimFonts(), singleFile(), ...(device ? [] : [mockDevice()])],
  resolve: { alias: { "@": fileURLToPath(new URL("./src", import.meta.url)) } },
  server: device ? { proxy: { "/api": device } } : {},
  build: { assetsInlineLimit: Number.MAX_SAFE_INTEGER, modulePreload: false },
});
