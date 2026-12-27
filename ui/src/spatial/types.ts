export type PointMm = { x: number; y: number };
export type RectMm = { x: number; y: number; width: number; height: number };
export type RotationDeg = number;
export type Matrix = { a: number; b: number; c: number; d: number; e: number; f: number };

export type FrameKind = "site" | "building" | "level" | "area" | "station";
export type LayerKind = "structure" | "equipment" | "connection" | "annotation" | "overlay" | "diagnostic";
export type ConnectionDomain = "electrical" | "mechanical" | "communication" | "containment" | "hydraulic" | "pneumatic";
export type ConnectionType =
  | "power_ac" | "power_dc" | "control_signal" | "field" | "earth"
  | "shaft" | "coupling" | "linear" | "mount" | "brake" | "belt" | "rope" | "lead_screw" | "rack" | "guide"
  | "ethernet" | "modbus_rtu" | "modbus_tcp" | "profinet" | "opc_ua" | "spi" | "i2c" | "uart"
  | "cable_tray" | "conduit"
  | "hydraulic_pressure" | "hydraulic_return" | "hydraulic_line"
  | "air_supply" | "air_exhaust" | "vacuum";

export type MovingPartKind = "rotor" | "impeller" | "wheel" | "roller" | "gear" | "pulley" | "drum" | "screw" | "rod" | "belt" | "flow" | "product" | "damper" | "hoist" | "valve" | "axis";

export interface MovingPart {
  part_id: string;
  label: string;
  kind: MovingPartKind;
  pivot_mm: PointMm;
  axis: "x" | "y" | "z";
  default_ratio: number;
  default_unit: string;
  primitives: SymbolPrimitive[];
  iso_axis?: "iso-x" | "iso-y" | "screen-y";
}

export type Provenance = {
  origin: "manual" | "template" | "import" | "generation" | "migration";
  actor?: string;
  created_at?: string;
  source_ref?: string;
};

export interface SpatialFrame {
  frame_id: string;
  kind: FrameKind;
  parent_id?: string | null;
  name?: string;
  origin_mm: PointMm;
  rotation_deg: RotationDeg;
  extent_mm?: RectMm;
  elevation_mm?: number;
}

export interface SpatialLayer {
  layer_id: string;
  id?: string;
  name: string;
  kind: LayerKind;
  order: number;
  visible: boolean;
  locked: boolean;
  opacity?: number;
}

export interface SpatialPlacement {
  placement_id: string;
  frame_id: string;
  equipment_ref?: string;
  symbol_id?: string;
  catalog_ref?: string;
  family?: string;
  variant?: string;
  equipment_kind?: string;
  anchor_mm: PointMm;
  rotation_deg: RotationDeg;
  footprint_mm: RectMm;
  layer_id: string;
  z_index?: number;
  alias_of?: string;
  provenance?: Provenance;
  metadata?: Record<string, unknown>;
}

export type RouteEndpoint =
  | { kind: "port"; placement_id: string; port_id: string }
  | { kind: "anchor"; frame_id: string; point_mm: PointMm }
  | { kind: "unconnected" };

export interface SpatialRoute {
  route_id: string;
  domain: ConnectionDomain;
  connection_type: ConnectionType;
  layer_id: string;
  from: RouteEndpoint;
  to: RouteEndpoint;
  waypoints_mm: PointMm[];
  functional_connection_ref?: string;
  bus_ref?: string;
  provenance?: Provenance;
}

export interface SpatialAnnotation {
  annotation_id: string;
  layer_id: string;
  frame_id: string;
  anchor_mm: PointMm;
  kind: "text" | "callout" | "dimension" | "note";
  text: string;
  rotation_deg?: RotationDeg;
  style_ref?: string;
}

export interface SpatialGroup {
  group_id: string;
  name: string;
  placement_ids: string[];
  layer_id: string;
}

export type VisualProperty = "rotation" | "translation_x" | "translation_y" | "scale_x" | "scale_y" | "flow" | "state" | "visibility";

export interface VisualBinding {
  binding_id: string;
  spatial_id: string;
  property: VisualProperty;
  part_id?: string;
  quantity: string;
  unit: string;
  integration: "direct" | "integrate";
  sign: 1 | -1;
  scale: number;
  offset: number;
  clamp?: { min: number; max: number };
  stale_after_ms: number;
}

export type RelationKind = "gear" | "belt" | "coupling" | "pulley" | "lead_screw" | "rack_pinion" | "hoist";

