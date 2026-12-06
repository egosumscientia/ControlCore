import type {
  ConnectionDomain,
  ConnectionType,
  RectMm,
  SymbolCatalog,
  SymbolCatalogEntry,
  SymbolDefinition,
  SymbolPort,
  SymbolPrimitive,
} from "./types";

type Role = SymbolCatalogEntry["functional_roles"][number];

type Spec = {
  id: string;
  label: string;
  kind: string;
  role: Role;
  family?: string;
  variant?: string;
};

const BBOX: RectMm = { x: -350, y: -250, width: 700, height: 500 };

function port(
  port_id: string,
  label: string,
  domain: ConnectionDomain,
  connection_types: ConnectionType[],
  x: number,
  y: number,
  direction: SymbolPort["direction"],
  max_connections = 1024,
): SymbolPort {
  return { port_id, label, domain, connection_types, position_mm: { x, y }, direction, max_connections };
}

const ELECTRICAL_POWER: ConnectionType[] = ["power_ac", "power_dc"];
const COMMUNICATION: ConnectionType[] = ["ethernet", "modbus_rtu", "modbus_tcp", "profinet", "opc_ua", "spi", "i2c", "uart"];

const MOTOR_PORTS: SymbolPort[] = [
  port("power", "Alimentación", "electrical", ELECTRICAL_POWER, -350, 0, "left"),
  port("shaft", "Eje mecánico", "mechanical", ["shaft", "coupling", "brake"], 350, 0, "right", 1024),
  port("earth", "Tierra", "electrical", ["earth"], -350, -180, "left"),
];
const DRIVE_PORTS: SymbolPort[] = [
  port("power_in", "Entrada de potencia", "electrical", ELECTRICAL_POWER, -350, 80, "left"),
  port("motor_out", "Salida a motor", "electrical", ELECTRICAL_POWER, 350, 80, "right"),
  port("control", "Señal de control", "electrical", ["control_signal", "field"], -350, -80, "left"),
  port("comm", "Comunicación", "communication", COMMUNICATION, 350, -80, "right"),
  port("earth", "Tierra", "electrical", ["earth"], 0, -250, "down"),
];
const SUPPLY_PORTS: SymbolPort[] = [
  port("ac_in", "Entrada AC", "electrical", ["power_ac"], -350, 0, "left"),
  port("dc_out", "Salida DC", "electrical", ["power_dc"], 350, 0, "right"),
  port("earth", "Tierra", "electrical", ["earth"], 0, -250, "down"),
];
const SENSOR_PORTS: SymbolPort[] = [
  port("signal", "Señal", "electrical", ["control_signal", "field"], -350, 0, "left"),
  port("comm", "Comunicación", "communication", COMMUNICATION, 350, 0, "right"),
  port("mount", "Montaje", "mechanical", ["mount"], 0, -250, "down", 1024),
];
const CONTROLLER_PORTS: SymbolPort[] = [
  port("power", "Alimentación", "electrical", ["power_dc"], -350, -120, "left"),
  port("io", "E/S de campo", "electrical", ["control_signal", "field"], -350, 120, "left"),
  port("comm", "Comunicación", "communication", COMMUNICATION, 350, 0, "right", 64),
  port("earth", "Tierra", "electrical", ["earth"], 0, -250, "down"),
];
const LOAD_PORTS: SymbolPort[] = [
  port("shaft", "Eje", "mechanical", ["shaft", "coupling", "linear"], -350, 0, "left", 1024),
  port("mount", "Montaje", "mechanical", ["mount"], 0, -250, "down", 1024),
  port("brake", "Freno", "mechanical", ["brake"], 350, 0, "right", 1024),
];
const PROTECTION_PORTS: SymbolPort[] = [
  port("power_in", "Entrada", "electrical", ELECTRICAL_POWER, -350, 0, "left"),
  port("power_out", "Salida", "electrical", ELECTRICAL_POWER, 350, 0, "right"),
  port("earth", "Tierra", "electrical", ["earth"], 0, -250, "down"),
];
const CONNECTIVITY_PORTS: SymbolPort[] = [
  port("in", "Entrada", "electrical", ["power_ac", "power_dc", "control_signal", "field", "earth"], -350, 0, "left", 64),
  port("out", "Salida", "electrical", ["power_ac", "power_dc", "control_signal", "field", "earth"], 350, 0, "right", 64),
  port("tray", "Bandeja", "containment", ["cable_tray", "conduit"], 0, -250, "down", 32),
];

