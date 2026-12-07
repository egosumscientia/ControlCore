import { fireEvent, render, screen, waitFor } from "@testing-library/react";
import { beforeEach, describe, expect, it, vi } from "vitest";
import type { StateSnapshot } from "../types";

const mocks = vi.hoisted(() => {
  let token: string | null = null;
  return {
    state: vi.fn(),
    health: vi.fn(),
    alarms: vi.fn(),
    events: vi.fn(),
    audit: vi.fn(),
    access: vi.fn(),
    users: vi.fn(),
    configuration: vi.fn(),
    me: vi.fn(),
    login: vi.fn(),
    logout: vi.fn(),
    command: vi.fn(),
    acknowledgeAlarm: vi.fn(),
    createUser: vi.fn(),
    deactivateUser: vi.fn(),
    labCommunication: vi.fn(),
    families: vi.fn(),
    family: vi.fn(),
    selectFamily: vi.fn(),
    familyCommand: vi.fn(),
    familyAdvance: vi.fn(),
    familyFault: vi.fn(),
    validateConfiguration: vi.fn(),
    changeConfiguration: vi.fn(),
    setToken: vi.fn((value: string | null) => { token = value; }),
    getToken: () => token,
    telemetryUrl: () => "ws://localhost/ws/v1/telemetry",
    telemetryProtocols: () => ["controlcore", "test-token"],
  };
});

vi.mock("../api", () => {
  class ApiError extends Error {
    status: number;
    code: string;
    constructor(status: number, code: string, message: string) {
      super(message);
      this.status = status;
      this.code = code;
    }
  }
  return { ApiError, api: mocks };
});

import App from "../App";

function snapshot(overrides: Partial<StateSnapshot> = {}): StateSnapshot {
  return {
    state: "READY",
    state_code: 3,
    configuration_valid: true,
    configuration_version: 1,
    configuration_hash: "abc",
    protections_clear: true,
    latched: false,
    latched_id: "none",
    fault_code: "none",
    supervision_valid: true,
    enable_permitted: true,
    stop_confirmed: false,
    stop_not_confirmed: false,
    speed_known: false,
    speed_rpm: 0,
    reference_rpm: 0,
    target_rpm: 0,
    current_a: 1.2,
    bus_voltage_v: 24,
    motor_temperature_c: 32,
    power_temperature_c: 34,
    duty: 0,
    communication_available: true,
    communication_up: true,
    communication_synchronized: true,
    communication_losses: 0,
    central_available: true,
    repository_available: true,
    degraded: false,
    time_ns: 1_000_000,
    command_sequence: 0,
    bench_fault: "",
    measurements: {
      speed: { value: 0, unit: "rpm", valid: false, status: "unknown" },
      reference: { value: 0, unit: "rpm", valid: false, status: "unknown" },
      current: { value: 1.2, unit: "A", valid: true, status: "valid" },
      bus_voltage: { value: 24, unit: "V", valid: true, status: "valid" },
      motor_temperature: { value: 32, unit: "°C", valid: true, status: "valid" },
      power_temperature: { value: 34, unit: "°C", valid: true, status: "valid" },
      duty: { value: 0, unit: "", valid: false, status: "unknown" },
    },
    runtime: {
      api: "online",
      postgres: "online",
      communication: "online",
      central: "online",
    },
    ...overrides,
  };
}

function health(overrides = {}) {
  return {
    status: "ok",
    api: "online",
    postgres: "online",
    postgres_error: "",
    control: "online",
    communication: "online",
    configuration_valid: true,
    degraded: false,
    schema_version: 2,
    server: "18.7",
    ...overrides,
  };
}

