import type {
  MovingPart,
  PointMm,
  RectMm,
  SymbolCatalog,
  SymbolDefinition,
  SymbolPrimitive,
} from "./types";

/**
 * CC-UX-03B · Catálogo isométrico derivado del catálogo funcional.
 *
 * Las primitivas son ilustrativas (misma caja de 700 × 500 unidades que el
 * catálogo 2D) y no declaran dimensiones volumétricas certificadas. Conserva
 * identificadores, categorías y partes móviles para reutilizar scene-builder,
 * animation y el renderizador SVG sin duplicar modelos ni simulación.
 */

type Prim = SymbolPrimitive;
type V3 = [number, number, number];
type P2 = [number, number];

const C30 = Math.sqrt(3) / 2;
const round = (value: number) => Math.round(value * 100) / 100;

function project(point: V3): P2 {
  return [round((point[0] - point[1]) * C30), round((point[0] + point[1]) * 0.5 - point[2])];
}

function polygon(points: V3[], fill: string, stroke = "stroke", strokeWidth = 3): Prim {
  return { type: "polygon", points: points.map(project), fill, stroke, strokeWidth };
}

function line(a: V3, b: V3, stroke = "stroke", strokeWidth = 3): Prim {
  const p = project(a);
  const q = project(b);
  return { type: "line", x1: p[0], y1: p[1], x2: q[0], y2: q[1], stroke, strokeWidth };
}

function polyline(points: V3[], stroke = "contrast", strokeWidth = 4): Prim {
  return { type: "polyline", points: points.map(project), fill: "none", stroke, strokeWidth };
}

function circleAt(point: V3, radius: number, fill: string, stroke = "stroke", strokeWidth = 3): Prim {
  const [cx, cy] = project(point);
  return { type: "circle", cx, cy, r: radius, fill, stroke, strokeWidth };
}

function ellipsePoints(plane: "xy" | "xz" | "yz", center: V3, r1: number, r2: number, count = 24): V3[] {
  const points: V3[] = [];
  for (let index = 0; index < count; index += 1) {
    const angle = (index / count) * Math.PI * 2;
    const c1 = r1 * Math.cos(angle);
    const c2 = r2 * Math.sin(angle);
    if (plane === "xy") points.push([center[0] + c1, center[1] + c2, center[2]]);
    else if (plane === "xz") points.push([center[0] + c1, center[1], center[2] + c2]);
    else points.push([center[0], center[1] + c1, center[2] + c2]);
  }
  return points;
}

function ellipse(plane: "xy" | "xz" | "yz", center: V3, r1: number, r2: number, fill: string, stroke = "stroke", strokeWidth = 3): Prim {
  return polygon(ellipsePoints(plane, center, r1, r2), fill, stroke, strokeWidth);
}

function ellipseOutline(plane: "xy" | "xz" | "yz", center: V3, r1: number, r2: number, stroke = "stroke", strokeWidth = 3): Prim {
  return ellipse(plane, center, r1, r2, "none", stroke, strokeWidth);
}

function convexHull(points: P2[]): P2[] {
  const sorted = [...points].sort((a, b) => a[0] - b[0] || a[1] - b[1]);
  if (sorted.length <= 2) return sorted;
  const cross = (o: P2, a: P2, b: P2) => (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]);
  const lower: P2[] = [];
  for (const point of sorted) {
    while (lower.length >= 2 && cross(lower[lower.length - 2], lower[lower.length - 1], point) <= 0) lower.pop();
    lower.push(point);
  }
  const upper: P2[] = [];
  for (let index = sorted.length - 1; index >= 0; index -= 1) {
    const point = sorted[index];
    while (upper.length >= 2 && cross(upper[upper.length - 2], upper[upper.length - 1], point) <= 0) upper.pop();
    upper.push(point);
  }
  return lower.slice(0, -1).concat(upper.slice(0, -1));
}

function cylinder(axis: "x" | "y" | "z", start: V3, end: V3, radius: number, options: {
  fill?: string;
  capFill?: string;
  stroke?: string;
  strokeWidth?: number;
  rings?: number;
} = {}): Prim[] {
  const fill = options.fill || "body-dim";
  const capFill = options.capFill || "body-soft";
  const stroke = options.stroke || "stroke";
  const strokeWidth = options.strokeWidth ?? 3.5;
  const plane = axis === "x" ? "yz" : axis === "y" ? "xz" : "xy";
  const ringAt = (center: V3) => ellipsePoints(plane, center, radius, radius).map(project);
  const points: P2[] = [...ringAt(start), ...ringAt(end)];
  const primitives: Prim[] = [
    { type: "polygon", points: convexHull(points), fill, stroke, strokeWidth },
    ellipse(plane, end, radius, radius, capFill, stroke, strokeWidth),
  ];
  const rings = options.rings ?? 0;
  for (let index = 1; index <= rings; index += 1) {
    const t = index / (rings + 1);
    const center: V3 = [
      start[0] + (end[0] - start[0]) * t,
      start[1] + (end[1] - start[1]) * t,
      start[2] + (end[2] - start[2]) * t,
    ];
    primitives.push(ellipseOutline(plane, center, radius, radius, "stroke", 2));
  }
  return primitives;
}

