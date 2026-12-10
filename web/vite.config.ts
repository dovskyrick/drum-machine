import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";

// Project pages live at https://dovskyrick.github.io/drum-machine/
export default defineConfig({
  base: "/drum-machine/",
  plugins: [react()],
  build: {
    target: "es2020",
    outDir: "dist",
  },
});
