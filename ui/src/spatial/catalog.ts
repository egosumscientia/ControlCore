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
      { type: "circle", cx: 100, cy: 0, r: 76, fill: "none", stroke: "contrast", strokeWidth: 12 },
      { type: "circle", cx: 100, cy: 0, r: 26, fill: "contrast", stroke: "stroke", strokeWidth: 4 },
      { type: "line", x1: 30, y1: 0, x2: 170, y2: 0, stroke: "contrast", strokeWidth: 10 },
      { type: "line", x1: 100, y1: -70, x2: 100, y2: 70, stroke: "contrast", strokeWidth: 10 },
    ], { x: 100, y: 0 })],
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
      { type: "path", d: "M -34 114 Q 0 150 34 114", fill: "none", stroke: "contrast", strokeWidth: 9 },
      { type: "rect", x: -108, y: -78, width: 216, height: 164, rx: 14, fill: "contrast", stroke: "stroke", strokeWidth: 5 },
      { type: "line", x1: -108, y1: -22, x2: 108, y2: -22, stroke: "stroke", strokeWidth: 4 },
      { type: "line", x1: -108, y1: 34, x2: 108, y2: 34, stroke: "stroke", strokeWidth: 4 },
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
      { type: "circle", cx: 0, cy: 0, r: 48, fill: "none", stroke: "contrast", strokeWidth: 11 },
      { type: "line", x1: -40, y1: 0, x2: 40, y2: 0, stroke: "contrast", strokeWidth: 9 },
      { type: "line", x1: -20, y1: -34, x2: 20, y2: 34, stroke: "contrast", strokeWidth: 8 },
      { type: "line", x1: 20, y1: -34, x2: -20, y2: 34, stroke: "contrast", strokeWidth: 8 },
      { type: "circle", cx: 0, cy: 0, r: 13, fill: "contrast", stroke: "stroke", strokeWidth: 4 },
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

function radialLines(
  cx: number,
  cy: number,
  inner: number,
  outer: number,
  count: number,
  rotation = 0,
  strokeWidth = 8,
): SymbolPrimitive[] {
  const items: SymbolPrimitive[] = [];
  for (let index = 0; index < count; index += 1) {
    const angle = rotation + (index * 2 * Math.PI) / count;
    items.push({
      type: "line",
      x1: cx + Math.cos(angle) * inner,
      y1: cy + Math.sin(angle) * inner,
      x2: cx + Math.cos(angle) * outer,
      y2: cy + Math.sin(angle) * outer,
      stroke: "body",
      strokeWidth,
    });
  }
  return items;
}

