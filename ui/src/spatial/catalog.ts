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
  group?: string;
  dimensions_mm?: { width: number; height: number; depth?: number };
  ports?: SymbolPort[];
  moving_parts?: import("./types").MovingPart[];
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

// --- B47.1: componentes industriales dinámicos -----------------------------
// Los 66 símbolos anteriores conservan su definición. Los componentes nuevos
// declaran geometría, dimensiones, puertos y partes móviles propias.

const TRANSMISSION_PORTS: SymbolPort[] = [
  port("input", "Entrada mecánica", "mechanical", ["shaft", "coupling", "belt"], -350, 0, "left"),
  port("output", "Salida mecánica", "mechanical", ["shaft", "coupling", "belt", "lead_screw"], 350, 0, "right"),
  port("mount", "Montaje", "mechanical", ["mount"], 0, -250, "down", 1024),
  port("control", "Señal de control", "electrical", ["control_signal", "field"], 0, 250, "up"),
];
const FLUID_PORTS: SymbolPort[] = [
  port("shaft", "Eje mecánico", "mechanical", ["shaft", "coupling", "belt"], -350, 150, "left"),
  port("suction", "Aspiración", "hydraulic", ["hydraulic_line", "hydraulic_pressure"], -350, 0, "left"),
  port("discharge", "Descarga", "hydraulic", ["hydraulic_line", "hydraulic_pressure"], 350, 0, "right"),
  port("drain", "Drenaje", "hydraulic", ["hydraulic_return"], 0, -250, "down"),
  port("mount", "Montaje", "mechanical", ["mount"], 0, 250, "up", 1024),
];
const CONVEYING_PORTS: SymbolPort[] = [
  port("infeed", "Entrada de material", "mechanical", ["belt", "linear"], -350, 0, "left"),
  port("outfeed", "Salida de material", "mechanical", ["belt", "linear"], 350, 0, "right"),
  port("mount", "Montaje", "mechanical", ["mount"], 0, -250, "down", 1024),
];
const AIR_PORTS: SymbolPort[] = [
  port("shaft", "Eje mecánico", "mechanical", ["shaft", "coupling", "belt"], -350, 150, "left"),
  port("air_in", "Entrada de aire", "pneumatic", ["air_supply", "vacuum"], -350, 0, "left"),
  port("air_out", "Salida de aire", "pneumatic", ["air_supply", "air_exhaust"], 350, 0, "right"),
  port("mount", "Montaje", "mechanical", ["mount"], 0, -250, "down", 1024),
];
const LIFTING_PORTS: SymbolPort[] = [
  port("rope", "Cable", "mechanical", ["rope"], 0, 250, "up"),
  port("load", "Carga", "mechanical", ["rope", "mount"], 0, -250, "down"),
  port("mount", "Montaje", "mechanical", ["mount"], -350, 0, "left", 1024),
];
const PNEUMATIC_PORTS: SymbolPort[] = [
  port("shaft", "Eje mecánico", "mechanical", ["shaft", "coupling", "belt"], -350, 150, "left"),
  port("air_in", "Aire de entrada", "pneumatic", ["air_supply"], -350, 0, "left"),
  port("air_out", "Aire de salida", "pneumatic", ["air_supply", "air_exhaust"], 350, 0, "right"),
  port("drain", "Purga", "pneumatic", ["air_exhaust"], 0, -250, "down"),
];
const WINDING_PORTS: SymbolPort[] = [
  port("web", "Material continuo", "mechanical", ["belt", "linear", "rope"], -350, 0, "left"),
  port("shaft", "Eje de arrastre", "mechanical", ["shaft", "coupling"], 350, 0, "right"),
  port("mount", "Montaje", "mechanical", ["mount"], 0, -250, "down", 1024),
];
const MOTION_PORTS: SymbolPort[] = [
  port("input", "Entrada de husillo", "mechanical", ["shaft", "coupling", "lead_screw"], -350, 0, "left"),
  port("output", "Salida lineal", "mechanical", ["linear", "lead_screw", "rack"], 350, 0, "right"),
  port("guide", "Guía", "mechanical", ["guide"], 0, -250, "down", 1024),
  port("control", "Señal de control", "electrical", ["control_signal", "field"], 0, 250, "up"),
];

