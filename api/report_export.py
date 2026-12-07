"""B40.4 deterministic CSV and PDF exports.

The export is generated from the same canonical report document used by the
UI. CSV uses UTF-8 BOM, comma, decimal point and CRLF for Excel/LibreOffice
compatibility. Text that a spreadsheet could interpret as a formula is
escaped. PDF uses ReportLab with deterministic metadata and local resources.
"""

from __future__ import annotations

import csv
import hashlib
import io
import json
from decimal import Decimal
from typing import Any
from xml.sax.saxutils import escape

from reportlab import rl_config
from reportlab.graphics.shapes import Circle, Drawing, Line, Polygon, PolyLine, Rect, String
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import mm
from reportlab.platypus import (
    BaseDocTemplate,
    Frame,
    PageBreak,
    PageTemplate,
    Paragraph,
    Spacer,
    Table,
    TableStyle,
)

CSV_COLUMNS = (
    "record_type",
    "section_id",
    "section_title",
    "metric_id",
    "label",
    "magnitude",
    "unit",
    "period_start",
    "period_end",
    "value",
    "coverage",
    "quality",
    "data_mode",
    "asset_id",
    "table_id",
    "column_key",
    "source",
    "limitation",
)

SAMPLE_COLUMNS = (
    "installation_id",
    "asset_id",
    "axis_id",
    "magnitude",
    "unit",
    "period_start",
    "timezone",
    "value",
    "status",
    "quality",
    "data_mode",
    "session_id",
    "source_kind",
    "source_ref",
    "limitation",
)

NAVY = colors.HexColor("#0f2a44")
TEAL = colors.HexColor("#0f766e")
GREY = colors.HexColor("#5b6770")
LIGHT = colors.HexColor("#e8eef3")
INK = colors.HexColor("#17211f")


class ExportError(ValueError):
    pass


def _safe(value: Any) -> str:
    if value is None:
        return ""
    text = str(value)
    if text.startswith(("=", "+", "@", "\t", "\r")):
        return "'" + text
    if text.startswith("-"):
        try:
            float(text)
            return text
        except ValueError:
            return "'" + text
    return text


def _csv(rows: list[dict[str, Any]], columns: tuple[str, ...]) -> bytes:
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(columns), lineterminator="\r\n", extrasaction="ignore")
    writer.writeheader()
    for row in rows:
        writer.writerow({column: _safe(row.get(column)) for column in columns})
    return ("﻿" + stream.getvalue()).encode("utf-8")


def report_rows(document: dict[str, Any]) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for section in document.get("sections", []):
        source = ";".join(
            f"{item.get('kind', '')}:{item.get('ref', '')}"
            for metric in section.get("metrics", [])
            for item in (metric.get("sources") or [])
        )
        for metric in section.get("metrics", []):
            rows.append(
                {
                    "record_type": "metric",
                    "section_id": section["section_id"],
                    "section_title": section["title"],
                    "metric_id": metric["metric_id"],
                    "label": metric["label"],
                    "magnitude": metric["magnitude"],
                    "unit": metric.get("unit", ""),
                    "period_start": metric.get("support", {}).get("start", ""),
                    "period_end": metric.get("support", {}).get("end", ""),
                    "value": metric.get("value"),
                    "coverage": metric.get("coverage"),
                    "quality": metric.get("quality"),
                    "data_mode": metric.get("data_mode"),
                    "source": source,
                    "limitation": ";".join(metric.get("limitations") or []),
                }
            )
        for series in section.get("series", []):
            for point in series.get("points", []):
                rows.append(
                    {
                        "record_type": "series_point",
                        "section_id": section["section_id"],
                        "section_title": section["title"],
                        "metric_id": series["metric_id"],
                        "label": series["series_id"],
                        "magnitude": series["metric_id"],
                        "unit": series.get("unit", ""),
                        "period_start": point.get("start", ""),
                        "period_end": point.get("end", ""),
                        "value": point.get("value"),
                        "coverage": point.get("coverage"),
                        "quality": point.get("quality"),
                        "data_mode": "",
                        "source": "history",
                        "limitation": "serie_agregada",
                    }
                )
        for table in section.get("tables", []):
            for index, row in enumerate(table.get("rows", [])):
                for column in table.get("columns", []):
                    rows.append(
                        {
                            "record_type": "table_cell",
                            "section_id": section["section_id"],
                            "section_title": section["title"],
                            "metric_id": "",
                            "label": f"Fila {index + 1}",
                            "magnitude": "",
                            "unit": column.get("unit") or "",
                            "period_start": section.get("period", {}).get("start", ""),
                            "period_end": section.get("period", {}).get("end", ""),
                            "value": row.get(column["key"]),
                            "coverage": "",
                            "quality": "valida",
                            "data_mode": "desconocido",
                            "asset_id": row.get("asset_id", ""),
                            "table_id": table["table_id"],
                            "column_key": column["key"],
                            "source": "history",
                            "limitation": "",
                        }
                    )
    return rows


