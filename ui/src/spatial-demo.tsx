import { StrictMode } from "react";
import { createRoot } from "react-dom/client";
import { SpatialDemo } from "./spatial/demo/SpatialDemo";

const root = document.getElementById("root");
if (!root) throw new Error("No se encontró el contenedor de la demostración.");

createRoot(root).render(
  <StrictMode>
    <SpatialDemo />
  </StrictMode>,
);
