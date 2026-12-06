export type Role = "operator" | "technician" | "admin";
export type MeasurementStatus = "valid" | "stale" | "invalid" | "unknown";

export interface User {
  username: string;
  role: Role;
  role_label: string;
  active: boolean;
}

export interface Measurement {
  value: number | null;
  unit: string;
  valid: boolean;
  status: MeasurementStatus;
}

export interface StateSnapshot {
  state: string;
  state_code: number;
  configuration_valid: boolean;
  configuration_version: number;
  configuration_hash: string;
  protections_clear: boolean;
  latched: boolean;
  latched_id: string;
  fault_code: string;
  supervision_valid: boolean;
  enable_permitted: boolean;
  stop_confirmed: boolean;
  stop_not_confirmed: boolean;
  speed_known: boolean;
  speed_rpm: number;
  reference_rpm: number;
  target_rpm: number;
  current_a: number;
  bus_voltage_v: number;
  motor_temperature_c: number;
  power_temperature_c: number;
  duty: number;
  communication_available: boolean;
  communication_up: boolean;
  communication_synchronized: boolean;
  communication_losses: number;
  central_available: boolean;
  repository_available: boolean;
  degraded: boolean;
  time_ns: number;
  command_sequence: number;
  bench_fault: string;
  measurements: Record<string, Measurement>;
  runtime: {
    api: string;
    postgres: string;
    communication: string;
    central: string;
  };
}

export interface Health {
  status: "ok" | "degraded";
  api: string;
  postgres: string;
  postgres_error: string;
  control: string;
  communication: string;
  configuration_valid: boolean;
  degraded: boolean;
  schema_version: number;
  server: string;
}

export interface CommandResult {
  type: string;
  requested: boolean;
  validated: boolean;
  accepted: boolean;
  executed: boolean;
  verified: boolean;
  reason: string;
  sequence: number;
}

export interface Alarm {
  id: string;
  code: string;
  severity: "info" | "warning" | "trip" | "critical";
  source: string;
  state: "active" | "acknowledged" | "resolved";
  activated_ns: number;
  acknowledged_ns: number;
  resolved_ns: number;
  correlation: string;
}

export interface EventRecord {
  id: number;
  timestamp_ns: number;
  type: string;
  severity: string;
  source: string;
  state: string;
  code: string;
  cause: string;
  context: string;
  correlation: string;
}

export interface Parameter {
  key: string;
  unit: string;
  criticality: "C1" | "C2" | "C3";
  minimum: string;
  maximum: string;
  default: string;
  value: string;
}

export interface ConfigurationView {
  version: number;
  hash: string;
  valid: boolean;
  degraded: boolean;
  repository_available: boolean;
  parameters: Parameter[];
}

export interface ConfigChangeResult {
  accepted: boolean;
  rejection: string;
  version: number;
  hash: string;
  audit_entries: number;
}

export interface AuditRecord {
  sequence: number;
  kind: string;
  timestamp_ns: number;
  actor: string;
  role: string;
  authorization_id: string;
  reason: string;
  parameter: string;
  criticality: string;
  previous_value: number;
  new_value: number;
  previous_version: number;
  new_version: number;
  configuration_hash: string;
  validation: string;
  application: string;
  result: string;
  rejection: string;
}

export interface AccessEntry {
  timestamp: number;
  username: string;
  action: string;
  result: string;
  correlation_id: string;
}


export interface FamilyCatalogEntry {
  family: string;
  variant: string;
  label: string;
}

export interface FamilySnapshot {
  family: string;
  variant: string;
  label: string;
  mode: string;
  state: string;
  state_code: number;
  enabled: boolean;
  speed_rpm: number;
  reference_rpm: number;
  position_rad: number;
  position_reference_rad: number;
  current_a: number;
  bus_voltage_v: number;
  d_current_a: number;
  q_current_a: number;
  field_current_a: number;
  motor_temperature_c: number;
  torque_reference_nm: number;
  valid: boolean;
  saturated: boolean;
  protection_trip: boolean;
  protection_latched: boolean;
  family_latched: boolean;
  family_fault: string;
  maximum_current_a: number;
  phase_count: number;
}

export interface FamilyCommandResult {
  type: string;
  received: boolean;
  validated: boolean;
  accepted: boolean;
  executed: boolean;
  verified: boolean;
  reason: string;
  state: string;
}