function movingPart(part_id: string, label: string, kind: import("./types").MovingPartKind, primitives: SymbolPrimitive[], pivot = { x: 0, y: 0 }, default_unit = "deg"): import("./types").MovingPart {
  return { part_id, label, kind, pivot_mm: pivot, axis: "z", default_ratio: 1, default_unit, primitives };
}

const TRANSMISSION: Spec[] = [
  {
    id: "cc.transmission.gearmotor", label: "Motorreductor", kind: "gearmotor", role: "transmission", group: "transmission",
    dimensions_mm: { width: 700, height: 500, depth: 320 }, ports: TRANSMISSION_PORTS,
    moving_parts: [movingPart("output", "Eje de salida", "gear", [
      { type: "circle", cx: 0, cy: 0, r: 70, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -70, y1: 0, x2: 70, y2: 0, stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: 0, y1: -70, x2: 0, y2: 70, stroke: "contrast", strokeWidth: 16 },
    ], { x: 220, y: 0 })],
  },
  {
    id: "cc.transmission.reducer.planetary", label: "Reductor planetario", kind: "reducer", role: "transmission", group: "transmission",
    dimensions_mm: { width: 600, height: 600, depth: 300 }, ports: TRANSMISSION_PORTS,
    moving_parts: [movingPart("carrier", "Portasatélites", "gear", [
      { type: "circle", cx: 0, cy: 0, r: 110, fill: "none", stroke: "contrast", strokeWidth: 14 },
      { type: "circle", cx: 55, cy: 0, r: 32, fill: "none", stroke: "contrast", strokeWidth: 12 },
      { type: "circle", cx: -55, cy: 0, r: 32, fill: "none", stroke: "contrast", strokeWidth: 12 },
    ])],
  },
  { id: "cc.transmission.shaft", label: "Eje de transmisión", kind: "shaft", role: "transmission", group: "transmission",
    dimensions_mm: { width: 700, height: 160 }, ports: TRANSMISSION_PORTS,
    moving_parts: [movingPart("shaft", "Eje", "rod", [
      { type: "rect", x: -280, y: -24, width: 560, height: 48, rx: 12, fill: "contrast", stroke: "stroke", strokeWidth: 6 },
      { type: "line", x1: -280, y1: 0, x2: 280, y2: 0, stroke: "stroke", strokeWidth: 6 },
    ])] },
  { id: "cc.transmission.coupling", label: "Acoplamiento", kind: "coupling", role: "transmission", group: "transmission",
    dimensions_mm: { width: 360, height: 220 }, ports: TRANSMISSION_PORTS,
    moving_parts: [movingPart("coupling", "Acoplamiento", "rod", [
      { type: "rect", x: -140, y: -80, width: 280, height: 160, rx: 20, fill: "none", stroke: "contrast", strokeWidth: 14 },
    ])] },
  { id: "cc.transmission.gear", label: "Engranaje", kind: "gear", role: "transmission", group: "transmission",
    dimensions_mm: { width: 420, height: 420 }, ports: TRANSMISSION_PORTS,
    moving_parts: [movingPart("gear", "Rueda dentada", "gear", [
      { type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: "contrast", strokeWidth: 18 },
      { type: "line", x1: -150, y1: 0, x2: 150, y2: 0, stroke: "contrast", strokeWidth: 14 },
      { type: "line", x1: 0, y1: -150, x2: 0, y2: 150, stroke: "contrast", strokeWidth: 14 },
    ])] },
  { id: "cc.transmission.brake", label: "Freno mecánico", kind: "brake", role: "transmission", group: "transmission",
    dimensions_mm: { width: 500, height: 360 }, ports: TRANSMISSION_PORTS,
    moving_parts: [movingPart("disc", "Disco", "wheel", [
      { type: "circle", cx: 0, cy: 0, r: 120, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -120, y1: 0, x2: 120, y2: 0, stroke: "contrast", strokeWidth: 10 },
    ])] },
];