def report_csv(document: dict[str, Any]) -> bytes:
    return _csv(report_rows(document), CSV_COLUMNS)


def samples_csv(records: list[dict[str, Any]], timezone_name: str = "") -> bytes:
    rows = []
    for record in records:
        rows.append(
            {
                "installation_id": record.get("installation_id", ""),
                "asset_id": record.get("asset_id", ""),
                "axis_id": record.get("axis_id", ""),
                "magnitude": record.get("magnitude", ""),
                "unit": record.get("unit", ""),
                "period_start": record.get("wall_time", ""),
                "timezone": timezone_name,
                "value": record.get("value"),
                "status": record.get("sample_status", ""),
                "quality": record.get("quality", ""),
                "data_mode": record.get("data_mode", ""),
                "session_id": record.get("session_id", ""),
                "source_kind": record.get("source_kind", ""),
                "source_ref": record.get("source_ref", ""),
                "limitation": "",
            }
        )
    return _csv(rows, SAMPLE_COLUMNS)


def _chart(series: dict[str, Any], width: float = 470, height: float = 130) -> Drawing | None:
    points = []
    for point in series.get("points", []):
        if point.get("value") is None:
            continue
        try:
            points.append((point.get("start", ""), Decimal(str(point["value"]))))
        except Exception:
            continue
    if not points:
        return None
    drawing = Drawing(width, height)
    pad = 24
    values = [float(value) for _, value in points]
    minimum = min(values)
    maximum = max(values)
    span = maximum - minimum or 1.0
    drawing.add(Line(pad, pad, width - pad, pad, strokeColor=GREY, strokeWidth=0.5))
    drawing.add(Line(pad, pad, pad, height - pad, strokeColor=GREY, strokeWidth=0.5))
    drawing.add(String(pad, height - pad + 4, f"{maximum:.2f}", fontSize=7, fillColor=GREY))
    drawing.add(String(pad, 8, f"{minimum:.2f}", fontSize=7, fillColor=GREY))
    points_path = []
    for index, value in enumerate(values):
        x = pad + (0 if len(values) <= 1 else index / (len(values) - 1) * (width - pad * 2))
        y = pad + (value - minimum) / span * (height - pad * 2)
        points_path.append((x, y))
    drawing.add(PolyLine(points_path, strokeColor=TEAL, strokeWidth=1.4))
    return drawing


