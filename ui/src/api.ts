import type { SpatialDocument, SymbolCatalog } from "./spatial/types";
import type {
  AccessEntry,
  Alarm,
  AuditRecord,
  CommandResult,
  ConfigurationView,
  ConfigChangeResult,
  EventRecord,
  FamilyCatalogEntry,
  FamilyCommandResult,
  FamilySnapshot,
  Health,
  ReportCatalogEntry,
  ReportDocument,
  ReportRequest,
  ReportTemplate,
  StateSnapshot,
  User,
} from "./types";

export class ApiError extends Error {
  status: number;
  code: string;
  correlationId: string;

  constructor(status: number, code: string, message: string, correlationId = "") {
    super(message);
    this.status = status;
    this.code = code;
    this.correlationId = correlationId;
  }
}

type RequestOptions = {
  method?: string;
  body?: unknown;
  token?: string | null;
  signal?: AbortSignal;
};

export class ApiClient {
  private token: string | null = null;

  setToken(token: string | null) {
    this.token = token;
  }

  getToken() {
    return this.token;
  }

  private async download(path: string, options: RequestOptions = {}): Promise<Response> {
    const headers: Record<string, string> = {};
    if (options.body !== undefined) headers["Content-Type"] = "application/json";
    if (options.token) headers.Authorization = `Bearer ${options.token}`;
    let response: Response;
    try {
      response = await fetch(path, {
        method: options.method ?? "GET",
        headers,
        body: options.body === undefined ? undefined : JSON.stringify(options.body),
      });
    } catch {
      throw new ApiError(0, "API_UNAVAILABLE", "API no disponible");
    }
    if (!response.ok) {
      const text = await response.text();
      let payload: { error?: { code?: string; message?: string; correlation_id?: string } } | null = null;
      try {
        payload = text ? JSON.parse(text) : null;
      } catch {
        payload = null;
      }
      throw new ApiError(
        response.status,
        payload?.error?.code ?? `HTTP_${response.status}`,
        payload?.error?.message ?? response.statusText,
        payload?.error?.correlation_id ?? "",
      );
    }
    return response;
  }

  private async request<T>(path: string, options: RequestOptions = {}): Promise<T> {
    const headers: Record<string, string> = { Accept: "application/json" };
    if (options.body !== undefined) headers["Content-Type"] = "application/json";
    if (options.token) headers.Authorization = `Bearer ${options.token}`;
    let response: Response;
    try {
      response = await fetch(path, {
        method: options.method ?? "GET",
        headers,
        signal: options.signal,
        body: options.body === undefined ? undefined : JSON.stringify(options.body),
      });
    } catch {
      throw new ApiError(0, "API_UNAVAILABLE", "API no disponible");
    }
    const text = await response.text();
    const payload = text ? JSON.parse(text) : null;
    if (!response.ok) {
      const error = payload?.error;
      throw new ApiError(
        response.status,
        error?.code ?? `HTTP_${response.status}`,
        error?.message ?? response.statusText,
        error?.correlation_id ?? "",
      );
    }
    return payload as T;
  }

  families() {
    return this.request<FamilyCatalogEntry[]>("/api/v1/lab/families", {
      token: this.token,
    });
  }

  family() {
    return this.request<FamilySnapshot>("/api/v1/lab/family", {
      token: this.token,
    });
  }

  selectFamily(
    family: string,
    variant: string,
    reason: string,
    authorizationId: string,
  ) {
    return this.request<FamilySnapshot>("/api/v1/lab/family/select", {
      method: "POST",
      token: this.token,
      body: {
        family,
        variant,
        reason,
        authorization_id: authorizationId,
      },
    });
  }

  familyCommand(type: string, referenceRpm = 0) {
    return this.request<FamilyCommandResult>("/api/v1/lab/family/command", {
      method: "POST",
      token: this.token,
      body: { type, reference_rpm: referenceRpm },
    });
  }

  familyAdvance(milliseconds: number) {
    return this.request<FamilySnapshot>("/api/v1/lab/family/advance", {
      method: "POST",
      token: this.token,
      body: { milliseconds },
    });
  }

  familySetSpeed(rpm: number) {
    return this.request<FamilySnapshot>("/api/v1/lab/family/speed", {
      method: "POST",
      token: this.token,
      body: { rpm },
    });
  }

