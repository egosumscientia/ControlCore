export { ControlCoreSpatial2D, default } from "./ControlCoreSpatial2D";
export { buildScene, toRenderScene, validateSpatialDocument, resolveSymbol } from "./scene-builder";
export {
  canonicalJson,
  canonicalSpatialJson,
  documentDigest,
  normalizeSpatialDocument,
  sealSpatialDocument,
  verifySpatialIntegrity,
  validateSymbolCatalog,
  validateSceneContract,
} from "./contracts";
export { createIndustrialCatalog, INDUSTRIAL_CATALOG, catalogCoverage, catalogEntry, portsForSymbol, portForConnection } from "./catalog";
export { generateSpatialDocument } from "./generation";
export * from "./editor";
export * from "./connectivity";
export * from "./dynamics";
export type { GenerationInput, GenerationResult, LayoutTemplate } from "./generation";
export type * from "./types";