const MOTORS: Spec[] = [
  { id: "cc.motor.dc.pm", label: "Motor DC imán permanente", kind: "motor", role: "motor", family: "dc", variant: "pm" },
  { id: "cc.motor.dc.separately_excited", label: "Motor DC excitación independiente", kind: "motor", role: "motor", family: "dc", variant: "separately_excited" },
  { id: "cc.motor.dc.shunt", label: "Motor DC shunt", kind: "motor", role: "motor", family: "dc", variant: "shunt" },
  { id: "cc.motor.dc.series", label: "Motor DC serie", kind: "motor", role: "motor", family: "dc", variant: "series" },
  { id: "cc.motor.bldc.trapezoidal", label: "Motor BLDC trapezoidal", kind: "motor", role: "motor", family: "bldc", variant: "trapezoidal" },
  { id: "cc.motor.pmsm.spm", label: "Motor PMSM SPM", kind: "motor", role: "motor", family: "pmsm", variant: "spm" },
  { id: "cc.motor.pmsm.ipm", label: "Motor PMSM IPM", kind: "motor", role: "motor", family: "pmsm", variant: "ipm" },
  { id: "cc.motor.induction.squirrel_cage", label: "Motor de inducción jaula", kind: "motor", role: "motor", family: "induction", variant: "squirrel_cage" },
  { id: "cc.motor.induction.wound_rotor", label: "Motor de inducción rotor bobinado", kind: "motor", role: "motor", family: "induction", variant: "wound_rotor" },
  { id: "cc.motor.synchronous.salient", label: "Motor síncrono saliente", kind: "motor", role: "motor", family: "synchronous", variant: "salient" },
  { id: "cc.motor.synchronous.cylindrical", label: "Motor síncrono cilíndrico", kind: "motor", role: "motor", family: "synchronous", variant: "cylindrical" },
  { id: "cc.motor.stepper.pm", label: "Motor paso a paso PM", kind: "motor", role: "motor", family: "stepper", variant: "pm" },
  { id: "cc.motor.stepper.vr", label: "Motor paso a paso reluctancia variable", kind: "motor", role: "motor", family: "stepper", variant: "vr" },
  { id: "cc.motor.stepper.hybrid", label: "Motor paso a paso híbrido", kind: "motor", role: "motor", family: "stepper", variant: "hybrid" },
  { id: "cc.motor.srm.analytic", label: "Motor SRM mapa analítico", kind: "motor", role: "motor", family: "srm", variant: "analytic" },
  { id: "cc.motor.srm.tabulated", label: "Motor SRM mapa tabulado", kind: "motor", role: "motor", family: "srm", variant: "tabulated" },
];

const DRIVES: Spec[] = [
  { id: "cc.drive.h_bridge_dc", label: "Puente H DC", kind: "drive", role: "drive" },
  { id: "cc.drive.inverter_lv", label: "Inversor trifásico LV", kind: "drive", role: "drive" },
  { id: "cc.drive.inverter_hv", label: "Inversor trifásico HV", kind: "drive", role: "drive" },
  { id: "cc.drive.srm_bridge", label: "Puente asimétrico SRM", kind: "drive", role: "drive" },
  { id: "cc.drive.stepper", label: "Driver de paso a paso", kind: "drive", role: "drive" },
  { id: "cc.drive.servo", label: "Servo drive", kind: "drive", role: "drive" },
  { id: "cc.drive.vfd", label: "Variador de frecuencia", kind: "drive", role: "drive" },
];