def _plan_drawing(figure: dict[str, Any], width: float = 470, height: float = 190) -> Drawing | None:
    plan = figure.get("plan") or {}
    shapes = plan.get("shapes") or []
    placements = plan.get("placements") or []
    routes = plan.get("routes") or []
    if not shapes and not placements and not routes:
        return None
    bounds = plan.get("bounds") or {}
    margin = float(bounds.get("margin", 0) or 0)
    view_w = float(bounds.get("width", 1) or 1) + margin * 2
    view_h = float(bounds.get("height", 1) or 1) + margin * 2
    pad = 12
    scale = min((width - pad * 2) / view_w, (height - pad * 2) / view_h)
    drawing = Drawing(width, height)
    drawing.add(Rect(0, 0, width, height, fillColor=colors.HexColor("#f7fafc"), strokeColor=LIGHT))

    def paint(value: str | None):
        if not value or value == "none":
            return None
        if not str(value).startswith("#"):
            role = str(value)
            value = {
                "body": "#4d5865", "running": "#4d5865", "muted": "#94a3b8",
                "contrast": "#ffffff", "stroke": "#243242",
                "warning": "#b45309", "fault": "#a01818",
            }.get(role, "#4d5865")
        return colors.HexColor(value)

    def point(x: float, y: float) -> tuple[float, float]:
        return (pad + float(x) * scale, height - pad - float(y) * scale)

    if shapes:
        for shape in shapes:
            kind = shape.get("type")
            stroke = paint(shape.get("stroke"))
            fill = paint(shape.get("fill"))
            stroke_width = max(0.2, float(shape.get("width", 2) or 2) * scale)
            if kind in ("polygon", "polyline"):
                points = [point(x, y) for x, y in shape.get("points") or []]
                if len(points) < 2:
                    continue
                flat = [coordinate for pair in points for coordinate in pair]
                if kind == "polygon":
                    drawing.add(Polygon(flat, fillColor=fill, strokeColor=stroke, strokeWidth=stroke_width))
                else:
                    drawing.add(PolyLine(flat, strokeColor=stroke, strokeWidth=stroke_width))
            elif kind == "line":
                points = [point(x, y) for x, y in shape.get("points") or []]
                if len(points) == 2:
                    drawing.add(Line(points[0][0], points[0][1], points[1][0], points[1][1], strokeColor=stroke, strokeWidth=stroke_width))
            elif kind == "circle":
                cx, cy = point(float(shape.get("cx", 0)), float(shape.get("cy", 0)))
                drawing.add(Circle(cx, cy, max(0.2, float(shape.get("r", 1)) * scale), fillColor=fill, strokeColor=stroke, strokeWidth=stroke_width))
            elif kind == "text":
                text = str(shape.get("text", ""))
                if not text:
                    continue
                size = max(2.2, min(7.0, float(shape.get("size", 120) or 120) * scale))
                x, y = point(float(shape.get("x", 0)), float(shape.get("y", 0)))
                if shape.get("anchor") == "middle":
                    x -= len(text) * size * 0.28
                drawing.add(String(x, y - size * 0.35, text[:24], fontSize=size, fillColor=paint(shape.get("fill")) or INK))
    else:
        for route in routes:
            points = [point(x, y) for x, y in route.get("points") or []]
            if len(points) > 1:
                drawing.add(PolyLine(points, strokeColor=GREY, strokeWidth=0.7))
        for placement in placements:
            x = pad + float(placement.get("x", 0) or 0) * scale
            y = height - pad - (float(placement.get("y", 0) or 0) + float(placement.get("height", 0) or 0)) * scale
            w = max(1.0, float(placement.get("width", 1) or 1) * scale)
            h = max(1.0, float(placement.get("height", 1) or 1) * scale)
            drawing.add(Rect(x, y, w, h, fillColor=colors.HexColor("#dbe7f2"), strokeColor=NAVY, strokeWidth=0.7))
    drawing.add(String(pad, height - 8, "Plano 2D de representación · geometría, símbolos y estados del documento", fontSize=5.5, fillColor=GREY))
    return drawing


def _styles():
    styles = getSampleStyleSheet()
    styles.add(ParagraphStyle(name="CCBrand", parent=styles["Title"], fontName="Helvetica-Bold", fontSize=24, textColor=NAVY, spaceAfter=4))
    styles.add(ParagraphStyle(name="CCSub", parent=styles["Normal"], fontName="Helvetica", fontSize=11, textColor=GREY, spaceAfter=14))
    styles.add(ParagraphStyle(name="CCH1", parent=styles["Heading1"], fontName="Helvetica-Bold", fontSize=15, textColor=NAVY, spaceBefore=10, spaceAfter=6))
    styles.add(ParagraphStyle(name="CCH2", parent=styles["Heading2"], fontName="Helvetica-Bold", fontSize=12, textColor=TEAL, spaceBefore=8, spaceAfter=4))
    styles.add(ParagraphStyle(name="CCBody", parent=styles["BodyText"], fontName="Helvetica", fontSize=9, textColor=INK, leading=12))
    styles.add(ParagraphStyle(name="CCSmall", parent=styles["BodyText"], fontName="Helvetica", fontSize=7.5, textColor=GREY, leading=10))
    return styles