function box(
  x: number, y: number, z: number, width: number, depth: number, height: number,
  colors: { top?: string; left?: string; right?: string; stroke?: string; strokeWidth?: number } = {},
): Prim[] {
  const top = colors.top || "body-soft";
  const left = colors.left || "body";
  const right = colors.right || "body-dim";
  const stroke = colors.stroke || "stroke";
  const sw = colors.strokeWidth ?? 3;
  const x1 = x + width;
  const y1 = y + depth;
  const z1 = z + height;
  return [
    polygon([[x1, y, z], [x1, y1, z], [x1, y1, z1], [x1, y, z1]], right, stroke, sw),
    polygon([[x, y1, z], [x1, y1, z], [x1, y1, z1], [x, y1, z1]], left, stroke, sw),
    polygon([[x, y, z1], [x1, y, z1], [x1, y1, z1], [x, y1, z1]], top, stroke, sw),
  ];
}

function shadow(cx: number, cy: number, rx: number, ry: number): Prim {
  const points: P2[] = [];
  for (let index = 0; index < 20; index += 1) {
    const angle = (index / 20) * Math.PI * 2;
    points.push(project([cx + rx * Math.cos(angle), cy + ry * Math.sin(angle), 0]));
  }
  return { type: "polygon", points, fill: "shadow", stroke: "none", strokeWidth: 0 };
}

function screenPoint(point: V3): P2 {
  return project(point);
}

function rotaryHub(center: P2, radius: number, spokes = 4, blades = false): Prim[] {
  const [cx, cy] = center;
  const primitives: Prim[] = [
    { type: "circle", cx, cy, r: radius, fill: "none", stroke: "contrast", strokeWidth: 5.5 },
  ];
  for (let index = 0; index < spokes; index += 1) {
    const angle = (index / spokes) * Math.PI * 2;
    const inner = radius * 0.24;
    const outer = radius * (blades ? 0.88 : 0.78);
    primitives.push({
      type: "line",
      x1: round(cx + Math.cos(angle) * inner),
      y1: round(cy + Math.sin(angle) * inner),
      x2: round(cx + Math.cos(angle) * outer),
      y2: round(cy + Math.sin(angle) * outer),
      stroke: "contrast",
      strokeWidth: blades ? 7 : 5,
    });
  }
  primitives.push({ type: "circle", cx, cy, r: Math.max(7, round(radius * 0.2)), fill: "contrast", stroke: "none", strokeWidth: 0 });
  return primitives;
}

function screenLine(a: P2, b: P2, stroke = "contrast", strokeWidth = 4): Prim {
  return { type: "line", x1: a[0], y1: a[1], x2: b[0], y2: b[1], stroke, strokeWidth };
}

function topChevrons(z: number, xs: number[], stroke = "contrast", strokeWidth = 5): Prim[] {
  const primitives: Prim[] = [];
  for (const x of xs) {
    primitives.push(polyline([[x - 34, -22, z], [x, 0, z], [x - 34, 22, z]], stroke, strokeWidth));
  }
  return primitives;
}

type PartBuild = { primitives: Prim[]; pivot?: PointMm; iso_axis?: MovingPart["iso_axis"] };
type IsoBuild = { base: Prim[]; parts: Record<string, PartBuild> };

function skid(width: number, depth: number, height = 24): Prim[] {
  return box(-width / 2, -depth / 2, 0, width, depth, height, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 });
}