const SUPPLIES: Spec[] = [
  { id: "cc.supply.acdc_24", label: "Fuente AC/DC 24 V", kind: "supply", role: "supply" },
  { id: "cc.supply.acdc_48", label: "Fuente AC/DC 48 V", kind: "supply", role: "supply" },
  { id: "cc.supply.dc_bus", label: "Bus DC", kind: "supply", role: "supply" },
  { id: "cc.supply.field", label: "Fuente de campo", kind: "supply", role: "supply" },
  { id: "cc.supply.precharge", label: "Circuito de precarga", kind: "supply", role: "supply" },
  { id: "cc.supply.brake_chopper", label: "Chopper de frenado", kind: "supply", role: "supply" },
  { id: "cc.supply.transformer", label: "Transformador", kind: "supply", role: "supply" },
];

const SENSORS: Spec[] = [
  { id: "cc.sensor.encoder_incremental", label: "Encoder incremental", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.encoder_absolute", label: "Encoder absoluto", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.resolver", label: "Resolver", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.hall", label: "Sensor Hall", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.current", label: "Sensor de corriente", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.voltage", label: "Sensor de tensión", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.pt1000", label: "Sensor PT1000", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.torque", label: "Sensor de par", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.speed", label: "Sensor de velocidad", kind: "sensor", role: "sensor" },
  { id: "cc.sensor.proximity", label: "Sensor de posición y proximidad", kind: "sensor", role: "sensor" },
];

const CONTROLLERS: Spec[] = [
  { id: "cc.controller.esp32_s3", label: "Controlador ESP32-S3", kind: "controller", role: "controller" },
  { id: "cc.controller.s7_1200_g2", label: "PLC S7-1200 G2", kind: "controller", role: "controller" },
  { id: "cc.controller.hybrid", label: "Controlador híbrido PLC+ESP32", kind: "controller", role: "controller" },
  { id: "cc.controller.hil", label: "Adaptador HIL", kind: "controller", role: "controller" },
  { id: "cc.controller.virtual_plc", label: "PLC virtual", kind: "controller", role: "controller" },
];

const LOADS: Spec[] = [
  { id: "cc.load.inertial", label: "Carga inercial", kind: "load", role: "load" },
  { id: "cc.load.conveyor", label: "Transportador", kind: "load", role: "load" },
  { id: "cc.load.pump_fan", label: "Bomba o ventilador", kind: "load", role: "load" },
  { id: "cc.load.dynamometer", label: "Dinamómetro", kind: "load", role: "load" },
  { id: "cc.load.linear_actuator", label: "Actuador lineal", kind: "load", role: "load" },
  { id: "cc.load.brake", label: "Freno", kind: "load", role: "load" },
  { id: "cc.load.friction", label: "Carga de fricción", kind: "load", role: "load" },
  { id: "cc.load.user_defined", label: "Carga definida por usuario", kind: "load", role: "load" },
];

const PROTECTIONS: Spec[] = [
  { id: "cc.protection.fuse", label: "Fusible", kind: "protection", role: "protection" },
  { id: "cc.protection.breaker", label: "Magnetotérmico", kind: "protection", role: "protection" },
  { id: "cc.protection.contactor", label: "Contactor", kind: "protection", role: "protection" },
  { id: "cc.protection.overload", label: "Relé térmico", kind: "protection", role: "protection" },
  { id: "cc.protection.over_under_voltage", label: "Protección de sobretensión y subtensión", kind: "protection", role: "protection" },
  { id: "cc.protection.phase_loss", label: "Protección de pérdida de fase", kind: "protection", role: "protection" },
  { id: "cc.protection.watchdog", label: "Watchdog", kind: "protection", role: "protection" },
  { id: "cc.protection.safety_relay", label: "Relé de seguridad y STO", kind: "protection", role: "protection" },
];