beforeEach(() => {
  vi.clearAllMocks();
  sessionStorage.setItem("cc_token", "token-1");
  mocks.me.mockResolvedValue({ username: "operator", role: "operator", role_level: 1 });
  mocks.state.mockResolvedValue(snapshot());
  mocks.health.mockResolvedValue(health());
  mocks.alarms.mockResolvedValue([]);
  mocks.configuration.mockResolvedValue({
    version: 1,
    hash: "abc",
    valid: true,
    degraded: false,
    repository_available: true,
    parameters: [],
  });
  mocks.command.mockResolvedValue({
    type: "enable",
    requested: true,
    validated: true,
    accepted: true,
    executed: true,
    verified: true,
    reason: "",
    sequence: 1,
  });
  mocks.events.mockResolvedValue([]);
  mocks.audit.mockResolvedValue([]);
  mocks.access.mockResolvedValue([]);
  mocks.users.mockResolvedValue([]);
  mocks.families.mockResolvedValue([
    { family: "dc", variant: "pmdc", label: "DC permanent magnet" },
  ]);
  mocks.family.mockResolvedValue({
    family: "dc",
    variant: "pmdc",
    label: "DC permanent magnet",
    mode: "speed",
    state: "READY",
    state_code: 3,
    enabled: false,
    speed_rpm: 0,
    reference_rpm: 0,
    position_rad: 0,
    position_reference_rad: 0,
    current_a: 0,
    bus_voltage_v: 24,
    d_current_a: 0,
    q_current_a: 0,
    field_current_a: 0,
    motor_temperature_c: 25,
    torque_reference_nm: 0,
    valid: true,
    saturated: false,
    protection_trip: false,
    protection_latched: false,
    family_latched: false,
    family_fault: "",
    maximum_current_a: 10,
    phase_count: 3,
  });
});

describe("industrial UI", () => {
  it("shows supervision, gates navigation by role and reflects command stages", async () => {
    render(<App />);
    expect(await screen.findByText("Supervisión")).toBeInTheDocument();
    expect(screen.queryAllByRole("button", { name: "Configuración" })).toHaveLength(0);
    expect((await screen.findAllByText("READY")).length).toBeGreaterThan(0);
    expect(screen.getAllByText("DESCONOCIDA").length).toBeGreaterThan(0);

    fireEvent.click(screen.getByText("Control"));
    const enable = await screen.findByRole("button", { name: "Habilitar" });
    expect(enable).toBeEnabled();
    fireEvent.click(enable);
    await waitFor(() => expect(mocks.command).toHaveBeenCalledWith("enable", 0));
    expect(await screen.findByText(/enable · secuencia 1/)).toBeInTheDocument();
  });

  it("shows communication loss and degraded PostgreSQL without inventing state", async () => {
    mocks.state.mockResolvedValue(
      snapshot({ communication_up: false, communication_available: false }),
    );
    mocks.health.mockResolvedValue(
      health({ status: "degraded", postgres: "unavailable", degraded: true }),
    );
    render(<App />);
    expect(
      await screen.findByText("Pérdida de comunicación B19"),
    ).toBeInTheDocument();
    expect(await screen.findByText("PostgreSQL no disponible")).toBeInTheDocument();
  });

  it("allows technicians to open configuration and blocks apply when degraded", async () => {
    mocks.me.mockResolvedValue({
      username: "technician",
      role: "technician",
      role_level: 2,
    });
    mocks.configuration.mockResolvedValue({
      version: 1,
      hash: "abc",
      valid: true,
      degraded: true,
      repository_available: false,
      parameters: [],
    });
    render(<App />);
    const configTab = await screen.findByRole("button", { name: "Configuración" });
    fireEvent.click(configTab);
    expect(
      await screen.findByText("Persistencia central no disponible"),
    ).toBeInTheDocument();
    expect(
      screen.getByRole("button", { name: "Validar y aplicar" }),
    ).toBeDisabled();
  });

  it("shows the multifamily virtual bench for technicians", async () => {
    mocks.me.mockResolvedValue({
      username: "technician",
      role: "technician",
      role_level: 2,
    });
    render(<App />);
    const tab = await screen.findByRole("button", { name: "Multifamilia" });
    fireEvent.click(tab);
    expect(
      await screen.findByText("Banco multifamilia B7/B8/B14–B16"),
    ).toBeInTheDocument();
    expect((await screen.findAllByText("DC permanent magnet")).length).toBeGreaterThan(0);
    fireEvent.click(await screen.findByRole("button", { name: "Habilitar" }));
    await waitFor(() =>
      expect(mocks.familyCommand).toHaveBeenCalledWith("enable", 0),
    );
  });
});
