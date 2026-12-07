import { validateConnectivity } from "./connectivity";
import type {
  SceneDiagnostic,
  SpatialDocument,
  SpatialPlacement,
  SpatialRelation,
  SymbolCatalog,
} from "./types";

/**
 * B47.4 — composición de máquinas.
 *
 * Una ruta es estructura gráfica. Solo una relación `explicit_model` define
 * acoplamiento cinemático. La composición no crea física, no calcula pares y no
 * escribe en el documento.
 */

export type CompositionSummary = {
  components: number;
  by_category: Record<string, number>;
  connections: number;
  by_domain: Record<string, number>;
  graphical_routes: number;
  functional_relations: number;
  relation_kinds: Record<string, number>;
  unbound_components: number;
};

const ROTATIONAL_KINDS = new Set(["motor", "gearmotor", "reducer", "gear", "shaft", "coupling", "flywheel", "fan", "pump", "compressor", "winder", "unwinder"]);
const DRIVEN_KINDS = new Set(["pump", "fan", "compressor", "conveyor", "roller", "winder", "unwinder", "hoist", "pulley", "lead_screw", "multi_axis", "gearmotor", "reducer", "web", "duct", "tank", "air_tank", "positioning_table"]);

const RELATION_ENDPOINTS: Record<string, { from: Set<string>; to: Set<string> }> = {
  gear: { from: ROTATIONAL_KINDS, to: new Set([...ROTATIONAL_KINDS, "reducer", "gearmotor"]) },
  belt: { from: new Set([...ROTATIONAL_KINDS, "conveyor"]), to: new Set([...DRIVEN_KINDS, "roller", "pulley"]) },
  coupling: { from: ROTATIONAL_KINDS, to: new Set([...ROTATIONAL_KINDS, ...DRIVEN_KINDS]) },
  pulley: { from: new Set([...ROTATIONAL_KINDS, "pulley"]), to: new Set([...ROTATIONAL_KINDS, "pulley", "hoist", "cable", "load"]) },
  lead_screw: { from: new Set([...ROTATIONAL_KINDS, "lead_screw"]), to: new Set(["positioning_table", "linear_guide", "multi_axis", "lead_screw"]) },
  rack_pinion: { from: new Set([...ROTATIONAL_KINDS, "gear"]), to: new Set(["positioning_table", "linear_guide", "multi_axis"]) },
  hoist: { from: new Set([...ROTATIONAL_KINDS, "hoist"]), to: new Set(["hoist", "pulley", "cable", "load"]) },
};

function kindOf(placement: SpatialPlacement, catalog?: SymbolCatalog): string {
  if (placement.equipment_kind) return placement.equipment_kind;
  const symbolId = placement.symbol_id || placement.catalog_ref;
  if (catalog && symbolId) {
    const kind = catalog.symbols[symbolId]?.equipment_kind;
    if (kind) return kind;
  }
  return symbolId?.split(".").slice(-1)[0] || "unknown";
}

function diag(code: string, severity: SceneDiagnostic["severity"], message: string, path: string, itemId?: string): SceneDiagnostic {
  return { code, severity, message, path, ...(itemId ? { item_id: itemId } : {}) };
}

function hasCycle(relations: SpatialRelation[]): boolean {
  const adjacency = new Map<string, string[]>();
  for (const relation of relations) {
    const left = relation.from.placement_id;
    const right = relation.to.placement_id;
    if (left === right) return true;
    if (!adjacency.has(left)) adjacency.set(left, []);
    if (!adjacency.has(right)) adjacency.set(right, []);
    adjacency.get(left)!.push(right);
    adjacency.get(right)!.push(left);
  }
  const visited = new Set<string>();
  const walk = (node: string, parent: string | null): boolean => {
    visited.add(node);
    for (const neighbor of adjacency.get(node) || []) {
      if (neighbor === parent) continue;
      if (visited.has(neighbor) || walk(neighbor, node)) return true;
    }
    return false;
  };
  for (const node of adjacency.keys()) {
    if (!visited.has(node) && walk(node, null)) return true;
  }
  return false;
}

export function buildComposition(document: SpatialDocument, catalog?: SymbolCatalog): CompositionSummary {
  const byCategory: Record<string, number> = {};
  for (const placement of document.placements) {
    const kind = kindOf(placement, catalog);
    byCategory[kind] = (byCategory[kind] || 0) + 1;
  }
  const byDomain: Record<string, number> = {};
  for (const route of document.routes) byDomain[route.domain] = (byDomain[route.domain] || 0) + 1;
  const relationKinds: Record<string, number> = {};
  for (const relation of document.relations || []) relationKinds[relation.kind] = (relationKinds[relation.kind] || 0) + 1;
  const bound = new Set([
    ...document.bindings.equipment.map((entry) => entry.spatial_id),
    ...(document.relations || []).flatMap((relation) => [relation.from.placement_id, relation.to.placement_id]),
  ]);
  return {
    components: document.placements.length,
    by_category: byCategory,
    connections: document.routes.length,
    by_domain: byDomain,
    graphical_routes: document.routes.length,
    functional_relations: (document.relations || []).length,
    relation_kinds: relationKinds,
    unbound_components: document.placements.filter((placement) => !bound.has(placement.placement_id)).length,
  };
}