  familyFault(fault: string, active: boolean) {
    return this.request<FamilySnapshot>("/api/v1/lab/family/fault", {
      method: "POST",
      token: this.token,
      body: { fault, active },
    });
  }

  login(username: string, password: string) {
    return this.request<{ token: string; expires_in: number; user: User }>(
      "/api/v1/auth/login",
      { method: "POST", body: { username, password } },
    );
  }

  logout() {
    return this.request<{ ok: boolean }>("/api/v1/auth/logout", {
      method: "POST",
      token: this.token,
    });
  }

  me() {
    return this.request<{ username: string; role: string; role_level: number }>(
      "/api/v1/auth/me",
      { token: this.token },
    );
  }

  health(signal?: AbortSignal) {
    return this.request<Health>("/api/v1/health", { signal });
  }

  state(signal?: AbortSignal) {
    return this.request<StateSnapshot>("/api/v1/state", { token: this.token, signal });
  }

  command(type: string, referenceRpm: number) {
    return this.request<CommandResult>("/api/v1/commands", {
      method: "POST",
      token: this.token,
      body: { type, reference_rpm: referenceRpm },
    });
  }

  configuration() {
    return this.request<ConfigurationView>("/api/v1/config", {
      token: this.token,
    });
  }

  validateConfiguration(updates: Record<string, number>) {
    return this.request<{ valid: boolean; issues: string }>(
      "/api/v1/config/validate",
      { method: "POST", token: this.token, body: { updates } },
    );
  }

  changeConfiguration(
    updates: Record<string, number>,
    reason: string,
    authorizationId: string,
    operational: boolean,
  ) {
    return this.request<ConfigChangeResult>("/api/v1/config", {
      method: "PUT",
      token: this.token,
      body: {
        updates,
        reason,
        authorization_id: authorizationId,
        operational,
      },
    });
  }

  events(limit = 200) {
    return this.request<EventRecord[]>(`/api/v1/events?limit=${limit}`, {
      token: this.token,
    });
  }

  alarms(signal?: AbortSignal) {
    return this.request<Alarm[]>("/api/v1/alarms", { token: this.token, signal });
  }

  acknowledgeAlarm(id: string) {
    return this.request<{ acknowledged: boolean }>(
      `/api/v1/alarms/${encodeURIComponent(id)}/ack`,
      { method: "POST", token: this.token },
    );
  }

  audit(limit = 200) {
    return this.request<AuditRecord[]>(`/api/v1/audit?limit=${limit}`, {
      token: this.token,
    });
  }

  users() {
    return this.request<User[]>("/api/v1/users", { token: this.token });
  }

  createUser(username: string, role: string, password: string) {
    return this.request<User>("/api/v1/users", {
      method: "POST",
      token: this.token,
      body: { username, role, password },
    });
  }

  deactivateUser(username: string) {
    return this.request<{ deactivated: boolean }>(
      `/api/v1/users/${encodeURIComponent(username)}`,
      { method: "DELETE", token: this.token },
    );
  }

  access() {
    return this.request<AccessEntry[]>("/api/v1/access", { token: this.token });
  }

  labCommunication(available: boolean) {
    return this.request<StateSnapshot>("/api/v1/lab/communication", {
      method: "POST",
      token: this.token,
      body: { available },
    });
  }

  labFault(fault: string, active: boolean) {
    return this.request<StateSnapshot>("/api/v1/lab/fault", {
      method: "POST",
      token: this.token,
      body: { fault, active },
    });
  }

  clearLabFaults() {
    return this.request<StateSnapshot>("/api/v1/lab/clear-faults", {
      method: "POST",
      token: this.token,
    });
  }

  spatialList() {
    return this.request<Array<{ spatial_id: string; title: string; revision: number; digest: string; updated_at: string }>>(
      "/api/v1/spatial", { token: this.token },
    );
  }

  spatialGet(spatialId: string) {
    return this.request<{ spatial_id: string; revision: number; digest: string; document: SpatialDocument; catalog: SymbolCatalog }>(
      `/api/v1/spatial/${encodeURIComponent(spatialId)}`, { token: this.token },
    );
  }

  spatialCreate(document: SpatialDocument, catalog: SymbolCatalog) {
    return this.request<{ spatial_id: string; revision: number; digest: string; document: SpatialDocument }>(
      "/api/v1/spatial", { method: "POST", token: this.token, body: { document, catalog } },
    );
  }