def _table(rows: list[list[str]], widths: list[float] | None = None, header: bool = True) -> Table:
    table = Table(rows, colWidths=widths, repeatRows=1 if header else 0)
    style = [
        ("FONTNAME", (0, 0), (-1, -1), "Helvetica"),
        ("FONTSIZE", (0, 0), (-1, -1), 7.5),
        ("TEXTCOLOR", (0, 0), (-1, -1), INK),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("GRID", (0, 0), (-1, -1), 0.25, LIGHT),
        ("LEFTPADDING", (0, 0), (-1, -1), 4),
        ("RIGHTPADDING", (0, 0), (-1, -1), 4),
        ("TOPPADDING", (0, 0), (-1, -1), 3),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 3),
    ]
    if header:
        style.extend([("BACKGROUND", (0, 0), (-1, 0), NAVY), ("TEXTCOLOR", (0, 0), (-1, 0), colors.white), ("FONTNAME", (0, 0), (-1, 0), "Helvetica-Bold")])
    table.setStyle(TableStyle(style))
    return table


def _display(value: Any, unit: str = "") -> str:
    if value is None or value == "":
        return "Sin dato"
    text = str(value)
    try:
        number = Decimal(text)
        text = format(number, "f")
        if "." in text:
            text = text.rstrip("0").rstrip(".")
    except Exception:
        pass
    if unit == "count":
        unit = ""
    return f"{text} {unit}".strip()


MAGNITUDE_LABELS = {
    "current_a": "Corriente",
    "bus_voltage_v": "Tensión de bus",
    "speed_rpm": "Velocidad",
    "position_rad": "Posición",
    "torque_reference_nm": "Par de referencia",
    "motor_temperature_c": "Temperatura del motor",
    "power_temperature_c": "Temperatura de potencia",
    "time": "Tiempo",
    "count": "Conteo",
    "ratio": "Relación",
    "power": "Potencia",
    "energy": "Energía",
}


def _magnitude_label(value: Any) -> str:
    text = "" if value is None else str(value)
    return MAGNITUDE_LABELS.get(text, text)


def _coverage(value: Any) -> str:
    if value is None or value == "":
        return "Sin dato"
    try:
        return f"{float(value) * 100:.1f} %"
    except (TypeError, ValueError):
        return str(value)


def _installation_label(value: Any) -> str:
    text = "" if value is None else str(value)
    if text in ("lab", "inst-default", ""):
        return "Instalación local"
    return text


def _conclusions(document: dict[str, Any]) -> list[str]:
    metrics = [metric for section in document.get("sections", []) for metric in section.get("metrics", []) if metric.get("value") is not None]
    if not metrics:
        return ["No se registraron datos suficientes para emitir conclusiones operativas en el período."]
    lines = []
    running = next((metric for metric in metrics if metric.get("metric_id") == "running_time"), None)
    stops = next((metric for metric in metrics if metric.get("metric_id") == "stops"), None)
    alarms = next((metric for metric in metrics if metric.get("metric_id") in ("alarm_activations", "alarms")), None)
    if running:
        lines.append(f"El período registra {_display(running.get('value'), running.get('unit', ''))} en marcha.")
    if stops:
        lines.append(f"Se contabilizan {_display(stops.get('value'), '')} paradas.")
    if alarms:
        lines.append(f"Se registran {_display(alarms.get('value'), '')} alarmas activadas.")
    if document.get("summary", {}).get("coverage") is not None:
        lines.append(f"La cobertura declarada del informe es {float(document['summary']['coverage']) * 100:.1f} %.")
    lines.append("Las conclusiones describen exclusivamente los datos registrados; no implican causa, diagnóstico ni validación industrial.")
    return lines


class _Template(BaseDocTemplate):
    def __init__(self, *args, document, **kwargs):
        super().__init__(*args, **kwargs)
        self.document_data = document
        frame = Frame(18 * mm, 18 * mm, A4[0] - 36 * mm, A4[1] - 36 * mm, id="body")
        self.addPageTemplates([PageTemplate(id="main", frames=[frame], onPage=self._decorate)])

    def _decorate(self, canvas, doc):
        canvas.saveState()
        canvas.setFont("Helvetica", 7)
        canvas.setFillColor(GREY)
        canvas.drawString(18 * mm, A4[1] - 12 * mm, "ControlCore — makeAutomatic")
        canvas.drawRightString(A4[0] - 18 * mm, A4[1] - 12 * mm, f"Página {canvas.getPageNumber()}")
        canvas.setStrokeColor(LIGHT)
        canvas.line(18 * mm, A4[1] - 14 * mm, A4[0] - 18 * mm, A4[1] - 14 * mm)
        canvas.line(18 * mm, 14 * mm, A4[0] - 18 * mm, 14 * mm)
        canvas.drawString(18 * mm, 9 * mm, f"Informe operativo · revisión {self.document_data['revision']}")
        canvas.restoreState()