const FLUID: Spec[] = [
  { id: "cc.fluid.pump.centrifugal", label: "Bomba centrífuga", kind: "pump", role: "fluid", group: "fluid",
    dimensions_mm: { width: 700, height: 500 }, ports: FLUID_PORTS,
    moving_parts: [movingPart("impeller", "Impulsor", "impeller", [
      { type: "circle", cx: 0, cy: 0, r: 130, fill: "none", stroke: "contrast", strokeWidth: 14 },
      { type: "path", d: "M -90 0 Q -30 -70 40 -20 Q 80 10 40 60", fill: "none", stroke: "contrast", strokeWidth: 16 },
    ])] },
  { id: "cc.fluid.pipe", label: "Tubería", kind: "pipe", role: "fluid", group: "fluid",
    dimensions_mm: { width: 700, height: 180 }, ports: FLUID_PORTS,
    moving_parts: [movingPart("flow", "Flujo", "flow", [
      { type: "polyline", points: [[-220, 0], [-140, 0]], fill: "none", stroke: "contrast", strokeWidth: 18 },
    ], { x: -220, y: 0 }, "mm")] },
  { id: "cc.fluid.valve.gate", label: "Válvula de compuerta", kind: "valve", role: "fluid", group: "fluid",
    dimensions_mm: { width: 420, height: 500 }, ports: FLUID_PORTS,
    moving_parts: [movingPart("stem", "Husillo de válvula", "valve", [
      { type: "line", x1: 0, y1: -120, x2: 0, y2: 120, stroke: "contrast", strokeWidth: 18 },
      { type: "rect", x: -110, y: -30, width: 220, height: 60, fill: "none", stroke: "contrast", strokeWidth: 14 },
    ], { x: 0, y: 120 }, "mm")] },
  { id: "cc.fluid.tank", label: "Depósito de fluido", kind: "tank", role: "fluid", group: "fluid",
    dimensions_mm: { width: 600, height: 700 }, ports: FLUID_PORTS,
    moving_parts: [movingPart("level", "Nivel", "flow", [
      { type: "rect", x: -240, y: -260, width: 480, height: 40, rx: 8, fill: "contrast", stroke: "none", strokeWidth: 0 },
    ], { x: 0, y: 260 }, "mm")] },
  { id: "cc.fluid.instrument.pressure", label: "Instrumento de presión", kind: "instrument", role: "fluid", group: "fluid",
    dimensions_mm: { width: 360, height: 360 }, ports: FLUID_PORTS,
    moving_parts: [movingPart("needle", "Aguja", "rod", [
      { type: "line", x1: 0, y1: 0, x2: 0, y2: 140, stroke: "contrast", strokeWidth: 14 },
    ], { x: 0, y: 0 })] },
];