  spatialSave(spatialId: string, document: SpatialDocument, catalog: SymbolCatalog, expectedRevision: number) {
    return this.request<{ spatial_id: string; revision: number; digest: string; document: SpatialDocument }>(
      `/api/v1/spatial/${encodeURIComponent(spatialId)}`,
      { method: "PUT", token: this.token, body: { document, catalog, expected_revision: expectedRevision } },
    );
  }

  spatialExport(spatialId: string) {
    return this.request<{ spatial_id: string; revision: number; bundle_base64: string; sha256: string; bytes: number }>(
      `/api/v1/spatial/${encodeURIComponent(spatialId)}/export`, { token: this.token },
    );
  }

  portfolioList() {
    return this.request<Array<Record<string, any>>>("/api/v1/portfolio", { token: this.token });
  }

  portfolioGet(code: string) {
    return this.request<Record<string, any>>(`/api/v1/portfolio/${encodeURIComponent(code)}`, { token: this.token });
  }

  portfolioInstall(projects: Array<{ code: string; document: unknown; catalog: unknown }>) {
    return this.request<Record<string, any>>("/api/v1/portfolio/install", { method: "POST", token: this.token, body: { projects } });
  }

  portfolioSimulate(code: string, seed?: number) {
    return this.request<Record<string, any>>(`/api/v1/portfolio/${encodeURIComponent(code)}/simulate`, { method: "POST", token: this.token, body: { seed } });
  }

  portfolioLatestSimulation(code: string) {
    return this.request<Record<string, any>>(`/api/v1/portfolio/${encodeURIComponent(code)}/simulation/latest`, { token: this.token });
  }

  portfolioRestore(code: string) {
    return this.request<Record<string, any>>(`/api/v1/portfolio/${encodeURIComponent(code)}/restore`, { method: "POST", token: this.token });
  }

  portfolioClone(code: string, newCode: string, name: string) {
    return this.request<Record<string, any>>(`/api/v1/portfolio/${encodeURIComponent(code)}/clone`, { method: "POST", token: this.token, body: { code: newCode, name } });
  }

  reportArchive(document: unknown, reason = "") {
    return this.request<Record<string, any>>("/api/v1/reports/archive", { method: "POST", token: this.token, body: { document, reason } });
  }

  reportArchivedList(installationId = "lab", limit = 20) {
    const query = new URLSearchParams({ installation_id: installationId, limit: String(limit) });
    return this.request<Array<Record<string, any>>>(`/api/v1/reports/archive?${query}`, { token: this.token });
  }

  reportArchivedGet(reportId: string, revision = 1) {
    return this.request<Record<string, any>>(`/api/v1/reports/archive/${encodeURIComponent(reportId)}?revision=${revision}`, { token: this.token });
  }

  spatialReport(spatialId: string, options: Record<string, unknown> = {}) {
    return this.request<Record<string, unknown>>(
      `/api/v1/spatial/${encodeURIComponent(spatialId)}/report`, { method: "POST", token: this.token, body: { options } },
    );
  }

  spatialReportDownload(spatialId: string, format: "csv" | "pdf", options: Record<string, unknown> = {}) {
    return this.download(
      `/api/v1/spatial/${encodeURIComponent(spatialId)}/report/export`,
      { method: "POST", token: this.token, body: { format, options } },
    );
  }

  spatialImport(bundleBase64: string) {
    return this.request<{ spatial_id: string; revision: number; digest: string; bundle_id: string }>(
      "/api/v1/spatial/import", { method: "POST", token: this.token, body: { bundle_base64: bundleBase64 } },
    );
  }

  reportCatalog() {
    return this.request<ReportCatalogEntry[]>("/api/v1/reports/catalog", {
      token: this.token,
    });
  }

  reportTemplates() {
    return this.request<ReportTemplate[]>("/api/v1/reports/templates", {
      token: this.token,
    });
  }

  reportPreview(request: ReportRequest) {
    return this.request<ReportDocument>("/api/v1/reports/preview", {
      method: "POST",
      token: this.token,
      body: request,
    });
  }