def pdf_bytes(document: dict[str, Any]) -> bytes:
    try:
        rl_config.invariant = 1
        styles = _styles()
        output = io.BytesIO()
        template = _Template(
            output,
            pagesize=A4,
            document=document,
            title=document.get("sections", [{}])[0].get("title", "Informe ControlCore"),
            author="ControlCore — makeAutomatic",
            subject="Informe operativo",
            creator="ControlCore",
            producer="ControlCore",
        )
        flow: list[Any] = []
        flow.append(Spacer(1, 28 * mm))
        flow.append(Paragraph("ControlCore", styles["CCBrand"]))
        flow.append(Paragraph("makeAutomatic · Supervisión industrial", styles["CCSub"]))
        flow.append(Paragraph(escape(document.get("sections", [{}])[0].get("title", "Informe operativo")), styles["CCH1"]))
        flow.append(Paragraph(f"Instalación: {escape(_installation_label(document.get('scope', {}).get('installation_id', '')))}", styles["CCBody"]))
        flow.append(Paragraph(f"Período: {escape(document['period']['start'])} — {escape(document['period']['end'])}", styles["CCBody"]))
        flow.append(Paragraph(f"Zona horaria: {escape(document['period']['timezone'])}", styles["CCBody"]))
        flow.append(Paragraph(f"Fecha de emisión: {escape(document['generated_at'])}", styles["CCBody"]))
        flow.append(Paragraph(f"Estado: {escape(document['summary']['status'])}", styles["CCBody"]))
        flow.append(Spacer(1, 8 * mm))
        flow.append(Paragraph("El informe describe datos registrados. No constituye certificación, diagnóstico físico ni validación industrial.", styles["CCSmall"]))
        flow.append(PageBreak())

        flow.append(Paragraph("Resumen", styles["CCH1"]))
        flow.append(Paragraph(f"Estado global: {escape(document['summary']['status'])} · Cobertura: {_coverage(document['summary'].get('coverage'))}", styles["CCBody"]))
        summary_rows = [["Indicador", "Valor", "Cobertura", "Calidad"]]
        for metric in document.get("summary", {}).get("metrics", []):
            summary_rows.append([metric.get("label", ""), _display(metric.get("value"), metric.get("unit", "")), _coverage(metric.get("coverage")), metric.get("quality", "")])
        if len(summary_rows) > 1:
            flow.append(Spacer(1, 3 * mm))
            flow.append(_table(summary_rows, [70 * mm, 50 * mm, 30 * mm, 28 * mm]))
        flow.append(Spacer(1, 4 * mm))
        flow.append(Paragraph("Conclusiones", styles["CCH2"]))
        for line in _conclusions(document):
            flow.append(Paragraph(f"• {escape(line)}", styles["CCBody"]))
        flow.append(PageBreak())

        for section in document.get("sections", []):
            flow.append(Paragraph(escape(section["title"]), styles["CCH1"]))
            quality_value = section.get("quality", "")
            quality_text = quality_value.get("coverage", "") if isinstance(quality_value, dict) else str(quality_value or "")
            flow.append(Paragraph(f"Estado: {escape(section['status'])} · Calidad: {escape(str(quality_text))}", styles["CCSmall"]))
            metrics = section.get("metrics", [])
            if metrics:
                rows = [["Indicador", "Valor", "Unidad", "Cobertura", "Calidad"]]
                for metric in metrics:
                    rows.append([metric.get("label", ""), _display(metric.get("value"), ""), metric.get("unit", ""), _coverage(metric.get("coverage")), metric.get("quality", "")])
                flow.append(_table(rows, [66 * mm, 32 * mm, 20 * mm, 26 * mm, 28 * mm]))
                flow.append(Spacer(1, 3 * mm))
            for series in section.get("series", []):
                chart = _chart(series)
                if chart is not None:
                    flow.append(Paragraph(escape(f"{_magnitude_label(series.get('metric_id', ''))} ({series.get('unit', '')})"), styles["CCH2"]))
                    flow.append(chart)
                    flow.append(Spacer(1, 2 * mm))
            for figure in section.get("figures", []):
                if figure.get("kind") != "plan":
                    continue
                drawing = _plan_drawing(figure)
                if drawing is not None:
                    flow.append(Paragraph(escape(str(figure.get("title", "Plano 2D"))), styles["CCH2"]))
                    flow.append(drawing)
                    flow.append(Spacer(1, 2 * mm))
            for table in section.get("tables", []):
                if not table.get("columns"):
                    continue
                flow.append(Paragraph(escape(table.get("title", "Tabla")), styles["CCH2"]))
                rows = [[column.get("label", column.get("key", "")) for column in table["columns"]]]
                for row in table.get("rows", [])[:40]:
                    rows.append([
                        _coverage(row.get(column["key"])) if column["key"] == "coverage"
                        else _magnitude_label(row.get(column["key"])) if column["key"] == "magnitude"
                        else _display(row.get(column["key"]), column.get("unit") or "")
                        for column in table["columns"]
                    ])
                flow.append(_table(rows))
                if len(table.get("rows", [])) > 40:
                    flow.append(Paragraph(f"Se muestran 40 de {len(table['rows'])} filas; la exportación CSV contiene el conjunto completo.", styles["CCSmall"]))
                flow.append(Spacer(1, 2 * mm))
            for finding in section.get("findings", [])[:20]:
                flow.append(Paragraph(escape(f"{finding.get('title', '')}: {finding.get('description', '')}"), styles["CCSmall"]))
            if section.get("limitations"):
                flow.append(Paragraph("Limitaciones: " + escape("; ".join(section["limitations"])), styles["CCSmall"]))
            flow.append(Spacer(1, 4 * mm))

        if document.get("limitations"):
            flow.append(Paragraph("Limitaciones del documento", styles["CCH2"]))
            for limitation in document["limitations"]:
                flow.append(Paragraph(f"• {escape(limitation)}", styles["CCSmall"]))

        template.build(flow)
        return output.getvalue()
    except Exception as error:  # pragma: no cover - ReportLab failure path
        raise ExportError("No se pudo generar el PDF") from error