const CONNECTIVITY: Spec[] = [
  { id: "cc.connectivity.terminal", label: "Bornera", kind: "connectivity", role: "connectivity" },
  { id: "cc.connectivity.junction", label: "Caja de unión", kind: "connectivity", role: "connectivity" },
  { id: "cc.connectivity.tray", label: "Bandeja portacables", kind: "connectivity", role: "connectivity" },
  { id: "cc.connectivity.connector", label: "Conector industrial", kind: "connectivity", role: "connectivity" },
  { id: "cc.connectivity.ground_bar", label: "Barra de tierra", kind: "connectivity", role: "connectivity" },
];

const ALL_SPECS = [...MOTORS, ...DRIVES, ...SUPPLIES, ...SENSORS, ...CONTROLLERS, ...LOADS, ...PROTECTIONS, ...CONNECTIVITY];

const PORTS_BY_KIND: Record<string, SymbolPort[]> = {
  motor: MOTOR_PORTS,
  drive: DRIVE_PORTS,
  supply: SUPPLY_PORTS,
  sensor: SENSOR_PORTS,
  controller: CONTROLLER_PORTS,
  load: LOAD_PORTS,
  protection: PROTECTION_PORTS,
  connectivity: CONNECTIVITY_PORTS,
  structure: [],
  annotation: [],
};

const COLOR_ROLE: Record<string, string> = {
  motor: "running",
  drive: "running",
  supply: "warning",
  sensor: "contrast",
  controller: "contrast",
  load: "muted",
  protection: "fault",
  connectivity: "muted",
};

function primitivesFor(spec: Spec): SymbolPrimitive[] {
  const accent = COLOR_ROLE[spec.kind] || "body";
  const base: SymbolPrimitive[] = [
    { type: "rect", x: -350, y: -250, width: 700, height: 500, rx: 24, fill: "body", stroke: "stroke", strokeWidth: 8 },
  ];
  if (spec.kind === "motor") {
    base.push({ type: "circle", cx: 0, cy: 0, r: 150, fill: accent, stroke: "stroke", strokeWidth: 8 });
    base.push({ type: "line", x1: -90, y1: 0, x2: 90, y2: 0, stroke: "contrast", strokeWidth: 10 });
  } else if (spec.kind === "drive") {
    base.push({ type: "polyline", points: [[-180, -100], [0, -100], [180, 100]], fill: "none", stroke: accent, strokeWidth: 14 });
  } else if (spec.kind === "supply") {
    base.push({ type: "line", x1: 0, y1: -150, x2: 0, y2: 150, stroke: accent, strokeWidth: 14 });
    base.push({ type: "line", x1: -150, y1: 0, x2: 150, y2: 0, stroke: accent, strokeWidth: 14 });
  } else if (spec.kind === "sensor") {
    base.push({ type: "polygon", points: [[0, -150], [150, 150], [-150, 150]], fill: accent, stroke: "stroke", strokeWidth: 8 });
  } else if (spec.kind === "controller") {
    base.push({ type: "rect", x: -220, y: -160, width: 440, height: 320, fill: accent, stroke: "stroke", strokeWidth: 8 });
    base.push({ type: "line", x1: -150, y1: -80, x2: 150, y2: -80, stroke: "contrast", strokeWidth: 8 });
    base.push({ type: "line", x1: -150, y1: 0, x2: 150, y2: 0, stroke: "contrast", strokeWidth: 8 });
  } else if (spec.kind === "load") {
    base.push({ type: "rect", x: -180, y: -180, width: 360, height: 360, fill: accent, stroke: "stroke", strokeWidth: 8 });
  } else if (spec.kind === "protection") {
    base.push({ type: "line", x1: -180, y1: -180, x2: 180, y2: 180, stroke: accent, strokeWidth: 18 });
    base.push({ type: "line", x1: -180, y1: 180, x2: 180, y2: -180, stroke: accent, strokeWidth: 18 });
  } else {
    base.push({ type: "circle", cx: 0, cy: 0, r: 90, fill: accent, stroke: "stroke", strokeWidth: 8 });
  }
  return base;
}

