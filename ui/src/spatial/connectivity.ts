import { portsForSymbol } from "./catalog";
import { isValidConnectionType } from "./contracts";
import type {
  ConnectionDomain,
  SceneDiagnostic,
  SpatialDocument,
  SpatialRoute,
  SymbolCatalog,
} from "./types";

export interface FunctionalEquipment {
  functional_id: string;
  kind: string;
  label?: string;
}

export interface FunctionalConnection {
  connection_id: string;
  from_functional_id: string;
  to_functional_id: string;
  domain: ConnectionDomain;
  connection_type: string;
}

export interface ValidationResult {
  valid: boolean;
  issues: Array<{ code: string; message: string; path?: string }>;
}

/**
 * Puerto de solo lectura hacia la topología funcional existente.
 * La estación no escribe topología; solo comprueba referencias.
 */
export interface FunctionalTopologyPort {
  listEquipment(): Promise<FunctionalEquipment[]>;
  listConnections(equipmentId: string): Promise<FunctionalConnection[]>;
  validateBinding(binding: { spatial_id: string; functional_id: string }): ValidationResult;
}

type PortUsage = { count: number; max: number; placement_id: string; port_id: string };

function diag(code: string, message: string, path?: string, itemId?: string): SceneDiagnostic {
  return { code, severity: "error", message, path, ...(itemId ? { item_id: itemId } : {}) };
}

function resolvePort(document: SpatialDocument, catalog: SymbolCatalog, placementId: string, portId: string) {
  const placement = document.placements.find((entry) => entry.placement_id === placementId);
  if (!placement) return undefined;
  return portsForSymbol(catalog, placement.symbol_id || placement.catalog_ref).find((entry) => entry.port_id === portId);
}

/**
 * Valida coherencia estructural de rutas: dominio/tipo, puertos, cardinalidad,
 * extremos y ciclos mecánicos. No certifica corrección eléctrica, mecánica ni
 * de seguridad, y no crea ni modifica topología funcional.
 */