function buildMotor(): IsoBuild {
  const hub = screenPoint([205, 0, 150]);
  return {
    base: [
      shadow(0, 0, 310, 220),
      ...skid(560, 340, 24),
      ...box(-220, -130, 24, 90, 260, 46, { top: "body-dim", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(130, -130, 24, 90, 260, 46, { top: "body-dim", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...cylinder("x", [-200, 0, 150], [200, 0, 150], 126, { rings: 3, fill: "body-dim", capFill: "body" }),
      ...box(-92, -78, 270, 156, 120, 62, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("x", [200, 0, 150], [334, 0, 150], 24, { fill: "stroke", capFill: "contrast", strokeWidth: 2.5 }),
      ellipseOutline("yz", [200, 0, 150], 92, 92, "body-dim", 2),
    ],
    parts: {
      rotor: { primitives: rotaryHub(hub, 66, 4), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildPump(): IsoBuild {
  const hub = screenPoint([0, 120, 175]);
  return {
    base: [
      shadow(0, 20, 330, 230),
      ...skid(560, 360, 24),
      ...box(-180, -110, 24, 360, 220, 60, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...cylinder("y", [0, -96, 175], [0, 120, 175], 156, { fill: "body-dim", capFill: "body", rings: 1 }),
      ...cylinder("x", [-330, 0, 175], [-156, 0, 175], 44, { fill: "body-dim", capFill: "body" }),
      ...cylinder("z", [120, 0, 250], [120, 0, 360], 44, { fill: "body-dim", capFill: "body-soft" }),
      ...box(-120, -110, 250, 110, 90, 56, { top: "body-soft", left: "body", right: "body-dim" }),
      ellipseOutline("xz", [0, 122, 175], 112, 112, "body-dim", 2),
    ],
    parts: {
      impeller: { primitives: rotaryHub(hub, 74, 5, true), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildTank(kind: "tank" | "air_tank"): IsoBuild {
  const radius = kind === "tank" ? 172 : 162;
  const height = kind === "tank" ? 330 : 350;
  const base: Prim[] = [
    shadow(0, 0, 290, 220),
    ellipse("xy", [0, 0, 18], radius + 28, radius + 28, "body-deep", "stroke", 2.5),
    ...cylinder("z", [0, 0, 18], [0, 0, height], radius, { fill: "body-dim", capFill: "body-soft" }),
    ellipseOutline("xy", [0, 0, 18 + height * 0.28], radius, radius, "stroke", 2),
    ellipseOutline("xy", [0, 0, 18 + height * 0.72], radius, radius, "stroke", 2),
    ...cylinder("x", [-radius - 90, 0, height * 0.55], [-radius, 0, height * 0.55], 34, { fill: "body-dim", capFill: "body" }),
    ...cylinder("x", [radius, 0, 80], [radius + 82, 0, 80], 34, { fill: "body-dim", capFill: "body" }),
    ...box(-70, -radius + 8, height + 36, 140, 90, 34, { top: "body-soft", left: "body", right: "body-dim", strokeWidth: 2.5 }),
  ];
  if (kind === "air_tank") {
    base.push(
      ...box(-96, radius - 2, height * 0.58, 192, 12, 98, { top: "body", left: "body-dim", right: "body-dim", strokeWidth: 2.5 }),
      circleAt([0, radius + 12, height * 0.68], 30, "body-soft", "stroke", 3),
      line([-16, radius + 15, height * 0.68], [12, radius + 15, height * 0.76], "contrast", 3),
    );
  }
  const levelRing = kind === "air_tank"
    ? ellipseOutline("xy", [0, 0, height * 0.34], radius + 4, radius + 4, "contrast", 5)
    : ellipseOutline("xy", [0, 0, height * 0.48], radius + 4, radius + 4, "contrast", 5);
  return {
    base,
    parts: {
      level: { primitives: [levelRing], pivot: { x: 0, y: 0 } },
    },
  };
}

function buildGearmotor(): IsoBuild {
  const hub = screenPoint([110, 118, 170]);
  return {
    base: [
      shadow(0, 10, 320, 230),
      ...skid(580, 360, 24),
      ...box(-270, -120, 24, 230, 240, 250, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-246, -126, 60, 40, 252, 170, { top: "body-dim", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...cylinder("y", [100, -130, 170], [100, 118, 170], 152, { fill: "body-dim", capFill: "body-soft", rings: 1 }),
      ...box(-130, -84, 274, 130, 120, 50, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("x", [240, 0, 170], [336, 0, 170], 24, { fill: "stroke", capFill: "contrast", strokeWidth: 2.5 }),
      ellipseOutline("xz", [100, 120, 170], 108, 108, "body-dim", 2),
    ],
    parts: {
      output: { primitives: rotaryHub(hub, 66, 8), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildConveyor(): IsoBuild {
  const topZ = 118;
  const base: Prim[] = [
    shadow(0, 0, 430, 250),
    ...box(-370, -98, 0, 44, 196, 108, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
    ...box(326, -98, 0, 44, 196, 108, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
    ...box(-360, -84, 88, 720, 168, 24, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2.5 }),
    ...box(-332, -72, topZ - 6, 664, 144, 16, { top: "body-soft", left: "body", right: "body-dim", strokeWidth: 2.5 }),
    ...cylinder("y", [-334, -96, topZ + 8], [-334, 96, topZ + 8], 34, { fill: "body-dim", capFill: "body" }),
    ...cylinder("y", [334, -96, topZ + 8], [334, 96, topZ + 8], 34, { fill: "body-dim", capFill: "body" }),
  ];
  const belt: Prim[] = [
    ...topChevrons(topZ + 14, [-250, -84, 82, 248], "contrast", 5),
    line([-300, 62, topZ + 14], [300, 62, topZ + 14], "body-dim", 3),
  ];
  return {
    base,
    parts: {
      belt: { primitives: belt, pivot: { x: 0, y: 0 }, iso_axis: "iso-x" },
    },
  };
}

function buildRoller(): IsoBuild {
  const hub = screenPoint([0, 96, 150]);
  return {
    base: [
      shadow(0, 0, 250, 190),
      ...box(-160, -110, 0, 320, 220, 42, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(-110, -96, 42, 70, 192, 68, { top: "body-dim", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(40, -96, 42, 70, 192, 68, { top: "body-dim", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...cylinder("y", [0, -94, 150], [0, 96, 150], 68, { fill: "body-dim", capFill: "body-soft", rings: 1 }),
    ],
    parts: {
      roller: { primitives: rotaryHub(hub, 46, 4), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildProduct(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 130, 100),
      line([-170, 0, 0], [-106, 0, 0], "stroke", 2),
      line([106, 0, 0], [170, 0, 0], "stroke", 2),
    ],
    parts: {
      product: {
        primitives: [
          ...box(-74, -58, 18, 148, 116, 104, { top: "body-soft", left: "body", right: "body-dim" }),
          line([-46, -58, 30], [-46, -58, 112], "stroke", 2.5),
          line([46, -58, 30], [46, -58, 112], "stroke", 2.5),
          line([-74, -58, 70], [74, -58, 70], "stroke", 2.5),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "iso-x",
      },
    },
  };
}

function buildFan(): IsoBuild {
  const hub = screenPoint([0, 118, 180]);
  return {
    base: [
      shadow(0, 10, 330, 230),
      ...skid(560, 360, 24),
      ...box(-190, -120, 24, 380, 240, 56, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...cylinder("y", [0, -92, 180], [0, 118, 180], 164, { fill: "body-dim", capFill: "body", rings: 1 }),
      ...box(90, -60, 240, 150, 120, 90, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("x", [240, 0, 285], [332, 0, 285], 40, { fill: "body-dim", capFill: "body-soft" }),
      ellipseOutline("xz", [0, 120, 180], 116, 116, "body-dim", 2),
    ],
    parts: {
      fan: { primitives: rotaryHub(hub, 82, 6, true), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildDuct(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 420, 200),
      ...box(-340, -74, 120, 680, 148, 132, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-354, -88, 110, 20, 176, 152, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
      ...box(334, -88, 110, 20, 176, 152, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
      line([-210, -74, 186], [-210, 74, 186], "body-dim", 2),
      line([0, -74, 186], [0, 74, 186], "body-dim", 2),
      line([210, -74, 186], [210, 74, 186], "body-dim", 2),
    ],
    parts: {
      flow: {
        primitives: [polyline([[-300, 0, 186], [-180, 0, 186], [-60, 0, 186], [60, 0, 186], [180, 0, 186], [300, 0, 186]], "contrast", 7)],
        pivot: { x: 0, y: 0 },
      },
    },
  };
}

function buildDamper(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 240, 180),
      ...box(-160, -72, 40, 320, 144, 36, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...box(-160, -66, 76, 44, 132, 220, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(116, -66, 76, 44, 132, 220, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(-116, -66, 250, 232, 132, 42, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-116, -66, 76, 232, 132, 42, { top: "body-soft", left: "body", right: "body-dim" }),
      polygon([[-116, 70, 118], [116, 70, 118], [116, 70, 250], [-116, 70, 250]], "shadow", "none", 0),
    ],
    parts: {
      blade: {
        primitives: [
          polygon([[-104, 72, 132], [104, 72, 132], [104, 72, 236], [-104, 72, 236]], "contrast", "stroke", 2),
          line([0, 72, 132], [0, 72, 236], "body-dim", 2),
        ],
        pivot: { x: 0, y: 0 },
      },
    },
  };
}

function buildHoist(): IsoBuild {
  const hub = screenPoint([0, 92, 300]);
  return {
    base: [
      shadow(0, 0, 330, 230),
      ...skid(560, 360, 24),
      ...box(-230, -112, 24, 90, 224, 330, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(140, -112, 24, 90, 224, 330, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(-160, -96, 350, 320, 192, 40, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("y", [0, -108, 300], [0, 92, 300], 114, { fill: "body-dim", capFill: "body", rings: 1 }),
      ...box(180, -70, 24, 80, 140, 170, { top: "body-soft", left: "body", right: "body-dim" }),
      ellipseOutline("xz", [0, 94, 300], 78, 78, "body-dim", 2),
    ],
    parts: {
      drum: { primitives: rotaryHub(hub, 68, 6), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildPulley(): IsoBuild {
  const hub = screenPoint([0, 44, 180]);
  return {
    base: [
      shadow(0, 0, 240, 180),
      ...box(-150, -70, 0, 300, 140, 40, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...box(-42, -86, 40, 84, 172, 170, { top: "body-dim", left: "body", right: "body-dim" }),
      ...cylinder("y", [0, -44, 180], [0, 44, 180], 140, { fill: "body-dim", capFill: "body-soft" }),
    ],
    parts: {
      pulley: { primitives: rotaryHub(hub, 84, 4), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildLiftingLoad(): IsoBuild {
  return {
    base: [
      circleAt([0, 0, 250], 22, "body-soft", "stroke", 2.5),
      line([0, 0, 250], [0, 0, 218], "contrast", 4),
    ],
    parts: {
      load: {
        primitives: [
          polyline([[-32, 0, 206], [-42, 0, 226], [0, 0, 242], [42, 0, 226], [32, 0, 206]], "contrast", 6),
          ...box(-92, -72, 0, 184, 144, 178, { top: "body-soft", left: "body", right: "body-dim" }),
          line([-92, -72, 64], [92, -72, 64], "stroke", 2.5),
          line([-92, -72, 122], [92, -72, 122], "stroke", 2.5),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "screen-y",
      },
    },
  };
}

function buildCable(): IsoBuild {
  return {
    base: [
      ...box(-36, -28, 200, 72, 56, 30, { top: "body-soft", left: "body", right: "body-dim", strokeWidth: 2.5 }),
    ],
    parts: {
      cable: {
        primitives: [
          line([0, 0, 200], [0, 0, -230], "contrast", 7),
          line([12, 8, 180], [12, 8, -210], "body-dim", 3),
          line([-12, -8, 180], [-12, -8, -210], "body-dim", 3),
        ],
        pivot: { x: 0, y: 0 },
      },
    },
  };
}

function buildCompressor(): IsoBuild {
  const hub = screenPoint([232, 0, 150]);
  return {
    base: [
      shadow(0, 0, 360, 230),
      ...skid(620, 360, 24),
      ...box(-210, -118, 24, 360, 236, 50, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...cylinder("x", [-210, 0, 150], [230, 0, 150], 126, { fill: "body-dim", capFill: "body", rings: 3 }),
      ...box(-150, -90, 260, 180, 160, 72, { top: "body-soft", left: "body", right: "body-dim" }),
      ellipseOutline("yz", [230, 0, 150], 94, 94, "body-dim", 2),
    ],
    parts: {
      rotor: { primitives: rotaryHub(hub, 64, 3, true), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildValve(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 240, 170),
      ...box(-150, -78, 36, 300, 156, 136, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("x", [-330, 0, 104], [-150, 0, 104], 42, { fill: "body-dim", capFill: "body" }),
      ...cylinder("x", [150, 0, 104], [330, 0, 104], 42, { fill: "body-dim", capFill: "body" }),
      ...box(-86, -60, 172, 172, 120, 86, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("z", [0, 0, 258], [0, 0, 318], 28, { fill: "body-dim", capFill: "body-soft" }),
    ],
    parts: {
      spool: {
        primitives: [
          ...box(-104, 50, 78, 208, 18, 54, { top: "contrast", left: "body", right: "body-dim", strokeWidth: 2 }),
        ],
        pivot: { x: 0, y: 0 },
      },
    },
  };
}

function buildWinder(kind: "winder" | "unwinder"): IsoBuild {
  const hub = screenPoint([0, 68, 200]);
  return {
    base: [
      shadow(0, 0, 310, 220),
      ...skid(560, 340, 24),
      ...box(-160, -96, 24, 90, 192, 280, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(70, -96, 24, 90, 192, 280, { top: "body-dim", left: "body", right: "body-dim" }),
      ...cylinder("y", [0, -62, 200], [0, 68, 200], 156, { fill: "body-dim", capFill: "body-soft", rings: 1 }),
      ...box(-40, -96, 304, 80, 192, 40, { top: "body-soft", left: "body", right: "body-dim" }),
      ellipseOutline("xz", [0, 70, 200], 112, 112, "body-dim", 2),
    ],
    parts: {
      drum: { primitives: rotaryHub(hub, 84, kind === "winder" ? 6 : 4), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildWeb(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 420, 190),
      ...box(-330, -62, 104, 660, 124, 20, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-340, -74, 124, 22, 148, 26, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
      ...box(318, -74, 124, 22, 148, 26, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
      ...box(-106, -78, 44, 70, 156, 60, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(36, -78, 44, 70, 156, 60, { top: "body-dim", left: "body", right: "body-dim" }),
    ],
    parts: {
      web: {
        primitives: [
          ...topChevrons(130, [-230, -60, 110, 280], "contrast", 5),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "iso-x",
      },
    },
  };
}

function buildLeadScrew(): IsoBuild {
  const hub = screenPoint([0, 0, 150]);
  const threads: Prim[] = [];
  for (let x = -260; x <= 260; x += 52) threads.push(ellipseOutline("yz", [x, 0, 150], 44, 44, "body", 2));
  return {
    base: [
      shadow(0, 0, 420, 170),
      ...box(-360, -90, 0, 90, 180, 110, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(270, -90, 0, 90, 180, 110, { top: "body-soft", left: "body", right: "body-dim" }),
      ...cylinder("x", [-280, 0, 150], [280, 0, 150], 36, { fill: "body-dim", capFill: "body" }),
      ...threads,
    ],
    parts: {
      screw: { primitives: rotaryHub(hub, 52, 4), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildPositioningTable(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 440, 250),
      ...box(-360, -138, 0, 720, 54, 58, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(-360, 84, 0, 720, 54, 58, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(-250, -70, 58, 500, 140, 18, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2.5 }),
    ],
    parts: {
      table: {
        primitives: [
          ...box(-136, -84, 76, 272, 168, 54, { top: "body-soft", left: "body", right: "body-dim" }),
          ...box(-104, -58, 130, 208, 116, 18, { top: "body-soft", left: "body", right: "body-dim", strokeWidth: 2.5 }),
          line([-80, -58, 148], [80, -58, 148], "contrast", 3),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "iso-x",
      },
    },
  };
}

function buildLinearGuide(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 420, 180),
      ...box(-330, -92, 0, 660, 42, 46, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(-330, 50, 0, 660, 42, 46, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
      ...box(-300, -46, 46, 600, 92, 14, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
    ],
    parts: {
      carriage: {
        primitives: [
          ...box(-98, -72, 60, 196, 144, 66, { top: "body-soft", left: "body", right: "body-dim" }),
          line([-66, -72, 126], [66, -72, 126], "contrast", 3),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "iso-x",
      },
    },
  };
}

function buildMultiAxis(): IsoBuild {
  return {
    base: [
      shadow(0, 0, 460, 290),
      ...box(-290, -200, 0, 580, 400, 44, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...box(-286, -188, 44, 68, 150, 288, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(218, -188, 44, 68, 150, 288, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(-286, 38, 44, 68, 150, 288, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(218, 38, 44, 68, 150, 288, { top: "body-dim", left: "body", right: "body-dim" }),
      ...box(-240, -190, 332, 480, 54, 42, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-240, 136, 332, 480, 54, 42, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-232, -118, 44, 464, 30, 22, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
      ...box(-232, 88, 44, 464, 30, 22, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
    ],
    parts: {
      x_axis: {
        primitives: [
          ...box(-96, -86, 74, 192, 172, 58, { top: "body-soft", left: "body", right: "body-dim" }),
          ...box(-74, -58, 132, 148, 116, 30, { top: "body-soft", left: "body", right: "body-dim", strokeWidth: 2.5 }),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "iso-x",
      },
      y_axis: {
        primitives: [
          ...box(-64, -96, 170, 128, 192, 38, { top: "body-dim", left: "body", right: "body-dim" }),
          circleAt([0, 0, 226], 44, "body-soft", "stroke", 2.5),
        ],
        pivot: { x: 0, y: 0 },
        iso_axis: "iso-y",
      },
    },
  };
}

function buildGeneric(kind: string): IsoBuild {
  if (kind === "drive" || kind === "controller" || kind === "protection") {
    const height = kind === "controller" ? 280 : 240;
    const base: Prim[] = [
      shadow(0, 0, 280, 190),
      ...box(-210, -135, 0, 420, 270, 34, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2.5 }),
      ...box(-180, -110, 34, 360, 220, height, { top: "body-soft", left: "body", right: "body-dim" }),
      ...box(-140, 112, 72, 280, 10, 48, { top: "shadow", left: "shadow", right: "shadow", stroke: "stroke", strokeWidth: 2 }),
    ];
    for (let index = 0; index < 3; index += 1) {
      base.push(line([-140 + index * 90, -110, 34 + height], [-140 + index * 90, -110, 34 + height + 32], "body-dim", 3));
    }
    base.push(
      line([-130, 116, 170], [130, 116, 170], "contrast", 4),
      line([-130, 116, 140], [130, 116, 140], "contrast", 4),
      circleAt([120, 116, 72], 14, "contrast", "stroke", 2),
      circleAt([70, 116, 72], 14, "body-dim", "stroke", 2),
    );
    if (kind === "protection") base.push(line([-90, 116, 120], [90, 116, 220], "contrast", 5));
    return { base, parts: {} };
  }
  if (kind === "sensor") {
    return {
      base: [
        shadow(0, 0, 210, 160),
        ...cylinder("y", [0, -80, 150], [0, 70, 150], 118, { fill: "body-dim", capFill: "body-soft" }),
        ...cylinder("x", [-250, 0, 150], [-118, 0, 150], 34, { fill: "body-dim", capFill: "body" }),
        ...cylinder("x", [118, 0, 150], [250, 0, 150], 34, { fill: "body-dim", capFill: "body" }),
        ellipseOutline("xz", [0, 72, 150], 64, 64, "stroke", 2),
        circleAt([0, 74, 150], 20, "contrast", "none", 0),
      ],
      parts: {},
    };
  }
  if (kind === "supply") {
    return {
      base: [
        shadow(0, 0, 270, 180),
        ...skid(460, 280, 22),
        ...box(-190, -105, 22, 380, 210, 260, { top: "body-soft", left: "body", right: "body-dim" }),
        ...cylinder("z", [-70, 0, 282], [-70, 0, 356], 38, { fill: "body-dim", capFill: "body-soft" }),
        ...cylinder("z", [70, 0, 282], [70, 0, 356], 38, { fill: "body-dim", capFill: "body-soft" }),
        line([-130, 105, 120], [130, 105, 120], "contrast", 4),
        line([-130, 105, 70], [130, 105, 70], "contrast", 4),
      ],
      parts: {},
    };
  }
  if (kind === "reducer" || kind === "gear") {
    const hub = screenPoint([0, 86, 170]);
    const radius = kind === "gear" ? 172 : 156;
    return {
      base: [
        shadow(0, 0, 300, 220),
        ...skid(500, 320, 24),
        ...box(-150, -92, 24, 300, 184, 86, { top: "body-deep", left: "body-deep", right: "body-deep", strokeWidth: 2 }),
        ...cylinder("y", [0, -78, 180], [0, 86, 180], radius, { fill: "body-dim", capFill: "body-dim", rings: 1 }),
        ...cylinder("x", [-330, 0, 180], [-radius, 0, 180], 32, { fill: "body-dim", capFill: "body" }),
        ...cylinder("x", [radius, 0, 180], [330, 0, 180], 32, { fill: "body-dim", capFill: "body" }),
      ],
      parts: kind === "reducer"
        ? {
            carrier: {
              primitives: [
                ...rotaryHub(hub, 92, 3),
                circleAt([0, 86, 170], 28, "none", "contrast", 4),
              ],
              pivot: { x: hub[0], y: hub[1] },
            },
          }
        : {
            gear: { primitives: rotaryHub(hub, 124, 12), pivot: { x: hub[0], y: hub[1] } },
          },
    };
  }
  if (kind === "shaft") {
    const hub = screenPoint([0, 0, 110]);
    return {
      base: [
        shadow(0, 0, 400, 130),
        ...cylinder("x", [-330, 0, 110], [330, 0, 110], 44, { fill: "body-dim", capFill: "body-soft", rings: 2 }),
        ...box(-72, -72, 44, 144, 144, 130, { top: "body-dim", left: "body", right: "body-dim" }),
      ],
      parts: { shaft: { primitives: rotaryHub(hub, 42, 4), pivot: { x: hub[0], y: hub[1] } } },
    };
  }
  if (kind === "coupling") {
    const hub = screenPoint([0, 0, 120]);
    return {
      base: [
        shadow(0, 0, 280, 150),
        ...cylinder("x", [-340, 0, 120], [-120, 0, 120], 42, { fill: "body-dim", capFill: "body" }),
        ...cylinder("x", [120, 0, 120], [340, 0, 120], 42, { fill: "body-dim", capFill: "body" }),
        ...cylinder("y", [0, -70, 120], [0, 70, 120], 98, { fill: "body-dim", capFill: "body-soft" }),
      ],
      parts: { coupling: { primitives: rotaryHub(hub, 56, 4), pivot: { x: hub[0], y: hub[1] } } },
    };
  }
  if (kind === "brake") {
    const hub = screenPoint([0, 56, 160]);
    return {
      base: [
        shadow(0, 0, 270, 190),
        ...skid(440, 300, 22),
        ...cylinder("y", [0, -58, 160], [0, 56, 160], 148, { fill: "body-dim", capFill: "body-soft" }),
        ...box(-40, -72, 64, 80, 150, 196, { top: "body-soft", left: "body", right: "body-dim" }),
        ...box(-170, 58, 100, 80, 24, 120, { top: "body-soft", left: "body", right: "body-dim" }),
        ...box(90, 58, 100, 80, 24, 120, { top: "body-soft", left: "body", right: "body-dim" }),
      ],
      parts: { disc: { primitives: rotaryHub(hub, 82, 5), pivot: { x: hub[0], y: hub[1] } } },
    };
  }
  if (kind === "pipe") {
    return {
      base: [
        shadow(0, 0, 420, 120),
        ...cylinder("x", [-330, 0, 100], [330, 0, 100], 54, { fill: "body-dim", capFill: "body-soft", rings: 3 }),
        ...box(-330, -68, 40, 20, 136, 122, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
        ...box(310, -68, 40, 20, 136, 122, { top: "body-dim", left: "body-dim", right: "body-deep", strokeWidth: 2 }),
      ],
      parts: {
        flow: { primitives: [polyline([[-290, 0, 100], [-140, 0, 100], [0, 0, 100], [140, 0, 100], [290, 0, 100]], "contrast", 6)], pivot: { x: 0, y: 0 } },
      },
    };
  }
  if (kind === "valve") {
    return {
      base: [
        shadow(0, 0, 240, 160),
        ...box(-150, -72, 30, 300, 144, 120, { top: "body-soft", left: "body", right: "body-dim" }),
        ...cylinder("x", [-330, 0, 90], [-150, 0, 90], 38, { fill: "body-dim", capFill: "body" }),
        ...cylinder("x", [150, 0, 90], [330, 0, 90], 38, { fill: "body-dim", capFill: "body" }),
        ...cylinder("z", [0, 0, 150], [0, 0, 250], 24, { fill: "body-dim", capFill: "body-soft" }),
        ellipseOutline("xy", [0, 0, 270], 66, 66, "stroke", 3),
      ],
      parts: {
        stem: { primitives: [...box(-14, -14, 90, 28, 28, 150, { top: "contrast", left: "contrast", right: "contrast", strokeWidth: 2 })], pivot: { x: 0, y: 0 } },
      },
    };
  }
  if (kind === "instrument") {
    const hub = screenPoint([0, 0, 200]);
    return {
      base: [
        shadow(0, 0, 190, 150),
        ...cylinder("z", [0, 0, 0], [0, 0, 110], 26, { fill: "body-dim", capFill: "body-soft" }),
        ...cylinder("y", [0, -26, 200], [0, 26, 200], 128, { fill: "body-dim", capFill: "body-soft" }),
        ellipseOutline("xz", [0, 28, 200], 94, 94, "stroke", 2),
        ...cylinder("x", [-220, 0, 110], [-26, 0, 110], 22, { fill: "body-dim", capFill: "body" }),
      ],
      parts: { needle: { primitives: [screenLine(hub, [round(hub[0] + 58), round(hub[1] - 40)], "contrast", 4)], pivot: { x: hub[0], y: hub[1] } } },
    };
  }
  if (kind === "load") {
    return {
      base: [
        shadow(0, 0, 260, 190),
        ...skid(460, 300, 24),
        ...box(-170, -112, 24, 340, 224, 220, { top: "body-soft", left: "body", right: "body-dim" }),
        ...cylinder("x", [-330, 0, 140], [-170, 0, 140], 36, { fill: "body-dim", capFill: "body" }),
        ...cylinder("x", [170, 0, 140], [330, 0, 140], 36, { fill: "body-dim", capFill: "body" }),
      ],
      parts: {},
    };
  }
  if (kind === "connectivity") {
    return {
      base: [
        shadow(0, 0, 250, 160),
        ...box(-190, -120, 0, 380, 240, 72, { top: "body-soft", left: "body", right: "body-dim" }),
        ...box(-150, -80, 72, 300, 160, 26, { top: "body-dim", left: "body", right: "body-deep", strokeWidth: 2 }),
      ],
      parts: {},
    };
  }
  const hub = screenPoint([0, 0, 150]);
  return {
    base: [
      shadow(0, 0, 260, 180),
      ...skid(460, 300, 24),
      ...box(-180, -112, 24, 360, 224, 240, { top: "body-soft", left: "body", right: "body-dim" }),
      ellipseOutline("xy", [0, 0, 270], 96, 96, "body-dim", 2),
    ],
    parts: {
      rotor: { primitives: rotaryHub(hub, 58, 4), pivot: { x: hub[0], y: hub[1] } },
    },
  };
}

function buildIso(def: SymbolDefinition): IsoBuild {
  const kind = def.equipment_kind || "";
  const id = def.id || "";
  if (kind === "motor") return buildMotor();
  if (kind === "pump") return buildPump();
  if (kind === "tank" || kind === "air_tank") return buildTank(kind);
  if (kind === "gearmotor") return buildGearmotor();
  if (kind === "conveyor") return buildConveyor();
  if (kind === "roller") return buildRoller();
  if (kind === "product") return buildProduct();
  if (kind === "fan") return buildFan();
  if (kind === "duct") return buildDuct();
  if (kind === "damper") return buildDamper();
  if (kind === "hoist") return buildHoist();
  if (kind === "pulley") return buildPulley();
  if (kind === "cable") return buildCable();
  if (kind === "load" && id.startsWith("cc.lifting")) return buildLiftingLoad();
  if (kind === "compressor") return buildCompressor();
  if (kind === "pneumatic_valve") return buildValve();
  if (kind === "winder") return buildWinder("winder");
  if (kind === "unwinder") return buildWinder("unwinder");
  if (kind === "web") return buildWeb();
  if (kind === "lead_screw" || kind === "screw") return buildLeadScrew();
  if (kind === "positioning_table") return buildPositioningTable();
  if (kind === "linear_guide") return buildLinearGuide();
  if (kind === "multi_axis") return buildMultiAxis();
  if (kind === "air_tank") return buildTank("air_tank");
  return buildGeneric(kind);
}

function primitivesBounds(primitives: Prim[]): RectMm {
  let minX = Infinity;
  let minY = Infinity;
  let maxX = -Infinity;
  let maxY = -Infinity;
  const take = (x: number, y: number) => {
    minX = Math.min(minX, x);
    minY = Math.min(minY, y);
    maxX = Math.max(maxX, x);
    maxY = Math.max(maxY, y);
  };
  for (const primitive of primitives) {
    if (primitive.type === "circle") {
      take(primitive.cx - primitive.r, primitive.cy - primitive.r);
      take(primitive.cx + primitive.r, primitive.cy + primitive.r);
    } else if (primitive.type === "line") {
      take(primitive.x1, primitive.y1);
      take(primitive.x2, primitive.y2);
    } else if (primitive.type === "rect") {
      take(primitive.x, primitive.y);
      take(primitive.x + primitive.width, primitive.y + primitive.height);
    } else if (primitive.type === "polygon" || primitive.type === "polyline") {
      for (const point of primitive.points) take(point[0], point[1]);
    } else if (primitive.type === "text") {
      take(primitive.x - 40, primitive.y - 20);
      take(primitive.x + primitive.text.length * 24, primitive.y + 20);
    }
  }
  if (!Number.isFinite(minX) || !Number.isFinite(minY)) return { x: -350, y: -260, width: 700, height: 520 };
  return {
    x: round(minX - 20),
    y: round(minY - 20),
    width: round(maxX - minX + 40),
    height: round(maxY - minY + 40),
  };
}

function fallbackPart(part: MovingPart): PartBuild {
  if (part.kind === "flow" || part.kind === "belt") {
    return {
      primitives: [polyline([[-240, 0, 120], [-120, 0, 120], [0, 0, 120], [120, 0, 120], [240, 0, 120]], "contrast", 5)],
      pivot: { x: 0, y: 0 },
    };
  }
  if (part.kind === "product" || part.kind === "axis") {
    return { primitives: [...box(-90, -70, 40, 180, 140, 90)], pivot: { x: 0, y: 0 } };
  }
  if (part.kind === "rod" || part.kind === "hoist") {
    return { primitives: [line([0, 0, 180], [0, 0, -180], "contrast", 5)], pivot: { x: 0, y: 0 } };
  }
  const hub = screenPoint([0, 0, 150]);
  return { primitives: rotaryHub(hub, 58, 4), pivot: { x: hub[0], y: hub[1] } };
}

const catalogCache = new WeakMap<SymbolCatalog, SymbolCatalog>();

export function createIsometricCatalog(base: SymbolCatalog): SymbolCatalog {
  const symbols: Record<string, SymbolDefinition> = {};
  for (const [id, definition] of Object.entries(base.symbols)) {
    const built = buildIso(definition);
    const isoParts: MovingPart[] = (definition.moving_parts || []).map((part) => {
      const custom = built.parts[part.part_id] || fallbackPart(part);
      const bounds = primitivesBounds(custom.primitives);
      const pivot: PointMm = custom.pivot
        ? { x: round(custom.pivot.x), y: round(custom.pivot.y) }
        : { x: round(bounds.x + bounds.width / 2), y: round(bounds.y + bounds.height / 2) };
      return {
        ...part,
        pivot_mm: pivot,
        primitives: custom.primitives,
        ...(custom.iso_axis ? { iso_axis: custom.iso_axis } : {}),
      };
    });
    const allPrimitives: Prim[] = [...built.base, ...isoParts.flatMap((part) => part.primitives)];
    symbols[id] = {
      ...definition,
      id,
      primitives: built.base,
      moving_parts: isoParts,
      bbox_mm: primitivesBounds(allPrimitives),
      category_group: definition.category_group,
    };
  }
  return {
    ...base,
    id: `${base.id}@iso25d`,
    version: base.version,
    box: base.box,
    fallback_id: base.fallback_id,
    symbols,
    entries: base.entries,
    bindings: base.bindings,
  };
}

export function isometricCatalogFor(catalog: SymbolCatalog): SymbolCatalog {
  const cached = catalogCache.get(catalog);
  if (cached) return cached;
  const iso = createIsometricCatalog(catalog);
  catalogCache.set(catalog, iso);
  return iso;
}