def manifest(document: dict[str, Any], *, fmt: str, data: bytes, filename: str) -> dict[str, Any]:
    return {
        "schema_version": "controlcore.report.export/1",
        "export_id": f"exp-{hashlib.sha256(data).hexdigest()[:16]}",
        "report_id": document["report_id"],
        "revision": int(document["revision"]),
        "content_hash": document["content_hash"],
        "format": fmt,
        "created_at": document["generated_at"],
        "generator": {"name": "ControlCore", "version": "0.46.0"},
        "period": document["period"],
        "scope": document["scope"],
        "filters": document.get("options", {}),
        "files": [{"path": filename, "sha256": "sha256:" + hashlib.sha256(data).hexdigest(), "bytes": len(data), "rows": len(report_rows(document))}],
        "limits": {"max_rows": 100000, "max_bytes": 50000000, "truncated": False},
        "limitations": list(document.get("limitations", [])),
    }


def export_bytes(document: dict[str, Any], fmt: str) -> tuple[bytes, str, str, dict[str, Any]]:
    if fmt == "csv":
        data = report_csv(document)
        filename = f"controlcore-informe-{document['revision']}.csv"
        media = "text/csv; charset=utf-8"
    elif fmt == "pdf":
        data = pdf_bytes(document)
        filename = f"controlcore-informe-{document['revision']}.pdf"
        media = "application/pdf"
    else:
        raise ExportError("Formato no admitido")
    return data, media, filename, manifest(document, fmt=fmt, data=data, filename=filename)


def manifest_json(manifest_value: dict[str, Any]) -> bytes:
    return (json.dumps(manifest_value, ensure_ascii=False, sort_keys=True, indent=2) + "\n").encode("utf-8")