export interface SpatialRelation {
  relation_id: string;
  kind: RelationKind;
  from: { placement_id: string; port_id?: string };
  to: { placement_id: string; port_id?: string };
  ratio: number;
  unit: string;
  sign: 1 | -1;
  source: "explicit_model";
  model_ref?: string;
  metadata?: Record<string, unknown>;
}

export interface SpatialBindings {
  equipment: Array<{
    spatial_id: string;
    functional_id: string;
    role: "motor" | "drive" | "supply" | "sensor" | "controller" | "load" | "protection" | "connectivity"
      | "transmission" | "fluid" | "air" | "pneumatic" | "conveying" | "lifting" | "winding" | "motion";
    catalog_ref?: string;
  }>;
  telemetry: Array<{
    binding_id: string;
    spatial_id: string;
    quantity: string;
    unit: string;
    source: string;
    aggregation: "instant" | "mean" | "max" | "min" | "sum";
    stale_after_ms: number;
  }>;
  alarms: Array<{ binding_id: string; spatial_id: string; source: string }>;
  controls: Array<{ spatial_id: string; surface: string; commands: string[] }>;
  visual?: VisualBinding[];
}

export interface SpatialIntegrity {
  algorithm: "SHA-256";
  digest: string;
}

export interface SpatialDocument {
  contract: "controlcore.spatial/1";
  schema_version: 1;
  spatial_id: string;
  revision: number;
  title?: string;
  units: { length: "mm"; angle: "deg" };
  coordinate_system: { x: "right"; y: "up"; rotation: "counterclockwise" };
  frames: SpatialFrame[];
  placements: SpatialPlacement[];
  routes: SpatialRoute[];
  layers: SpatialLayer[];
  annotations: SpatialAnnotation[];
  groups: SpatialGroup[];
  bindings: SpatialBindings;
  relations?: SpatialRelation[];
  metadata: Record<string, unknown>;
  integrity: SpatialIntegrity;
}

export interface SymbolPort {
  port_id: string;
  label: string;
  domain: ConnectionDomain;
  connection_types: ConnectionType[];
  position_mm: PointMm;
  direction: "left" | "right" | "up" | "down" | "bidirectional";
  max_connections: number;
}

export type SymbolPrimitive =
  | { type: "rect"; x: number; y: number; width: number; height: number; rx?: number; fill?: string; stroke?: string; strokeWidth?: number }
  | { type: "circle"; cx: number; cy: number; r: number; fill?: string; stroke?: string; strokeWidth?: number }
  | { type: "line"; x1: number; y1: number; x2: number; y2: number; stroke?: string; strokeWidth?: number }
  | { type: "polyline"; points: Array<[number, number]>; fill?: string; stroke?: string; strokeWidth?: number }
  | { type: "polygon"; points: Array<[number, number]>; fill?: string; stroke?: string; strokeWidth?: number }
  | { type: "path"; d: string; fill?: string; stroke?: string; strokeWidth?: number }
  | { type: "text"; x: number; y: number; text: string; size?: number; anchor?: string; fill?: string };

export interface SymbolDefinition {
  id: string;
  label: string;
  category: string;
  equipment_kind?: string;
  family?: string;
  variant?: string;
  size: number;
  status_ring: boolean;
  hit_radius: number;
  primitives: SymbolPrimitive[];
  ports?: SymbolPort[];
  bbox_mm?: RectMm;
  rotation_policy?: "free" | "90" | "fixed";
  category_group?: string;
  dimensions_mm?: { width: number; height: number; depth?: number };
  moving_parts?: MovingPart[];
}

export interface SymbolCatalogEntry {
  catalog_id: string;
  version: string;
  equipment_kind: string;
  label: string;
  category: string;
  family?: string;
  variant?: string;
  symbol_id: string;
  functional_roles: string[];
  ports: SymbolPort[];
  compatibility?: Record<string, unknown>;
  metadata?: Record<string, unknown>;
}

export interface SymbolCatalog {
  contract: "controlcore.symbols/1";
  id: string;
  version: string;
  box: number;
  fallback_id: string;
  symbols: Record<string, SymbolDefinition>;
  entries?: SymbolCatalogEntry[];
  bindings: Array<{ selector: { kind?: string; model?: string; family?: string; variant?: string }; symbol_id: string; layer_id?: string }>;
}

export interface SceneDiagnostic {
  code: string;
  severity: "error" | "warning" | "info";
  message: string;
  path?: string;
  item_id?: string;
}