export function validateConnectivity(document: SpatialDocument, catalog: SymbolCatalog): SceneDiagnostic[] {
  const out: SceneDiagnostic[] = [];
  const usage = new Map<string, PortUsage>();
  const mechanicalEdges: Array<[string, string, string]> = [];

  for (const [index, route] of document.routes.entries()) {
    if (!isValidConnectionType(route.domain, route.connection_type)) {
      out.push(diag("SPATIAL_PORT_DOMAIN_MISMATCH", `Tipo '${route.connection_type}' incompatible con '${route.domain}'.`, `/routes/${index}`, route.route_id));
    }
    if (!document.layers.some((layer) => layer.layer_id === route.layer_id)) {
      out.push(diag("SPATIAL_LAYER_MISSING", `Capa inexistente '${route.layer_id}'.`, `/routes/${index}`, route.route_id));
    }
    if (!Array.isArray(route.waypoints_mm) || route.waypoints_mm.length < 2) {
      out.push(diag("SPATIAL_ROUTE_DEGENERATE", `Ruta '${route.route_id}' con menos de 2 puntos.`, `/routes/${index}`, route.route_id));
    }
    if (route.bus_ref && route.domain !== "communication") {
      out.push(diag("SPATIAL_ROUTE_BUS", `bus_ref solo se admite en comunicación ('${route.route_id}').`, `/routes/${index}`, route.route_id));
    }
    if (route.domain === "communication" && !route.bus_ref && (route.from.kind === "unconnected" || route.to.kind === "unconnected")) {
      out.push(diag("SPATIAL_ROUTE_POINT_TO_POINT", `La comunicación punto a punto '${route.route_id}' requiere dos extremos.`, `/routes/${index}`, route.route_id));
    }

    if (route.domain === "mechanical" && route.from.kind === "port" && route.to.kind === "port") {
      mechanicalEdges.push([route.route_id, route.from.placement_id, route.to.placement_id]);
    }

    for (const [endpointIndex, endpoint] of [route.from, route.to].entries()) {
      if (endpoint.kind === "port") {
        if (!document.placements.some((entry) => entry.placement_id === endpoint.placement_id)) {
          out.push(diag("SPATIAL_ROUTE_ORPHAN", `Extremo de ruta '${route.route_id}' sin colocación.`, `/routes/${index}/${endpointIndex}`, route.route_id));
          continue;
        }
        const port = resolvePort(document, catalog, endpoint.placement_id, endpoint.port_id);
        if (!port) {
          out.push(diag("SPATIAL_PORT_MISSING", `Puerto inexistente '${endpoint.placement_id}/${endpoint.port_id}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
          continue;
        }
        if (port.domain !== route.domain || !port.connection_types.includes(route.connection_type)) {
          out.push(diag("SPATIAL_PORT_DOMAIN_MISMATCH", `Dominio o tipo incompatible en '${route.route_id}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
        }
        const key = `${endpoint.placement_id}/${endpoint.port_id}`;
        const current = usage.get(key) || { count: 0, max: port.max_connections, placement_id: endpoint.placement_id, port_id: endpoint.port_id };
        current.count += 1;
        usage.set(key, current);
        if (current.count > current.max) {
          out.push(diag("SPATIAL_PORT_OVERFLOW", `Cardinalidad excedida en '${key}' (${current.count}/${current.max}).`, `/routes/${index}/${endpointIndex}`, route.route_id));
        }
      } else if (endpoint.kind === "anchor") {
        if (!document.frames.some((frame) => frame.frame_id === endpoint.frame_id)
          || !Number.isFinite(endpoint.point_mm?.x) || !Number.isFinite(endpoint.point_mm?.y)) {
          out.push(diag("SPATIAL_ROUTE_ORPHAN", `Extremo de ruta '${route.route_id}' sin marco o punto válido.`, `/routes/${index}/${endpointIndex}`, route.route_id));
        }
      } else if (endpoint.kind !== "unconnected") {
        out.push(diag("SPATIAL_ROUTE_ORPHAN", `Extremo no resoluble en '${route.route_id}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
      }
    }
  }

  if (detectCycle(mechanicalEdges)) {
    out.push(diag("SPATIAL_MECHANICAL_CYCLE", "Ciclo mecánico detectado en un mismo eje.", "/routes"));
  }
  return out;
}

function detectCycle(edges: Array<[string, string, string]>): boolean {
  const adjacency = new Map<string, Array<{ node: string; route: string }>>();
  for (const [routeId, from, to] of edges) {
    if (from === to) return true;
    if (!adjacency.has(from)) adjacency.set(from, []);
    if (!adjacency.has(to)) adjacency.set(to, []);
    adjacency.get(from)!.push({ node: to, route: routeId });
    adjacency.get(to)!.push({ node: from, route: routeId });
  }
  const visited = new Set<string>();
  const walk = (node: string, parent: string | null): boolean => {
    visited.add(node);
    for (const edge of adjacency.get(node) || []) {
      if (edge.node === parent) continue;
      if (visited.has(edge.node)) return true;
      if (walk(edge.node, node)) return true;
    }
    return false;
  };
  for (const node of adjacency.keys()) {
    if (!visited.has(node) && walk(node, null)) return true;
  }
  return false;
}

export type ConnectionReport = {
  routes: number;
  by_domain: Record<ConnectionDomain, number>;
  by_type: Record<string, number>;
  placements_with_routes: number;
  ports_used: number;
  functional_refs: number;
  buses: string[];
  diagnostics: number;
  meets_domains: boolean;
};

export function connectionReport(document: SpatialDocument, catalog: SymbolCatalog): ConnectionReport {
  const byDomain: Record<ConnectionDomain, number> = { electrical: 0, mechanical: 0, communication: 0, containment: 0, hydraulic: 0, pneumatic: 0 };
  const byType: Record<string, number> = {};
  const placements = new Set<string>();
  const ports = new Set<string>();
  const buses = new Set<string>();
  for (const route of document.routes) {
    byDomain[route.domain] += 1;
    byType[route.connection_type] = (byType[route.connection_type] || 0) + 1;
    if (route.bus_ref) buses.add(route.bus_ref);
    for (const endpoint of [route.from, route.to]) {
      if (endpoint.kind === "port") {
        placements.add(endpoint.placement_id);
        ports.add(`${endpoint.placement_id}/${endpoint.port_id}`);
      }
    }
  }
  const diagnostics = validateConnectivity(document, catalog).length;
  return {
    routes: document.routes.length,
    by_domain: byDomain,
    by_type: byType,
    placements_with_routes: placements.size,
    ports_used: ports.size,
    functional_refs: document.routes.filter((route) => Boolean(route.functional_connection_ref)).length,
    buses: [...buses].sort(),
    diagnostics,
    meets_domains: byDomain.electrical > 0 && byDomain.mechanical > 0 && byDomain.communication > 0,
  };
}

export function routesForPlacement(document: SpatialDocument, placementId: string): SpatialRoute[] {
  return document.routes.filter((route) =>
    (route.from.kind === "port" && route.from.placement_id === placementId)
    || (route.to.kind === "port" && route.to.placement_id === placementId));
}

/**
 * Comprueba las referencias funcionales contra un puerto de solo lectura.
 * Devuelve diagnósticos; no repara ni reescribe la topología.
 */
export async function validateFunctionalReferences(
  document: SpatialDocument,
  topology: FunctionalTopologyPort,
  options: { strict?: boolean } = {},
): Promise<SceneDiagnostic[]> {
  const out: SceneDiagnostic[] = [];
  const equipment = await topology.listEquipment();
  const available = new Set(equipment.map((entry) => entry.functional_id));
  for (const binding of document.bindings.equipment) {
    if (!available.has(binding.functional_id)) {
      out.push({
        code: "SPATIAL_BINDING_ORPHAN",
        severity: options.strict ? "error" : "warning",
        message: `Referencia funcional inexistente '${binding.functional_id}'.`,
        path: "/bindings/equipment",
        item_id: binding.spatial_id,
      });
    }
  }
  for (const route of document.routes) {
    if (!route.functional_connection_ref) continue;
    const endpoints = [route.from, route.to]
      .filter((endpoint): endpoint is Extract<typeof endpoint, { kind: "port" }> => endpoint.kind === "port")
      .map((endpoint) => document.bindings.equipment.find((binding) => binding.spatial_id === endpoint.placement_id)?.functional_id)
      .filter((value): value is string => Boolean(value));
    let found = false;
    for (const functionalId of endpoints) {
      const connections = await topology.listConnections(functionalId);
      if (connections.some((connection) => connection.connection_id === route.functional_connection_ref)) {
        found = true;
        break;
      }
    }
    if (!found) {
      out.push({
        code: "SPATIAL_REFERENCE_STALE",
        severity: options.strict ? "error" : "warning",
        message: `Referencia de conexión no encontrada '${route.functional_connection_ref}'.`,
        path: "/routes",
        item_id: route.route_id,
      });
    }
  }
  return out;
}
