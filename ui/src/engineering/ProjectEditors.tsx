import { useState } from "react";
import { api } from "../api";
import { Banner } from "../components";
import { canonicalHash, bytesToBase64, sha256Hex } from "./hash";
import { ActionRow, FieldGrid, TextField } from "./fields";

type DraftProps = {
  projectId: string;
  document: Record<string, any>;
  update: (mutator: (draft: Record<string, any>) => void) => void;
  catalog: Record<string, any>;
  capabilities: string[];
  role: string;
  onSaved: (message: string) => void;
  onError: (message: string) => void;
};

const ASSET_KINDS = ["motor", "drive", "sensor", "actuator", "load", "controller", "other"];
const ASSET_STATUSES = ["activo", "inactivo", "retirado"];
const INSTALLATION_STATUSES = ["activa", "inactiva", "archivada"];
const DATA_MODES = ["simulado", "fisico", "declarado"];
const CLOCK_DOMAINS = ["simulated", "real", "accelerated", "paused"];

export function InstallationsEditor({ document, update }: DraftProps) {
  const installations = document.installations ?? [];
  const assets = document.assets ?? [];
  return (
    <fieldset className="form-section" aria-label="Instalaciones del proyecto">
      <legend>Instalaciones</legend>
      <table className="entity-table">
        <thead>
          <tr><th>Identificador</th><th>Nombre</th><th>Emplazamiento</th><th>Zona IANA</th><th>Escena B39</th><th>Estado</th><th>Equipos</th><th /></tr>
        </thead>
        <tbody>
          {installations.map((installation: any, index: number) => (
            <tr key={`${installation.installation_id}-${index}`}>
              <td><input value={installation.installation_id ?? ""} onChange={(event) => update((draft) => { draft.installations[index].installation_id = event.target.value; })} /></td>
              <td><input value={installation.name ?? ""} onChange={(event) => update((draft) => { draft.installations[index].name = event.target.value; })} /></td>
              <td><input value={installation.site ?? ""} onChange={(event) => update((draft) => { draft.installations[index].site = event.target.value || null; })} /></td>
              <td><input value={installation.timezone ?? ""} onChange={(event) => update((draft) => { draft.installations[index].timezone = event.target.value; })} /></td>
              <td><input value={installation.spatial_id ?? ""} onChange={(event) => update((draft) => { draft.installations[index].spatial_id = event.target.value || null; })} placeholder="opcional" /></td>
              <td><select value={installation.status ?? "activa"} onChange={(event) => update((draft) => { draft.installations[index].status = event.target.value; })}>
                {INSTALLATION_STATUSES.map((status) => <option key={status} value={status}>{status}</option>)}
              </select></td>
              <td>
                <select multiple size={3} value={installation.asset_ids ?? []} onChange={(event) => update((draft) => {
                  draft.installations[index].asset_ids = [...event.target.selectedOptions].map((option) => option.value);
                })}>
                  {assets.map((asset: any) => <option key={asset.asset_id} value={asset.asset_id}>{asset.name || asset.asset_id}</option>)}
                </select>
              </td>
              <td><button type="button" className="ghost" disabled={installations.length <= 1} onClick={() => update((draft) => { draft.installations.splice(index, 1); })}>Quitar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <ActionRow>
        <button type="button" className="ghost" onClick={() => update((draft) => {
          draft.installations.push({
            installation_id: `inst-${draft.installations.length + 1}`,
            name: `Instalación ${draft.installations.length + 1}`,
            site: null, spatial_id: null, timezone: draft.project?.timezone ?? "America/Bogota",
            asset_ids: [], status: "activa",
          });
        })}>Añadir instalación</button>
      </ActionRow>
    </fieldset>
  );
}

export function AssetsEditor({ document, update, catalog }: DraftProps) {
  const assets = document.assets ?? [];
  const components = Object.entries(catalog?.components ?? {}).map(([id, value]: [string, any]) => ({
    value: id, label: `${id} · ${value.kind ?? ""}`,
  }));
  return (
    <fieldset className="form-section" aria-label="Equipos del proyecto">
      <legend>Equipos y ejes</legend>
      <table className="entity-table">
        <thead>
          <tr><th>Identificador</th><th>Nombre</th><th>Tipo</th><th>Familia</th><th>Variante</th><th>Catálogo B22</th><th>Configuración B17</th><th>Ejes</th><th>Padre</th><th>Estado</th><th /></tr>
        </thead>
        <tbody>
          {assets.map((asset: any, index: number) => (
            <tr key={`${asset.asset_id}-${index}`}>
              <td><input value={asset.asset_id ?? ""} onChange={(event) => update((draft) => { draft.assets[index].asset_id = event.target.value; })} /></td>
              <td><input value={asset.name ?? ""} onChange={(event) => update((draft) => { draft.assets[index].name = event.target.value; })} /></td>
              <td><select value={asset.asset_kind ?? "motor"} onChange={(event) => update((draft) => { draft.assets[index].asset_kind = event.target.value; })}>
                {ASSET_KINDS.map((kind) => <option key={kind} value={kind}>{kind}</option>)}
              </select></td>
              <td><input value={asset.family ?? ""} onChange={(event) => update((draft) => { draft.assets[index].family = event.target.value; })} /></td>
              <td><input value={asset.variant ?? ""} onChange={(event) => update((draft) => { draft.assets[index].variant = event.target.value; })} /></td>
              <td><select value={asset.catalog_ref?.id ?? ""} onChange={(event) => update((draft) => {
                draft.assets[index].catalog_ref = event.target.value ? { kind: "catalog_component", id: event.target.value, revision: "3" } : null;
              })}>
                <option value="">Sin referencia</option>
                {components.map((entry) => <option key={entry.value} value={entry.value}>{entry.label}</option>)}
              </select></td>
              <td><input value={asset.configuration_ref?.id ?? ""} onChange={(event) => update((draft) => {
                draft.assets[index].configuration_ref = event.target.value ? { kind: "b17_configuration", id: event.target.value } : null;
              })} placeholder="cfg-..." /></td>
              <td><input value={(asset.axis_ids ?? []).join(", ")} onChange={(event) => update((draft) => {
                draft.assets[index].axis_ids = event.target.value.split(",").map((item) => item.trim()).filter(Boolean);
              })} placeholder="axis-x, axis-y" /></td>
              <td><select value={asset.parent_asset_id ?? ""} onChange={(event) => update((draft) => { draft.assets[index].parent_asset_id = event.target.value || null; })}>
                <option value="">Sin padre</option>
                {assets.filter((item: any) => item.asset_id !== asset.asset_id).map((item: any) => <option key={item.asset_id} value={item.asset_id}>{item.name || item.asset_id}</option>)}
              </select></td>
              <td><select value={asset.status ?? "activo"} onChange={(event) => update((draft) => { draft.assets[index].status = event.target.value; })}>
                {ASSET_STATUSES.map((status) => <option key={status} value={status}>{status}</option>)}
              </select></td>
              <td><button type="button" className="ghost" onClick={() => update((draft) => { draft.assets.splice(index, 1); })}>Quitar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <ActionRow>
        <button type="button" className="ghost" onClick={() => update((draft) => {
          draft.assets.push({
            asset_id: `asset-${draft.assets.length + 1}`, name: `Equipo ${draft.assets.length + 1}`,
            asset_kind: "motor", family: "", variant: "", catalog_ref: null,
            configuration_ref: null, axis_ids: [], parent_asset_id: null, status: "activo",
          });
        })}>Añadir equipo</button>
      </ActionRow>
    </fieldset>
  );
}

export function ScenariosEditor({ document, update, onError }: DraftProps) {
  const scenarios = document.scenarios ?? [];
  const [busy, setBusy] = useState(false);
  const addScenario = async () => {
    setBusy(true);
    try {
      const draft = {
        kind: "scenario", id: `scn-${scenarios.length + 1}`, revision: "1",
        data_mode: "simulado", seed: 1, clock_domain: "simulated",
      };
      const hash = await canonicalHash(draft);
      update((next) => {
        next.scenarios = [...(next.scenarios ?? []), {
          ...draft, content_hash: `sha256:${hash}`,
        }];
      });
    } catch {
      onError("No fue posible calcular el hash del escenario");
    } finally { setBusy(false); }
  };
  return (
    <fieldset className="form-section" aria-label="Escenarios del proyecto">
      <legend>Escenarios B12/B21</legend>
      <div className="empty-state" hidden={scenarios.length > 0}>Sin escenarios declarados.</div>
      <table className="entity-table">
        <thead><tr><th>Identificador</th><th>Tipo</th><th>Revisión</th><th>Modo</th><th>Semilla</th><th>Reloj</th><th>Hash</th><th /></tr></thead>
        <tbody>
          {scenarios.map((scenario: any, index: number) => (
            <tr key={index}>
              <td><input value={scenario.id ?? ""} onChange={(event) => update((draft) => { draft.scenarios[index].id = event.target.value; })} /></td>
              <td><input value={scenario.kind ?? "scenario"} onChange={(event) => update((draft) => { draft.scenarios[index].kind = event.target.value; })} /></td>
              <td><input value={scenario.revision ?? "1"} onChange={(event) => update((draft) => { draft.scenarios[index].revision = event.target.value; })} /></td>
              <td><select value={scenario.data_mode ?? "simulado"} onChange={(event) => update((draft) => { draft.scenarios[index].data_mode = event.target.value; })}>
                {DATA_MODES.map((mode) => <option key={mode} value={mode}>{mode}</option>)}
              </select></td>
              <td><input type="number" min={0} value={scenario.seed ?? 1} onChange={(event) => update((draft) => { draft.scenarios[index].seed = Number(event.target.value); })} /></td>
              <td><select value={scenario.clock_domain ?? "simulated"} onChange={(event) => update((draft) => { draft.scenarios[index].clock_domain = event.target.value; })}>
                {CLOCK_DOMAINS.map((domain) => <option key={domain} value={domain}>{domain}</option>)}
              </select></td>
              <td className="mono">{String(scenario.content_hash ?? "").slice(0, 14)}…</td>
              <td><button type="button" className="ghost" onClick={() => update((draft) => { draft.scenarios.splice(index, 1); })}>Quitar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <ActionRow>
        <button type="button" className="ghost" disabled={busy} onClick={() => void addScenario()}>Añadir escenario</button>
      </ActionRow>
    </fieldset>
  );
}

export function DocumentsEditor({ projectId, document, onSaved, onError }: DraftProps) {
  const documents = document.documents ?? [];
  const [busy, setBusy] = useState(false);
  const upload = async (file: File) => {
    setBusy(true);
    try {
      const buffer = await file.arrayBuffer();
      const bytes = new Uint8Array(buffer);
      const hash = await sha256Hex(buffer);
      const documentId = `doc-${Date.now()}`;
      await api.engineeringDocumentAdd(projectId, {
        document_id: documentId,
        name: file.name, title: file.name, revision: "1",
        media_type: file.type || "application/octet-stream",
        sha256: `sha256:${hash}`, bytes: bytes.length,
        content_base64: bytesToBase64(bytes),
      });
      onSaved(`Documento ${file.name} almacenado con SHA-256.`);
    } catch (failure) {
      onError(failure instanceof Error ? failure.message : "Carga rechazada");
    } finally { setBusy(false); }
  };
  const download = async (item: Record<string, any>) => {
    setBusy(true);
    try {
      const record = await api.engineeringDocumentGet(projectId, String(item.document_id));
      if (!record.content_base64) throw new Error("El contenido no está disponible");
      const bytes = Uint8Array.from(atob(record.content_base64), (char) => char.charCodeAt(0));
      const url = URL.createObjectURL(new Blob([bytes], { type: record.media_type || "application/octet-stream" }));
      const anchor = window.document.createElement("a");
      anchor.href = url; anchor.download = record.name || item.document_id; anchor.click();
      URL.revokeObjectURL(url);
    } catch (failure) {
      onError(failure instanceof Error ? failure.message : "Descarga rechazada");
    } finally { setBusy(false); }
  };
  return (
    <fieldset className="form-section" aria-label="Documentos del proyecto">
      <legend>Documentos</legend>
      <div className="empty-state" hidden={documents.length > 0}>Sin documentos.</div>
      <table className="entity-table">
        <thead><tr><th>Documento</th><th>Nombre</th><th>Bytes</th><th>SHA-256</th><th /></tr></thead>
        <tbody>
          {documents.map((item: any, index: number) => (
            <tr key={index}>
              <td className="mono">{item.document_id}</td>
              <td>{item.name ?? item.title ?? "—"}</td>
              <td>{item.bytes}</td>
              <td className="mono">{String(item.sha256 ?? "").slice(0, 20)}…</td>
              <td><button type="button" className="ghost" disabled={busy} onClick={() => void download(item)}>Descargar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <label className="field">
        <span>Añadir documento (hash y tamaño calculados)</span>
        <input type="file" disabled={busy} onChange={(event) => {
          const file = event.target.files?.[0];
          if (file) void upload(file);
        }} />
      </label>
    </fieldset>
  );
}

export function PermissionsEditor({ projectId, document, update, capabilities, role, onSaved, onError }: DraftProps) {
  const permissions = document.permissions ?? [];
  const [busy, setBusy] = useState(false);
  const save = async () => {
    setBusy(true);
    try {
      await api.engineeringPermissions(projectId, permissions);
      onSaved("Permisos guardados.");
    } catch (failure) {
      onError(failure instanceof Error ? failure.message : "Permisos rechazados");
    } finally { setBusy(false); }
  };
  return (
    <fieldset className="form-section" aria-label="Permisos del proyecto">
      <legend>Permisos delegados</legend>
      <div className="empty-state" hidden={permissions.length > 0}>Sin permisos delegados.</div>
      <table className="entity-table">
        <thead><tr><th>Sujeto</th><th>Capacidades</th><th /></tr></thead>
        <tbody>
          {permissions.map((item: any, index: number) => (
            <tr key={index}>
              <td><input value={item.subject ?? ""} onChange={(event) => update((draft) => { draft.permissions[index].subject = event.target.value; })} /></td>
              <td><select multiple size={4} value={item.capabilities ?? []} onChange={(event) => update((draft) => {
                draft.permissions[index].capabilities = [...event.target.selectedOptions].map((option) => option.value);
              })}>
                {capabilities.map((capability) => <option key={capability} value={capability}>{capability}</option>)}
              </select></td>
              <td><button type="button" className="ghost" onClick={() => update((draft) => { draft.permissions.splice(index, 1); })}>Quitar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <ActionRow>
        <button type="button" className="ghost" onClick={() => update((draft) => { draft.permissions = [...(draft.permissions ?? []), { subject: "", capabilities: [] }]; })}>Añadir sujeto</button>
        <button type="button" disabled={busy || role !== "admin"} onClick={() => void save()}>Guardar permisos</button>
      </ActionRow>
      {role !== "admin" ? <p className="inline-hint">Solo administración puede modificar permisos.</p> : null}
    </fieldset>
  );
}

export function TraceabilityEditor({ document, update }: DraftProps) {
  const rows = document.traceability ?? [];
  return (
    <fieldset className="form-section" aria-label="Trazabilidad del proyecto">
      <legend>Trazabilidad requisito-artefacto</legend>
      <div className="empty-state" hidden={rows.length > 0}>Sin requisitos registrados.</div>
      <table className="entity-table">
        <thead><tr><th>Requisito</th><th>Tipo de artefacto</th><th>Artefacto</th><th>Estado</th><th /></tr></thead>
        <tbody>
          {rows.map((item: any, index: number) => (
            <tr key={index}>
              <td><input value={item.requirement_id ?? ""} onChange={(event) => update((draft) => { draft.traceability[index].requirement_id = event.target.value; })} /></td>
              <td><select value={item.artifact_ref?.kind ?? "sizing"} onChange={(event) => update((draft) => {
                draft.traceability[index].artifact_ref = { ...(draft.traceability[index].artifact_ref ?? {}), kind: event.target.value };
              })}>
                {["sizing", "application", "tuning", "sequence", "commissioning"].map((kind) => <option key={kind} value={kind}>{kind}</option>)}
              </select></td>
              <td><input value={item.artifact_ref?.id ?? ""} onChange={(event) => update((draft) => {
                draft.traceability[index].artifact_ref = { ...(draft.traceability[index].artifact_ref ?? {}), id: event.target.value };
              })} /></td>
              <td><select value={item.status ?? "cubierto"} onChange={(event) => update((draft) => { draft.traceability[index].status = event.target.value; })}>
                <option value="cubierto">cubierto</option><option value="parcial">parcial</option><option value="pendiente">pendiente</option>
              </select></td>
              <td><button type="button" className="ghost" onClick={() => update((draft) => { draft.traceability.splice(index, 1); })}>Quitar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <ActionRow>
        <button type="button" className="ghost" onClick={() => update((draft) => {
          draft.traceability = [...(draft.traceability ?? []), {
            requirement_id: `REQ-${String((draft.traceability?.length ?? 0) + 1).padStart(3, "0")}`,
            artifact_ref: { kind: "sizing", id: "" }, status: "pendiente",
          }];
        })}>Añadir requisito</button>
      </ActionRow>
    </fieldset>
  );
}

export function ProjectMetaEditor({ document, update }: DraftProps) {
  const project = document.project ?? {};
  return (
    <FieldGrid columns={4}>
      <TextField label="Código" value={project.code ?? ""} onChange={(value) => update((draft) => { draft.project.code = value; })} />
      <TextField label="Nombre" value={project.name ?? ""} onChange={(value) => update((draft) => { draft.project.name = value; })} />
      <TextField label="Cliente" value={project.customer_ref ?? ""} onChange={(value) => update((draft) => { draft.project.customer_ref = value || null; })} />
      <TextField label="Zona IANA" value={project.timezone ?? ""} onChange={(value) => update((draft) => { draft.project.timezone = value; })} />
    </FieldGrid>
  );
}

export function ProjectScopeEditor({ document, update }: DraftProps) {
  const scope = document.scope ?? {};
  const installations = document.installations ?? [];
  const assets = document.assets ?? [];
  return (
    <FieldGrid columns={2}>
      <label className="field">
        <span>Instalaciones en alcance</span>
        <select multiple size={3} value={scope.installation_ids ?? []} onChange={(event) => update((draft) => {
          draft.scope.installation_ids = [...event.target.selectedOptions].map((option) => option.value);
        })}>
          {installations.map((item: any) => <option key={item.installation_id} value={item.installation_id}>{item.name || item.installation_id}</option>)}
        </select>
      </label>
      <label className="field">
        <span>Equipos en alcance</span>
        <select multiple size={3} value={scope.asset_ids ?? []} onChange={(event) => update((draft) => {
          draft.scope.asset_ids = [...event.target.selectedOptions].map((option) => option.value);
        })}>
          {assets.map((item: any) => <option key={item.asset_id} value={item.asset_id}>{item.name || item.asset_id}</option>)}
        </select>
      </label>
    </FieldGrid>
  );
}

export function DocumentIntegrityBanner({ document }: { document: Record<string, any> }) {
  if (!document.content_hash) return null;
  return <Banner tone="info" title="Integridad" detail={`SHA-256 ${String(document.content_hash).slice(0, 24)}…`} />;
}
