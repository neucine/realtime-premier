import { defineConfig } from "vite";
import { weiv } from "weivjs/vite";

export default defineConfig({
  plugins: [weiv()],
  build: {
    outDir: "dist/reader-assets",
    emptyOutDir: true,
    lib: {
      entry: "src/main.js",
      formats: ["es"],
      fileName: "app",
    },
  },
});