const CONVEYING: Spec[] = [
  { id: "cc.conveying.belt", label: "Banda transportadora", kind: "conveyor", role: "conveying", group: "conveying",
    dimensions_mm: { width: 900, height: 320 }, ports: CONVEYING_PORTS,
    moving_parts: [movingPart("belt", "Banda", "belt", [
      { type: "line", x1: -360, y1: 0, x2: 360, y2: 0, stroke: "contrast", strokeWidth: 22 },
      { type: "line", x1: -240, y1: -10, x2: -200, y2: 10, stroke: "stroke", strokeWidth: 10 },
      { type: "line", x1: -40, y1: -10, x2: 0, y2: 10, stroke: "stroke", strokeWidth: 10 },
      { type: "line", x1: 160, y1: -10, x2: 200, y2: 10, stroke: "stroke", strokeWidth: 10 },
    ])] },
  { id: "cc.conveying.roller", label: "Rodillo", kind: "roller", role: "conveying", group: "conveying",
    dimensions_mm: { width: 360, height: 360 }, ports: CONVEYING_PORTS,
    moving_parts: [movingPart("roller", "Rodillo", "roller", [
      { type: "circle", cx: 0, cy: 0, r: 120, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -120, y1: 0, x2: 120, y2: 0, stroke: "contrast", strokeWidth: 14 },
    ])] },
  { id: "cc.conveying.product", label: "Producto transportado", kind: "product", role: "conveying", group: "conveying",
    dimensions_mm: { width: 260, height: 220 }, ports: CONVEYING_PORTS,
    moving_parts: [movingPart("product", "Producto", "product", [
      { type: "rect", x: -90, y: -70, width: 180, height: 140, rx: 12, fill: "contrast", stroke: "stroke", strokeWidth: 8 },
    ])] },
];

const AIR: Spec[] = [
  { id: "cc.air.fan.centrifugal", label: "Ventilador centrífugo", kind: "fan", role: "air", group: "air",
    dimensions_mm: { width: 700, height: 700 }, ports: AIR_PORTS,
    moving_parts: [movingPart("fan", "Rotor", "impeller", [
      { type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: "contrast", strokeWidth: 14 },
      { type: "path", d: "M 0 0 Q 90 -40 120 50 Q 40 100 0 0", fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "path", d: "M 0 0 Q -90 -40 -120 50 Q -40 100 0 0", fill: "none", stroke: "contrast", strokeWidth: 16 },
    ])] },
  { id: "cc.air.duct", label: "Conducto de aire", kind: "duct", role: "air", group: "air",
    dimensions_mm: { width: 900, height: 300 }, ports: AIR_PORTS,
    moving_parts: [movingPart("flow", "Flujo de aire", "flow", [
      { type: "line", x1: -300, y1: 0, x2: 300, y2: 0, stroke: "contrast", strokeWidth: 18 },
    ], { x: -300, y: 0 }, "mm")] },
  { id: "cc.air.damper", label: "Compuerta de aire", kind: "damper", role: "air", group: "air",
    dimensions_mm: { width: 420, height: 420 }, ports: AIR_PORTS,
    moving_parts: [movingPart("blade", "Hoja", "damper", [
      { type: "rect", x: -160, y: -20, width: 320, height: 40, rx: 8, fill: "contrast", stroke: "stroke", strokeWidth: 6 },
    ], { x: -160, y: 0 })] },
];

const LIFTING: Spec[] = [
  { id: "cc.lifting.hoist", label: "Polipasto", kind: "hoist", role: "lifting", group: "lifting",
    dimensions_mm: { width: 700, height: 700 }, ports: LIFTING_PORTS,
    moving_parts: [movingPart("drum", "Tambor", "drum", [
      { type: "circle", cx: 0, cy: 0, r: 100, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -100, y1: 0, x2: 100, y2: 0, stroke: "contrast", strokeWidth: 12 },
    ])] },
  { id: "cc.lifting.pulley", label: "Polea", kind: "pulley", role: "lifting", group: "lifting",
    dimensions_mm: { width: 420, height: 420 }, ports: LIFTING_PORTS,
    moving_parts: [movingPart("pulley", "Polea", "pulley", [
      { type: "circle", cx: 0, cy: 0, r: 120, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: 0, y1: -120, x2: 0, y2: 120, stroke: "contrast", strokeWidth: 10 },
    ])] },
  { id: "cc.lifting.cable", label: "Cable de elevación", kind: "cable", role: "lifting", group: "lifting",
    dimensions_mm: { width: 200, height: 800 }, ports: LIFTING_PORTS,
    moving_parts: [movingPart("cable", "Cable", "rod", [
      { type: "line", x1: 0, y1: -300, x2: 0, y2: 300, stroke: "contrast", strokeWidth: 12 },
    ], { x: 0, y: -300 }, "mm")] },
  { id: "cc.lifting.load", label: "Carga suspendida", kind: "load", role: "lifting", group: "lifting",
    dimensions_mm: { width: 360, height: 320 }, ports: LIFTING_PORTS,
    moving_parts: [movingPart("load", "Carga", "rod", [
      { type: "rect", x: -120, y: -100, width: 240, height: 200, rx: 16, fill: "contrast", stroke: "stroke", strokeWidth: 8 },
    ], { x: 0, y: 100 }, "mm")] },
];