export interface SceneItem {
  id: string;
  kind: "level" | "area" | "equipment" | "route" | "annotation" | "aggregate";
  layer_id: string;
  layer_kind: LayerKind;
  order: number;
  transform: Matrix;
  geometry: { type: "rect"; x: number; y: number; width: number; height: number } | { type: "polygon" | "polyline"; points: PointMm[] };
  bounds: RectMm;
  label: string;
  accessible_label: string;
  symbol_id?: string | null;
  symbol_label?: string | null;
  status?: string | null;
  entity_ref?: { kind: string; id: string } | null;
  spatial_ref?: { kind: string; id: string } | null;
  frame_id?: string | null;
  level_id?: string | null;
  area_id?: string | null;
  lod_min: number;
  lod_max: number;
  selectable: boolean;
  provenance?: Provenance | null;
  metadata?: Record<string, unknown> | null;
  dynamic_label?: string;
  dynamic_state?: string;
  group_kind?: string;
  count?: number;
  center?: PointMm;
  visual?: SceneItemVisual;
}

export interface SceneItemVisual {
  rotation_deg?: number;
  translate_mm?: PointMm;
  scale?: { x: number; y: number };
  parts?: Record<string, { rotation_deg?: number; translate_mm?: PointMm; scale?: { x: number; y: number }; visible?: boolean }>;
  flow?: { active: boolean; phase: number; direction: 1 | -1 };
  opacity?: number;
}

export interface RenderFrame {
  id: string;
  parent: string | null;
  kind: FrameKind;
  label: string;
  level: number;
  bounds: RectMm;
}

export interface RenderArea {
  id: string;
  label: string;
  bounds: RectMm;
}

export interface SpatialScene {
  contract_version: "controlcore.scene/1";
  contract: "controlcore.scene/1";
  schema_version: 1;
  source: { contract: "controlcore.spatial/1"; spatial_id: string; revision: number; digest: string };
  units: { length: "mm"; angle: "deg" };
  layers: SpatialLayer[];
  items: SceneItem[];
  frames: RenderFrame[];
  levels: RenderFrame[];
  areas: RenderArea[];
  bounds: RectMm;
  level_aggregates: SceneItem[];
  area_aggregates: SceneItem[];
  group_aggregates: SceneItem[];
  site_aggregate: SceneItem | null;
  lod: { thresholds_px_per_mm: [number, number, number]; level: number };
  diagnostics: SceneDiagnostic[];
  stats: { frames: number; placements: number; routes: number; annotations: number; items: number };
  integrity: SpatialIntegrity;
}

export type SpatialSelection = {
  kind: "equipment" | "level" | "area" | "route" | "aggregate";
  id: string;
  item_id: string;
  entity_ref?: { kind: string; id: string } | null;
  spatial_ref?: { kind: string; id: string } | null;
  label: string;
};

export type ViewportState = { scale: number; tx: number; ty: number; lod: number; width?: number; height?: number };
export type SpatialMode = "view" | "operate" | "edit" | "simulate";

export interface SpatialComponentOptions {
  container: HTMLElement;
  scene: SpatialScene;
  symbolLibrary: SymbolCatalog;
  lodThresholds?: number[];
  maxNodes?: number;
  width?: number;
  height?: number;
  onSelect?: (selection: SpatialSelection | null) => void;
  onSelectionChange?: (selection: SpatialSelection[]) => void;
  onViewportChange?: (viewport: ViewportState) => void;
  onLodChange?: (detail: { lod: number; previous: number }) => void;
  onLayersChange?: (detail: { layer_id: string; visible: boolean; layers: SpatialLayer[] }) => void;
  onEditStart?: (detail: { item_id: string; mode: "move" | "resize" }) => void;
  onEdit?: (detail: { item_id: string; mode: "move" | "resize"; dx: number; dy: number; factor?: number }) => void;
  onEditEnd?: (detail: { item_id: string; mode: "move" | "resize" }) => void;
}