  async reportExport(request: ReportRequest, format: "csv" | "pdf") {
    const response = await this.download("/api/v1/reports/export", {
      method: "POST",
      token: this.token,
      body: { ...request, format },
    });
    return {
      blob: await response.blob(),
      filename:
        response.headers.get("content-disposition")?.match(/filename="([^"]+)"/)?.[1] ??
        `controlcore-informe.${format}`,
      reportId: response.headers.get("X-Report-Id") ?? "",
      contentHash: response.headers.get("X-Content-Hash") ?? "",
    };
  }

  async historyExportCsv(params: {
    installation_id?: string;
    asset_id?: string[];
    magnitude?: string[];
    start: string;
    end: string;
    timezone: string;
  }) {
    const query = new URLSearchParams();
    if (params.installation_id) query.set("installation_id", params.installation_id);
    for (const asset of params.asset_id ?? []) query.append("asset_id", asset);
    for (const magnitude of params.magnitude ?? []) query.append("magnitude", magnitude);
    query.set("start", params.start);
    query.set("end", params.end);
    query.set("timezone", params.timezone);
    const response = await this.download(`/api/v1/history/export.csv?${query.toString()}`, {
      token: this.token,
    });
    return {
      blob: await response.blob(),
      filename:
        response.headers.get("content-disposition")?.match(/filename="([^"]+)"/)?.[1] ??
        "controlcore-muestras.csv",
    };
  }







  engineeringOptions() {
    return this.request<Record<string, any>>("/api/v1/engineering/options", { token: this.token });
  }

  engineeringReportTypes() {
    return this.request<Array<Record<string, any>>>("/api/v1/engineering/report-types", { token: this.token });
  }

  engineeringReportPreview(projectId: string, reportType: string, assetId?: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/reports/preview`, {
      method: "POST", token: this.token, body: { report_type: reportType, asset_id: assetId || null },
    });
  }

  engineeringReportGenerate(projectId: string, reportType: string, assetId?: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/reports`, {
      method: "POST", token: this.token, body: { report_type: reportType, asset_id: assetId || null },
    });
  }

  engineeringReports(projectId: string, reportType?: string) {
    const query = new URLSearchParams();
    if (reportType) query.set("report_type", reportType);
    const suffix = query.toString() ? `?${query}` : "";
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/reports${suffix}`, { token: this.token });
  }

  engineeringReportGet(projectId: string, reportId: string, revision = 1) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/reports/${encodeURIComponent(reportId)}?revision=${revision}`, { token: this.token });
  }

  async engineeringReportExportStored(projectId: string, reportId: string, format: "csv" | "pdf", revision = 1) {
    const response = await this.download(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/reports/${encodeURIComponent(reportId)}/export?format=${format}&revision=${revision}`, { token: this.token });
    return { blob: await response.blob(), filename: `${reportId}.${format}` };
  }

  engineeringCommissioningList(projectId: string) {
    const query = new URLSearchParams({ project_id: projectId });
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/commissioning?${query}`, { token: this.token });
  }

  engineeringCommissioningGet(protocolId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/commissioning/${encodeURIComponent(protocolId)}`, { token: this.token });
  }

  engineeringCommissioningSave(protocolId: string, document: unknown, expectedRevision: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/commissioning/${encodeURIComponent(protocolId)}`, {
      method: "PUT", token: this.token, body: { document, expected_revision: expectedRevision },
    });
  }

  engineeringCommissioningCreate(body: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/commissioning", { method: "POST", token: this.token, body });
  }

  engineeringCommissioningStatus(protocolId: string, status: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/commissioning/${encodeURIComponent(protocolId)}/status`, { method: "POST", token: this.token, body: { status } });
  }

  engineeringCommissioningRun(protocolId: string, seed: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/commissioning/${encodeURIComponent(protocolId)}/run`, { method: "POST", token: this.token, body: { seed } });
  }

  engineeringCommissioningReport(runId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/commissioning/runs/${encodeURIComponent(runId)}/report`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequences(projectId: string) {
    const query = new URLSearchParams({ project_id: projectId });
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/sequences?${query}`, { token: this.token });
  }

  engineeringSequenceCreate(body: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/sequences", { method: "POST", token: this.token, body });
  }

  engineeringSequenceGet(sequenceId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/${encodeURIComponent(sequenceId)}`, { token: this.token });
  }

  engineeringSequenceSave(sequenceId: string, document: unknown, expectedRevision: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/${encodeURIComponent(sequenceId)}`, { method: "PUT", token: this.token, body: { document, expected_revision: expectedRevision } });
  }

  engineeringSequenceStatus(sequenceId: string, status: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/${encodeURIComponent(sequenceId)}/status`, { method: "POST", token: this.token, body: { status } });
  }

  engineeringSequenceCompile(sequenceId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/${encodeURIComponent(sequenceId)}/compile`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequenceStart(sequenceId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/${encodeURIComponent(sequenceId)}/runtime/start`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequenceScan(runId: string, inputs: Record<string, unknown>, nowMs: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/${encodeURIComponent(runId)}/scan`, { method: "POST", token: this.token, body: { inputs, now_ms: nowMs } });
  }

  engineeringSequenceStop(runId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/${encodeURIComponent(runId)}/stop`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequenceL2Start(sequenceId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/${encodeURIComponent(sequenceId)}/runtime/l2/start`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequenceL2Advance(runId: string, milliseconds: number, inputs: Record<string, unknown>) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/l2/${encodeURIComponent(runId)}/advance`, {
      method: "POST", token: this.token, body: { milliseconds, inputs },
    });
  }

  engineeringSequenceL2Status(runId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/l2/status?run_id=${encodeURIComponent(runId)}`, { token: this.token });
  }

  engineeringSequenceL2History(runId: string, limit = 256) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/l2/${encodeURIComponent(runId)}/history?limit=${limit}`, { token: this.token });
  }

  engineeringSequenceL2Stop(runId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/l2/${encodeURIComponent(runId)}/stop`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequenceL2Abort(runId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sequences/runtime/l2/${encodeURIComponent(runId)}/abort`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSequenceExecutions(sequenceId?: string, limit = 50) {
    const query = new URLSearchParams({ limit: String(limit) });
    if (sequenceId) query.set("sequence_id", sequenceId);
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/sequences/executions?${query}`, { token: this.token });
  }

  engineeringTuningIdentify(samples: unknown[], samplePeriodS: string, seed: number) {
    return this.request<Record<string, any>>("/api/v1/engineering/tuning/identify", { method: "POST", token: this.token, body: { samples, sample_period_s: samplePeriodS, seed } });
  }

  engineeringTuningList(projectId: string) {
    const query = new URLSearchParams({ project_id: projectId });
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/tuning?${query}`, { token: this.token });
  }

  engineeringTuningGet(tuningId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/tuning/${encodeURIComponent(tuningId)}`, { token: this.token });
  }

  engineeringTuningSave(tuningId: string, document: unknown, expectedRevision: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/tuning/${encodeURIComponent(tuningId)}`, {
      method: "PUT", token: this.token, body: { document, expected_revision: expectedRevision },
    });
  }

  engineeringTuningCreate(body: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/tuning", { method: "POST", token: this.token, body });
  }

  engineeringTuningStatus(tuningId: string, status: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/tuning/${encodeURIComponent(tuningId)}/status`, { method: "POST", token: this.token, body: { status } });
  }

  engineeringTuningApply(tuningId: string, authorizationId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/tuning/${encodeURIComponent(tuningId)}/apply`, { method: "POST", token: this.token, body: { authorization_id: authorizationId } });
  }

  engineeringApplications(projectId: string) {
    const query = new URLSearchParams({ project_id: projectId });
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/applications?${query}`, { token: this.token });
  }

  engineeringApplicationGet(applicationId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/applications/${encodeURIComponent(applicationId)}`, { token: this.token });
  }

  engineeringApplicationSave(applicationId: string, document: unknown, expectedRevision: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/applications/${encodeURIComponent(applicationId)}`, {
      method: "PUT", token: this.token, body: { document, expected_revision: expectedRevision },
    });
  }

  engineeringApplicationCreate(body: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/applications", { method: "POST", token: this.token, body });
  }

  engineeringApplicationSimulateMultiaxis(applicationId: string, body: Record<string, unknown>) {
    return this.request<Record<string, any>>(`/api/v1/engineering/applications/${encodeURIComponent(applicationId)}/simulate-multiaxis`, {
      method: "POST", token: this.token, body,
    });
  }

  engineeringApplicationEvaluate(applicationId: string, speedRadS: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/applications/${encodeURIComponent(applicationId)}/evaluate`, { method: "POST", token: this.token, body: { speed_rad_s: speedRadS } });
  }

  engineeringApplicationSimulateCore(applicationId: string, steps: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/applications/${encodeURIComponent(applicationId)}/simulate-core`, { method: "POST", token: this.token, body: { steps, dt_s: "0.001" } });
  }

  engineeringApplicationSimulate(applicationId: string, steps: number, motorTorque: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/applications/${encodeURIComponent(applicationId)}/simulate`, { method: "POST", token: this.token, body: { steps, dt_s: "0.0001", motor_torque_nm: motorTorque } });
  }

  engineeringSizingPreview(body: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/sizing/preview", { method: "POST", token: this.token, body });
  }

  engineeringSizingCreate(body: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/sizing", { method: "POST", token: this.token, body });
  }

  engineeringSizingSensitivity(sizingId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sizing/${encodeURIComponent(sizingId)}/sensitivity`, { method: "POST", token: this.token, body: {} });
  }

  engineeringSizingList(projectId: string) {
    const query = new URLSearchParams({ project_id: projectId });
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/sizing?${query}`, { token: this.token });
  }

  engineeringSizingGet(sizingId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sizing/${encodeURIComponent(sizingId)}`, { token: this.token });
  }

  engineeringSizingSave(sizingId: string, document: unknown, expectedRevision: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/sizing/${encodeURIComponent(sizingId)}`, {
      method: "PUT", token: this.token, body: { document, expected_revision: expectedRevision },
    });
  }

  engineeringProjects() {
    return this.request<Array<Record<string, any>>>("/api/v1/engineering/projects", {
      token: this.token,
    });
  }

  engineeringProject(projectId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}`, {
      token: this.token,
    });
  }

  engineeringCreate(document: unknown, references: unknown) {
    return this.request<Record<string, any>>("/api/v1/engineering/projects", {
      method: "POST",
      token: this.token,
      body: { document, references },
    });
  }

  engineeringSave(projectId: string, document: unknown, expectedRevision: number) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}`, {
      method: "PUT",
      token: this.token,
      body: { document, expected_revision: expectedRevision },
    });
  }

  engineeringRevisions(projectId: string) {
    return this.request<Array<Record<string, any>>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/revisions`, {
      token: this.token,
    });
  }

  async engineeringReportExport(projectId: string, format: "csv" | "pdf") {
    const response = await this.download(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/report/export?format=${format}`, { token: this.token });
    return { blob: await response.blob(), filename: `${projectId}-engineering-report.${format}` };
  }

  engineeringReport(projectId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/report`, {
      method: "POST",
      token: this.token,
      body: {},
    });
  }

  engineeringTraceability(projectId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/traceability`, {
      token: this.token,
    });
  }

  engineeringStatus(projectId: string, status: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/status`, {
      method: "POST",
      token: this.token,
      body: { status },
    });
  }

  engineeringBranch(projectId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/branch`, {
      method: "POST",
      token: this.token,
      body: {},
    });
  }

  engineeringClone(projectId: string, body: { project_id: string; code: string; name: string }) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/clone`, {
      method: "POST", token: this.token, body,
    });
  }

  engineeringDocumentAdd(projectId: string, document: Record<string, unknown>) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/documents`, {
      method: "POST", token: this.token, body: { document },
    });
  }

  engineeringDocumentGet(projectId: string, documentId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/documents/${encodeURIComponent(documentId)}`, { token: this.token });
  }

  engineeringPermissions(projectId: string, permissions: Array<Record<string, unknown>>) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/permissions`, {
      method: "PUT", token: this.token, body: { permissions },
    });
  }

  engineeringArchive(projectId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/archive`, {
      method: "POST",
      token: this.token,
      body: {},
    });
  }

  engineeringExport(projectId: string) {
    return this.request<Record<string, any>>(`/api/v1/engineering/projects/${encodeURIComponent(projectId)}/export`, {
      token: this.token,
    });
  }

  engineeringImport(bundleBase64: string) {
    return this.request<Record<string, any>>("/api/v1/engineering/projects/import", {
      method: "POST",
      token: this.token,
      body: { bundle_base64: bundleBase64 },
    });
  }

  telemetryUrl() {
    if (!this.token) return "";
    const protocol = window.location.protocol === "https:" ? "wss" : "ws";
    return `${protocol}://${window.location.host}/ws/v1/telemetry`;
  }

  telemetryProtocols() {
    return this.token ? ["controlcore", this.token] : [];
  }

  eventsUrl() {
    if (!this.token) return "";
    const protocol = window.location.protocol === "https:" ? "wss" : "ws";
    return `${protocol}://${window.location.host}/ws/v1/events`;
  }

  eventsProtocols() {
    return this.token ? ["controlcore", this.token] : [];
  }
}

export const api = new ApiClient();