const PNEUMATIC: Spec[] = [
  { id: "cc.pneumatic.compressor", label: "Compresor", kind: "compressor", role: "pneumatic", group: "pneumatic",
    dimensions_mm: { width: 800, height: 600 }, ports: PNEUMATIC_PORTS,
    moving_parts: [movingPart("rotor", "Rotor", "rotor", [
      { type: "circle", cx: 0, cy: 0, r: 120, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "path", d: "M -60 0 Q 0 -70 60 0 Q 0 70 -60 0", fill: "none", stroke: "contrast", strokeWidth: 16 },
    ])] },
  { id: "cc.pneumatic.tank", label: "Depósito de aire", kind: "air_tank", role: "pneumatic", group: "pneumatic",
    dimensions_mm: { width: 600, height: 800 }, ports: PNEUMATIC_PORTS,
    moving_parts: [movingPart("level", "Presión", "flow", [
      { type: "rect", x: -220, y: -300, width: 440, height: 36, rx: 8, fill: "contrast", stroke: "none", strokeWidth: 0 },
    ], { x: 0, y: 300 }, "mm")] },
  { id: "cc.pneumatic.valve", label: "Válvula neumática", kind: "pneumatic_valve", role: "pneumatic", group: "pneumatic",
    dimensions_mm: { width: 420, height: 360 }, ports: PNEUMATIC_PORTS,
    moving_parts: [movingPart("spool", "Corredera", "valve", [
      { type: "rect", x: -120, y: -20, width: 240, height: 40, rx: 8, fill: "contrast", stroke: "stroke", strokeWidth: 6 },
    ], { x: -120, y: 0 }, "mm")] },
];

const WINDING: Spec[] = [
  { id: "cc.winding.winder", label: "Bobinadora", kind: "winder", role: "winding", group: "winding",
    dimensions_mm: { width: 700, height: 700 }, ports: WINDING_PORTS,
    moving_parts: [movingPart("drum", "Bobina", "drum", [
      { type: "circle", cx: 0, cy: 0, r: 110, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -110, y1: 0, x2: 110, y2: 0, stroke: "contrast", strokeWidth: 12 },
    ])] },
  { id: "cc.winding.unwinder", label: "Desbobinadora", kind: "unwinder", role: "winding", group: "winding",
    dimensions_mm: { width: 700, height: 700 }, ports: WINDING_PORTS,
    moving_parts: [movingPart("drum", "Bobina", "drum", [
      { type: "circle", cx: 0, cy: 0, r: 110, fill: "none", stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -110, y1: 0, x2: 110, y2: 0, stroke: "contrast", strokeWidth: 12 },
    ])] },
  { id: "cc.winding.web", label: "Material continuo", kind: "web", role: "winding", group: "winding",
    dimensions_mm: { width: 900, height: 160 }, ports: WINDING_PORTS,
    moving_parts: [movingPart("web", "Banda de material", "belt", [
      { type: "line", x1: -360, y1: 0, x2: 360, y2: 0, stroke: "contrast", strokeWidth: 20 },
    ])] },
];

