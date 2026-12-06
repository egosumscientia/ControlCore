import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";

const apiProxy = (globalThis as any).process?.env?.CONTROLCORE_API_PROXY || "http://127.0.0.1:8000";

export default defineConfig({
  plugins: [react()],
  build: {
    rollupOptions: {
      input: {
        main: "index.html",
        spatialDemo: "spatial-demo.html",
      },
    },
  },
  server: {
    port: 5173,
    proxy: {
      "/api": apiProxy,
      "/ws": { target: apiProxy.replace("http", "ws"), ws: true },
    },
  },
  test: {
    environment: "jsdom",
    globals: true,
    setupFiles: "./src/setupTests.ts",
    exclude: ["e2e/**", "node_modules/**"],
  },
});