export interface SpatialComponentLike {
  mount(): SpatialComponentLike;
  setScene(scene: SpatialScene, options?: { fit?: boolean }): SpatialComponentLike;
  updateScene(scene: SpatialScene, options?: { fit?: boolean }): SpatialComponentLike;
  setEditing(enabled: boolean): void;
  fit(padding?: number): SpatialComponentLike;
  fitBounds(bounds: RectMm, padding?: number): SpatialComponentLike;
  getFitViewport(padding?: number): { scale: number; tx: number; ty: number } | null;
  getItemsBounds(ids: string[]): RectMm | null;
  getItemsViewport(ids: string[], options?: { padding?: number; maxZoomFactor?: number }): { scale: number; tx: number; ty: number } | null;
  getItemsClientBounds(ids: string[]): RectMm | null;
  fitLevel(levelId: string): SpatialComponentLike;
  fitArea(areaId: string): SpatialComponentLike;
  navigateLevel(direction: number): SpatialComponentLike;
  setViewport(viewport: Partial<ViewportState>): ViewportState;
  getViewport(): ViewportState;
  zoomAt(factor: number, clientX?: number | null, clientY?: number | null): ViewportState;
  panBy(dx: number, dy: number): ViewportState;
  selectItem(itemId: string): SpatialSelection | null;
  clearSelection(options?: { announce?: boolean }): void;
  getSelection(): SpatialSelection | null;
  getSelectionList(): SpatialSelection[];
  setSelection(itemIds: string | string[], options?: { announce?: boolean; focus?: boolean }): SpatialSelection[];
  toggleSelection(itemId: string): SpatialSelection[];
  setLayerVisibility(layerId: string, visible: boolean): SpatialComponentLike;
  toggleLayer(layerId: string): SpatialComponentLike;
  getLayers(): SpatialLayer[];
  getLevels(): RenderFrame[];
  getStats(): Record<string, unknown>;
  patchItems(patches: Array<{ id: string; patch: Record<string, unknown> }>): string[];
  hitTest(clientX: number, clientY: number): SceneItem | null;
  hitTestWorld(point: PointMm): SceneItem | null;
  renderNow(): Record<string, unknown>;
  destroy(): void;
}

export interface SpatialCore {
  geometry: Record<string, (...args: never[]) => unknown> & Record<string, unknown>;
  sceneCore: Record<string, unknown>;
  SYMBOL_LIBRARY: SymbolCatalog;
  symbolLibrary: { resolve: (...args: unknown[]) => unknown; selectorMatches: (...args: unknown[]) => boolean };
  renderers: Record<string, new (container: HTMLElement, options: Record<string, unknown>) => unknown>;
  SpatialComponent: new (options: SpatialComponentOptions) => SpatialComponentLike;
  SCENE_CONTRACT: string;
  DEFAULT_LOD_THRESHOLDS: number[];
}

export interface ControlCoreSpatial2DProps {
  document: SpatialDocument;
  catalog: SymbolCatalog;
  mode?: SpatialMode;
  projection?: "2d" | "iso";
  height?: number | string;
  className?: string;
  maxNodes?: number;
  onSelectionChange?: (selection: SpatialSelection | null) => void;
  onSelectionListChange?: (selection: SpatialSelection[]) => void;
  onViewportChange?: (viewport: ViewportState) => void;
  onEdit?: (detail: { item_id: string; mode: "move" | "resize"; dxMm: number; dyMm: number; factor?: number }) => void;
  onEditStart?: (detail: { item_id: string; mode: "move" | "resize" }) => void;
  onEditEnd?: (detail: { item_id: string; mode: "move" | "resize" }) => void;
  onDiagnostic?: (diagnostic: SceneDiagnostic) => void;
}

export interface ControlCoreSpatial2DHandle {
  fit(): void;
  fitArea(areaId: string): void;
  fitLevel(levelId: string): void;
  zoomIn(): void;
  zoomOut(): void;
  setLayerVisibility(layerId: string, visible: boolean): void;
  getLayers(): SpatialLayer[];
  getStats(): Record<string, unknown>;
  getSelection(): SpatialSelection | null;
  getSelectionList(): SpatialSelection[];
  setSelection(itemIds: string | string[]): void;
  applyPatches(patches: Array<{ id: string; patch: Record<string, unknown> }>): void;
  renderNow(): void;
  panBy(dx: number, dy: number): void;
  hitTestWorld(x: number, y: number): SceneItem | null;
  getViewport(): ViewportState;
  setViewport(viewport: Partial<ViewportState>): void;
  getFitViewport(padding?: number): { scale: number; tx: number; ty: number } | null;
  getItemsBounds(ids: string[]): RectMm | null;
  getItemsViewport(ids: string[], options?: { padding?: number; maxZoomFactor?: number }): { scale: number; tx: number; ty: number } | null;
  getItemsClientBounds(ids: string[]): RectMm | null;
}