const MOTION: Spec[] = [
  { id: "cc.motion.table", label: "Mesa de posicionamiento", kind: "positioning_table", role: "motion", group: "motion",
    dimensions_mm: { width: 800, height: 400 }, ports: MOTION_PORTS,
    moving_parts: [movingPart("table", "Carro", "axis", [
      { type: "rect", x: -180, y: -90, width: 360, height: 180, rx: 14, fill: "contrast", stroke: "stroke", strokeWidth: 8 },
    ], { x: 0, y: 0 }, "mm")] },
  { id: "cc.motion.lead_screw", label: "Husillo de bolas", kind: "lead_screw", role: "motion", group: "motion",
    dimensions_mm: { width: 900, height: 180 }, ports: MOTION_PORTS,
    moving_parts: [movingPart("screw", "Husillo", "screw", [
      { type: "line", x1: -360, y1: 0, x2: 360, y2: 0, stroke: "contrast", strokeWidth: 16 },
      { type: "line", x1: -300, y1: -40, x2: -220, y2: 40, stroke: "contrast", strokeWidth: 10 },
      { type: "line", x1: -100, y1: -40, x2: -20, y2: 40, stroke: "contrast", strokeWidth: 10 },
      { type: "line", x1: 100, y1: -40, x2: 180, y2: 40, stroke: "contrast", strokeWidth: 10 },
    ])] },
  { id: "cc.motion.guide", label: "Guía lineal", kind: "linear_guide", role: "motion", group: "motion",
    dimensions_mm: { width: 900, height: 240 }, ports: MOTION_PORTS,
    moving_parts: [movingPart("carriage", "Carro", "axis", [
      { type: "rect", x: -120, y: -80, width: 240, height: 160, rx: 12, fill: "contrast", stroke: "stroke", strokeWidth: 8 },
    ], { x: 0, y: 0 }, "mm")] },
  { id: "cc.motion.multi_axis", label: "Mecanismo multieje", kind: "multi_axis", role: "motion", group: "motion",
    dimensions_mm: { width: 900, height: 700 }, ports: MOTION_PORTS,
    moving_parts: [movingPart("x_axis", "Eje X", "axis", [
      { type: "rect", x: -100, y: -60, width: 200, height: 120, rx: 10, fill: "contrast", stroke: "stroke", strokeWidth: 8 },
    ], { x: 0, y: 0 }, "mm"), movingPart("y_axis", "Eje Y", "axis", [
      { type: "line", x1: 0, y1: -120, x2: 0, y2: 120, stroke: "contrast", strokeWidth: 14 },
    ], { x: 0, y: 0 }, "mm")] },
];

const ALL_SPECS = [
  ...MOTORS, ...DRIVES, ...SUPPLIES, ...SENSORS, ...CONTROLLERS, ...LOADS, ...PROTECTIONS, ...CONNECTIVITY,
  ...TRANSMISSION, ...FLUID, ...CONVEYING, ...AIR, ...LIFTING, ...PNEUMATIC, ...WINDING, ...MOTION,
];