function definitionFor(spec: Spec): SymbolDefinition {
  return {
    id: spec.id,
    label: spec.label,
    category: spec.role,
    equipment_kind: spec.kind,
    ...(spec.family ? { family: spec.family } : {}),
    ...(spec.variant ? { variant: spec.variant } : {}),
    size: 700,
    status_ring: true,
    hit_radius: 400,
    primitives: primitivesFor(spec),
    ports: PORTS_BY_KIND[spec.kind] || [],
    bbox_mm: { ...BBOX },
    rotation_policy: spec.kind === "motor" ? "free" : "90",
  };
}

const FALLBACK: SymbolDefinition = {
  id: "cc.fallback",
  label: "Equipo sin símbolo",
  category: "unknown",
  equipment_kind: "structure",
  size: 700,
  status_ring: false,
  hit_radius: 400,
  primitives: [
    { type: "rect", x: -350, y: -250, width: 700, height: 500, rx: 24, fill: "muted", stroke: "stroke", strokeWidth: 8 },
    { type: "text", x: 0, y: 0, text: "?", size: 220, anchor: "middle", fill: "contrast" },
  ],
  ports: [],
  bbox_mm: { ...BBOX },
  rotation_policy: "90",
};

export function createIndustrialCatalog(): SymbolCatalog {
  const symbols: Record<string, SymbolDefinition> = { [FALLBACK.id]: FALLBACK };
  const entries: SymbolCatalogEntry[] = [];
  for (const spec of ALL_SPECS) {
    const definition = definitionFor(spec);
    symbols[spec.id] = definition;
    entries.push({
      catalog_id: spec.id,
      version: "1.0.0",
      equipment_kind: spec.kind,
      label: spec.label,
      category: spec.role,
      ...(spec.family ? { family: spec.family } : {}),
      ...(spec.variant ? { variant: spec.variant } : {}),
      symbol_id: spec.id,
      functional_roles: [spec.role === "motor" ? "motor" : spec.role],
      ports: definition.ports || [],
      compatibility: { domain: spec.role, metadata_only: true },
      metadata: { source: "controlcore.industrial", certified_limits: false },
    });
  }
  return {
    contract: "controlcore.symbols/1",
    id: "controlcore.industrial",
    version: "1.0.0",
    box: 700,
    fallback_id: FALLBACK.id,
    symbols,
    entries,
    bindings: [],
  };
}

export const INDUSTRIAL_CATALOG: SymbolCatalog = createIndustrialCatalog();

export function catalogCoverage(catalog: SymbolCatalog = INDUSTRIAL_CATALOG) {
  const entries = catalog.entries || [];
  const motors = entries.filter((entry) => entry.equipment_kind === "motor");
  const families = new Set(motors.map((entry) => entry.family).filter(Boolean));
  const variants = new Set(motors.map((entry) => `${entry.family}/${entry.variant}`).filter((value) => !value.startsWith("undefined")));
  return {
    total: entries.length,
    motors: motors.length,
    families: [...families].sort(),
    familyCount: families.size,
    variantCount: variants.size,
    meetsMinimum: entries.length >= 66 && families.size === 7 && variants.size === 16,
  };
}

export function catalogEntry(catalog: SymbolCatalog, symbolId: string | undefined): SymbolCatalogEntry | undefined {
  if (!symbolId) return undefined;
  return (catalog.entries || []).find((entry) => entry.symbol_id === symbolId || entry.catalog_id === symbolId);
}

export function portsForSymbol(catalog: SymbolCatalog, symbolId: string | undefined): SymbolPort[] {
  if (!symbolId) return [];
  return catalog.symbols[symbolId]?.ports || catalogEntry(catalog, symbolId)?.ports || [];
}

export function portForConnection(
  catalog: SymbolCatalog,
  symbolId: string | undefined,
  domain: ConnectionDomain,
  connectionType: ConnectionType,
  preferred = "power",
): SymbolPort | undefined {
  const ports = portsForSymbol(catalog, symbolId);
  return ports.find((entry) => entry.domain === domain && entry.connection_types.includes(connectionType) && entry.port_id === preferred)
    || ports.find((entry) => entry.domain === domain && entry.connection_types.includes(connectionType));
}