export function validateRelationRules(document: SpatialDocument, catalog?: SymbolCatalog): SceneDiagnostic[] {
  const out: SceneDiagnostic[] = [];
  const placements = new Map(document.placements.map((placement) => [placement.placement_id, placement]));
  const ids = new Set<string>();
  const relations = document.relations || [];
  for (const [index, relation] of relations.entries()) {
    const path = `/relations/${index}`;
    if (!relation.relation_id || ids.has(relation.relation_id)) {
      out.push(diag("SPATIAL_RELATION_DUPLICATE", "error", `Relación vacía o repetida '${relation.relation_id}'.`, path));
    }
    ids.add(relation.relation_id);
    const endpoints = RELATION_ENDPOINTS[relation.kind];
    if (!endpoints) {
      out.push(diag("SPATIAL_RELATION_KIND", "error", `Tipo de relación desconocido '${relation.kind}'.`, path, relation.relation_id));
      continue;
    }
    const from = placements.get(relation.from?.placement_id);
    const to = placements.get(relation.to?.placement_id);
    if (!from || !to) {
      out.push(diag("SPATIAL_RELATION_ORPHAN", "error", "Extremo de relación inexistente.", path, relation.relation_id));
      continue;
    }
    if (from.placement_id === to.placement_id) {
      out.push(diag("SPATIAL_RELATION_SELF", "error", "Relación de un componente consigo mismo.", path, relation.relation_id));
    }
    const fromKind = kindOf(from, catalog);
    const toKind = kindOf(to, catalog);
    if (!endpoints.from.has(fromKind)) {
      out.push(diag("SPATIAL_RELATION_COMPATIBILITY", "error", `'${relation.kind}' no admite origen '${fromKind}'.`, path, relation.relation_id));
    }
    if (!endpoints.to.has(toKind)) {
      out.push(diag("SPATIAL_RELATION_COMPATIBILITY", "error", `'${relation.kind}' no admite destino '${toKind}'.`, path, relation.relation_id));
    }
    if (!Number.isFinite(relation.ratio) || relation.ratio === 0) {
      out.push(diag("SPATIAL_RELATION_RATIO", "error", "Relación finita distinta de cero requerida.", path, relation.relation_id));
    }
    if (relation.kind === "lead_screw" && relation.unit !== "mm/rev") {
      out.push(diag("SPATIAL_RELATION_UNIT", "error", "Husillo requiere mm/rev.", path, relation.relation_id));
    } else if ((relation.kind === "hoist" || relation.kind === "rack_pinion") && !["ratio", "mm/rev"].includes(relation.unit)) {
      out.push(diag("SPATIAL_RELATION_UNIT", "error", "La relación requiere ratio o mm/rev.", path, relation.relation_id));
    } else if (!["lead_screw", "hoist", "rack_pinion"].includes(relation.kind) && relation.unit !== "ratio") {
      out.push(diag("SPATIAL_RELATION_UNIT", "error", "Relación adimensional requiere unit 'ratio'.", path, relation.relation_id));
    }
    if (relation.source !== "explicit_model") {
      out.push(diag("SPATIAL_RELATION_SOURCE", "error", "Una relación exige modelo explícito.", path, relation.relation_id));
    }
        for (const [end, endpoint] of [["from", relation.from], ["to", relation.to]] as const) {
      if (endpoint.port_id && catalog) {
        const placement = end === "from" ? from : to;
        const symbolId = placement.symbol_id || placement.catalog_ref;
        const ports = symbolId ? catalog.symbols[symbolId]?.ports || [] : [];
        if (!ports.some((port) => port.port_id === endpoint.port_id)) {
          out.push(diag("SPATIAL_RELATION_PORT", "error", `Puerto '${endpoint.port_id}' no declarado en '${placement.placement_id}'.`, path, relation.relation_id));
        }
      }
    }
  }
  if (hasCycle(relations)) {
    out.push(diag("SPATIAL_RELATION_CYCLE", "error", "Ciclo de relaciones explícitas.", "/relations"));
  }
  return out;
}

export function validateComposition(document: SpatialDocument, catalog: SymbolCatalog): SceneDiagnostic[] {
  return [...validateConnectivity(document, catalog), ...validateRelationRules(document, catalog)];
}

export function compositionLabel(relation: SpatialRelation): string {
  if (relation.kind === "lead_screw") return `Husillo ${relation.ratio} mm/rev`;
  return `${relation.kind} ${relation.ratio}:1`;
}