const PORTS_BY_KIND: Record<string, SymbolPort[]> = {
  motor: MOTOR_PORTS,
  drive: DRIVE_PORTS,
  supply: SUPPLY_PORTS,
  sensor: SENSOR_PORTS,
  controller: CONTROLLER_PORTS,
  load: LOAD_PORTS,
  protection: PROTECTION_PORTS,
  connectivity: CONNECTIVITY_PORTS,
  gearmotor: TRANSMISSION_PORTS,
  reducer: TRANSMISSION_PORTS,
  shaft: TRANSMISSION_PORTS,
  coupling: TRANSMISSION_PORTS,
  gear: TRANSMISSION_PORTS,
  brake: TRANSMISSION_PORTS,
  pump: FLUID_PORTS,
  pipe: FLUID_PORTS,
  valve: FLUID_PORTS,
  tank: FLUID_PORTS,
  instrument: FLUID_PORTS,
  conveyor: CONVEYING_PORTS,
  roller: CONVEYING_PORTS,
  product: CONVEYING_PORTS,
  fan: AIR_PORTS,
  duct: AIR_PORTS,
  damper: AIR_PORTS,
  hoist: LIFTING_PORTS,
  pulley: LIFTING_PORTS,
  cable: LIFTING_PORTS,
  compressor: PNEUMATIC_PORTS,
  air_tank: PNEUMATIC_PORTS,
  pneumatic_valve: PNEUMATIC_PORTS,
  winder: WINDING_PORTS,
  unwinder: WINDING_PORTS,
  web: WINDING_PORTS,
  positioning_table: MOTION_PORTS,
  lead_screw: MOTION_PORTS,
  linear_guide: MOTION_PORTS,
  multi_axis: MOTION_PORTS,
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
  gearmotor: "running",
  reducer: "running",
  shaft: "muted",
  coupling: "muted",
  gear: "running",
  brake: "fault",
  pump: "running",
  pipe: "muted",
  valve: "warning",
  tank: "muted",
  instrument: "contrast",
  conveyor: "running",
  roller: "muted",
  product: "muted",
  fan: "running",
  duct: "muted",
  damper: "warning",
  hoist: "running",
  pulley: "muted",
  cable: "muted",
  compressor: "running",
  air_tank: "muted",
  pneumatic_valve: "warning",
  winder: "running",
  unwinder: "running",
  web: "muted",
  positioning_table: "running",
  lead_screw: "muted",
  linear_guide: "muted",
  multi_axis: "running",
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
  } else if (spec.kind === "gearmotor" || spec.kind === "reducer" || spec.kind === "gear") {
    base.push({ type: "circle", cx: -80, cy: 0, r: 120, fill: "none", stroke: accent, strokeWidth: 14 });
    base.push({ type: "circle", cx: 120, cy: 0, r: 80, fill: "none", stroke: accent, strokeWidth: 12 });
  } else if (spec.kind === "shaft" || spec.kind === "coupling" || spec.kind === "lead_screw") {
    base.push({ type: "line", x1: -280, y1: 0, x2: 280, y2: 0, stroke: accent, strokeWidth: 18 });
  } else if (spec.kind === "brake") {
    base.push({ type: "circle", cx: 0, cy: 0, r: 140, fill: "none", stroke: accent, strokeWidth: 14 });
    base.push({ type: "rect", x: -190, y: -60, width: 380, height: 120, rx: 20, fill: "none", stroke: accent, strokeWidth: 10 });
  } else if (spec.kind === "pump" || spec.kind === "tank" || spec.kind === "air_tank") {
    base.push({ type: "circle", cx: 0, cy: 0, r: 140, fill: "none", stroke: accent, strokeWidth: 16 });
    base.push({ type: "line", x1: -140, y1: 0, x2: 140, y2: 0, stroke: accent, strokeWidth: 8 });
  } else if (spec.kind === "pipe" || spec.kind === "duct" || spec.kind === "cable" || spec.kind === "web") {
    base.push({ type: "line", x1: -300, y1: 0, x2: 300, y2: 0, stroke: accent, strokeWidth: 22 });
  } else if (spec.kind === "valve" || spec.kind === "pneumatic_valve" || spec.kind === "damper") {
    base.push({ type: "polygon", points: [[-140, 120], [0, -120], [140, 120]], fill: "none", stroke: accent, strokeWidth: 16 });
  } else if (spec.kind === "instrument") {
    base.push({ type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: accent, strokeWidth: 14 });
    base.push({ type: "line", x1: 0, y1: 0, x2: 100, y2: -80, stroke: accent, strokeWidth: 12 });
  } else if (spec.kind === "conveyor") {
    base.push({ type: "line", x1: -300, y1: -40, x2: 300, y2: -40, stroke: accent, strokeWidth: 20 });
    base.push({ type: "line", x1: -300, y1: 80, x2: 300, y2: 80, stroke: accent, strokeWidth: 20 });
    base.push({ type: "circle", cx: -260, cy: 20, r: 60, fill: "none", stroke: accent, strokeWidth: 10 });
    base.push({ type: "circle", cx: 260, cy: 20, r: 60, fill: "none", stroke: accent, strokeWidth: 10 });
  } else if (spec.kind === "roller" || spec.kind === "pulley" || spec.kind === "hoist" || spec.kind === "winder" || spec.kind === "unwinder") {
    base.push({ type: "circle", cx: 0, cy: 0, r: 130, fill: "none", stroke: accent, strokeWidth: 16 });
    base.push({ type: "circle", cx: 0, cy: 0, r: 24, fill: accent, stroke: "none", strokeWidth: 0 });
  } else if (spec.kind === "product" || spec.kind === "load") {
    base.push({ type: "rect", x: -120, y: -90, width: 240, height: 180, rx: 14, fill: "none", stroke: accent, strokeWidth: 12 });
  } else if (spec.kind === "fan" || spec.kind === "compressor") {
    base.push({ type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: accent, strokeWidth: 14 });
    base.push({ type: "path", d: "M 0 0 Q 90 -50 130 40 Q 40 110 0 0", fill: "none", stroke: accent, strokeWidth: 14 });
    base.push({ type: "path", d: "M 0 0 Q -90 -50 -130 40 Q -40 110 0 0", fill: "none", stroke: accent, strokeWidth: 14 });
  } else if (spec.kind === "positioning_table" || spec.kind === "linear_guide" || spec.kind === "multi_axis") {
    base.push({ type: "rect", x: -200, y: -100, width: 400, height: 200, rx: 12, fill: "none", stroke: accent, strokeWidth: 14 });
    base.push({ type: "line", x1: -200, y1: -140, x2: 200, y2: -140, stroke: accent, strokeWidth: 10 });
    base.push({ type: "line", x1: -200, y1: 140, x2: 200, y2: 140, stroke: accent, strokeWidth: 10 });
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
    ...(spec.group ? { category_group: spec.group } : {}),
    ...(spec.dimensions_mm ? { dimensions_mm: { ...spec.dimensions_mm } } : {}),
    ...(spec.moving_parts ? { moving_parts: spec.moving_parts } : {}),
    size: 700,
    status_ring: true,
    hit_radius: 400,
    primitives: primitivesFor(spec),
    ports: spec.ports || PORTS_BY_KIND[spec.kind] || [],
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
      functional_roles: [spec.role],
      ports: definition.ports || [],
      compatibility: { domain: spec.role, metadata_only: true },
      metadata: {
        source: "controlcore.industrial",
        certified_limits: false,
        ...(spec.group ? { category_group: spec.group } : {}),
        ...(spec.dimensions_mm ? { dimensions_mm: spec.dimensions_mm } : {}),
        ...(spec.moving_parts ? { moving_parts: spec.moving_parts.map((part) => part.part_id) } : {}),
      },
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
  const baseEntries = entries.filter((entry) => !(entry.metadata as Record<string, unknown> | undefined)?.category_group);
  const industrial = entries.filter((entry) => Boolean((entry.metadata as Record<string, unknown> | undefined)?.category_group));
  const groups = new Set(industrial.map((entry) => String((entry.metadata as Record<string, unknown>).category_group)));
  return {
    total: entries.length,
    base_total: baseEntries.length,
    industrial_total: industrial.length,
    groupCount: groups.size,
    groups: [...groups].sort(),
    motors: motors.length,
    families: [...families].sort(),
    familyCount: families.size,
    variantCount: variants.size,
    meetsMinimum: entries.length >= 66 && families.size === 7 && variants.size === 16,
    meetsIndustrialMinimum: baseEntries.length >= 66 && industrial.length >= 28 && groups.size === 8,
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