function primitivesFor(spec: Spec): SymbolPrimitive[] {
  const kind = spec.kind;
  const id = spec.id;
  const primitives: SymbolPrimitive[] = [];
  const add = (...items: SymbolPrimitive[]) => { primitives.push(...items); };

  if (kind === "motor") {
    add(
      { type: "rect", x: -230, y: -155, width: 340, height: 310, rx: 32, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "line", x1: -192, y1: -118, x2: -192, y2: 118, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -156, y1: -126, x2: -156, y2: 126, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -120, y1: -132, x2: -120, y2: 132, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -84, y1: -134, x2: -84, y2: 134, stroke: "body", strokeWidth: 6 },
      { type: "rect", x: -138, y: -208, width: 116, height: 52, rx: 8, fill: "body", stroke: "stroke", strokeWidth: 5 },
      { type: "circle", cx: -60, cy: 0, r: 114, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "circle", cx: -60, cy: 0, r: 40, fill: "body", stroke: "stroke", strokeWidth: 4 },
      { type: "line", x1: -230, y1: 0, x2: -350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 54, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 14 },
      { type: "line", x1: -350, y1: -180, x2: -282, y2: -180, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: -282, y1: -180, x2: -230, y2: -128, stroke: "stroke", strokeWidth: 6 },
      { type: "line", x1: -182, y1: 155, x2: -182, y2: 204, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 56, y1: 155, x2: 56, y2: 204, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -198, y1: 204, x2: 72, y2: 204, stroke: "stroke", strokeWidth: 8 },
    );
    const variant = `${spec.family || ""} ${spec.variant || ""}`;
    if (variant.includes("stepper")) {
      add(...radialLines(-60, 0, 86, 108, 12, 0, 5));
    } else if (variant.includes("induction")) {
      add(
        { type: "path", d: "M -90 -52 Q -32 -92 26 -52", fill: "none", stroke: "contrast", strokeWidth: 7 },
        { type: "path", d: "M -90 52 Q -32 92 26 52", fill: "none", stroke: "contrast", strokeWidth: 7 },
      );
    } else if (variant.includes("srm")) {
      add(...radialLines(-60, 0, 118, 142, 4, Math.PI / 4, 8));
    } else if (variant.includes("synchronous")) {
      add({ type: "line", x1: -60, y1: -114, x2: -60, y2: -74, stroke: "contrast", strokeWidth: 7 });
    } else if (variant.includes("dc")) {
      add(
        { type: "line", x1: -38, y1: -30, x2: -82, y2: -30, stroke: "contrast", strokeWidth: 6 },
        { type: "line", x1: -38, y1: 30, x2: -82, y2: 30, stroke: "contrast", strokeWidth: 6 },
      );
    }
    return primitives;
  }

  if (kind === "drive") {
    add(
      { type: "rect", x: -220, y: -150, width: 440, height: 300, rx: 18, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "line", x1: -350, y1: 80, x2: -220, y2: 80, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -350, y1: -80, x2: -220, y2: -80, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: 220, y1: 80, x2: 350, y2: 80, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 220, y1: -80, x2: 350, y2: -80, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: 0, y1: -150, x2: 0, y2: -250, stroke: "body", strokeWidth: 8 },
      { type: "rect", x: -150, y: -92, width: 300, height: 184, rx: 8, fill: "none", stroke: "stroke", strokeWidth: 6 },
      { type: "path", d: "M -124 42 Q -100 -42 -76 42 T -28 42 T 20 42", fill: "none", stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 62, y1: -54, x2: 122, y2: 12, stroke: "body", strokeWidth: 7 },
      { type: "circle", cx: 62, cy: -54, r: 9, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 122, cy: 12, r: 9, fill: "body", stroke: "none", strokeWidth: 0 },
    );
    return primitives;
  }

  if (kind === "supply") {
    add(
      { type: "rect", x: -220, y: -142, width: 440, height: 284, rx: 16, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "line", x1: -350, y1: 0, x2: -220, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 220, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 0, y1: -142, x2: 0, y2: -250, stroke: "body", strokeWidth: 8 },
      { type: "path", d: "M -160 -14 Q -132 -74 -104 -14 T -48 -14", fill: "none", stroke: "body", strokeWidth: 9 },
      { type: "line", x1: -16, y1: -88, x2: -16, y2: 88, stroke: "stroke", strokeWidth: 6 },
      { type: "line", x1: 38, y1: -38, x2: 148, y2: -38, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: 38, y1: 38, x2: 148, y2: 38, stroke: "body", strokeWidth: 12 },
    );
    if (id.includes("transformer")) {
      add(
        { type: "circle", cx: 44, cy: -38, r: 30, fill: "none", stroke: "body", strokeWidth: 8 },
        { type: "circle", cx: 116, cy: -38, r: 30, fill: "none", stroke: "body", strokeWidth: 8 },
        { type: "circle", cx: 44, cy: 38, r: 30, fill: "none", stroke: "body", strokeWidth: 8 },
        { type: "circle", cx: 116, cy: 38, r: 30, fill: "none", stroke: "body", strokeWidth: 8 },
      );
    }
    return primitives;
  }

  if (kind === "sensor") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "circle", cx: 0, cy: 0, r: 96, fill: "none", stroke: "body", strokeWidth: 6 },
      { type: "circle", cx: 0, cy: 0, r: 24, fill: "body", stroke: "stroke", strokeWidth: 4 },
      { type: "line", x1: 0, y1: 0, x2: 92, y2: -74, stroke: "contrast", strokeWidth: 9 },
      { type: "line", x1: -350, y1: 0, x2: -150, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 150, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: 0, y1: 150, x2: 0, y2: 232, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "controller") {
    add(
      { type: "rect", x: -230, y: -160, width: 460, height: 320, rx: 14, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "line", x1: -350, y1: -120, x2: -230, y2: -120, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -350, y1: 120, x2: -230, y2: 120, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 230, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: 0, y1: -160, x2: 0, y2: -250, stroke: "body", strokeWidth: 8 },
      { type: "rect", x: -150, y: -104, width: 300, height: 128, rx: 6, fill: "none", stroke: "stroke", strokeWidth: 6 },
      { type: "line", x1: -114, y1: -60, x2: 102, y2: -60, stroke: "body", strokeWidth: 7 },
      { type: "line", x1: -114, y1: -18, x2: 46, y2: -18, stroke: "body", strokeWidth: 7 },
      { type: "circle", cx: -112, cy: 76, r: 10, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: -74, cy: 76, r: 10, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: -36, cy: 76, r: 10, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "rect", x: 84, y: 58, width: 66, height: 36, rx: 6, fill: "none", stroke: "stroke", strokeWidth: 5 },
    );
    return primitives;
  }

  if (kind === "load") {
    if (id.startsWith("cc.lifting")) {
      add(
        { type: "line", x1: 0, y1: 250, x2: 0, y2: 196, stroke: "stroke", strokeWidth: 8 },
        { type: "line", x1: -26, y1: 196, x2: 26, y2: 196, stroke: "body", strokeWidth: 7 },
      );
      return primitives;
    }
    add(
      { type: "rect", x: -190, y: -150, width: 380, height: 300, rx: 14, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 0, cy: 0, r: 94, fill: "none", stroke: "body", strokeWidth: 10 },
      { type: "circle", cx: 0, cy: 0, r: 28, fill: "body", stroke: "stroke", strokeWidth: 4 },
      { type: "line", x1: -350, y1: 0, x2: -190, y2: 0, stroke: "stroke", strokeWidth: 12 },
      { type: "line", x1: 190, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 10 },
      { type: "line", x1: 0, y1: 150, x2: 0, y2: 232, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "protection") {
    add(
      { type: "rect", x: -170, y: -196, width: 340, height: 392, rx: 12, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "line", x1: -350, y1: 0, x2: -170, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 170, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 0, y1: 196, x2: 0, y2: 250, stroke: "body", strokeWidth: 8 },
    );
    if (id.includes("breaker") || id.includes("phase_loss") || id.includes("watchdog")) {
      add(
        { type: "circle", cx: -78, cy: 0, r: 15, fill: "body", stroke: "none", strokeWidth: 0 },
        { type: "circle", cx: 78, cy: 0, r: 15, fill: "body", stroke: "none", strokeWidth: 0 },
        { type: "line", x1: -64, y1: -8, x2: 62, y2: -62, stroke: "body", strokeWidth: 11 },
      );
    } else if (id.includes("contactor") || id.includes("safety")) {
      add(
        { type: "line", x1: -126, y1: -60, x2: -16, y2: -112, stroke: "body", strokeWidth: 11 },
        { type: "line", x1: -126, y1: 60, x2: -16, y2: 112, stroke: "body", strokeWidth: 11 },
        { type: "line", x1: -16, y1: -112, x2: 70, y2: -112, stroke: "body", strokeWidth: 11 },
        { type: "line", x1: -16, y1: 112, x2: 70, y2: 112, stroke: "body", strokeWidth: 11 },
        { type: "line", x1: 70, y1: -112, x2: 70, y2: 112, stroke: "body", strokeWidth: 11 },
      );
    } else if (id.includes("overload")) {
      add(
        { type: "path", d: "M -98 -84 L -30 -84 L -30 84 L 52 84", fill: "none", stroke: "body", strokeWidth: 11 },
        { type: "path", d: "M 20 -84 L 84 -84 L 84 -20", fill: "none", stroke: "body", strokeWidth: 11 },
      );
    } else {
      add(
        { type: "rect", x: -64, y: -116, width: 128, height: 232, rx: 10, fill: "none", stroke: "body", strokeWidth: 9 },
        { type: "line", x1: -112, y1: 0, x2: 112, y2: 0, stroke: "body", strokeWidth: 10 },
      );
    }
    return primitives;
  }

  if (kind === "connectivity") {
    if (id.includes("tray")) {
      add(
        { type: "line", x1: -300, y1: -72, x2: 300, y2: -72, stroke: "body", strokeWidth: 9 },
        { type: "line", x1: -300, y1: 72, x2: 300, y2: 72, stroke: "body", strokeWidth: 9 },
        { type: "line", x1: -220, y1: -72, x2: -220, y2: 72, stroke: "body", strokeWidth: 6 },
        { type: "line", x1: -100, y1: -72, x2: -100, y2: 72, stroke: "body", strokeWidth: 6 },
        { type: "line", x1: 20, y1: -72, x2: 20, y2: 72, stroke: "body", strokeWidth: 6 },
        { type: "line", x1: 140, y1: -72, x2: 140, y2: 72, stroke: "body", strokeWidth: 6 },
      );
      return primitives;
    }
    add(
      { type: "rect", x: -160, y: -130, width: 320, height: 260, rx: 14, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "line", x1: -350, y1: 0, x2: -160, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 160, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "circle", cx: -76, cy: 0, r: 27, fill: "body", stroke: "stroke", strokeWidth: 5 },
      { type: "circle", cx: 0, cy: 0, r: 27, fill: "body", stroke: "stroke", strokeWidth: 5 },
      { type: "circle", cx: 76, cy: 0, r: 27, fill: "body", stroke: "stroke", strokeWidth: 5 },
      { type: "line", x1: 0, y1: 130, x2: 0, y2: 224, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "gearmotor") {
    add(
      { type: "rect", x: -300, y: -128, width: 236, height: 256, rx: 26, fill: "none", stroke: "body", strokeWidth: 15 },
      { type: "line", x1: -264, y1: -92, x2: -264, y2: 92, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -222, y1: -100, x2: -222, y2: 100, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -180, y1: -106, x2: -180, y2: 106, stroke: "body", strokeWidth: 6 },
      { type: "circle", cx: 100, cy: 0, r: 150, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 100, cy: 0, r: 108, fill: "none", stroke: "body", strokeWidth: 6 },
      { type: "circle", cx: -30, cy: -94, r: 12, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 230, cy: -94, r: 12, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: -30, cy: 94, r: 12, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 230, cy: 94, r: 12, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "line", x1: -350, y1: 0, x2: -300, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 250, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 12 },
      { type: "rect", x: -266, y: -178, width: 92, height: 38, rx: 6, fill: "body", stroke: "stroke", strokeWidth: 4 },
    );
    return primitives;
  }

  if (kind === "reducer") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 214, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 0, cy: 0, r: 168, fill: "none", stroke: "body", strokeWidth: 7 },
      { type: "circle", cx: 0, cy: 0, r: 50, fill: "none", stroke: "body", strokeWidth: 7 },
      ...radialLines(0, 0, 172, 206, 12, 0, 5),
      { type: "line", x1: -350, y1: 0, x2: -214, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 214, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
    );
    return primitives;
  }

  if (kind === "shaft") {
    add(
      { type: "rect", x: -350, y: -44, width: 700, height: 88, rx: 26, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "line", x1: -316, y1: -24, x2: -240, y2: -24, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: 240, y1: 24, x2: 316, y2: 24, stroke: "body", strokeWidth: 6 },
      { type: "rect", x: -76, y: -58, width: 152, height: 116, rx: 22, fill: "none", stroke: "stroke", strokeWidth: 6 },
    );
    return primitives;
  }

  if (kind === "coupling") {
    add(
      { type: "rect", x: -350, y: -36, width: 132, height: 72, rx: 14, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "rect", x: 218, y: -36, width: 132, height: 72, rx: 14, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "circle", cx: -76, cy: 0, r: 16, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 76, cy: 0, r: 16, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: -76, cy: -72, r: 11, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 76, cy: -72, r: 11, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: -76, cy: 72, r: 11, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 76, cy: 72, r: 11, fill: "body", stroke: "none", strokeWidth: 0 },
    );
    return primitives;
  }

  if (kind === "gear") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 176, fill: "none", stroke: "body", strokeWidth: 12 },
      ...radialLines(0, 0, 176, 214, 16, 0, 10),
      { type: "circle", cx: 0, cy: 0, r: 48, fill: "none", stroke: "body", strokeWidth: 8 },
      { type: "line", x1: -350, y1: 0, x2: -214, y2: 0, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 214, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "brake") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 186, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "rect", x: -66, y: -238, width: 132, height: 74, rx: 12, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "rect", x: -66, y: 164, width: 132, height: 74, rx: 12, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -350, y1: 0, x2: -186, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 186, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
    );
    return primitives;
  }

  if (kind === "pump") {
    add(
      { type: "circle", cx: 24, cy: 0, r: 190, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "path", d: "M 150 -120 L 288 -120 L 288 -40 L 205 -40", fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -350, y1: 0, x2: -166, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 214, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 24, y1: 190, x2: 24, y2: 238, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: -350, y1: 150, x2: -210, y2: 150, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: -210, y1: 150, x2: -112, y2: 132, stroke: "stroke", strokeWidth: 6 },
    );
    return primitives;
  }

  if (kind === "pipe") {
    add(
      { type: "line", x1: -350, y1: -56, x2: 350, y2: -56, stroke: "body", strokeWidth: 11 },
      { type: "line", x1: -350, y1: 56, x2: 350, y2: 56, stroke: "body", strokeWidth: 11 },
      { type: "line", x1: -288, y1: -86, x2: -288, y2: 86, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 288, y1: -86, x2: 288, y2: 86, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 0, y1: 56, x2: 0, y2: 100, stroke: "stroke", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "valve") {
    add(
      { type: "polygon", points: [[-166, 118], [0, -72], [166, 118]], fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "polygon", points: [[-166, -118], [0, 72], [166, -118]], fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "line", x1: 0, y1: -72, x2: 0, y2: -192, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -74, y1: -192, x2: 74, y2: -192, stroke: "stroke", strokeWidth: 12 },
      { type: "line", x1: -350, y1: 0, x2: -166, y2: 0, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: 166, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 12 },
    );
    return primitives;
  }

  if (kind === "tank" || kind === "air_tank") {
    add(
      { type: "rect", x: -184, y: -238, width: 368, height: 448, rx: 46, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "line", x1: -144, y1: -196, x2: 144, y2: -196, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -144, y1: 170, x2: 144, y2: 170, stroke: "body", strokeWidth: 6 },
      { type: "line", x1: -350, y1: 0, x2: -184, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 184, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 0, y1: 210, x2: 0, y2: 250, stroke: "stroke", strokeWidth: 8 },
    );
    if (kind === "air_tank") {
      add(
        { type: "circle", cx: 0, cy: -72, r: 56, fill: "none", stroke: "body", strokeWidth: 10 },
        { type: "line", x1: 0, y1: -72, x2: 28, y2: -102, stroke: "body", strokeWidth: 8 },
      );
    } else {
      add({ type: "path", d: "M -122 -80 Q -82 -112 -42 -80 T 38 -80 T 118 -80", fill: "none", stroke: "body", strokeWidth: 10 });
    }
    return primitives;
  }

  if (kind === "instrument") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 176, fill: "none", stroke: "body", strokeWidth: 15 },
      { type: "circle", cx: 0, cy: 0, r: 136, fill: "none", stroke: "body", strokeWidth: 5 },
      ...radialLines(0, 0, 112, 136, 10, Math.PI / 10, 6),
      { type: "circle", cx: 0, cy: 0, r: 18, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "line", x1: 0, y1: 176, x2: 0, y2: 242, stroke: "body", strokeWidth: 10 },
    );
    return primitives;
  }

  if (kind === "conveyor") {
    add(
      { type: "rect", x: -330, y: -110, width: 660, height: 220, rx: 110, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: -220, cy: 0, r: 64, fill: "none", stroke: "body", strokeWidth: 9 },
      { type: "circle", cx: 220, cy: 0, r: 64, fill: "none", stroke: "body", strokeWidth: 9 },
      { type: "line", x1: -180, y1: 0, x2: 180, y2: 0, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: -350, y1: 0, x2: -330, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 330, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -200, y1: 110, x2: -240, y2: 180, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: 200, y1: 110, x2: 240, y2: 180, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: -282, y1: 180, x2: -158, y2: 180, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: 158, y1: 180, x2: 282, y2: 180, stroke: "stroke", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "roller") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 176, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "circle", cx: 0, cy: 0, r: 132, fill: "none", stroke: "body", strokeWidth: 5 },
      ...radialLines(0, 0, 32, 132, 6, 0, 6),
      { type: "circle", cx: 0, cy: 0, r: 28, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "line", x1: -350, y1: 0, x2: -176, y2: 0, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: 176, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 9 },
    );
    return primitives;
  }

  if (kind === "product") {
    add(
      { type: "line", x1: -350, y1: 0, x2: -180, y2: 0, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 180, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: -120, y1: -128, x2: -120, y2: -104, stroke: "stroke", strokeWidth: 6 },
      { type: "line", x1: 120, y1: 104, x2: 120, y2: 128, stroke: "stroke", strokeWidth: 6 },
    );
    return primitives;
  }

  if (kind === "fan" || kind === "compressor") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 182, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 0, cy: 0, r: 138, fill: "none", stroke: "body", strokeWidth: 5 },
      { type: "circle", cx: 0, cy: 0, r: 34, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "line", x1: -350, y1: 0, x2: -182, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 182, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -350, y1: 150, x2: -232, y2: 150, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: -232, y1: 150, x2: -142, y2: 116, stroke: "stroke", strokeWidth: 6 },
      { type: "line", x1: 0, y1: 182, x2: 0, y2: 236, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "duct") {
    add(
      { type: "line", x1: -350, y1: -82, x2: 350, y2: -82, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -350, y1: 82, x2: 350, y2: 82, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -280, y1: -116, x2: -280, y2: 116, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 280, y1: -116, x2: 280, y2: 116, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: -350, y1: 150, x2: -240, y2: 150, stroke: "stroke", strokeWidth: 7 },
      { type: "line", x1: -240, y1: 150, x2: -190, y2: 100, stroke: "stroke", strokeWidth: 6 },
      { type: "path", d: "M -150 -28 L -104 -28 L -104 28 L -150 28", fill: "none", stroke: "body", strokeWidth: 5 },
      { type: "path", d: "M -20 -28 L 26 -28 L 26 28 L -20 28", fill: "none", stroke: "body", strokeWidth: 5 },
      { type: "path", d: "M 110 -28 L 156 -28 L 156 28 L 110 28", fill: "none", stroke: "body", strokeWidth: 5 },
    );
    return primitives;
  }

  if (kind === "damper") {
    add(
      { type: "rect", x: -180, y: -180, width: 360, height: 360, rx: 14, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "line", x1: -350, y1: 0, x2: -180, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 180, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 0, y1: -180, x2: 0, y2: -236, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: -180, y1: -180, x2: 180, y2: 180, stroke: "stroke", strokeWidth: 5 },
    );
    return primitives;
  }

  if (kind === "hoist") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 178, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 0, cy: 0, r: 128, fill: "none", stroke: "body", strokeWidth: 5 },
      { type: "line", x1: -350, y1: 0, x2: -178, y2: 0, stroke: "stroke", strokeWidth: 10 },
      { type: "line", x1: 178, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 10 },
      { type: "line", x1: 0, y1: 178, x2: 0, y2: 250, stroke: "body", strokeWidth: 10 },
      { type: "circle", cx: 0, cy: 0, r: 24, fill: "body", stroke: "none", strokeWidth: 0 },
    );
    return primitives;
  }

  if (kind === "pulley") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 176, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 0, cy: 0, r: 138, fill: "none", stroke: "body", strokeWidth: 6 },
      { type: "circle", cx: 0, cy: 0, r: 26, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "line", x1: 0, y1: 176, x2: 0, y2: 250, stroke: "body", strokeWidth: 10 },
    );
    return primitives;
  }

  if (kind === "cable") {
    add(
      { type: "line", x1: 0, y1: -250, x2: 0, y2: 250, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -12, y1: -220, x2: -12, y2: 220, stroke: "stroke", strokeWidth: 5 },
      { type: "line", x1: 12, y1: -220, x2: 12, y2: 220, stroke: "stroke", strokeWidth: 5 },
      { type: "line", x1: -36, y1: -140, x2: 36, y2: -104, stroke: "body", strokeWidth: 5 },
      { type: "line", x1: -36, y1: 104, x2: 36, y2: 140, stroke: "body", strokeWidth: 5 },
    );
    return primitives;
  }

  if (kind === "pneumatic_valve") {
    add(
      { type: "rect", x: -166, y: -74, width: 332, height: 148, rx: 10, fill: "none", stroke: "body", strokeWidth: 14 },
      { type: "rect", x: -70, y: -166, width: 140, height: 74, rx: 10, fill: "none", stroke: "body", strokeWidth: 12 },
      { type: "line", x1: 0, y1: -166, x2: 0, y2: -74, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -350, y1: 0, x2: -166, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 166, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 0, y1: 74, x2: 0, y2: 236, stroke: "stroke", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "winder" || kind === "unwinder") {
    add(
      { type: "circle", cx: 0, cy: 0, r: 196, fill: "none", stroke: "body", strokeWidth: 16 },
      { type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: "body", strokeWidth: 6 },
      { type: "circle", cx: 0, cy: 0, r: 34, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "line", x1: -350, y1: 0, x2: -196, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 196, y1: 0, x2: 350, y2: 0, stroke: "stroke", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "web") {
    add(
      { type: "line", x1: -350, y1: -22, x2: 350, y2: -22, stroke: "body", strokeWidth: 8 },
      { type: "line", x1: -350, y1: 22, x2: 350, y2: 22, stroke: "body", strokeWidth: 8 },
      { type: "circle", cx: -250, cy: 0, r: 56, fill: "none", stroke: "stroke", strokeWidth: 7 },
      { type: "circle", cx: 250, cy: 0, r: 56, fill: "none", stroke: "stroke", strokeWidth: 7 },
    );
    return primitives;
  }

  if (kind === "positioning_table") {
    add(
      { type: "line", x1: -300, y1: -146, x2: 300, y2: -146, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -300, y1: 146, x2: 300, y2: 146, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -260, y1: 0, x2: 260, y2: 0, stroke: "stroke", strokeWidth: 8 },
      { type: "line", x1: -350, y1: 0, x2: -300, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: 300, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 10 },
      { type: "rect", x: -112, y: 146, width: 224, height: 54, rx: 8, fill: "none", stroke: "body", strokeWidth: 8 },
      { type: "line", x1: 0, y1: -146, x2: 0, y2: -236, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "lead_screw") {
    add(
      { type: "line", x1: -350, y1: -44, x2: 350, y2: -44, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: -350, y1: 44, x2: 350, y2: 44, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: -300, y1: 0, x2: 300, y2: 0, stroke: "body", strokeWidth: 8 },
      { type: "circle", cx: -316, cy: 0, r: 18, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "circle", cx: 316, cy: 0, r: 18, fill: "body", stroke: "none", strokeWidth: 0 },
    );
    return primitives;
  }

  if (kind === "linear_guide") {
    add(
      { type: "line", x1: -350, y1: -92, x2: 350, y2: -92, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -350, y1: 92, x2: 350, y2: 92, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -300, y1: 0, x2: 300, y2: 0, stroke: "stroke", strokeWidth: 7 },
      { type: "line", x1: 0, y1: 92, x2: 0, y2: 232, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  if (kind === "multi_axis") {
    add(
      { type: "line", x1: -320, y1: -190, x2: 320, y2: -190, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -320, y1: -146, x2: 320, y2: -146, stroke: "body", strokeWidth: 7 },
      { type: "line", x1: -286, y1: -220, x2: -286, y2: 214, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: 286, y1: -220, x2: 286, y2: 214, stroke: "body", strokeWidth: 12 },
      { type: "line", x1: -286, y1: -190, x2: 286, y2: -190, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -286, y1: 204, x2: 286, y2: 204, stroke: "body", strokeWidth: 10 },
      { type: "line", x1: -350, y1: 0, x2: -286, y2: 0, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: 286, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 9 },
      { type: "line", x1: 0, y1: 204, x2: 0, y2: 250, stroke: "body", strokeWidth: 8 },
    );
    return primitives;
  }

  add(
    { type: "circle", cx: 0, cy: 0, r: 150, fill: "none", stroke: "body", strokeWidth: 12 },
    { type: "line", x1: -350, y1: 0, x2: -150, y2: 0, stroke: "body", strokeWidth: 9 },
    { type: "line", x1: 150, y1: 0, x2: 350, y2: 0, stroke: "body", strokeWidth: 9 },
  );
  return primitives;
}

const MOTOR_ROTOR = (): import("./types").MovingPart[] => [movingPart("rotor", "Rotor", "rotor", [
  { type: "circle", cx: -60, cy: 0, r: 70, fill: "none", stroke: "contrast", strokeWidth: 7 },
  { type: "line", x1: -60, y1: -70, x2: -60, y2: -34, stroke: "contrast", strokeWidth: 8 },
  { type: "line", x1: -60, y1: 70, x2: -60, y2: 34, stroke: "contrast", strokeWidth: 8 },
  { type: "line", x1: -130, y1: 0, x2: -94, y2: 0, stroke: "contrast", strokeWidth: 8 },
  { type: "line", x1: -26, y1: 0, x2: 10, y2: 0, stroke: "contrast", strokeWidth: 8 },
])];

function definitionFor(spec: Spec): SymbolDefinition {
  const movingParts = spec.moving_parts || (spec.kind === "motor" ? MOTOR_ROTOR() : undefined);
  return {
    id: spec.id,
    label: spec.label,
    category: spec.role,
    equipment_kind: spec.kind,
    ...(spec.family ? { family: spec.family } : {}),
    ...(spec.variant ? { variant: spec.variant } : {}),
    ...(spec.group ? { category_group: spec.group } : {}),
    ...(spec.dimensions_mm ? { dimensions_mm: { ...spec.dimensions_mm } } : {}),
    ...(movingParts ? { moving_parts: movingParts } : {}),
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
