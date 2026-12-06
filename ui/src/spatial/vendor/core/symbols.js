/*
 * ControlCore · núcleo espacial · catálogo de símbolos industriales
 * Catálogo de demostración para B39.1; B39.2 amplía la cobertura a ≥ 66 equipos.
 * Las primitivas se declaran en una caja de 16 × 16 unidades (centro 0,0).
 */
(function (global) {
  "use strict";

  const NS = global.ControlCoreSpatialCore = global.ControlCoreSpatialCore || {};

  function symbol(id, label, category, primitives, options = {}) {
    return {
      id,
      label,
      category,
      size: options.size || 16,
      status_ring: options.status_ring !== false,
      hit_radius: options.hit_radius || 8,
      primitives,
    };
  }

  function motorSymbol(id, label, code) {
    return symbol(id, label, "motor", [
      { type: "rect", x: -7, y: -5.5, width: 14, height: 11, rx: 1.5, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "line", x1: -4.5, y1: 2.5, x2: 4.5, y2: 2.5, stroke: "contrast", strokeWidth: 1.2 },
      { type: "text", x: 0, y: -1, text: code, size: 5.4, anchor: "middle", fill: "contrast" },
    ]);
  }

  function driveSymbol(id, label, code) {
    return symbol(id, label, "drive", [
      { type: "rect", x: -7, y: -6, width: 14, height: 12, rx: 1.4, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "path", d: "M -3 4 L -3 -4 L 4 0 Z", fill: "none", stroke: "contrast", strokeWidth: 1.2 },
      { type: "text", x: 0, y: 4.8, text: code, size: 4.2, anchor: "middle", fill: "contrast" },
    ]);
  }

  function supplySymbol(id, label, code) {
    return symbol(id, label, "supply", [
      { type: "rect", x: -7, y: -6, width: 14, height: 12, rx: 1.4, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "path", d: "M -4 1 Q -2 -3 0 1 Q 2 5 4 1", fill: "none", stroke: "contrast", strokeWidth: 1.2 },
      { type: "text", x: 0, y: 4.8, text: code, size: 3.8, anchor: "middle", fill: "contrast" },
    ]);
  }

  function sensorSymbol(id, label, code) {
    return symbol(id, label, "sensor", [
      { type: "circle", cx: 0, cy: 0, r: 6.6, fill: "none", stroke: "body", strokeWidth: 1.8 },
      { type: "circle", cx: 0, cy: 0, r: 1.8, fill: "body", stroke: "none", strokeWidth: 0 },
      { type: "text", x: 0, y: 5.2, text: code, size: 3.6, anchor: "middle", fill: "contrast" },
    ]);
  }

  function controllerSymbol(id, label, code) {
    return symbol(id, label, "controller", [
      { type: "rect", x: -7, y: -6.5, width: 14, height: 13, rx: 1.2, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "line", x1: -4.5, y1: -3.5, x2: 4.5, y2: -3.5, stroke: "contrast", strokeWidth: 1 },
      { type: "line", x1: -4.5, y1: -1, x2: 4.5, y2: -1, stroke: "contrast", strokeWidth: 1 },
      { type: "line", x1: -4.5, y1: 1.5, x2: 1.5, y2: 1.5, stroke: "contrast", strokeWidth: 1 },
      { type: "text", x: 0, y: 5, text: code, size: 3.4, anchor: "middle", fill: "contrast" },
    ]);
  }

  function loadSymbol(id, label, code) {
    return symbol(id, label, "load", [
      { type: "polygon", points: [[-7, 0], [-2, -5], [4, -5], [4, 5], [-2, 5]], fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "line", x1: 4, y1: 0, x2: 7.5, y2: 0, stroke: "stroke", strokeWidth: 1.4 },
      { type: "text", x: 0, y: 1.6, text: code, size: 4, anchor: "middle", fill: "contrast" },
    ]);
  }

  function protectionSymbol(id, label, code) {
    return symbol(id, label, "protection", [
      { type: "rect", x: -6, y: -7, width: 12, height: 14, rx: 1.2, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "line", x1: -3, y1: 3, x2: 3, y2: -3, stroke: "contrast", strokeWidth: 1.4 },
      { type: "text", x: 0, y: 5.2, text: code, size: 3.6, anchor: "middle", fill: "contrast" },
    ]);
  }

  function connectivitySymbol(id, label) {
    return symbol(id, label, "connectivity", [
      { type: "rect", x: -5, y: -5, width: 10, height: 10, rx: 1, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "circle", cx: 0, cy: 0, r: 1.8, fill: "contrast", stroke: "none", strokeWidth: 0 },
    ]);
  }

  const symbols = {
    "symbol.fallback": symbol("symbol.fallback", "Reserva", "fallback", [
      { type: "rect", x: -7, y: -7, width: 14, height: 14, rx: 2, fill: "body", stroke: "stroke", strokeWidth: 1.4 },
      { type: "text", x: 0, y: 2.5, text: "?", size: 8, anchor: "middle", fill: "contrast" },
    ]),
    "equipment.generic": symbol("equipment.generic", "Equipo", "equipment", [
      { type: "rect", x: -7, y: -6, width: 14, height: 12, rx: 1.5, fill: "body", stroke: "stroke", strokeWidth: 1.2 },
      { type: "line", x1: -4, y1: 0, x2: 4, y2: 0, stroke: "contrast", strokeWidth: 1.3 },
    ]),
  };

  const motorVariants = [
    ["motor.dc.pm", "Motor DC PM", "DC"],
    ["motor.dc.separately_excited", "Motor DC excitación independiente", "DCI"],
    ["motor.dc.shunt", "Motor DC shunt", "DCS"],
    ["motor.dc.series", "Motor DC serie", "DCSr"],
    ["motor.bldc.trapezoidal", "Motor BLDC trapezoidal", "BL"],
    ["motor.pmsm.spm", "Motor PMSM SPM", "SPM"],
    ["motor.pmsm.ipm", "Motor PMSM IPM", "IPM"],
    ["motor.induction.squirrel_cage", "Motor inducción jaula", "IM"],
    ["motor.induction.wound_rotor", "Motor inducción rotor bobinado", "IMR"],
    ["motor.synchronous.salient", "Motor síncrono saliente", "SM"],
    ["motor.synchronous.cylindrical", "Motor síncrono cilíndrico", "SMC"],
    ["motor.stepper.pm", "Motor paso a paso PM", "STP"],
    ["motor.stepper.vr", "Motor paso a paso VR", "STV"],
    ["motor.stepper.hybrid", "Motor paso a paso híbrido", "STH"],
    ["motor.srm.analytic", "Motor SRM mapa analítico", "SRM"],
    ["motor.srm.tabulated", "Motor SRM mapa tabulado", "SRT"],
  ];
  for (const [id, label, code] of motorVariants) symbols[id] = motorSymbol(id, label, code);

  const drives = [
    ["drive.hbridge", "Puente H DC", "H"],
    ["drive.inverter_lv", "Inversor trifásico LV", "LV"],
    ["drive.inverter_hv", "Inversor trifásico HV", "HV"],
    ["drive.srm_bridge", "Puente asimétrico SRM", "SR"],
    ["drive.stepper", "Driver de paso a paso", "ST"],
    ["drive.servo", "Servo drive", "SV"],
    ["drive.vfd", "Variador de frecuencia", "VFD"],
  ];
  for (const [id, label, code] of drives) symbols[id] = driveSymbol(id, label, code);

  const supplies = [
    ["supply.acdc_24", "Fuente AC/DC 24 V", "24"],
    ["supply.acdc_48", "Fuente AC/DC 48 V", "48"],
    ["supply.dc_bus", "Bus DC", "BUS"],
    ["supply.field", "Fuente de campo", "FLD"],
    ["supply.precharge", "Precarga", "PRE"],
    ["supply.brake_chopper", "Chopper de frenado", "BRK"],
    ["supply.transformer", "Transformador", "TRF"],
  ];
  for (const [id, label, code] of supplies) symbols[id] = supplySymbol(id, label, code);

  const sensors = [
    ["sensor.encoder", "Encoder", "ENC"],
    ["sensor.resolver", "Resolver", "RES"],
    ["sensor.hall", "Sensor Hall", "HAL"],
    ["sensor.current", "Sensor de corriente", "I"],
    ["sensor.voltage", "Sensor de tensión", "V"],
    ["sensor.temperature", "Sensor de temperatura", "T"],
    ["sensor.torque", "Sensor de par", "TQ"],
  ];
  for (const [id, label, code] of sensors) symbols[id] = sensorSymbol(id, label, code);

  const controllers = [
    ["controller.esp32", "Controlador ESP32-S3", "ESP"],
    ["controller.plc", "PLC S7-1200 G2", "PLC"],
    ["controller.hybrid", "PLC + ESP32 híbrido", "HYB"],
    ["controller.hil", "Adaptador HIL", "HIL"],
  ];
  for (const [id, label, code] of controllers) symbols[id] = controllerSymbol(id, label, code);

  const loads = [
    ["load.inertial", "Carga inercial", "J"],
    ["load.conveyor", "Transportador", "CV"],
    ["load.pump", "Bomba", "P"],
    ["load.dynamometer", "Dinamómetro", "DYN"],
    ["load.actuator", "Actuador lineal", "LA"],
    ["load.brake", "Freno", "BR"],
  ];
  for (const [id, label, code] of loads) symbols[id] = loadSymbol(id, label, code);

  const protections = [
    ["protection.fuse", "Fusible", "F"],
    ["protection.breaker", "Magnetotérmico", "MCB"],
    ["protection.contactor", "Contactor", "KM"],
    ["protection.overload", "Relé térmico", "OL"],
    ["protection.safety_relay", "Relé de seguridad / STO", "STO"],
  ];
  for (const [id, label, code] of protections) symbols[id] = protectionSymbol(id, label, code);

  const connectivity = [
    ["connectivity.terminal", "Bornera", "TB"],
    ["connectivity.junction", "Caja de unión", "JB"],
    ["connectivity.tray", "Bandeja portacables", "CT"],
  ];
  for (const [id, label] of connectivity) symbols[id] = connectivitySymbol(id, label);

  const library = {
    contract: "controlcore.symbols/1",
    id: "controlcore.industrial.demo",
    version: "1.0.0",
    box: 16,
    fallback_id: "symbol.fallback",
    symbols,
    bindings: [
      { selector: { kind: "equipment" }, symbol_id: "equipment.generic" },
    ],
  };

  function selectorMatches(selector, context) {
    if (!selector || selector.kind !== context.kind) return false;
    if (selector.model && selector.model !== context.model) return false;
    if (selector.family && selector.family !== context.family) return false;
    if (selector.variant && selector.variant !== context.variant) return false;
    return true;
  }

  function findBinding(bindings, context, modelOnly) {
    for (const binding of bindings || []) {
      if (!selectorMatches(binding.selector, context)) continue;
      if (modelOnly && !binding.selector.model) continue;
      if (!modelOnly && binding.selector.model) continue;
      return binding;
    }
    return null;
  }

  function resolve(lib, documentBindings, context) {
    const symbolMap = lib.symbols;
    const diagnostics = [];
    function use(symbolId, layerId, matchedBy) {
      const definition = symbolMap[symbolId];
      if (!definition) return null;
      return { symbol_id: symbolId, symbol: definition, layer_id: layerId || null, matched_by: matchedBy };
    }
    if (context.symbol_id) {
      const explicit = use(context.symbol_id, null, "placement");
      if (explicit) return { ...explicit, diagnostics };
      diagnostics.push({ code: "SPATIAL_SYMBOL_MISSING", symbol_id: context.symbol_id, fallback: lib.fallback_id });
      const fallback = use(lib.fallback_id, null, "fallback");
      if (fallback) return { ...fallback, diagnostics };
      throw new Error("La biblioteca de símbolos no contiene símbolo de reserva");
    }
    const bindingSets = [
      { list: documentBindings, origin: "binding" },
      { list: lib.bindings, origin: "library" },
    ];
    for (const { list, origin } of bindingSets) {
      const modelBinding = context.model ? findBinding(list, context, true) : null;
      if (modelBinding) {
        const resolved = use(modelBinding.symbol_id, modelBinding.layer_id, `${origin}.model`);
        if (resolved) return { ...resolved, diagnostics };
      }
      const kindBinding = findBinding(list, context, false);
      if (kindBinding) {
        const resolved = use(kindBinding.symbol_id, kindBinding.layer_id, `${origin}.kind`);
        if (resolved) return { ...resolved, diagnostics };
      }
    }
    const fallback = use(lib.fallback_id, null, "fallback");
    if (fallback) return { ...fallback, diagnostics };
    throw new Error("La biblioteca de símbolos no contiene símbolo de reserva");
  }

  NS.SYMBOL_LIBRARY = library;
  NS.symbolLibrary = {
    resolve,
    selectorMatches,
  };
})(typeof window !== "undefined" ? window : globalThis);
