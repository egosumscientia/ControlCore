# -*- coding: utf-8 -*-
"""Generador del white paper institucional de ControlCore (v1.3.1)."""
from __future__ import annotations

import json
import math
import re
from pathlib import Path

from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER, TA_JUSTIFY, TA_LEFT, TA_RIGHT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (
    BaseDocTemplate, Frame, PageTemplate, Paragraph, Spacer, PageBreak,
    Table, LongTable, TableStyle, NextPageTemplate, KeepTogether,
)
from reportlab.platypus.tableofcontents import TableOfContents
from reportlab.graphics.shapes import Drawing, Rect, String, Line, Polygon, Circle
from reportlab.graphics.charts.barcharts import VerticalBarChart

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "docs" / "white-paper"
PDF = OUT / "ControlCore-White-Paper-ES.pdf"

NAVY = colors.HexColor("#0B1F3A")
NAVY2 = colors.HexColor("#122B4A")
GOLD = colors.HexColor("#C9A227")
LIGHT = colors.HexColor("#F5F2EA")
PALE = colors.HexColor("#EEF2F7")
GRAY = colors.HexColor("#5C6675")
MID = colors.HexColor("#8A94A3")
WHITE = colors.white
INK = colors.HexColor("#1C2430")

# Fonts with Greek/math coverage.
FONT_DIR = Path("/System/Library/Fonts/Supplemental")
pdfmetrics.registerFont(TTFont("Georgia", str(FONT_DIR / "Georgia.ttf")))
pdfmetrics.registerFont(TTFont("Georgia-Italic", str(FONT_DIR / "Georgia Italic.ttf")))
pdfmetrics.registerFont(TTFont("Georgia-Bold", str(FONT_DIR / "Georgia Bold.ttf")))
pdfmetrics.registerFont(TTFont("Georgia-BoldItalic", str(FONT_DIR / "Georgia Bold Italic.ttf")))
pdfmetrics.registerFontFamily("Georgia", normal="Georgia", bold="Georgia-Bold",
                              italic="Georgia-Italic", boldItalic="Georgia-BoldItalic")
pdfmetrics.registerFont(TTFont("ArialUnicode", str(FONT_DIR / "Arial Unicode.ttf")))
pdfmetrics.registerFont(TTFont("STIX", str(FONT_DIR / "STIXTwoText.ttf")))
pdfmetrics.registerFont(TTFont("STIX-Italic", str(FONT_DIR / "STIXTwoText-Italic.ttf")))
pdfmetrics.registerFontFamily("STIX", normal="STIX", bold="STIX", italic="STIX-Italic", boldItalic="STIX-Italic")

PAGE_W, PAGE_H = A4
LM, RM, TM, BM = 62, 62, 74, 54

ss = getSampleStyleSheet()
BODY = ParagraphStyle("Body", parent=ss["BodyText"], fontName="Georgia", fontSize=9.4,
                      leading=14.2, textColor=INK, alignment=TA_JUSTIFY,
                      spaceAfter=5, firstLineIndent=0)
BODY_S = ParagraphStyle("BodyS", parent=BODY, fontSize=8.5, leading=12.4)
BODY_I = ParagraphStyle("BodyI", parent=BODY, fontName="Georgia-Italic")
H1S = ParagraphStyle("H1", parent=ss["Heading1"], fontName="Georgia-Bold",
                     fontSize=17, leading=21, textColor=NAVY, spaceBefore=10,
                     spaceAfter=8, alignment=TA_LEFT, keepWithNext=1)
H2S = ParagraphStyle("H2", parent=ss["Heading2"], fontName="Georgia-Bold",
                     fontSize=11.6, leading=15, textColor=NAVY, spaceBefore=9,
                     spaceAfter=4, keepWithNext=1)
H3S = ParagraphStyle("H3", parent=ss["Heading3"], fontName="Georgia-Bold",
                     fontSize=9.8, leading=13, textColor=NAVY, spaceBefore=6,
                     spaceAfter=2, keepWithNext=1)
CAP = ParagraphStyle("Cap", parent=ss["BodyText"], fontName="Helvetica", fontSize=7.4,
                     leading=9.6, textColor=GRAY, alignment=TA_LEFT, spaceBefore=2,
                     spaceAfter=8)
CAPC = ParagraphStyle("CapC", parent=CAP, alignment=TA_CENTER)
TCELL = ParagraphStyle("TCell", parent=ss["BodyText"], fontName="ArialUnicode", fontSize=6.8,
                       leading=8.6, textColor=INK, alignment=TA_LEFT)
TCELLC = ParagraphStyle("TCellC", parent=TCELL, alignment=TA_CENTER)
THEAD = ParagraphStyle("THead", parent=TCELL, fontName="Georgia-Bold", fontSize=6.7,
                       leading=8.4, textColor=WHITE, alignment=TA_LEFT)
KEY = ParagraphStyle("Key", parent=BODY, fontName="Georgia-Italic", fontSize=8.6,
                     leading=12.2, textColor=INK, backColor=LIGHT, borderPadding=6,
                     spaceBefore=4, spaceAfter=8)
EQS = ParagraphStyle("EQ", parent=ss["BodyText"], fontName="ArialUnicode", fontSize=9.4,
                    leading=13, textColor=INK, alignment=TA_CENTER)
EQN = ParagraphStyle("EQN", parent=EQS, alignment=TA_RIGHT)
SMALL = ParagraphStyle("Small", parent=ss["BodyText"], fontName="Helvetica", fontSize=6.8,
                       leading=8.2, textColor=GRAY)
TOC1 = ParagraphStyle("TOC1", parent=ss["BodyText"], fontName="Georgia-Bold", fontSize=8.4,
                      leading=11, textColor=NAVY, spaceAfter=1)
TOC2 = ParagraphStyle("TOC2", parent=ss["BodyText"], fontName="Georgia", fontSize=7.6,
                      leading=9.6, textColor=INK, leftIndent=12, spaceAfter=0)
TOCTITLE = ParagraphStyle("TOCTitle", parent=H1S)
TOCPAGE = ParagraphStyle("TOCPage", parent=TOC1, alignment=TA_RIGHT)
HEADINGS = []

def P(text: str, style=BODY) -> Paragraph:
    return Paragraph(text, style)

def H1(text: str) -> Paragraph:
    HEADINGS.append(text)
    return Paragraph(text, H1S)

def H2(text: str) -> Paragraph:
    return Paragraph(text, H2S)

def H3(text: str) -> Paragraph:
    return Paragraph(text, H3S)

def EQ(text: str, num: int) -> Table:
    t = Table([[Paragraph(text, EQS), Paragraph(f"({num})", EQN)]],
              colWidths=[PAGE_W - LM - RM - 38, 34])
    t.setStyle(TableStyle([
        ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
        ("LEFTPADDING", (0, 0), (-1, -1), 2),
        ("RIGHTPADDING", (0, 0), (-1, -1), 2),
        ("TOPPADDING", (0, 0), (-1, -1), 2),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 2),
    ]))
    return t

def EQBLOCK(lines: list[str], num: int) -> Table:
    rows = []
    for i, line in enumerate(lines):
        rows.append([Paragraph(line, EQS),
                     Paragraph(f"({num})" if i == len(lines)//2 else "", EQN)])
    t = Table(rows, colWidths=[PAGE_W - LM - RM - 38, 34])
    t.setStyle(TableStyle([
        ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
        ("LEFTPADDING", (0, 0), (-1, -1), 2),
        ("RIGHTPADDING", (0, 0), (-1, -1), 2),
        ("TOPPADDING", (0, 0), (-1, -1), 2),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 2),
    ]))
    return KeepTogether(t)


def TBL(data, widths, caption: str, *, header=True, font=7.1, align_center=None,
        repeat=1, zebra=True) -> list:
    rows = []
    for r, row in enumerate(data):
        out = []
        for c, cell in enumerate(row):
            if isinstance(cell, Paragraph):
                out.append(cell)
            else:
                st = TCELLC if (align_center and c in align_center) else TCELL
                if header and r == 0:
                    st = THEAD
                out.append(Paragraph(str(cell), st))
        rows.append(out)
    cls = LongTable if len(data) > 14 else Table
    t = cls(rows, colWidths=widths, repeatRows=repeat if header else 0)
    style = [
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("LEFTPADDING", (0, 0), (-1, -1), 4),
        ("RIGHTPADDING", (0, 0), (-1, -1), 4),
        ("TOPPADDING", (0, 0), (-1, -1), 3.2),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 3.2),
        ("LINEBELOW", (0, 0), (-1, -1), 0.25, colors.HexColor("#D8DDE5")),
    ]
    if header:
        style += [("BACKGROUND", (0, 0), (-1, 0), NAVY),
                  ("LINEBELOW", (0, 0), (-1, 0), 1.0, GOLD)]
    if zebra:
        for i in range(1 if header else 0, len(data)):
            if i % 2 == 0:
                style.append(("BACKGROUND", (0, i), (-1, i), colors.HexColor("#F8F9FB")))
    t.setStyle(TableStyle(style))
    cap = Paragraph(caption, CAP)
    if len(data) <= 6:
        return [KeepTogether([cap, t]), Spacer(1, 7)]
    return [cap, t, Spacer(1, 7)]

def CAPFIG(text: str) -> Paragraph:
    return Paragraph(text, CAPC)

def FIG(drawing: Drawing, caption: str) -> list:
    return [Spacer(1, 4), drawing, CAPFIG(caption), Spacer(1, 8)]

def gold_rule(width=120, thickness=2.0):
    d = Drawing(width, thickness + 2)
    d.add(Rect(0, 0, width, thickness, fillColor=GOLD, strokeColor=None))
    return d

def draw_cover(canv, doc):
    canv.saveState()
    canv.setFillColor(NAVY)
    canv.rect(0, 0, PAGE_W, PAGE_H, fill=1, stroke=0)
    # institutional mark
    canv.setFillColor(GOLD)
    canv.setFont("Helvetica-Bold", 8.2)
    canv.drawString(62, PAGE_H - 68, "M A K E A U T O M A T I C   ·   C O N T R O L C O R E")
    canv.setStrokeColor(GOLD); canv.setLineWidth(1.4)
    canv.line(62, PAGE_H - 78, 62 + 128, PAGE_H - 78)
    # title
    title = ("ControlCore — Fundamentos científicos, modelado "
             "electromecánico, control de accionamientos industriales "
             "y validación computacional independiente")
    st = ParagraphStyle("CoverTitle", fontName="Georgia-Bold", fontSize=25.5,
                        leading=31, textColor=WHITE, alignment=TA_LEFT)
    p = Paragraph(title, st); w, h = p.wrap(PAGE_W - 124, 260)
    p.drawOn(canv, 62, PAGE_H - 118 - h)
    y = PAGE_H - 118 - h - 26
    canv.setFillColor(GOLD); canv.setFont("Georgia-Italic", 12.5)
    canv.drawString(62, y, "White paper científico · 2026")
    canv.setFillColor(colors.HexColor("#DDE5F0")); canv.setFont("Helvetica", 8.8)
    canv.drawString(62, y - 16, "makeAutomatic · ControlCore")
    # indicators
    indicators = [
        ("103", "capacidades\ntecnológicas"),
        ("100", "con experimento\ndirecto"),
        ("133", "registros\nconsolidados"),
        ("41 C + 1 C*", "contrastes\ndirectos"),
    ]
    y0 = 372
    for i, (num, label) in enumerate(indicators):
        x = 62 + i * 114
        canv.setFillColor(colors.HexColor("#102846")); canv.setStrokeColor(GOLD); canv.setLineWidth(0.9)
        canv.roundRect(x, y0, 104, 82, 4, fill=1, stroke=1)
        canv.setFillColor(WHITE)
        canv.setFont("Georgia-Bold", 14 if len(num) > 6 else 20)
        canv.drawString(x + 9, y0 + 46, num)
        canv.setFillColor(colors.HexColor("#C9D4E3")); canv.setFont("Helvetica", 7.1)
        for j, part in enumerate(label.split("\n")):
            canv.drawString(x + 9, y0 + 30 - j * 10, part)
    # note
    canv.setFillColor(colors.HexColor("#C9D4E3")); canv.setFont("Helvetica", 7.4)
    canv.drawString(62, y0 - 18, "0 modificaciones · 41 C + 1 C* · 91 históricos · 3 capacidades delimitadas")
    # metadata
    meta = [
        ("PRODUCTO", "ControlCore — plataforma modular de control y supervisión industrial"),
        ("ALCANCE", "Fundamentos físicos, modelado electromecánico, control, validación computacional y rendimiento"),
        ("EVIDENCIA", "16 dominios, 7 familias, 16 variantes, 133 registros (91+42), 128 archivos verificados"),
        ("FECHA", "2026"),
        ("VERSIÓN", "1.3.1 · publicación científica institucional"),
    ]
    ym = 278
    for k, v in meta:
        canv.setFillColor(GOLD); canv.setFont("Helvetica-Bold", 7.0)
        canv.drawString(62, ym, k)
        canv.setFillColor(colors.HexColor("#E8EEF6")); canv.setFont("Helvetica", 7.8)
        # simple wrap
        words = v.split(); line = ""; yy = ym
        for word in words:
            test = (line + " " + word).strip()
            if canv.stringWidth(test, "Helvetica", 7.8) > PAGE_W - 220:
                canv.drawString(172, yy, line); yy -= 10; line = word
            else:
                line = test
        canv.drawString(172, yy, line)
        ym -= 24
    # disclaimer box
    canv.setFillColor(colors.HexColor("#102846")); canv.setStrokeColor(GOLD); canv.setLineWidth(1.2)
    canv.roundRect(62, 92, PAGE_W - 124, 62, 3, fill=1, stroke=1)
    canv.setFillColor(GOLD); canv.rect(62, 92, 3, 62, fill=1, stroke=0)
    dt = ("Documento científico de makeAutomatic. La evidencia es computacional, numérica, "
          "funcional y de rendimiento. No constituye certificación, acreditación, aval institucional, "
          "conformidad normativa, validación instrumental ni validación industrial.")
    dp = Paragraph(dt, ParagraphStyle("CoverNote", fontName="Georgia", fontSize=7.4,
                                      leading=10.2, textColor=colors.HexColor("#DDE5F0")))
    dw, dh = dp.wrap(PAGE_W - 150, 58); dp.drawOn(canv, 74, 100)
    # footer
    canv.setFillColor(colors.HexColor("#8FA1BA")); canv.setFont("Helvetica", 6.8)
    canv.drawString(62, 34, "© makeAutomatic. Todos los derechos reservados.")
    canv.drawRightString(PAGE_W - 62, 34, "White paper científico · versión 1.3.1")
    canv.setFillColor(GOLD); canv.rect(0, 0, PAGE_W, 6, fill=1, stroke=0)
    canv.restoreState()

def draw_body(canv, doc):
    canv.saveState()
    # header
    canv.setFillColor(NAVY); canv.setFont("Helvetica-Bold", 6.6)
    canv.drawString(LM, PAGE_H - 38, "C O N T R O L C O R E   ·   W H I T E   P A P E R   C I E N T Í F I C O")
    canv.setFillColor(GRAY); canv.setFont("Helvetica", 6.6)
    canv.drawRightString(PAGE_W - RM, PAGE_H - 38, "makeAutomatic · 2026")
    canv.setStrokeColor(GOLD); canv.setLineWidth(0.9)
    canv.line(LM, PAGE_H - 46, PAGE_W - RM, PAGE_H - 46)
    # footer
    canv.setStrokeColor(colors.HexColor("#D8DDE5")); canv.setLineWidth(0.4)
    canv.line(LM, 40, PAGE_W - RM, 40)
    canv.setFillColor(GRAY); canv.setFont("Helvetica", 6.6)
    canv.drawString(LM, 28, "© makeAutomatic. Todos los derechos reservados.")
    canv.drawCentredString(PAGE_W / 2, 28, str(doc.page))
    canv.drawRightString(PAGE_W - RM, 28, "ControlCore · White paper 1.3.1 · Documento científico")
    canv.restoreState()

class Doc(BaseDocTemplate):
    def __init__(self, filename, **kw):
        super().__init__(filename, pagesize=A4, leftMargin=LM, rightMargin=RM,
                         topMargin=TM, bottomMargin=BM,
                         title="ControlCore — Fundamentos científicos, modelado electromecánico, control de accionamientos industriales y validación computacional independiente",
                         author="makeAutomatic", subject="White paper científico y tecnológico",
                         creator="makeAutomatic", keywords="ControlCore, motores eléctricos, control vectorial, validación computacional, accionamientos industriales")
        cover_frame = Frame(0, 0, PAGE_W, PAGE_H, id="cover", leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
        body_frame = Frame(LM, BM, PAGE_W - LM - RM, PAGE_H - TM - BM, id="body",
                           leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
        self.addPageTemplates([
            PageTemplate(id="Cover", frames=[cover_frame], onPage=draw_cover),
            PageTemplate(id="Body", frames=[body_frame], onPage=draw_body),
        ])

    def afterFlowable(self, flowable):
        if isinstance(flowable, Paragraph) and flowable.style.name in ("H1", "H2"):
            text = flowable.getPlainText()
            level = 0 if flowable.style.name == "H1" else 1
            key = f"{text}-{self.page}"
            self.canv.bookmarkPage(key)
            self.canv.addOutlineEntry(text, key, level=level, closed=False)
            if level == 0:
                self.notify("TOCEntry", (level, text, self.page, key))

# ---------------------------------------------------------------------------
# Content helpers
# ---------------------------------------------------------------------------
def c(n: int) -> str:
    return f'<a href="#ref-{n}">[{n}]</a>'

def bullets(items: list[str]) -> list:
    return [Paragraph("• " + x, ParagraphStyle("Bullet", parent=BODY, leftIndent=10,
                                               bulletIndent=0, spaceAfter=2)) for x in items]

def summary() -> list:
    out = [H1("1. Resumen científico y aportaciones principales")]
    out += [
        P("ControlCore es una plataforma modular de control, supervisión y diagnóstico de motores y actuadores industriales. Su diseño separa el modelo físico, el controlador, la electrónica de potencia, las protecciones, la supervisión y la persistencia, de modo que cada dominio pueda describirse con ecuaciones explícitas, verificarse con instrumentos independientes y delimitarse con hipótesis y dominios de validez declarados. Este white paper sintetiza los fundamentos científicos, la arquitectura computacional y la campaña de validación CC-IVV ejecutada en 2026 sobre una línea base funcional congelada."),
        P("La campaña inventarió 103 capacidades en 16 dominios, siete familias y 16 variantes. Cien tienen experimento directo; SEN-05, FW-04 y COM-04 quedan delimitadas por calibración, HIL o PROFINET. Los 91 registros históricos se completaron sin modificar el código. CC-IVV-21 añadió 42 contrastes directos del código productivo: 41 estrictos y uno, CC21-2-03, con salvedad metodológica declarada. El registro consolidado es 133 (91+42), sin doble contabilización."),
        P("Se ejecutaron motulator 0.30.0, SciPy 1.18.1, mpmath 1.4.1, Python Control 0.10.2, GNU Octave 11.3.0 + Control 4.3.0, ngspice 47 y OpenSSL. De los 42 contrastes directos, 32 ejecutan una biblioteca externa (5 motulator, 3 ngspice, 5 Octave, 1 python-control, 10 SciPy y 8 mpmath) y 10 usan una referencia analítica o independiente en Python. OpenModelica no se utilizó."),
        P("El margen máximo histórico es 0,583; el de CC-IVV-21, 0,947 (ángulo del observador back-EMF, tolerancia 0,5°). RK4 presenta orden 4,015 y error 7,56×10<super>-11</super>. Los márgenes B14 son 61,617° y 11,310 dB. La media de régimen del paso a paso es 60,000 rpm y la derivada de posición 59,580 rpm frente a un rizado de 13,14–110,61 rpm; las tres NC-B se explican por la métrica y se revalidan con el criterio pre-registrado."),
        P("El documento distingue con rigor fundamento bibliográfico, verificación matemática, contraste computacional externo, prueba funcional y validación experimental. No declara certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL, aval universitario ni aptitud industrial. Su valor es demostrar corrección y reproducibilidad dentro de dominios declarados, identificar límites y establecer qué evidencia falta para una validación física e industrial."),
    ]
    out.append(Paragraph("<b>Palabras clave:</b> motores eléctricos; accionamientos industriales; control vectorial; MTPA; electrónica de potencia; validación computacional; incertidumbre; reproducibilidad; sistemas multieje.", KEY))
    out.append(H2("Aportaciones principales"))
    out += bullets([
        "Un marco unificado para siete familias y 16 variantes de máquinas, electrónica de potencia, control, protecciones y supervisión, con ecuaciones, unidades SI e hipótesis explícitas.",
        "Una metodología de validación que separa evidencia interna E3-S, contraste externo E3-C y validación experimental E4–E6, y distingue independencia numérica, de implementación y de modelo físico.",
        "Una métrica normalizada m = |x−r|/(a<sub>tol</sub>+r<sub>tol</sub>|r|) que evita tolerancias relativas cerca de cero y permite comparar magnitudes heterogéneas sin relajar límites.",
        "Una campaña histórica de 91 registros y 42 contrastes directos, con resultados originales, manifiestos SHA-256 y trazabilidad de las 103 capacidades.",
        "Una caracterización cuantitativa del rendimiento en host: avance de simulación p95 de 0,97 ms, captura de estado de 4,3 µs y RSS de 18,4 MB.",
        "Una discusión explícita de las tres NC-B, su causa raíz, la revalidación con la métrica original y la conservación de resultados.",
        "Cuarenta y dos contrastes directos entre clases C++20 y referencias independientes, con cadena código <font name='ArialUnicode'>→</font> entradas <font name='ArialUnicode'>→</font> comparador <font name='ArialUnicode'>→</font> captura <font name='ArialUnicode'>→</font> evaluación <font name='ArialUnicode'>→</font> dictamen.",
    ])
    return out

def intro() -> list:
    out = [H1("2. Introducción, propósito y aportación tecnológica")]
    out += [
        P("La automatización industrial exige algo más que un controlador que produzca la salida esperada en un banco de pruebas. Requiere modelos cuyas hipótesis puedan auditarse, protecciones que no dependan de la aplicación, estados seguros ante fallas y evidencia reproducible de que el comportamiento observado corresponde al diseño. ControlCore se concibe como una plataforma para construir y verificar ese conjunto de propiedades antes de la integración física."),
        P("El producto reúne un núcleo C++20 determinista, una biblioteca de modelos electromecánicos, electrónica de potencia emulada, control multifamilia, supervisión y protecciones, una capa de comunicaciones industriales, una API y una interfaz de supervisión, persistencia PostgreSQL, reportes e ingeniería de accionamientos. La arquitectura completa se describe en la documentación del repositorio; este documento se concentra en los fundamentos científicos y en la evidencia que los sostiene."),
        P("La aportación tecnológica no es una única ecuación ni un algoritmo aislado. Es la integración verificable de un ciclo completo —modelo, control, actuación, realimentación, protección, diagnóstico y persistencia— con separación de responsabilidades y trazabilidad científica. El control vectorial, el MTPA, el debilitamiento de campo, los observadores, el frenado, las protecciones y el dimensionamiento se estudian dentro de esa cadena, no como piezas independientes."),
        P("El documento se organiza en tres capas. La primera desarrolla los fundamentos físicos y matemáticos. La segunda describe la arquitectura computacional y la metodología de validación. La tercera presenta los resultados cuantitativos, el benchmarking internacional, el rendimiento, los seis fundamentos de calidad, las limitaciones y las conclusiones. Los anexos contienen la matriz de 103 capacidades, los 91 registros históricos, los 42 contrastes directos, las comparativas, las discrepancias y el detalle de rendimiento."),
        P("Una advertencia de alcance: la evidencia es computacional, numérica, funcional y de rendimiento en host. No sustituye ensayos físicos, térmicos, EMC, HIL ni evaluaciones de seguridad funcional. Las conclusiones se limitan a los dominios y condiciones declarados."),
    ]
    return out

def foundations() -> list:
    out = [H1("3. Fundamentos físicos, matemáticos y científicos")]
    out.append(P("Esta sección sigue la secuencia referencia científica, principio físico, formulación, hipótesis, método numérico, implementación conceptual, contraste, resultado y dominio de validez. Las ecuaciones se numeran y las variables se definen en el texto y en el Anexo A. Todas las magnitudes se expresan en unidades SI."))

    out.append(H2("3.1 Álgebra, transformadas Clarke/Park y potencia"))
    out += [
        P("El control vectorial requiere una representación de las magnitudes trifásicas en un marco de dos ejes. ControlCore utiliza la transformada de Clarke de amplitud invariante y la rotación de Park. Para un conjunto equilibrado (i<sub>a</sub>+i<sub>b</sub>+i<sub>c</sub>=0), la componente de secuencia cero se elimina y la transformada se escribe:"),
        EQ("i<sub>α</sub> = (2i<sub>a</sub> − i<sub>b</sub> − i<sub>c</sub>)/3,   i<sub>β</sub> = (i<sub>b</sub> − i<sub>c</sub>)/√3", 1),
        EQ("i<sub>d</sub> = i<sub>α</sub>cos θ + i<sub>β</sub>sin θ,   i<sub>q</sub> = −i<sub>α</sub>sin θ + i<sub>β</sub>cos θ", 2),
        P("La transformada conserva la amplitud de fase: para un conjunto equilibrado se cumple la identidad de potencia"),
        EQ("i<sub>a</sub><super>2</super>+i<sub>b</sub><super>2</super>+i<sub>c</sub><super>2</super> = (3/2)(i<sub>d</sub><super>2</super>+i<sub>q</sub><super>2</super>),   p = (3/2)(v<sub>d</sub>i<sub>d</sub>+v<sub>q</sub>i<sub>q</sub>)", 3),
        P("La identidad (3) obliga a utilizar el factor 3/2 en la potencia, el par y las pérdidas de cobre. Su omisión subestima un tercio de la pérdida. La verificación IVV-01-01 encontró error relativo nulo en aritmética de 50 dígitos. La referencia es Kirtley, Class Notes 9, ecuaciones (13)–(20), y Class Notes 10, §3.1 " + c(1) + ". La hipótesis es un conjunto trifásico equilibrado; con secuencia cero la transformada debe ampliarse."),
    ]

    out.append(H2("3.2 Circuitos, electrónica de potencia y conversión"))
    out += [
        P("El modelo eléctrico de una máquina de continua en el marco del inducido se escribe"),
        EQ("L di/dt = v − R i − K<sub>e</sub>φω,   T<sub>e</sub> = K<sub>t</sub>φi", 4),
        P("donde v es la tensión de inducido, i la corriente, R y L la resistencia e inductancia, φ el flujo de campo, ω la velocidad mecánica y K<sub>e</sub>, K<sub>t</sub> las constantes de fem y par. En SI, para una máquina ideal, K<sub>e</sub>=K<sub>t</sub>; la igualdad se comprueba por el balance de potencia. La forma (4) y la corrección térmica de R son la base del modelo DC " + c(1) + "."),
        P("La etapa de conversión se describe con balances de potencia y tensiones medias. Para un rectificador trifásico de onda completa, la tensión media ideal es"),
        EQ("V<sub>dc</sub> = 3√3 V<sub>pk</sub>/π", 5),
        P("Para un enlace DC con capacidad C, ESR y carga i<sub>L</sub>:"),
        EQ("C dV<sub>c</sub>/dt = i<sub>in</sub> − i<sub>L</sub> − i<sub>bleed</sub>,   V<sub>t</sub> = V<sub>c</sub> + ESR·i<sub>c</sub>", 6),
        P("En un convertidor buck en conducción continua, la tensión de salida promediada satisface V<sub>o</sub>=DV<sub>in</sub>; en boost, V<sub>o</sub>=V<sub>in</sub>/(1−D). El puente H permite cuatro cuadrantes y su tensión diferencial media es"),
        EQ("V<sub>out</sub> = (2D−1)V<sub>bus</sub>", 7),
        P("El inversor trifásico con modulación vectorial tiene un límite lineal de fase pico V<sub>bus</sub>/√3, equivalente a un índice de modulación 2/√3. Esta relación es la que obliga a que el límite del lazo dq y el límite SVM sean el mismo; su desalineación fue objeto de la verificación IVV-13-02 y de la corrección RMC-R02. Las referencias son Perreault, lecciones 5–8, 15–17, 20 y 23 " + c(2) + ", y Erickson–Maksimović " + c(6) + "."),
        P("Hipótesis: componentes ideales en el modelo promediado, conmutación suficientemente rápida frente a la dinámica de interés y ausencia de saturación magnética. El modelo explícito resuelve conmutación y dead time, pero no sustituye la caracterización de un semiconductor real. El contraste con ngspice 47 se realizó en IVV-03 y IVV-07."),
    ]

    out.append(H2("3.3 Dinámica mecánica, inercia y cargas"))
    out += [
        P("El eje mecánico se representa con una inercia equivalente y un par resistente. La ecuación fundamental es"),
        EQ("J<sub>eq</sub> dω/dt = T<sub>e</sub> − T<sub>carga</sub> − Bω − T<sub>seca</sub>tanh(ω/ε),   dθ/dt = ω", 8),
        P("La inercia reflejada de una carga a través de una relación r=ω<sub>motor</sub>/ω<sub>carga</sub> es"),
        EQ("J<sub>eq</sub> = J<sub>rotor</sub> + J<sub>carga</sub>/r<super>2</super>", 9),
        P("Las leyes de carga implementadas incluyen par constante, lineal con la velocidad, cuadrático y dependiente de la posición. La fricción seca se regulariza con tanh(ω/ε); ε es un parámetro numérico, no una afirmación de stiction exacta. La convención de lado —carga referida al motor— se fijó en RMC-R21. La referencia mecánica es Lynch–Park, §8.9.1 y §5.2 " + c(4) + ". La verificación IVV-04-01 comprobó la igualdad de la inercia reflejada; IVV-04-03 comparó la fricción con el equilibrio analítico."),
    ]

    out.append(H2("3.4 Modelo térmico y pérdidas"))
    out += [
        P("La red térmica agrupada de n nodos se escribe"),
        EQ("C<sub>i</sub> dT<sub>i</sub>/dt = P<sub>i</sub> + Σ<sub>j</sub>G<sub>ij</sub>(T<sub>j</sub>−T<sub>i</sub>) + G<sub>amb,i</sub>(T<sub>amb</sub>−T<sub>i</sub>)", 10),
        P("con capacidades C<sub>i</sub> positivas, conductancias simétricas y temperatura ambiente T<sub>amb</sub>. Las pérdidas se agrupan en cobre, hierro y mecánicas:"),
        EQBLOCK([
            "P<sub>Cu,DC</sub> = R i<super>2</super> + R<sub>f</sub>i<sub>f</sub><super>2</super>",
            "P<sub>Cu,3φ</sub> = (3/2)[R<sub>s</sub>(i<sub>d</sub><super>2</super>+i<sub>q</sub><super>2</super>) + R<sub>r</sub>(i<sub>dr</sub><super>2</super>+i<sub>qr</sub><super>2</super>)]",
            "P<sub>Fe</sub> = h|ω<sub>e</sub>| + eω<sub>e</sub><super>2</super>,   P<sub>mec</sub> = cω<super>2</super>",
        ], 11),
        P("El factor 3/2 de la ecuación (11) corresponde a la transformada de Park de amplitud invariante y se aplica a las pérdidas trifásicas en dq. En una máquina DC se usa P<sub>Cu</sub>=Ri<super>2</super> más R<sub>f</sub>i<sub>f</sub><super>2</super>; en magnitudes de fase se usa ΣR i<sub>k</sub><super>2</super>. No se aplica el factor 3/2 a la rama de campo ni a una máquina DC. El equilibrio de un nodo con pérdida constante P y conductancia al ambiente G es ΔT=P/G. La verificación IVV-04-04 reprodujo el equilibrio de dos nodos con error relativo 3,5×10<super>-6</super>. Los coeficientes térmicos son parámetros agrupados a identificar; no se declaran valores de fabricante. La base termodinámica es DOE-HDBK-1012, vol. 2, ecuación (2-6) " + c(19) + ", y la pérdida de cobre se contrasta con Perreault, lección 16 " + c(2) + "."),
        P("Hipótesis: parámetros concentrados, conductancias constantes en el dominio y pérdidas no negativas. No se modela refrigeración por flujo, dependencia de la temperatura de las pérdidas de hierro ni acoplamiento electromagnético detallado. El modelo es adecuado para protección térmica y dimensionamiento, no para un estudio térmico experimental."),
    ]

    out.append(H2("3.5 Siete familias y 16 variantes de máquinas"))
    out += [
        P("La biblioteca B7 implementa siete familias electromagnéticas y 16 variantes: DC (PMDC, excitación independiente, shunt y serie), BLDC trapezoidal, PMSM (SPM e IPM), inducción (jaula y rotor bobinado), síncrona (saliente y cilíndrica), paso a paso (imán permanente, reluctancia variable e híbrido) y SRM (mapa analítico y tabulado). Cada familia comparte el contrato de modelo físico, la mecánica y la red térmica, pero conserva sus ecuaciones y variables de estado."),
    ]
    out += TBL([
        ["Familia", "Variantes", "Comparador ejecutado", "Magnitud contrastada", "Independencia"],
        ["DC", "PMDC, independiente, shunt, serie", "FamilyRuntime + ecuación de régimen", "i, ω a 600 rpm", "N2/I1/M1"],
        ["BLDC", "Trapezoidal", "FamilyRuntime + referencia de velocidad", "ω, par", "N2/I1/M1"],
        ["PMSM", "SPM, IPM", "FamilyRuntime + ecuación dq", "i<sub>q</sub>, tensión", "N2/I1/M1"],
        ["Inducción", "Jaula, bobinado", "FamilyRuntime + V/f", "ω", "N2/I1/M1"],
        ["Síncrona", "Saliente, cilíndrica", "FamilyRuntime + V<sub>f</sub>/R<sub>f</sub>", "i<sub>f</sub>", "N2/I1/M1"],
        ["Paso a paso", "PM, VR, híbrido", "FamilyRuntime + cinemática", "media y posición", "N2/I1/M1"],
        ["SRM", "Analítico, tabulado", "FamilyRuntime + referencia", "ω", "N2/I1/M1"],
    ], [45, 95, 140, 90, 70], "Tabla 1. Familias, variantes y comparadores efectivamente ejecutados.", font=6.3)
    out += [
        P("En CC-IVV-01–20, motulator 0.30.0 y OpenModelica no se ejecutaron como comparadores; en CC-IVV-21 motulator se ejecutó en cinco contrastes de PMSM e inducción mediante sus funciones magnéticas. OpenModelica no se ejecutó en ninguna campaña. No se atribuye a motulator un accionamiento, controlador o convertidor completo. La Tabla 2 fija las convenciones de signo, referencia y unidades."),
    ]
    out += TBL([
        ["Convención", "Regla"],
        ["Par electromagnético", "T<sub>e</sub> positivo en el sentido de ω positiva; la carga resistente se opone."],
        ["Ángulo eléctrico", "θ<sub>e</sub> = pθ<sub>m</sub>; Park de amplitud invariante; potencia con factor 3/2."],
        ["Lado de carga", "T<sub>carga</sub> referida al motor; el par externo se declara en el eje motor."],
        ["Unidades", "SI: A, V, Wb, H, Ω, N·m, rad/s, rad, K, W, J."],
        ["Notación", "Minúscula para magnitudes instantáneas; mayúscula para límites y constantes; subíndices d/q y α/β."],
        ["Temperatura", "K en ecuaciones; °C en la interfaz cuando se indica."],
    ], [110, 330], "Tabla 2. Convenciones de signo, referencia, unidades y notación.", font=6.8)
    out += [
        P("Las ecuaciones de cada familia se presentan a continuación. La notación completa está en el Anexo A. Todas las formas conservan el factor 3/2 de Park de amplitud invariante cuando corresponde."),
        H3("3.5.1 Máquina DC"),
        EQ("L di/dt = v − Ri − K<sub>e</sub>φω,   T<sub>e</sub> = K<sub>t</sub>φi,   L<sub>f</sub>di<sub>f</sub>/dt = v<sub>f</sub> − R<sub>f</sub>i<sub>f</sub>", 12),
        P("En PM, φ=1. En excitación independiente y shunt, φ depende de i<sub>f</sub> con saturación i/√(1+(i/i<sub>sat</sub>)<super>2</super>). En serie, el campo comparte la corriente de armadura y R<sub>a</sub>+R<sub>s</sub>, L<sub>a</sub>+L<sub>s</sub>. La verificación IVV-05-01 comparó la corriente de régimen con (T<sub>carga</sub>+Bω)/K<sub>t</sub> y obtuvo un margen normalizado de 1,1×10<super>-5</super>."),
        H3("3.5.2 BLDC trapezoidal"),
        EQ("di<sub>k</sub>/dt = (v<sub>k</sub> − v<sub>n</sub> − Ri<sub>k</sub> − e<sub>k</sub>)/L<sub>eff</sub>,   v<sub>n</sub> = (Σv<sub>k</sub> − Σe<sub>k</sub>)/3,   T<sub>e</sub> = K<sub>t</sub>Σf<sub>k</sub>i<sub>k</sub>", 13),
        P("La FEM trapezoidal tiene mesetas de 120° eléctricos y transiciones de 60°; la secuencia cero se elimina y L<sub>eff</sub>=L−M. La conmutación de seis pasos pertenece al controlador, no al modelo. La verificación IVV-05-02 midió el seguimiento de velocidad a 600 rpm (margen 0,270) y IVV-08-02 contrastó la fundamental de six-step con 2V<sub>bus</sub>/π."),
        H3("3.5.3 PMSM"),
        EQ("v<sub>d</sub> = Ri<sub>d</sub> + L<sub>d</sub>di<sub>d</sub>/dt − ω<sub>e</sub>L<sub>q</sub>i<sub>q</sub>,   v<sub>q</sub> = Ri<sub>q</sub> + L<sub>q</sub>di<sub>q</sub>/dt + ω<sub>e</sub>(L<sub>d</sub>i<sub>d</sub>+λ)", 14),
        EQ("T<sub>e</sub> = (3/2)p[λi<sub>q</sub> + (L<sub>d</sub>−L<sub>q</sub>)i<sub>d</sub>i<sub>q</sub>]", 15),
        P("SPM exige L<sub>d</sub>=L<sub>q</sub>; IPM conserva el par de reluctancia con L<sub>q</sub>>L<sub>d</sub>. λ se corrige por temperatura cuando el modelo lo declara. La verificación IVV-05-03 contrastó i<sub>q</sub> con el par de fricción a 300 rpm (margen 0,038)."),
        H3("3.5.4 Inducción"),
        EQ("dψ<sub>ds</sub>/dt = v<sub>ds</sub> − R<sub>s</sub>i<sub>ds</sub> + ω<sub>s</sub>ψ<sub>qs</sub>,   dψ<sub>qs</sub>/dt = v<sub>qs</sub> − R<sub>s</sub>i<sub>qs</sub> − ω<sub>s</sub>ψ<sub>ds</sub>", 16),
        EQ("dψ<sub>dr</sub>/dt = v<sub>dr</sub> − R<sub>r</sub>i<sub>dr</sub> + (ω<sub>s</sub>−ω<sub>e</sub>)ψ<sub>qr</sub>,   dψ<sub>qr</sub>/dt = v<sub>qr</sub> − R<sub>r</sub>i<sub>qr</sub> − (ω<sub>s</sub>−ω<sub>e</sub>)ψ<sub>dr</sub>", 17),
        EQ("T<sub>e</sub> = (3/2)p(ψ<sub>dr</sub>i<sub>qr</sub> − ψ<sub>qr</sub>i<sub>dr</sub>)", 18),
        P("El rotor se refiere al estator y las corrientes se obtienen de la matriz flujo-corriente. La verificación IVV-05-04 comparó el seguimiento V/f a 500 rpm (margen 0,160)."),
        H3("3.5.5 Síncrona de rotor excitado"),
        EQ("ψ<sub>d</sub> = L<sub>d</sub>i<sub>d</sub> + L<sub>md</sub>i<sub>f</sub>,   ψ<sub>q</sub> = L<sub>q</sub>i<sub>q</sub>,   ψ<sub>f</sub> = (3/2)L<sub>md</sub>i<sub>d</sub> + L<sub>f</sub>i<sub>f</sub>", 19),
        EQ("T<sub>e</sub> = (3/2)p(ψ<sub>d</sub>i<sub>q</sub> − ψ<sub>q</sub>i<sub>d</sub>)", 20),
        P("El marco es el del rotor, θ<sub>r</sub>=pθ<sub>m</sub>, y ω<sub>e</sub>=pω<sub>m</sub>. No se modelan devanados amortiguadores; por ello no se declara arranque asíncrono autónomo. IVV-05-05 verificó la corriente de campo 1,001 A frente a V<sub>f</sub>/R<sub>f</sub>=1,0 A (margen 0,0546)."),
        H3("3.5.6 Motor paso a paso"),
        EQ("L<sub>k</sub> = L<sub>0</sub> + L<sub>1</sub>cos(θ<sub>e</sub>−δ<sub>k</sub>),   ψ<sub>k</sub> = L<sub>k</sub>i<sub>k</sub> + ψ<sub>m</sub>cos(θ<sub>e</sub>−δ<sub>k</sub>)", 21),
        EQ("di<sub>k</sub>/dt = (v<sub>k</sub> − Ri<sub>k</sub> − i<sub>k</sub>(dL<sub>k</sub>/dθ)ω − (dψ<sub>m</sub>/dθ)ω)/L<sub>k</sub>", 22),
        EQ("T<sub>e</sub> = Σ[0,5i<sub>k</sub><super>2</super>dL<sub>k</sub>/dθ + i<sub>k</sub>dψ<sub>m</sub>/dθ] − T<sub>det</sub>sin(N<sub>r</sub>θ)", 23),
        P("El modelo es gobernado por tensión y no impone la secuencia de pasos. La variante VR anula ψ<sub>m</sub> y T<sub>det</sub>; la híbrida combina imán y reluctancia. La revalidación CC-IVV-20 demostró que la media de régimen de 60 rpm es correcta y que el rizado instantáneo de la variante híbrida es una dinámica de conmutación, no una pérdida de movimiento."),
        H3("3.5.7 SRM"),
        EQ("ψ = L(θ)i<sub>sat</sub>tanh(i/i<sub>sat</sub>),   L(θ) = L<sub>min</sub> + (L<sub>max</sub>−L<sub>min</sub>)(1+cos(N<sub>r</sub>θ))/2", 24),
        EQ("W′(i,θ) = ∫<sub>0</sub><super>i</super>ψ(i′,θ)di′,   T<sub>e</sub> = ∂W′/∂θ", 25),
        P("El mapa analítico usa log cosh estable; el tabulado interpola bilinealmente y calcula derivadas y coenergía numéricas. La variante tabulada exige rejilla de corriente creciente, contiene el cero y rechaza corrientes fuera de dominio. IVV-02-03: coenergía y par frente a mpmath; margen máximo 2,7×10<super>-9</super>."),
    ]
    return out

def foundations2() -> list:
    out = [H2("3.6 Modulación, PWM y conmutación")]
    out += [
        P("La modulación convierte una referencia de tensión en tiempos de encendido. En SPWM, la fundamental de fase pico es"),
        EQ("V<sub>1</sub> = m V<sub>bus</sub>/2,   m = 2V<sub>1</sub>/V<sub>bus</sub>", 26),
        P("En SPWM el rango lineal es 0 ≤ m ≤ 1; en SVPWM con inyección de secuencia cero se extiende hasta m ≤ 2/√3. ControlCore define m como tensión de fase pico dividida por V<sub>bus</sub>/2 y fija k<sub>SVM</sub>=2/√3; el límite físico de fase pico es V<sub>bus</sub>/√3. En six-step, la fundamental es 2V<sub>bus</sub>/π. La modulación vectorial reparte el vector en dos vectores activos y uno nulo. El tiempo muerto introduce un error medio"),
        EQ("ΔV<sub>dead</sub> = V<sub>bus</sub>t<sub>dead</sub>f<sub>sw</sub>", 27),
        P("La verificación IVV-08-01 contrastó SPWM con m=0,8 (fundamental 9,605 V frente a 9,600 V; margen 0,0090), IVV-08-02 six-step (15,2789 V frente a 15,2789 V; margen 2,2×10<super>-7</super>) y IVV-08-04 el error de dead time (11,52 V frente a 11,52 V). En el puente H, IVV-03-04 contrastó la tensión diferencial media (14,4477 V frente a 14,4 V; margen 0,0582)."),
        P("Hipótesis: portadora triangular, muestreo síncrono, conmutación ideal y ausencia de sobremodulación. El modelo promediado no reproduce rizado; el modelo explícito sí, con un coste de paso menor. La verificación con ngspice usa dispositivos ideales; no sustituye la caracterización de un semiconductor."),
    ]

    out.append(H2("3.7 Integración numérica, discretización y convergencia"))
    out += [
        P("El núcleo utiliza tiempo entero en nanosegundos, paso fijo y RK4 para las ecuaciones diferenciales. Para y′=f(t,y):"),
        EQ("k<sub>1</sub>=f(t<sub>n</sub>,y<sub>n</sub>),   k<sub>2</sub>=f(t<sub>n</sub>+h/2,y<sub>n</sub>+hk<sub>1</sub>/2)", 28),
        EQ("k<sub>3</sub>=f(t<sub>n</sub>+h/2,y<sub>n</sub>+hk<sub>2</sub>/2),   k<sub>4</sub>=f(t<sub>n</sub>+h,y<sub>n</sub>+hk<sub>3</sub>)", 29),
        EQ("y<sub>n+1</sub> = y<sub>n</sub> + (h/6)(k<sub>1</sub>+2k<sub>2</sub>+2k<sub>3</sub>+k<sub>4</sub>)", 30),
        P("El error global de RK4 es O(h<super>4</super>) para EDO suaves. La verificación IVV-02-01 midió un orden observado de 4,060, 4,030 y 4,015 para pasos 0,1, 0,05 y 0,025, y un error de 7,56×10<super>-11</super> en h=0,0125. La referencia es Driscoll–Braun, definición 6.4.2 y ecuación (6.4.14) " + c(5) + "."),
        P("Los sistemas conmutados, con eventos o con discontinuidades no se validan con la clase de EDO suave: usan la clase TP-C, con tres niveles de refinamiento y banda de 5 % en régimen, 10 % NRMS en transitorio y 0,5 % en balance energético. No se acepta un único paso como evidencia de convergencia."),
    ]

    out.append(H2("3.8 Regulación PI/PID, sintonización y anti-windup"))
    out += [
        P("El lazo de velocidad utiliza un PI con anti-windup por recálculo. La ley continua es"),
        EQ("u(t) = K<sub>p</sub>e(t) + K<sub>i</sub>∫e(τ)dτ,   e = r − y", 31),
        P("Con saturación u<sub>sat</sub>=sat(u), la corrección de seguimiento es"),
        EQ("I<sub>k+1</sub> = I<sub>k</sub> + K<sub>i</sub>e<sub>k</sub>Δt + (u<sub>sat,k</sub>−u<sub>k</sub>)Δt/T<sub>t</sub>", 32),
        P("donde T<sub>t</sub> es el tiempo de seguimiento. La verificación IVV-10-01 reprodujo los márgenes del lazo B14 con bus de 24 V: margen de fase 61,617° y margen de ganancia 11,310 dB, con error 0,017° y 0,010 dB frente a los valores de referencia. IVV-10-02 evaluó la matriz de lazo cerrado PI+planta+retardo discretizada por ZOH a 1 ms; el radio espectral 1,00000000001 corresponde al polo z=1 del integrador más redondeo de doble precisión, por lo que la estabilidad es marginal en el integrador y no se declara asintótica e IVV-10-04 midió sobreimpulso 5,77 % y asentamiento 0,093 s."),
        P("La sintonización se contrastó con IMC y Ziegler–Nichols independientes; los algoritmos producen ganancias distinguibles. El anti-windup se contrastó con una planta de segundo orden: el sobreimpulso fue 1,042 con corrección y 3,651 sin ella. La referencia de control es Åström–Murray " + c(3) + ", §5.3, §10.3 y §11.3–11.5."),
    ]

    out.append(H2("3.9 Control vectorial, FOC y desacoplo"))
    out += [
        P("El control vectorial lleva las corrientes al marco dq y regula i<sub>d</sub> e i<sub>q</sub> con PI. Para PMSM, el desacoplo alimenta las tensiones"),
        EQ("v<sub>d</sub><super>*</super> = PI<sub>d</sub>(i<sub>d</sub><super>*</super>−i<sub>d</sub>) − ω<sub>e</sub>L<sub>q</sub>i<sub>q</sub>", 33),
        EQ("v<sub>q</sub><super>*</super> = PI<sub>q</sub>(i<sub>q</sub><super>*</super>−i<sub>q</sub>) + ω<sub>e</sub>(L<sub>d</sub>i<sub>d</sub>+λ)", 34),
        P("El límite vectorial se aplica al módulo √(v<sub>d</sub><super>2</super>+v<sub>q</sub><super>2</super>) y debe coincidir con la capacidad lineal SVM. La verificación IVV-13-02 comprobó el límite dinámico; IVV-11-01 contrastó i<sub>q</sub> con el par de fricción a 600 rpm (margen 0,283); IVV-11-04 encontró i<sub>d</sub>≈0 en SPM. La referencia es Kirtley, Class Notes 7, §3.2 y ecuaciones (2)–(19) " + c(1) + "."),
    ]

    out.append(H2("3.10 MTPA y optimización restringida"))
    out += [
        P("Para IPM, el MTPA minimiza la corriente para un par dado. La condición de optimalidad conduce a"),
        EQ("i<sub>d</sub><super>*</super> = λ/(2(L<sub>q</sub>−L<sub>d</sub>)) − √(λ<super>2</super>/(4(L<sub>q</sub>−L<sub>d</sub>)<super>2</super>) + i<sub>q</sub><super>2</super>)", 35),
        P("El punto debe satisfacer las restricciones de corriente y tensión:"),
        EQ("i<sub>d</sub><super>2</super>+i<sub>q</sub><super>2</super> ≤ I<sub>max</sub><super>2</super>,   v<sub>d</sub><super>2</super>+v<sub>q</sub><super>2</super> ≤ (V<sub>bus</sub>/√3)<super>2</super>", 36),
        P("IVV-09-02 comprobó el MTPA y el círculo de corriente; IVV-12-01 contrastó la fórmula con SLSQP (error relativo 2,77×10<super>-7</super>); IVV-12-02 resolvió la asignación con restricciones y IVV-12-03 la frontera de debilitamiento a 1400 rpm. La optimización se apoya en Nocedal–Wright " + c(11) + " y en el álgebra numérica de Golub–Van Loan " + c(12) + "."),
    ]

    out.append(H2("3.11 Estabilidad y robustez"))
    out += [
        P("La estabilidad se evalúa con márgenes de fase y ganancia, radio espectral discreto, respuesta temporal y sensibilidad paramétrica. El margen normalizado de una magnitud es"),
        EQ("m = |x−r|/(a<sub>tol</sub>+r<sub>tol</sub>|r|),   conforme si m ≤ 1", 37),
        P("La campaña utilizó m para comparar magnitudes heterogéneas sin tolerancias relativas cerca de cero. El máximo corregido es 0,583; el máximo original de 1,383 se conserva en el registro de la NC-B de IVV-05-06. La robustez se contrastó con un barrido ±20 % de R, L y J: el mínimo margen de fase fue 48,788° y el de ganancia 7,610 dB, por encima de los umbrales de referencia 45° y 6 dB. La Monte Carlo de 300 muestras dio p05 de 51,686° y 8,301 dB. La referencia es Åström–Murray §10.3 " + c(3) + "."),
    ]

    out.append(H2("3.12 Observadores y estimación de estados"))
    out += [
        P("El observador de fem en el marco αβ estima el vector de fem y de él extrae ángulo y velocidad mediante un PLL. Para el modelo v=Ri+Ldi/dt+e, con e=ωλ[−sin θ, cos θ], la dinámica del observador es"),
        EQ("L dî/dt = v − Rî − ê + Lk<sub>i</sub>(i−î)<br/>dê/dt = ω̂Jê + k<sub>e</sub>(i−î),   J = [0 −1; 1 0]", 38),
        P("El PLL normaliza el vector de fem y aplica"),
        EQ("ω̂<sub>k+1</sub> = ω̂<sub>k</sub> + k<sub>i</sub>e<sub>θ</sub>Δt,   θ̂<sub>k+1</sub> = θ̂<sub>k</sub> + (ω̂<sub>k</sub> + k<sub>p</sub>e<sub>θ</sub>)Δt<br/>e<sub>θ</sub> = (−ê<sub>α</sub>cos θ̂ − ê<sub>β</sub>sin θ̂)/|ê|", 39),
        P("Con e=ωλ[−sin θ, cos θ], el error e<sub>θ</sub> se anula cuando θ̂=θ; la implementación usa una forma compleja backward-Euler con acoplamiento de velocidad y corrige θ̂−π cuando la velocidad es negativa. La sonda aislada CC-IVV-20 alimentó el observador con un PMSM sintético a 62,832 rad/s. El error máximo de ángulo fue 0,0087 rad y el de velocidad 0,4895 rad/s (0,78 %), con 29.999/29.999 muestras válidas. La estimación no sustituye la realimentación física; el observador declara invalidez en standstill y no se autoriza sensorless sin condiciones."),
    ]

    out.append(H2("3.13 Protecciones, restricciones físicas y estados operativos"))
    out += [
        P("Las protecciones se evalúan en una tarea determinista de 1 ms, con prioridad absoluta sobre el control. Cada protección combina umbral, temporizador e histéresis:"),
        EQ("disparo si |x| ≥ X<sub>umbral</sub> durante t ≥ t<sub>conf</sub>;   rearme si |x| ≤ X<sub>umbral</sub>(1−h)", 40),
        P("La máquina de estados BOOT–SELF_TEST–DISABLED–READY–ENABLED–RUNNING–STOPPING–FAULT–RECOVERY impide la reanudación automática. La parada se confirma por velocidad y realimentación válida; sin ella, la parada no se declara confirmada. Las protecciones cubren sobrecorriente, sobretensión, subtensión, térmica, bloqueo, pérdida de carga, aceleración, inversión, realimentación, sensores, alimentación y falla interna. La verificación ejecutó 23 casos y 359 comprobaciones de protección, 12 casos y 133 comprobaciones de estados, 272 comprobaciones de escenarios de falla, 13 casos y 484 comprobaciones de firmware y 6 casos y 49 comprobaciones de robustez."),
        P("Estas funciones son protección de proceso, no funciones de seguridad certificadas. No se declara PL/SIL ni conformidad IEC 61508/ISO 13849. La validación física y el análisis de riesgos de una instalación concreta siguen siendo necesarios."),
    ]

    out.append(H2("3.14 Dimensionamiento, multieje y aplicaciones"))
    out += [
        P("El dimensionamiento transforma una carga y un ciclo de trabajo en par, potencia, inercia, aceleración, energía de frenado y elevación térmica. Para una transmisión ideal:"),
        EQ("T<sub>motor</sub> = T<sub>carga</sub>/(rη) en motorización,   T<sub>motor</sub> = T<sub>carga</sub>η/r en regeneración", 41),
        EQ("P = Tω,   T<sub>rms</sub> = √(ΣT<sub>i</sub><super>2</super>Δt<sub>i</sub>/ΣΔt<sub>i</sub>)", 42),
        P("La incertidumbre se propaga con la ley de propagación de GUM:"),
        EQ("u<sub>c</sub><super>2</super> = Σ<sub>i</sub>(∂f/∂x<sub>i</sub>)<super>2</super>u<sub>i</sub><super>2</super> + 2Σ<sub>i&lt;j</sub>(∂f/∂x<sub>i</sub>)(∂f/∂x<sub>j</sub>)u<sub>ij</sub>", 43),
        P("con u<sub>i</sub><super>2</super>=u<super>2</super>(x<sub>i</sub>), u<sub>ij</sub>=u(x<sub>i</sub>,x<sub>j</sub>), Σ<sub>i</sub> de 1 a n y Σ<sub>i&lt;j</sub> sobre i=1,…,n−1 y j=i+1,…,n. Así cada covarianza se cuenta una sola vez."),
        P("La verificación IVV-17-01 calculó un par de 2,724 N·m y una potencia de 327,15 W para un transportador de 100 kg; IVV-17-05 propagó tres incertidumbres independientes y obtuvo u<sub>c</sub>=0,02291. Las ocho aplicaciones (transportador, bomba, ventilador, compresor, elevación, posicionamiento, bobinado y multieje) se evaluaron con leyes de carga deterministas. El multieje usa referencias offset+ratio·master y parada de grupo ante falla."),
        P("Las referencias son Lynch–Park §9.2.2 para perfiles y engranajes " + c(4) + ", JCGM 100 §5.1.2 y §5.2.2 para incertidumbre " + c(14) + ", y DOE para bombas, ventiladores y compresores " + c(19) + "."),
    ]

    out.append(H2("3.15 Arquitectura de control, supervisión y diagnóstico"))
    out += [
        P("La cadena de control se organiza en capas: referencia y perfil; lazo de velocidad; lazo de corriente o conmutación; modulación; etapa de potencia; máquina; sensores; protecciones; estados; diagnóstico; comunicaciones; persistencia. Cada capa expone un contrato y no invade la responsabilidad de la siguiente. La supervisión y el diagnóstico son pasivos: no crean comandos ni anulan protecciones. La persistencia es incremental y append-only para eventos y auditoría; el controlador conserva autonomía si PostgreSQL no está disponible."),
        P("El determinismo se garantiza con tiempo entero, paso fijo, orden de eventos y tareas, y semilla. La captura de estado y los hashes SHA-256 permiten reproducir una ejecución. La verificación IVV-18-01 comparó dos ejecuciones idénticas y obtuvo el mismo hash; IVV-18-05 verificó 73 archivos de manifiesto sin discrepancias."),
    ]

    out.append(H2("3.16 Dominio de validez y límites de los modelos"))
    out += [
        P("Los modelos son adecuados para control, protección, dimensionamiento y análisis de tendencias dentro de los dominios declarados. No incluyen saturación magnética de PM/BLDC/PMSM/inducción, efecto piel, saturación de fuga, devanados amortiguadores, pérdidas de hierro que realimenten las ecuaciones eléctricas, refrigeración por flujo ni mapas de fabricante. La fricción seca está regularizada; no se declara stiction exacta. Los parámetros son virtuales o de referencia, no datos de fabricante."),
        P("En consecuencia, las conclusiones son condicionales a los parámetros y al dominio. La validación experimental, la identificación de parámetros y la caracterización térmica/EMC son pasos separados. El Anexo F y la sección 14 detallan las limitaciones."),
    ]
    return out

# ---------------------------------------------------------------------------
# Evidence loaders and figures
# ---------------------------------------------------------------------------
DOCS_IVV = ROOT / "docs" / "05-validacion" / "ivv"
VAL_IVV = ROOT / "validation" / "ivv"

def load_inventory():
    text = (DOCS_IVV / "CC-IVV-00-INVENTARIO.md").read_text(encoding="utf-8")
    rows = []
    for line in text.splitlines():
        if re.match(r"^\| [A-Z]{2,3}-\d{2} \|", line):
            cells = [x.strip() for x in line.strip().strip("|").split("|")]
            if len(cells) >= 8:
                cells = [x.replace("`", "") for x in cells]
                rows.append({"id": cells[0], "capability": cells[1],
                             "implementation": cells[2], "evidence": cells[4],
                             "row": cells[5], "comparator": cells[6], "wave": cells[7]})
    return rows

def load_results():
    recs = {}
    for path in sorted(VAL_IVV.glob("CC-IVV-*/resultados.json")):
        for r in json.loads(path.read_text(encoding="utf-8"))["results"]:
            recs.setdefault(r["experiment"], r)
    plan = (DOCS_IVV / "CC-IVV-00-PLAN.md").read_text(encoding="utf-8")
    ids = re.findall(r"^\| (IVV-\d{2}-\d{2}) \|", plan, re.M)
    return ids, recs

def evidence_class(e: str, r: dict) -> str:
    tool = r.get("comparator", {}).get("tool", "")
    if e == "IVV-11-05":
        tool = "sonda C++ aislada"
    tl = tool.lower()
    if e.startswith("IVV-19"):
        return "Auditoría"
    if any(x in tl for x in ("mpmath", "scipy", "python-control", "ngspice", "octave", "openssl")):
        return "Contraste externo de formulación"
    if any(x in tl for x in ("suite", "pytest", "vitest", "familyruntime", "sonda")):
        return "Prueba funcional / sonda"
    if any(x in tl for x in ("analítica", "analítico", "referencia", "ecuación", "balance", "cinemática", "gum", "rss", "ley de", "serie de fourier", "elipse", "constante")):
        return "Control analítico"
    return "Control numérico / invariante"

def metric_summary(r: dict) -> str:
    m = r.get("metrics", {})
    if "E" in m and isinstance(m["E"], (int, float)):
        return f"m = {m['E']:.3g}"
    if "phase_margin_deg" in m:
        return f"PM {m['phase_margin_deg']:.3f}°; GM {m.get('gain_margin_db', 0):.3f} dB"
    if "mean_rpm" in m:
        return f"media {m['mean_rpm']:.3f} rpm"
    if "speed_rpm" in m:
        return f"velocidad {m['speed_rpm']:.3f} rpm"
    if "rel_error" in m and isinstance(m["rel_error"], (int, float)):
        return f"error rel. {m['rel_error']:.3g}"
    if "nrmse" in m and isinstance(m["nrmse"], (int, float)):
        return f"NRMSE {m['nrmse']:.3g}"
    if "max_torque_E" in m:
        return f"m par {m['max_torque_E']:.3g}"
    if "errors" in m and "orders" in m:
        return f"error final {m['errors'][-1]:.2e}; orden {m['orders'][-1]:.3f}"
    if "variants" in m:
        return f"{m.get('conforming', '?')}/{m['variants']} variantes"
    if "runs" in m:
        return "; ".join(x.get("summary", "") for x in m["runs"])[:90]
    if "summary" in m:
        return str(m["summary"])[:90]
    if "loads_nm" in m:
        return "8 leyes de carga"
    if "torques" in m:
        return "4 leyes de carga"
    if "power_signs" in m:
        return "Q1–Q4"
    if "probe" in m:
        return "sonda C++ válida"
    if "identity_rel_error" in m:
        return "errores 0; 0"
    if "max_wrap_error_rad" in m:
        return f"error {m['max_wrap_error_rad']:.2e}"
    if "distance_rel_error" in m:
        return f"error {m['distance_rel_error']:.2e}"
    if "match_openssl" in m:
        return "hash idéntico" if m["match_openssl"] else "hash distinto"
    if "initial_energy_j" in m and "relative_residual" in m:
        return f"residual {m['relative_residual']:.2e}"
    if "final_energy_j" in m:
        return f"energía final {m['final_energy_j']:.2e} J"
    if "overshoot_antiwindup" in m:
        return f"sobreimpulso {m['overshoot_antiwindup']:.3f} vs {m['overshoot_no_antiwindup']:.3f}"
    if "pm_nominal" in m:
        return f"PM {m['pm_nominal']:.3f}°; GM {m['gm_nominal']:.3f} dB"
    if "pm_p05" in m:
        return f"p05 PM {m['pm_p05']:.3f}°; GM {m['gm_p05']:.3f} dB"
    if "id" in m and "iq" in m and "violation" in m:
        return f"id {m['id']:.3f}; iq {m['iq']:.3f}; viol {m['violation']:.1e}"
    if "sha_a" in m:
        return "hash idéntico" if m.get("equal") else "hash distinto"
    if "advance_ms" in m:
        return f"p95 {m['advance_ms']['p95']:.3f} ms; snapshot {m['snapshot_ms']['p95']*1000:.2f} µs"
    if "torque_em_nm" in m:
        return f"T {m['torque_em_nm']:.3f} N·m; P {m['p_mech_w']:.2f} W"
    if "armature_current" in m:
        return f"i {m['armature_current']:.3f} A"
    if "power_signs" in m:
        return "Q1–Q4"
    if "iq" in m and "iq_ref" in m:
        return f"iq {m['iq']:.5f} A; ref {m['iq_ref']:.5f} A"
    if "torque_em_nm" in m:
        return f"T {m['torque_em_nm']:.3f} N·m; η {m.get('efficiency', 0):.3f}"
    if "relative_change" in m:
        return f"ΔI/I {m['relative_change']:.4f}"
    if "ratio" in m and "mean_before_v" in m:
        return f"ratio {m['ratio']:.2e}"
    if "u_c" in m:
        return f"u_c {m['u_c']:.5f}"
    if "advance_ms" in m:
        return f"p95 {m['advance_ms']['p95']:.3f} ms"
    if "rss_bytes" in m:
        return f"RSS {m['rss_bytes']/1e6:.1f} MB"
    parts = []
    for k, v in list(m.items())[:3]:
        if isinstance(v, (int, float, str)):
            parts.append(f"{k}={v}")
    return "; ".join(parts)[:100] or "—"

def fig_architecture() -> Drawing:
    d = Drawing(470, 250)
    layers = [
        ("Supervisión, reportes e ingeniería", "API · UI · PostgreSQL · informes · SFC · espacial"),
        ("Protecciones, estados y diagnóstico", "B15 · B16 · B18 · watchdog · parada segura"),
        ("Control multifamilia", "velocidad · corriente · FOC · MTPA · debilitamiento"),
        ("Modulación y electrónica de potencia", "PWM · SVM · puente H · inversor · frenado"),
        ("Máquina, mecánica y térmica", "7 familias · 16 variantes · cargas · red térmica"),
        ("Núcleo determinista y HAL", "tiempo entero · RK4 · eventos · adaptadores"),
    ]
    y = 210
    for i, (title, sub) in enumerate(layers):
        fill = NAVY if i % 2 == 0 else NAVY2
        d.add(Rect(30, y, 410, 30, fillColor=fill, strokeColor=None, rx=2, ry=2))
        d.add(String(42, y + 18, title, fontName="Helvetica-Bold", fontSize=7.6, fillColor=WHITE))
        d.add(String(42, y + 7, sub, fontName="Helvetica", fontSize=6.2, fillColor=colors.HexColor("#C9D4E3")))
        if i < len(layers) - 1:
            d.add(Line(235, y - 2, 235, y - 7, strokeColor=GOLD, strokeWidth=1.0))
            d.add(Polygon([235, y - 9, 231, y - 5, 239, y - 5], fillColor=GOLD, strokeColor=None))
        y -= 38
    return d

def fig_control() -> Drawing:
    d = Drawing(470, 190)
    boxes = [
        ("Referencia", "perfil y rampa"),
        ("Velocidad", "PI + anti-windup"),
        ("Corriente", "PI dq / fase"),
        ("Modulación", "SVM / PWM"),
        ("Convertidor", "puente / inversor"),
        ("Máquina", "modelo físico"),
        ("Sensores", "encoder / analógico"),
    ]
    x = 8; w = 58; gap = 7; y = 90
    for i, (t, sub) in enumerate(boxes):
        d.add(Rect(x, y, w, 44, fillColor=LIGHT, strokeColor=GOLD, strokeWidth=0.6, rx=2, ry=2))
        d.add(String(x + 4, y + 30, t, fontName="Helvetica-Bold", fontSize=6.9, fillColor=NAVY))
        d.add(String(x + 4, y + 18, sub, fontName="Helvetica", fontSize=5.8, fillColor=GRAY))
        if i < len(boxes) - 1:
            d.add(Line(x + w + 1, y + 22, x + w + gap - 2, y + 22, strokeColor=NAVY, strokeWidth=0.8))
            d.add(Polygon([x + w + gap - 2, y + 22, x + w + gap - 5, y + 19, x + w + gap - 5, y + 25], fillColor=NAVY, strokeColor=None))
        x += w + gap
    # feedback loop
    d.add(Line(440, y + 44, 440, y + 62, strokeColor=GOLD, strokeWidth=0.9))
    d.add(Line(440, y + 62, 37, y + 62, strokeColor=GOLD, strokeWidth=0.9))
    d.add(Line(37, y + 62, 37, y + 48, strokeColor=GOLD, strokeWidth=0.9))
    d.add(Polygon([37, y + 45, 33, y + 51, 41, y + 51], fillColor=GOLD, strokeColor=None))
    d.add(String(150, y + 67, "realimentación, protecciones y supervisión", fontName="Helvetica-Oblique", fontSize=6.2, fillColor=GRAY))
    return d

def fig_classes() -> Drawing:
    d = Drawing(470, 185)
    bc = VerticalBarChart()
    bc.x = 45; bc.y = 35; bc.width = 395; bc.height = 120
    bc.data = [[35, 25, 14, 13, 4]]
    bc.categoryAxis.categoryNames = ["Externo\nde formulación", "Analítico", "Funcional\n/ sonda", "Numérico\n/ invariante", "Auditoría"]
    bc.categoryAxis.labels.fontName = "Helvetica"; bc.categoryAxis.labels.fontSize = 6.0
    bc.valueAxis.valueMin = 0; bc.valueAxis.valueMax = 40; bc.valueAxis.valueStep = 10
    bc.valueAxis.labels.fontName = "Helvetica"; bc.valueAxis.labels.fontSize = 6.2
    bc.bars[0].fillColor = NAVY
    bc.barWidth = 10
    bc.barSpacing = 6
    bc.valueAxis.gridStrokeColor = colors.HexColor("#D8DDE5")
    bc.valueAxis.visibleGrid = 1
    d.add(bc)
    for i, v in enumerate([35, 25, 14, 13, 4]):
        x = bc.x + 32 + i * 75
        d.add(String(x, 160, str(v), fontName="Helvetica-Bold", fontSize=8, fillColor=NAVY, textAnchor="middle"))
    return d

def fig_waves() -> Drawing:
    d = Drawing(470, 175)
    bc = VerticalBarChart()
    bc.x = 38; bc.y = 30; bc.width = 405; bc.height = 110
    data = [5,5,5,5,7,4,4,4,4,5,5,3,4,4,4,6,6,6]
    bc.data = [data]
    bc.categoryAxis.categoryNames = [f"{i+1:02d}" for i in range(18)]
    bc.categoryAxis.labels.fontName = "Helvetica"; bc.categoryAxis.labels.fontSize = 5.4
    bc.valueAxis.valueMin = 0; bc.valueAxis.valueMax = 8; bc.valueAxis.valueStep = 2
    bc.valueAxis.labels.fontName = "Helvetica"; bc.valueAxis.labels.fontSize = 6.0
    bc.bars[0].fillColor = GOLD
    bc.barWidth = 7
    bc.barSpacing = 2
    bc.valueAxis.visibleGrid = 1
    bc.valueAxis.gridStrokeColor = colors.HexColor("#D8DDE5")
    d.add(bc)
    d.add(String(38, 153, "experimentos por oleada (01–18)", fontName="Helvetica-Bold", fontSize=6.6, fillColor=NAVY))
    return d

def fig_stepper(root: dict) -> Drawing:
    d = Drawing(470, 210)
    x0, y0, w, h = 78, 45, 360, 125
    d.add(Line(x0, y0, x0, y0+h, strokeColor=NAVY, strokeWidth=0.7))
    d.add(Line(x0, y0, x0+w, y0, strokeColor=NAVY, strokeWidth=0.7))
    # y scale 0..120
    def Y(v): return y0 + h * v / 120.0
    for v in (0, 30, 60, 90, 120):
        d.add(Line(x0-3, Y(v), x0, Y(v), strokeColor=NAVY, strokeWidth=0.5))
        d.add(String(x0-6, Y(v)-2, str(v), fontName="Helvetica", fontSize=5.8, fillColor=GRAY, textAnchor="end"))
    d.add(Line(x0, Y(60), x0+w, Y(60), strokeColor=GOLD, strokeWidth=1.0, strokeDashArray=[4,2]))
    d.add(String(x0+w-4, Y(60)+5, "referencia 60 rpm", fontName="Helvetica-Oblique", fontSize=5.8, fillColor=GOLD, textAnchor="end"))
    labels = [("híbrido", "hybrid"), ("imán permanente", "permanent_magnet"), ("reluctancia variable", "variable_reluctance")]
    for i, (label, key) in enumerate(labels):
        x = x0 + 60 + i * 110
        data = root[key]
        ymin, ymax = Y(data["min_rpm"]), Y(data["max_rpm"])
        d.add(Line(x, ymin, x, ymax, strokeColor=NAVY, strokeWidth=2.0))
        d.add(Line(x-4, ymin, x+4, ymin, strokeColor=NAVY, strokeWidth=0.6))
        d.add(Line(x-4, ymax, x+4, ymax, strokeColor=NAVY, strokeWidth=0.6))
        d.add(Circle(x, Y(data["mean_rpm"]), 3.2, fillColor=GOLD, strokeColor=None))
        d.add(Polygon([x, Y(data["position_rate_rpm"])-3, x-3, Y(data["position_rate_rpm"])+3, x+3, Y(data["position_rate_rpm"])+3], fillColor=NAVY, strokeColor=None))
        d.add(String(x, y0-10, label, fontName="Helvetica", fontSize=5.7, fillColor=INK, textAnchor="middle"))
    # legend
    d.add(Circle(80, 200, 3.0, fillColor=GOLD, strokeColor=None))
    d.add(String(88, 197, "media 200 ms", fontName="Helvetica", fontSize=5.8, fillColor=INK))
    d.add(Polygon([190, 203, 187, 197, 193, 197], fillColor=NAVY, strokeColor=None))
    d.add(String(198, 197, "derivada de posición", fontName="Helvetica", fontSize=5.8, fillColor=INK))
    d.add(Line(310, 200, 330, 200, strokeColor=NAVY, strokeWidth=2))
    d.add(String(336, 197, "rango instantáneo", fontName="Helvetica", fontSize=5.8, fillColor=INK))
    d.add(String(x0, y0+h+10, "rpm", fontName="Helvetica", fontSize=6.0, fillColor=GRAY))
    return d

def fig_rk4() -> Drawing:
    d = Drawing(470, 200)
    x0, y0, w, h = 70, 45, 350, 120
    d.add(Line(x0, y0, x0, y0+h, strokeColor=NAVY, strokeWidth=0.7))
    d.add(Line(x0, y0, x0+w, y0, strokeColor=NAVY, strokeWidth=0.7))
    hs = [0.1, 0.05, 0.025, 0.0125]
    errs = [3.3324105608301124e-07, 1.9976097331841913e-08, 1.2227420187471694e-09, 7.562883652667551e-11]
    lx = [math.log10(x) for x in hs]; ly = [math.log10(x) for x in errs]
    xmin, xmax = min(lx)-0.05, max(lx)+0.05
    ymin, ymax = min(ly)-0.2, max(ly)+0.2
    def X(v): return x0 + (v-xmin)/(xmax-xmin)*w
    def Y(v): return y0 + (v-ymin)/(ymax-ymin)*h
    for v, lab in [(-1.0,"0,1"),(-1.3,"0,05"),(-1.6,"0,025"),(-1.9,"0,0125")]:
        if xmin <= v <= xmax:
            d.add(Line(X(v), y0-3, X(v), y0, strokeColor=NAVY, strokeWidth=0.5))
            d.add(String(X(v), y0-9, lab, fontName="Helvetica", fontSize=5.6, fillColor=GRAY, textAnchor="middle"))
    for v, lab in [(-7,"1e-7"),(-8,"1e-8"),(-9,"1e-9"),(-10,"1e-10")]:
        if ymin <= v <= ymax:
            d.add(Line(x0-3, Y(v), x0, Y(v), strokeColor=NAVY, strokeWidth=0.5))
            d.add(String(x0-6, Y(v)-2, lab, fontName="Helvetica", fontSize=5.6, fillColor=GRAY, textAnchor="end"))
    pts = [(X(a), Y(b)) for a, b in zip(lx, ly)]
    for i in range(len(pts)-1):
        d.add(Line(pts[i][0], pts[i][1], pts[i+1][0], pts[i+1][1], strokeColor=NAVY, strokeWidth=1.1))
    for p in pts:
        d.add(Circle(p[0], p[1], 2.5, fillColor=GOLD, strokeColor=None))
    d.add(String(x0, y0+h+10, "error absoluto", fontName="Helvetica", fontSize=6.0, fillColor=GRAY))
    d.add(String(x0+w-20, y0-18, "paso h", fontName="Helvetica", fontSize=6.0, fillColor=GRAY))
    return d

def fig_performance() -> Drawing:
    d = Drawing(470, 170)
    bc = VerticalBarChart()
    bc.x = 45; bc.y = 30; bc.width = 340; bc.height = 105
    bc.data = [[0.929, 0.969, 1.010]]
    bc.categoryAxis.categoryNames = ["p50", "p95", "máx"]
    bc.categoryAxis.labels.fontName = "Helvetica"; bc.categoryAxis.labels.fontSize = 6.2
    bc.valueAxis.valueMin = 0; bc.valueAxis.valueMax = 1.2; bc.valueAxis.valueStep = 0.2
    bc.valueAxis.labels.fontName = "Helvetica"; bc.valueAxis.labels.fontSize = 6.0
    bc.bars[0].fillColor = NAVY
    bc.barWidth = 18
    bc.valueAxis.visibleGrid = 1
    bc.valueAxis.gridStrokeColor = colors.HexColor("#D8DDE5")
    d.add(bc)
    for i, v in enumerate([0.929, 0.969, 1.010]):
        d.add(String(bc.x + 70 + i*110, 139, f"{v:.3f} ms", fontName="Helvetica-Bold", fontSize=6.6, fillColor=NAVY, textAnchor="middle"))
    d.add(String(45, 156, "avance de simulación de 1 ms", fontName="Helvetica-Bold", fontSize=6.6, fillColor=NAVY))
    return d

def references_section() -> list:
    out = [H1("4. Referentes científicos e institucionales internacionales")]
    out += [
        P("ControlCore se apoya en literatura de máquinas eléctricas, electrónica de potencia, control, mecánica, métodos numéricos y metrología. La Tabla 3 distingue la fuente científica del instrumento computacional. Ninguna institución citada patrocina, avala ni certifica el producto; su mención identifica el origen del conocimiento o la herramienta de contraste."),
    ]
    out += TBL([
        ["Referente", "Contribución científica", "Papel en ControlCore"],
        ["J. L. Kirtley (MIT)", "Máquinas eléctricas, transformadas, par y potencia", "Fundamento de DC, PMSM, inducción, síncrona y SRM " + c(1)],
        ["D. J. Perreault (MIT)", "Electrónica de potencia, convertidores, SVM, pérdidas", "Fundamento de B8 y modulación " + c(2)],
        ["K. J. Åström y R. M. Murray", "Realimentación, estabilidad, PID y anti-windup", "Fundamento de B14, márgenes y robustez " + c(3)],
        ["K. M. Lynch y F. C. Park", "Robótica, mecánica, engranajes y perfiles", "Fundamento de mecánica, multieje y dimensionamiento " + c(4)],
        ["T. A. Driscoll y R. J. Braun", "Métodos numéricos, RK4, interpolación, OLS", "Fundamento del núcleo numérico " + c(5)],
        ["R. W. Erickson y D. Maksimović", "Electrónica de potencia y convertidores", "Contraste de B8 " + c(6)],
        ["P. C. Krause et al.", "Análisis de máquinas y accionamientos", "Marco de referencia de máquinas " + c(7)],
        ["R. Krishnan", "PMSM/BLDC y SRM", "Fundamento de familias y control " + c(8, ) + c(9)],
        ["C. Canudas de Wit et al.", "Modelo de fricción y stiction", "Referencia de fricción " + c(10)],
        ["J. Nocedal y S. J. Wright", "Optimización restringida y KKT", "MTPA y restricciones " + c(11)],
        ["G. H. Golub y C. F. Van Loan", "Álgebra numérica y condicionamiento", "Estabilidad numérica " + c(12)],
        ["BIPM / JCGM", "SI, GUM, conformidad metrológica", "Unidades e incertidumbre " + c(13, ) + c(14, ) + c(15)],
        ["NIST / DOE / NASA", "Termodinámica, fluidos, motores y datos públicos", "Pérdidas, térmica y aplicaciones " + c(19, ) + c(20)],
        ["Aalto University — motulator", "Máquinas PMSM e inducción", "Verificada en CC-IVV-01–20; ejecutada en 5 contrastes de CC-IVV-21 " + c(27)],
        ["GNU Octave / Control", "Álgebra y control numérico", "Contraste complementario de márgenes " + c(30)],
        ["Python Control", "Análisis LTI y márgenes", "Contraste de B14 " + c(29)],
        ["ngspice", "Simulación de circuitos", "Contraste de B8 y conmutación " + c(31)],
        ["SciPy", "ODE, optimización, FFT, estadística", "Contraste numérico transversal " + c(28)],
        ["mpmath", "Precisión arbitraria", "Valores de referencia " + c(32)],
    ], [128, 170, 170], "Tabla 3. Referentes científicos y herramientas de contraste, con su papel efectivo.", font=6.6)
    out += [
        P("La literatura se utilizó para fijar formas estándar, hipótesis y dominios; no se trasladaron datos de fabricante ni resultados de otros productos. Las fuentes comerciales sin texto accesible se citan por edición y sección cuando la cadena de contraste lo permite; las normas IEC/ISO se mantienen como familias de referencia y no como base de conformidad, porque no se dispone de edición y texto para todas ellas."),
        P("La distinción entre fuente y herramienta es deliberada. Kirtley o Perreault explican por qué una ecuación es correcta; ngspice o SciPy permiten comprobar si una implementación concreta la reproduce. Una cita bibliográfica no es un contraste computacional y una herramienta no es un aval institucional."),
    ]
    return out

def architecture_section() -> list:
    out = [H1("5. Arquitectura computacional y métodos numéricos")]
    out += [
        P("ControlCore se implementa en C++20 con un núcleo determinista y adaptadores de hardware. La Figura 1 muestra las capas: núcleo y HAL, máquina/mecánica/térmica, modulación y electrónica de potencia, control multifamilia, protecciones/estados/diagnóstico y supervisión/reportes/ingeniería. La separación impide que la interfaz o la persistencia participen en el ciclo crítico."),
        FIG(fig_architecture(), "Figura 1. Arquitectura por capas de ControlCore. La cadena crítica desciende del control al hardware; la supervisión y la persistencia son pasivas."),
        KeepTogether(FIG(fig_control(), "Figura 2. Cascada de control: referencia, velocidad, corriente, modulación, convertidor, máquina y sensores, con realimentación de protecciones y supervisión.")),
        P("El ciclo de control se ejecuta con tiempo entero en nanosegundos y paso fijo. La tarea de control nominal es de 1 ms; las familias paso a paso y SRM pueden usar 50 µs. El planificador ordena eventos, tareas y integración RK4. La captura de estado y los hashes SHA-256 permiten reproducir una ejecución. La Figura 2 muestra la cascada de control y la realimentación de protecciones y supervisión."),
        P("La API expone el runtime, los comandos, la configuración, los eventos, las alarmas y los servicios de ingeniería. La interfaz React/TypeScript consume esa API; PostgreSQL almacena configuración, auditoría, eventos, históricos, informes, proyectos y documentos espaciales. El controlador conserva autonomía si la base de datos no está disponible y bloquea cambios críticos cuando no puede auditarlos."),
        P("Los métodos numéricos principales son: RK4 de paso fijo para EDO suaves; integración explícita para conmutación; interpolación bilineal y diferencias centrales para el mapa SRM; optimización SLSQP para MTPA y restricciones; FFT de SciPy para el análisis espectral; y aritmética decimal/mpmath para referencias. La elección del paso y del método se declara por experimento."),
    ]
    out += TBL([
        ["Componente", "Responsabilidad", "Evidencia"],
        ["Núcleo C++20", "Tiempo, eventos, tareas, RK4, captura", "B6/B13; IVV-02, IVV-18"],
        ["Modelos de máquina", "7 familias, 16 variantes, mecánica y térmica", "B7; IVV-05, IVV-06"],
        ["Electrónica de potencia", "Fuentes, rectificadores, enlace, convertidores, puentes, frenado", "B8; IVV-03, IVV-07"],
        ["Control", "Velocidad, corriente, FOC, MTPA, debilitamiento, multieje", "B14; IVV-09–IVV-15"],
        ["Protecciones y estados", "Umbrales, prioridad, parada, reset, watchdog", "B15/B16; IVV-13, IVV-16"],
        ["Firmware y HAL", "GPIO, ADC, PWM, encoder, UART, SPI, I²C, Ethernet", "B24/B25/B27; IVV-16, IVV-18"],
        ["API, UI y persistencia", "Comandos, configuración, eventos, reportes, proyectos", "B17–B20, B39–B47; IVV-17, IVV-18"],
    ], [120, 220, 128], "Tabla 4. Componentes arquitectónicos y evidencia asociada.", font=6.8)
    return out

def methodology_section() -> list:
    out = [H1("6. Metodología de validación y contrastes independientes")]
    out += [
        P("La campaña CC-IVV se diseñó antes de ejecutar los experimentos. Cada caso declara capacidad, comparador, condiciones, métricas, tolerancia, criterio de aceptación, falsabilidad, invariantes y artefactos. La tolerancia se fija antes de observar el resultado y no se modifica después. Los resultados originales se conservan; una revalidación genera un registro nuevo y explica la causa. La excepción de las corridas diagnósticas del motor DC serie se declara en 21.2.1."),
        P("La evidencia se clasifica en niveles que no se confunden entre sí. E1 es inspección; E2 es prueba ejecutada; E3-S es simulación interna de ControlCore; E3-C es contraste computacional externo; E4 es HIL; E5 es ensayo físico; E6 es operación industrial. La campaña produce E3-C y pruebas funcionales; no alcanza E4–E6."),
    ]
    out += TBL([
        ["Nivel", "Significado", "Alcance en esta campaña"],
        ["E1", "Inspección estática", "Código, contratos y documentos"],
        ["E2", "Prueba ejecutada", "Suites C++, pytest, Vitest"],
        ["E3-S", "Simulación interna", "FamilyRuntime y modelos propios"],
        ["E3-C", "Contraste externo", "mpmath, SciPy, python-control, Octave, ngspice, motulator, OpenSSL"],
        ["E4", "HIL", "No disponible"],
        ["E5", "Ensayo físico", "No ejecutado"],
        ["E6", "Operación industrial", "No ejecutada"],
    ], [42, 150, 276], "Tabla 5. Niveles de evidencia y alcance efectivo.", font=6.9)
    out += [
        P("La independencia se declara en tres ejes: numérica (N), de implementación (I) y de modelo físico (M). El contraste mínimo es N1+I1+M1; el preferido es N2+I2+M2. Una diferencia solo de solver no se presenta como independencia de implementación, y una implementación distinta de las mismas ecuaciones no se presenta como modelo físico independiente. La Tabla 6 resume los niveles."),
    ]
    out += TBL([
        ["Eje", "Nivel", "Significado"],
        ["Numérica", "N1 / N2", "Solver, tolerancia o malla distintos / alta precisión o analítico"],
        ["Implementación", "I1 / I2", "Código independiente con las mismas ecuaciones / formulación alternativa"],
        ["Modelo físico", "M1 / M2", "Formulación equivalente / modelo independiente o medición"],
    ], [80, 75, 313], "Tabla 6. Ejes de independencia del comparador.", font=6.9)
    out += [
        P("Las tolerancias se agrupan en perfiles P1–P13: identidad algebraica, alta precisión, EDO suave, modelo físico continuo, conmutado, control, optimización, estadística, protocolo, integridad, geometría, contrato y documentación. Para una magnitud escalar se exige |e| ≤ a<sub>tol</sub> + r<sub>tol</sub>|r|; para series se añade NRMS y error de pico; la convergencia usa al menos tres niveles; la incertidumbre se declara como U=2u<sub>c</sub> y se aplica banda de guarda. La Tabla 7 resume los perfiles."),
    ]
    out += TBL([
        ["Perfil", "Uso", "Banda principal"],
        ["P1/P2", "Identidad / alta precisión", "1e−12 / 1e−30"],
        ["P3", "EDO suave", "1e−9 + 1e−7|r|; orden 4±0,2"],
        ["P4", "Modelo continuo", "1e−3 + 1e−2|r|; NRMS 3 %"],
        ["P5", "Conmutado", "5e−3 + 5e−2|r|; NRMS 10 %; energía 0,5 %"],
        ["P6", "Control", "0,5° o 0,02; rtol 2 %"],
        ["P7", "Optimización", "1e−6; KKT"],
        ["P8", "Estadística", "exacta o 1e−9; GUM/MC"],
        ["P9–P13", "Protocolo, integridad, geometría, contrato, documentación", "byte a byte, SHA-256, 1 px, pass/fail, 100 %"],
    ], [58, 235, 175], "Tabla 7. Perfiles de tolerancia pre-registrados.", font=6.9)
    out += [
        P("La campaña histórica ejecutó 91 registros: 87 experimentos en 18 oleadas y cuatro registros de auditoría. No son 91 contrastes internacionales independientes. La Figura 3 clasifica la evidencia histórica: 35 contrastes externos de la formulación, 25 controles analíticos, 14 pruebas funcionales o sondas, 13 controles numéricos o invariantes y cuatro auditorías. CC-IVV-21 añade 42 contrastes directos del producto, que no pertenecen a esas clases y se detallan en la sección 7.2. La Figura 4 muestra la distribución por oleada histórica."),
        FIG(fig_classes(), "Figura 3. Clases de evidencia de los 91 registros históricos. Los 35 contrastes externos son de formulación, no de salida del producto. CC-IVV-21 añade 42 contrastes directos del código productivo (sección 7.2), no incluidos en esta figura."),
        FIG(fig_waves(), "Figura 4. Experimentos por oleada (01–18). Las oleadas 03, 07 y 08 concentran la electrónica de potencia; 05 y 06, las máquinas."),
        P("La clasificación por comparador no es la única dimensión. Por comparador: 35 contrastes externos de la formulación (26 matemáticos o numéricos, 8 físicos de circuitos y 1 de integridad), 25 controles analíticos, 14 pruebas funcionales o sondas, 13 controles numéricos o invariantes y 4 auditorías. Por objeto verificado: 32 registros comprueban una salida de ControlCore (FamilyRuntime, suites C++/API/UI o sonda aislada) y 59 una formulación o método. Los dos ejes no se suman. Ninguno de los 91 registros históricos combina en el mismo lazo una salida de runtime con una herramienta externa. CC-IVV-21 cierra esa limitación para el alcance computacional con 42 contrastes directos, en los que la sonda invoca las clases originales y el comparador se ejecuta por separado con entradas equivalentes. La auditoría CC-IVV-20 conserva la etiqueta externo_directo para los 35 registros históricos; en este documento se denominan externos de la formulación para no atribuirles una salida de runtime."),
    ]
    out += [
        P("La preservación es parte del método. Cada oleada conserva resultados JSON, datos crudos, informe y manifiesto SHA-256. Las revalidaciones se registran aparte. La campaña no modificó código funcional: los únicos cambios fueron documentación, scripts de validación y evidencia. La Tabla 8 resume las oleadas."),
    ]
    out += TBL([
        ["Oleada", "Dominio", "Experimentos", "Clase dominante"],
        ["01–02", "Álgebra, geometría, métodos numéricos", "10", "Externo / analítico"],
        ["03", "Circuitos y energía", "5", "ngspice"],
        ["04", "Mecánica, cargas y térmica", "5", "SciPy / analítico"],
        ["05–06", "Máquinas, familias y variantes", "11", "FamilyRuntime / analítico"],
        ["07–08", "Electrónica de potencia, PWM", "8", "ngspice / SciPy"],
        ["09–10", "Envolventes, reguladores, sintonización", "9", "Analítico / python-control"],
        ["11–15", "Control vectorial, MTPA, robustez, transitorios", "21", "Mixto"],
        ["16", "Protecciones, estados y fallas", "6", "Suites C++"],
        ["17", "Ingeniería, informes y proyectos", "6", "Analítico / pytest"],
        ["18", "Precisión, reproducibilidad y eficiencia", "6", "Benchmark / pytest / UI"],
        ["19", "Auditoría", "4", "Auditoría"],
        ["21", "Contraste directo producto–comparador", "42", "Bibliotecas externas / analítico"],
    ], [65, 230, 70, 103], "Tabla 8. Distribución de las oleadas 01–19 y de la campaña directa 21.", font=6.9)
    return out

def results_section() -> list:
    out = [H1("7. Resultados cuantitativos de CC-IVV y CC-IVV-21")]
    root = json.loads((VAL_IVV / "CC-IVV-20" / "crudo" / "root_cause.json").read_text(encoding="utf-8"))
    out += [
        P("La Tabla 9 consolida el resultado de ambas campañas. Después de la revalidación CC-IVV-20, los 91 registros históricos son conformes. CC-IVV-21 añade 42 contrastes directos: 41 estrictos y uno con salvedad metodológica. Las tres no conformidades iniciales se conservan en el registro histórico y se explican en la sección 7.1 y en el Anexo F. La cobertura es de 100 capacidades con experimento directo y tres capacidades delimitadas por acceso físico o normativo."),
    ]
    out += TBL([
        ["Indicador", "Resultado"],
        ["Capacidades inventariadas", "103"],
        ["Capacidades con experimento directo", "100"],
        ["Capacidades bloqueadas/parciales", "3 (SEN-05, FW-04, COM-04)"],
        ["Dominios tecnológicos", "16"],
        ["Familias / variantes de máquinas", "7 / 16"],
        ["Registros históricos CC-IVV", "91 (87 experimentos + 4 auditorías)"],
        ["Contrastes directos CC-IVV-21", "42"],
        ["Registros consolidados", "133 (91 + 42)"],
        ["Conformidad CC-IVV-21", "41 C + 1 C*"],
        ["Contrastes externos de la formulación (histórico)", "35"],
        ["Verificaciones de salida de ControlCore (histórico)", "32"],
        ["Controles analíticos (histórico)", "25"],
        ["Pruebas funcionales / sondas (histórico)", "14"],
        ["Controles numéricos / invariantes (histórico)", "13"],
        ["No conformidades iniciales revalidadas", "3"],
        ["Bloqueo IVV-11-05 resuelto", "Sonda C++ aislada"],
        ["Modificaciones al código funcional", "0"],
        ["Margen máximo histórico / CC-IVV-21", "0,583 / 0,947"],
    ], [260, 200], "Tabla 9. Resultados consolidados de CC-IVV y CC-IVV-21.", font=7.0)
    out += [
        P("La Tabla 10 presenta resultados representativos por dominio. No sustituye el Anexo D, que contiene los 91 registros históricos y los 42 contrastes directos. Los valores son los reportados por los comparadores; las tolerancias están en el Anexo D y en la documentación de cada oleada."),
    ]
    out += TBL([
        ["Dominio", "Resultado representativo", "Evidencia"],
        ["Álgebra", "Error de identidad de Park 0; potencia 0", "IVV-01-01"],
        ["Numérico", "Orden RK4 4,015; error 7,56×10<super>-11</super>", "IVV-02-01"],
        ["Circuitos", "Rectificador 7,637 V vs 7,639 V (m=0,0064); RC NRMSE 5,55×10<super>-6</super>", "IVV-03-01/02"],
        ["Convertidores", "Buck 11,987 V vs 12 V (m=0,0186); boost 47,979 V vs 48 V", "IVV-03-03, IVV-07-01"],
        ["Mecánica", "Inercia reflejada 0; fricción 0,0025; térmica 3,5×10<super>-6</super>", "IVV-04-01/03/04"],
        ["Máquinas", "DC i 1,8753 A vs 1,8753 A; PMSM iq 0,004229 vs 0,004189 A", "IVV-05-01/03"],
        ["Control", "PM 61,617°; GM 11,310 dB; sobreimpulso 5,77 %", "IVV-10-01/04"],
        ["MTPA", "id −0,11957 vs −0,11957 A; frontera 1400 rpm id −3,549 A", "IVV-12-01/03"],
        ["Protecciones", "23 casos/359 comprobaciones; firmware 13/484", "IVV-16-01/04"],
        ["Ingeniería", "83 pruebas API/dominio; par 2,724 N·m", "IVV-17-06/01"],
        ["Rendimiento", "p95 0,969 ms; snapshot 4,33 µs; RSS 18,4 MB", "IVV-18-02/03"],
        ["Integridad", "73 manifiestos históricos; 0 discrepancias", "IVV-18-05"],
        ["DC / BLDC directo", "Régimen 1,07×10<super>-5</super>; BLDC 1,86×10<super>-11</super>", "CC21-2-01/04"],
        ["PMSM / inducción", "SPM m 0,144; IM par m 0,074; curva 0,684", "CC21-3-01/03/06"],
        ["Síncrona / paso a paso / SRM", "m 0,039; par 7,6×10<super>-15</super>; coenergía 6,3×10<super>-13</super>", "CC21-4-01/03/05"],
        ["PWM / convertidores", "Inversor m 0,209; buck 0,176; rectificador 0,116", "CC21-5-04/05/06"],
        ["Control / observador", "Lazo m 0,618; ángulo 0,00826 rad (m 0,947)", "CC21-6-03/04"],
        ["MTPA / límites", "id m 0,179; frontera 4,3×10<super>-10</super>; límite 1,2×10<super>-10</super>", "CC21-7-01/03/04"],
    ], [78, 270, 112], "Tabla 10. Resultados representativos por dominio histórico y directo.", font=6.7)
    out.append(H2("7.1 Resolución de las no conformidades del paso a paso"))
    out += [
        P("Las tres NC-B originales (IVV-05-06, IVV-06-01 e IVV-11-06) compartían una causa: la comparación de la velocidad instantánea con una tolerancia de régimen. La Figura 5 muestra, para las tres variantes, el rango instantáneo, la media de 200 ms y la velocidad derivada de la posición. La variante híbrida y la de imán permanente presentan un rizado de 13,14–110,61 rpm; la reluctancia variable, 59,96–60,04 rpm. La media de régimen es 60,000 rpm y la derivada de posición 59,580 rpm. El movimiento cumple; la métrica instantánea no era la adecuada para un requisito de régimen."),
        FIG(fig_stepper(root), "Figura 5. Paso a paso: rango instantáneo, media de régimen de 200 ms y velocidad derivada de posición. La referencia es 60 rpm."),
        P("La revalidación utilizó la media de los últimos 200 ms, que es el criterio pre-registrado en la aceptación de familias. No se relajó la tolerancia: se aplicó la métrica original. Los resultados iniciales se conservan; los nuevos registros se documentan en CC-IVV-20. La revalidación no modificó el código ni introdujo una corrección funcional: fue una corrección de métrica. La Tabla 11 resume la revalidación."),
    ]
    out += TBL([
        ["Experimento", "Original", "Causa", "Revalidación", "Final"],
        ["IVV-05-06", "NC-B", "Instantánea vs régimen", "Media 60,000 rpm; posición 59,580 rpm", "C"],
        ["IVV-06-01", "NC-B (14/16)", "Igual en híbrido/PM", "16/16 con media 200 ms", "C"],
        ["IVV-11-06", "NC-B", "Igual en híbrido", "Media 60,000 rpm", "C"],
        ["IVV-11-05", "B", "Observador no expuesto", "Sonda C++; error 0,0087 rad", "C"],
    ], [58, 55, 120, 175, 52], "Tabla 11. Revalidación de las NC-B y del bloqueo de observadores.", font=6.7)
    out += [
        P("La sonda de IVV-11-05 alimentó el observador back-EMF con un PMSM sintético a 62,832 rad/s. El error máximo de ángulo fue 0,0087 rad y el de velocidad 0,4895 rad/s, con 29.999/29.999 muestras válidas. La sonda es un ejecutable aislado sobre el encabezado del observador; no modifica interfaces productivas ni arquitectura."),
        P("El máximo margen normalizado histórico es 0,583; el máximo original de 1,383 se conserva como la NC-B de IVV-05-06. El máximo de CC-IVV-21 es 0,947. La diferencia entre ellos no es una relajación: son campañas y condiciones distintas, y cada una aplica su tolerancia pre-registrada."),
        H2("7.2 Validación computacional directa CC-IVV-21"),
        P("CC-IVV-21 se pre-registró en validation/ivv/CC-IVV-21/CC-IVV-21.0-PROTOCOLO.md antes de ejecutar los experimentos. La cadena experimental fue: código productivo original de ControlCore <font name='ArialUnicode'>→</font> entradas equivalentes <font name='ArialUnicode'>→</font> ejecución independiente del comparador <font name='ArialUnicode'>→</font> captura de ambas salidas <font name='ArialUnicode'>→</font> evaluación cuantitativa <font name='ArialUnicode'>→</font> dictamen. La sonda cc21_probe.cpp incluye las cabeceras C++20 y llama las clases originales (PmsmMotorModel, DcMotorModel, BldcMotorModel, InductionMotorModel, SynchronousMotorModel, StepperMotorModel, SrmMotorModel, CurrentLoop, MotorController, PiController, BackEmfObserver, ThreePhaseInverterModel, RectifierModel y DcDcConverterModel). No sustituye el producto por una reimplementación: instrumenta el código y lee sus salidas."),
        P("Los 42 experimentos se distribuyen en siete oleadas: 21.1 transformaciones y métodos numéricos (6/6), 21.2 máquinas DC y BLDC (5/6 estrictos + 1 con salvedad), 21.3 PMSM e inducción (6/6), 21.4 síncronas, paso a paso y SRM (6/6), 21.5 electrónica de potencia y PWM (7/7), 21.6 regulación, estabilidad y observadores (6/6) y 21.7 optimización y restricciones (5/5). La Tabla 10 resume resultados representativos; el detalle individual está en el Anexo D.3."),
        P("<b>Clasificación exacta de los contrastes.</b> Treinta y dos experimentos ejecutan efectivamente una biblioteca externa: cinco motulator (3-01, 3-02, 3-03, 3-05, 3-06), tres ngspice (5-04, 5-05, 5-06), cinco Octave (5-01, 5-02, 5-03, 5-07, 6-06), uno python-control (6-03), diez SciPy (1-04, 1-05, 2-02, 2-03, 2-04, 3-04, 4-01, 4-02, 7-01, 7-03) y ocho mpmath (1-01, 1-02, 1-03, 1-06, 4-05, 4-06, 7-02, 7-04). Los otros diez usan una referencia analítica o una implementación independiente en Python (2-01, 2-05, 2-06, 4-03, 4-04, 6-01, 6-02, 6-04, 6-05, 7-05). En estos últimos, la etiqueta histórica de la evidencia menciona SciPy o mpmath, pero la referencia no ejecuta el modelo de esa biblioteca: es una fórmula analítica o una integración independiente. No se atribuye a SciPy un modelo que no ejecutó."),
        P("<b>21.1 Transformaciones e integración.</b> La transformada de Clarke–Park se contrastó con la matriz de 40 dígitos de mpmath en 24 ángulos; el error máximo fue 1,9×10<super>-4</super> en margen normalizado P1 y la ida y vuelta dq<font name='ArialUnicode'>→</font>abc cerró con error 2,4×10<super>-4</super>. La identidad de potencia trifásica se verificó con vectores equilibrados; el error absoluto fue 1,1×10<super>-15</super>. El integrador RK4 se contrastó con SciPy DOP853 sobre el modelo PMSM: orden observado 4,151 y 4,075 en dos refinamientos, con error final 4,15×10<super>-11</super>. La forma trapezoidal del BLDC se reconstruyó con 199 armónicos de mpmath; NRMS 3,33×10<super>-4</super> y supresión de secuencia cero verificada. La independencia es N2/I2; el modelo físico lo aporta el propio código en 1-04 y 1-05."),
        P("<b>21.2 Máquinas DC y BLDC.</b> El PMDC en régimen se contrastó con la solución analítica (m 1,07×10<super>-5</super> en corriente y 5,1×10<super>-7</super> en velocidad); la excitación separada, con una integración SciPy de cuatro estados (m 6,8×10<super>-5</super>). El BLDC se contrastó con SciPy bajo excitación bifásica (m 1,86×10<super>-11</super>) y su par con la forma trapezoidal analítica en ocho ángulos (P4). El observador DC convergió a 100 rad/s con error nulo frente a una integración independiente. La independencia es N2/I2; el modelo físico del BLDC es M1."),
        P("<b>21.2.1 Motor DC serie y horizonte de asentamiento.</b> CC21-2-03 se contrastó con la raíz de régimen del modelo serie. Las corridas diagnósticas de 2 s y 30 s no alcanzaron el régimen: en la de 30 s los márgenes fueron 8,7 en corriente y 10,2 en velocidad. La linealización en el punto de operación (i=0,42639 A; ω=484,40 rad/s; R=1,5 Ω; L=0,104 H; K<sub>e</sub>=K<sub>t</sub>=0,055; J=0,001 kg·m²) da el polo lento λ=−0,03909 s<super>-1</super>, es decir τ=25,58 s; 2 s y 30 s equivalen a 0,08τ y 1,17τ. El horizonte de 300 s es 11,7τ y deja un residuo e<super>-11,7</super>=8,3×10<super>-6</super>, dentro de la banda P4 (1e−3+1e−2|r|). El protocolo no pre-registró el horizonte ni un criterio explícito de asentamiento; la extensión fue posterior a las corridas diagnósticas y estas no se conservaron como artefactos separados. Se declara una desviación metodológica: CC21-2-03 es conforme con salvedad, la tolerancia P4 no cambió y el resultado final se conserva. No se repitió ningún experimento conforme."),
        P("<b>21.3 PMSM e inducción frente a motulator.</b> El SPM se contrastó con SynchronousMachinePars de motulator 0.30.0 en régimen permanente: id −6,3322 A vs −6,3415 A (m 0,144), iq −2,9302 A vs −2,9268 A y par −0,4395 N·m vs −0,4390 N·m. El IPM dio id −5,3416 A vs −5,3488 A (m 0,132), con saliencia y par de reluctancia. La inducción en jaula se contrastó con InductionMachinePars (Γ) bajo la equivalencia Lm=Ls(motor), Ls(CC)=Ls(motor), Lr(CC)=Ls+Lσ: |is| 2,3324 A vs 2,3306 A (m 0,074) y par 0,4235 N·m vs 0,4253 N·m. La curva par–deslizamiento de cinco puntos dio margen máximo 0,684 en el punto de 2 %. El transitorio de inducción se contrastó con una integración SciPy del modelo T bajo la misma secuencia de tensiones muestreadas: NRMS 5,0×10<super>-11</super>. La relación par–flujo–corriente se verificó con magnetic_map (P1). Estos cinco experimentos ejecutan el modelo magnético de motulator; no ejecutan un accionamiento completo ni un controlador de motulator."),
        P("<b>21.4 Síncrona, paso a paso y SRM.</b> La síncrona saliente con campo se contrastó con la raíz SciPy de las ecuaciones dq (m 0,039 en id) y su transitorio de campo con DOP853 (m 3,3×10<super>-4</super>). El par de retención del paso a paso híbrido coincidió con la fórmula analítica en tres puntos (m 7,6×10<super>-15</super>) y el escalón R–L con la solución exponencial (P4). La coenergía del SRM se contrastó con la cuadratura mpmath de la ley de flujo (m 6,3×10<super>-13</super>) y el par con la derivada numérica de la coenergía (m 5,4×10<super>-10</super>, P7). La independencia es N2/I2; el SRM añade M1 por el mapa de flujo declarado. Estos contrastes son evidencia nueva del modelo y no sustituyen la métrica de régimen de 200 ms ni reabren las NC-B del paso a paso: la revalidación de CC-IVV-20 conserva su tolerancia pre-registrada."),
        P("<b>21.5 Electrónica de potencia y PWM.</b> Las funciones sine_phase_duties, six_step_duties y voltage_to_svm se contrastaron con Octave 11.3.0 (P1). El inversor promediado se contrastó con ngspice 47 mediante un puente conmutado a 20 kHz y promedio de cinco periodos de portadora: 9,176 V vs 9,171 V, −2,152 V vs −2,129 V y −7,024 V vs −7,043 V (m máximo 0,209). El buck se contrastó con ngspice (corriente 20,000 A vs 19,824 A, m 0,176; rizado 0,6028 A vs 0,6000 A). El rectificador trifásico con carga rígida de 14 V dio 12,699 A vs 12,626 A (m 0,116). La estimación de rizado se contrastó con Octave. La independencia es N2/I2/M1 para ngspice; las funciones PWM son N2/I2."),
        P("<b>21.6 Regulación, estabilidad y observadores.</b> El lazo de corriente con anti-windup se contrastó con una implementación independiente de la ley PI y el desacoplo (P6); el lazo cerrado sobre el PMSM se contrastó con python-control (m 0,618; sobreimpulso 9,71 %). El observador back-EMF dio error angular 0,008260 rad frente a una tolerancia de 0,5° (0,008727 rad): margen 0,947, el máximo de la campaña. La velocidad estimada fue 99,9995 rad/s frente a 100 rad/s. La estabilidad discreta se contrastó con Octave control 4.3.0: radios 0,9753, 0,9512, 0,8825 y 0,7788 para 0,1, 0,2, 0,5 y 1 ms, todos menores que uno; la clasificación estable coincidió en los cuatro casos. La independencia es N2/I2 en el lazo y N1/I2 en Octave."),
        P("<b>21.7 MTPA, debilitamiento y límites.</b> El reparto MTPA del IPM se contrastó con SLSQP y con la condición de estacionariedad en mpmath: id −0,22845 A vs −0,22845 A (m 0,179); el par estimado coincidió con la forma cerrada (P7). El punto de debilitamiento a 2500 rpm se contrastó con la intersección de la circunferencia de corriente y la elipse de tensión (m 4,3×10<super>-10</super>), sobre ambos límites. El reparto bajo Imax=5 A se contrastó con el máximo de par en la circunferencia (m 1,2×10<super>-10</super>) y el limitador vectorial con una implementación independiente en Python (P6). No se declara optimalidad global fuera de las restricciones modeladas."),
        P("<b>Independencia y validez.</b> Los contrastes físicos cumplen como mínimo N1+I1+M1; motulator y ngspice aportan M1. Las comparaciones algebraicas declaran M no aplicable y no se presentan como independencia de modelo físico. La coincidencia con una biblioteca demuestra acuerdo entre implementaciones dentro de una banda; no demuestra que el modelo sea la realidad. El dominio de validez es el de los parámetros, condiciones y horizontes declarados en el protocolo. La campaña no modifica código funcional y conserva los resultados originales de los 42 registros formales. Las corridas diagnósticas de 2 s y 30 s del motor DC serie no se conservaron como artefactos separados; se declara en 21.2.1."),
    ]
    return out

def fig_tools() -> Drawing:
    d = Drawing(470, 175)
    bc = VerticalBarChart()
    bc.x = 40; bc.y = 30; bc.width = 390; bc.height = 110
    bc.data = [[14, 26, 6, 6, 11, 5, 1]]
    bc.categoryAxis.categoryNames = ["mpmath", "SciPy", "pyCtrl", "Octave", "ngspice", "motulat.", "OpenSSL"]
    bc.categoryAxis.labels.fontName = "Helvetica"; bc.categoryAxis.labels.fontSize = 5.0
    bc.valueAxis.valueMin = 0; bc.valueAxis.valueMax = 30; bc.valueAxis.valueStep = 5
    bc.valueAxis.labels.fontName = "Helvetica"; bc.valueAxis.labels.fontSize = 6.0
    bc.bars[0].fillColor = NAVY
    bc.barWidth = 10
    bc.barSpacing = 3
    bc.valueAxis.visibleGrid = 1
    bc.valueAxis.gridStrokeColor = colors.HexColor("#D8DDE5")
    d.add(bc)
    for i, v in enumerate([14, 26, 6, 6, 11, 5, 1]):
        d.add(String(bc.x + (i + 0.5) * bc.width / 7, 143, str(v), fontName="Helvetica-Bold", fontSize=6.2, fillColor=NAVY, textAnchor="middle"))
    d.add(String(40, 155, "experimentos con participación de la herramienta (histórico + CC-IVV-21)", fontName="Helvetica-Bold", fontSize=6.4, fillColor=NAVY))
    return d

def benchmarking_section() -> list:
    out = [H1("8. Benchmarking científico internacional")]
    out += [
        P("La Tabla 12 registra las herramientas efectivamente utilizadas, su versión verificada, licencia, papel y número de experimentos en los que participaron, sumando la campaña histórica y CC-IVV-21. Las cifras de participación pueden solaparse: un experimento puede usar mpmath y SciPy a la vez. La campaña histórica aporta 35 contrastes externos de la formulación; CC-IVV-21 aporta 42 contrastes directos, de los cuales 32 ejecutan una biblioteca externa y 10 usan una referencia analítica o una implementación independiente en Python."),
    ]
    out += TBL([
        ["Herramienta", "Versión", "Licencia", "Papel", "Exp.", "Resultado"],
        ["mpmath", "1.4.1", "BSD-3-Clause", "Precisión arbitraria", "14", "Identidad, coenergía, MTPA"],
        ["SciPy", "1.18.1", "BSD-3-Clause", "ODE, optimización, FFT, estadística", "26", "Convergencia, energía, raíces, MTPA"],
        ["Python Control", "0.10.2", "BSD-3-Clause", "LTI, márgenes, discretización", "6", "PM 61,617°; GM 11,310 dB; lazo cerrado"],
        ["GNU Octave + Control", "11.3.0 / 4.3.0", "GPL-3.0+", "Control numérico, PWM, autovalores", "6", "PM 61,6174°; SVM; radios 0,78–0,98"],
        ["ngspice", "47", "GPL-3.0+", "Circuitos y conmutación", "11", "Rectificador, RC, buck, puente, boost, inversor"],
        ["OpenSSL", "sistema", "Apache-2.0", "SHA-256", "1", "Hash idéntico"],
        ["motulator", "0.30.0", "MIT", "Máquinas PMSM e inducción", "5", "Régimen, par–flujo, par–deslizamiento"],
        ["OpenModelica", "no usado", "—", "Modelos multifísicos", "0", "Sin resultados atribuidos"],
    ], [86, 76, 78, 110, 34, 115], "Tabla 12. Herramientas de contraste, versiones, licencias y participación efectiva (histórico + CC-IVV-21).", font=6.5)
    out += [
        P("mpmath se utilizó para identidades algebraicas, derivadas de coenergía, cuadratura y forma cerrada de MTPA. SciPy aportó solve_ivp, Radau, optimize, raíces, FFT y estadística. Python Control resolvió márgenes, discretización, respuesta temporal y el lazo cerrado de corriente. GNU Octave con Control 4.3.0 reprodujo los márgenes de B14, calculó PWM y autovalores discretos. ngspice resolvió rectificador, descarga RC, buck, puente H, boost, falla de interruptor, frenado e inversor conmutado. OpenSSL verificó el SHA-256 de la serialización canónica. motulator 0.30.0 se ejecutó en cinco experimentos de PMSM e inducción mediante sus funciones magnéticas."),
        P("motulator se utiliza como modelo de máquina, no como accionamiento completo: no se le atribuye control, modulación ni dinámica de convertidor. OpenModelica no se utilizó y no se le atribuye ningún resultado. Esta distinción es obligatoria: una herramienta disponible no es una herramienta ejecutada, y una referencia bibliográfica no es un contraste. En los diez experimentos de referencia analítica o implementación independiente en Python no se ejecuta el modelo de SciPy o mpmath, aunque la evidencia histórica los mencione; el Anexo D.3 identifica cada caso."),
        P("La independencia se declara en los ejes N/I/M. mpmath, SciPy, python-control y Octave son N2/I2; ngspice es N2/I2/M1; OpenSSL es N2/I2. La coincidencia de literatura se declara como riesgo residual. Las herramientas no se incorporan al producto ni a su cadena de compilación: se ejecutan en un entorno aislado o en el sistema, y sus resultados se registran como artefactos."),
        FIG(fig_tools(), "Figura 6. Experimentos con participación de cada herramienta, sumando la campaña histórica y CC-IVV-21. Las participaciones pueden solaparse."),
        P("La Tabla 13 resume la matriz de capacidades contrastadas por herramienta. El detalle por experimento está en el Anexo E."),
    ]
    out += TBL([
        ["Herramienta", "Capacidades contrastadas", "Ejemplos"],
        ["mpmath", "Álgebra, coenergía, precisión", "IVV-01-01, IVV-02-03, IVV-18-04"],
        ["SciPy", "ODE, optimización, FFT, estadística", "IVV-02-01, IVV-08-01, IVV-14-02"],
        ["python-control", "Márgenes, estabilidad, respuesta", "IVV-10-01, IVV-10-04, IVV-14-01"],
        ["Octave", "Márgenes complementarios", "IVV-20-04"],
        ["ngspice", "Circuitos y conmutación", "IVV-03-01, IVV-07-01, IVV-07-02"],
        ["OpenSSL", "Integridad SHA-256", "IVV-01-05"],
        ["motulator", "PMSM, inducción, par–flujo, par–deslizamiento", "CC21-3-01/02/03/05/06"],
        ["ngspice", "Inversor promediado, buck, rectificador", "CC21-5-04/05/06"],
        ["Octave", "PWM, SVM, rizado, autovalores", "CC21-5-01/02/03/07, CC21-6-06"],
    ], [90, 220, 160], "Tabla 13. Matriz resumida de capacidades contrastadas por herramienta.", font=6.8)
    return out

def precision_section() -> list:
    out = [H1("9. Precisión, errores, convergencia, estabilidad y conservación energética")]
    out += [
        P("La precisión se evalúa con el margen normalizado m de la ecuación (37). El máximo histórico es 0,583; el máximo original de 1,383 corresponde a la NC-B de IVV-05-06 y se conserva como evidencia histórica. CC-IVV-21 añade un máximo de 0,947 en CC21-6-04, el error angular del observador back-EMF. Un margen inferior a 1 no demuestra exactitud física; demuestra que la diferencia observada cabe en la banda pre-registrada para las condiciones del experimento."),
        P("La convergencia RK4 se midió con la ecuación y′= −y, solución exacta e<super>−t</super>. La Tabla 14 y la Figura 7 muestran el error absoluto y el orden observado. El orden se mantiene por encima de 4,0; el error en el paso más fino es 7,56×10<super>-11</super>."),
    ]
    out += TBL([
        ["Paso h", "Error absoluto", "Orden observado"],
        ["0,1", "3,332×10<super>-7</super>", "—"],
        ["0,05", "1,998×10<super>-8</super>", "4,060"],
        ["0,025", "1,223×10<super>-9</super>", "4,030"],
        ["0,0125", "7,563×10<super>-11</super>", "4,015"],
    ], [110, 170, 160], "Tabla 14. Convergencia de RK4 en y′=−y, y(0)=1.", font=7.0)
    out += FIG(fig_rk4(), "Figura 7. Error absoluto de RK4 frente al paso en escala logarítmica. La pendiente observada es próxima a 4.")
    out += [
        P("La Tabla 15 resume errores representativos por dominio. Los valores son cotas observadas, no garantías globales. Las condiciones y tolerancias exactas están en el Anexo D."),
    ]
    out += TBL([
        ["Dominio", "Métrica", "Resultado", "Lectura"],
        ["Circuitos", "Rectificador, media", "m=0,0064", "Dentro de TP-C"],
        ["Circuitos", "RC, NRMSE", "5,55×10<super>-6</super>", "Modelo y analítico coinciden"],
        ["Circuitos", "Buck, media", "m=0,0186", "Dentro de TP-C"],
        ["Mecánica", "Inercia reflejada", "0", "Identidad exacta"],
        ["Mecánica", "Fricción, régimen", "0,0025", "Dentro de TP-B"],
        ["Térmica", "Equilibrio RC", "3,5×10<super>-6</super>", "Dentro de TP-B"],
        ["Máquinas", "DC, corriente", "1,1×10<super>-5</super>", "Dentro de TP-B"],
        ["Máquinas", "PMSM, iq", "0,038", "Dentro de TP-B"],
        ["Control", "PM / GM", "61,617° / 11,310 dB", "Dentro de TC"],
        ["Control", "Sobreimpulso / asentamiento", "5,77 % / 0,093 s", "Dentro de TC"],
        ["MTPA", "Error relativo id", "2,77×10<super>-7</super>", "Dentro de TO"],
        ["Energía", "Residual RC", "2,2×10<super>-4</super>", "Conservación"],
        ["Frenado", "Residual RC", "8,8×10<super>-4</super>", "Conservación"],
        ["PMSM directo", "SPM, régimen", "m 0,144", "Dentro de P4"],
        ["Inducción directa", "Par, régimen", "m 0,074", "Dentro de P4"],
        ["Observador directo", "Ángulo, 0,5°", "0,008260 rad; m 0,947", "Dentro de P6"],
        ["Control directo", "Lazo cerrado", "m 0,618; 9,71 %", "Dentro de P6"],
        ["MTPA directo", "id, frontera", "m 0,179; 4,3×10<super>-10</super>", "Dentro de P7"],
    ], [85, 150, 120, 120], "Tabla 15. Errores y márgenes representativos por dominio histórico y directo.", font=6.7)
    out += [
        P("La estabilidad histórica se evaluó con márgenes continuos y discretos, barrido paramétrico ±20 %, Monte Carlo de 300 muestras y retardo de 1 ms. El mínimo margen de fase fue 48,788° y el de ganancia 7,610 dB; la Monte Carlo dio p05 de 51,686° y 8,301 dB. El radio espectral discreto fue 1,00000000001: la matriz evaluada es la del lazo cerrado PI+planta+retardo discretizada por ZOH a 1 ms, el polo z=1 es el integrador y el exceso 1e−11 es redondeo de doble precisión. Se declara estabilidad marginal en el integrador, no asintótica; el retardo de 1 ms mantuvo radio 0,99999999993. Estos resultados no son una garantía de estabilidad global ni de robustez física."),
        P("CC21-6-06 evaluó un sistema distinto: el lazo de corriente linealizado, sin retardo explícito, para periodos de 0,1, 0,2, 0,5 y 1 ms. Los radios espectrales fueron 0,9753, 0,9512, 0,8825 y 0,7788, todos menores que uno; la clasificación estable de Octave coincidió con la convergencia del lazo del producto en los cuatro casos. No se atribuye estabilidad asintótica a ningún sistema con radio igual o superior a uno. La diferencia con IVV-10-02 no es una contradicción: son matrices distintas, con y sin retardo explícito. La atribución del radio unitario histórico al integrador y al redondeo se sustenta en la matriz y los autovalores registrados; no se presenta como una explicación no demostrada."),
        P("El error angular del observador back-EMF fue 0,008260 rad (0,473°) frente a la tolerancia de 0,5° (0,008727 rad), con velocidad 99,9995 rad/s frente a 100 rad/s y 100 muestras válidas. El margen 0,947 es el máximo de CC-IVV-21 y no autoriza a declarar observabilidad global ni funcionamiento a velocidad cero: por debajo del umbral de FEM el observador declara la estimación no válida."),
        P("La conservación energética se comprobó en la descarga RC, el frenado y el acoplamiento multieje. Los residuales relativos fueron 2,2×10<super>-4</super>, 8,8×10<super>-4</super> y una energía final de 1,9×10<super>-21</super> J en el multieje sin excitación. La incertidumbre se declara con U=2u<sub>c</sub>; no se oculta la incertidumbre del comparador."),
    ]
    return out

def performance_section() -> list:
    out = [H1("10. Rendimiento, eficiencia y recursos computacionales")]
    out += [
        P("El rendimiento se midió en host, no en hardware objetivo. La Tabla 16 recoge la campaña CC-IVV-18: avance de simulación de 1 ms y captura de estado en un proceso FamilyRuntime. La Figura 8 muestra la latencia de avance. El snapshot es dos órdenes de magnitud más rápido que el avance y no domina el coste."),
        P("Condiciones de medición: Mac mini Mac14,3, Apple M2, 8 GiB de RAM, macOS 27.2.1, Python 3.15.3, extensión pybind11 compilada con -O2; proceso único, 500 muestras por operación, cronometraje con time.perf_counter_ns() y sin calentamiento explícito. Se reportan p50, p95 y máximo. El máximo de 1,010 ms para un avance de 1 ms es latencia de reloj en host, no un plazo de tiempo real: no se declara WCET, jitter físico ni garantía de tiempo real duro. La API, PostgreSQL y los informes se midieron por separado en las condiciones de la Tabla 17."),
        P("CC-IVV-21 midió la sonda sobre el código original en el mismo equipo: PMSM, 20.000 pasos, 0,014 s de pared y 1,85 MB de RSS; inducción, 10.000 pasos, 0,007 s y 1,85 MB; DC, 10.000 pasos, 0,014 s y 2,02 MB. Son tiempos de pared de la sonda, no de la aplicación completa ni de hardware industrial, y no incluyen el comparador ni el análisis. La campaña produjo 56 archivos y 345,4 KiB de evidencia; los manifiestos son ocho de oleada y uno global."),
    ]
    out += TBL([
        ["Indicador", "p50", "p95", "Máximo"],
        ["Avance de 1 ms (ms)", "0,929", "0,969", "1,010"],
        ["Snapshot (ms)", "0,003667", "0,004333", "0,031583"],
        ["RSS del proceso", "18.448.384 bytes", "—", "—"],
    ], [160, 90, 90, 90], "Tabla 16. Rendimiento de FamilyRuntime en host durante CC-IVV-18.", font=7.0)
    out += FIG(fig_performance(), "Figura 8. Latencia de avance de simulación de 1 ms: p50, p95 y máximo.")
    out += [
        P("La Tabla 17 recupera mediciones históricas verificables de otros componentes. No se repitieron benchmarks en esta campaña; se citan como evidencia existente. Las condiciones completas están en la documentación de B27 y CC-PROD."),
    ]
    out += TBL([
        ["Componente", "Métrica reportada", "Condición"],
        ["Núcleo C++20 / B27", "600.000 ciclos en 10 min virtuales; 0 asignaciones; ≈30,2 ns/ciclo host", "Host, no WCET"],
        ["API / CC-PROD", "898 rps; p99 74,7 ms", "10 conexiones, local"],
        ["Persistencia / CC-PROD", "242,4 proyectos/s; 238,2 revisiones/s", "100 activos, 8 hilos"],
        ["Informes / CC-PROD", "138,2–138,4 exportaciones/s; p95 65,5/68,8 ms", "8 hilos, 25.627 muestras"],
        ["PostgreSQL / V-B", "3.932 op/s; p95 3,6 ms", "Pool de 10 conexiones"],
        ["Respaldo / CC-PROD", "pg_dump/restore 0,097 s; PITR 0,245 s", "Local, no AWS"],
        ["Snapshot / CC-IVV-18", "p95 4,33 µs", "FamilyRuntime, host"],
        ["Sonda PMSM / CC-IVV-21", "20.000 pasos; 0,014 s; RSS 1,85 MB", "Apple M2, código original"],
        ["Sonda inducción / CC-IVV-21", "10.000 pasos; 0,007 s; RSS 1,85 MB", "Apple M2, código original"],
        ["Sonda DC / CC-IVV-21", "10.000 pasos; 0,014 s; RSS 2,02 MB", "Apple M2, código original"],
    ], [115, 240, 115], "Tabla 17. Mediciones de rendimiento y sus condiciones (histórico + CC-IVV-21).", font=6.7)
    out += [
        P("La eficiencia de la campaña se planificó con dos presupuestos: inicial 61 h de CPU y 6,7 GB; optimizado 42,5 h y 4,2 GB. El consumo efectivo documentado es una ventana de reloj de 28 min 54 s (con 28 min 21 s cubiertos por los timestamps JSON y 33 s de preparación) y 5,8 MB de evidencias. No se midió tiempo acumulado de CPU por oleada. Por tanto, no se calcula un ahorro de CPU comparando horas presupuestadas con tiempo de reloj: son magnitudes distintas. La Tabla 18 separa las magnitudes."),
    ]
    out += TBL([
        ["Magnitud", "Inicial", "Optimizado", "Efectivo documentado"],
        ["CPU presupuestada", "61 h", "42,5 h", "No medida por oleada"],
        ["Almacenamiento presupuestado", "6,7 GB", "4,2 GB", "5,8 MB en disco"],
        ["Ventana de reloj", "—", "—", "28 min 54 s"],
        ["Manifiestos SHA-256", "—", "—", "29 archivos: 20 históricos + 8 de oleada + 1 global"],
        ["Entradas de verificación", "—", "—", "152: 73 históricas + 79 de CC-IVV-21"],
        ["Entradas redundantes", "—", "—", "24: artefactos repetidos en oleada y global"],
        ["Archivos con cobertura múltiple", "—", "—", "24 artefactos (oleada + global)"],
        ["Archivos únicos verificados", "—", "—", "128: 73 históricos + 55 de CC-IVV-21"],
        ["Evidencias CC-IVV-21", "—", "—", "56 archivos; 345,4 KiB"],
    ], [130, 85, 85, 150], "Tabla 18. Presupuesto y consumo efectivo: magnitudes separadas.", font=7.0)
    out += [
        P("El presupuesto económico adicional de CC-IVV-21 fue COP 0: no se adquirieron licencias, servicios ni hardware; las herramientas son gratuitas y se ejecutaron localmente. Los benchmarks no permiten declarar WCET, jitter, tiempo real duro ni comportamiento en hardware objetivo. El firmware ESP32-S3 se compiló y enlazó, pero no se flasheó ni se energizó. La API y PostgreSQL se midieron en host. El coste de la sonda CC-IVV-21 es tiempo de pared de un ejecutable de validación, no coste del producto en operación. Estas distinciones se mantienen en las conclusiones."),
    ]
    return out

def capabilities_section() -> list:
    out = [H1("11. Capacidades tecnológicas y aplicaciones industriales potenciales")]
    out += [
        P("ControlCore implementa siete familias y 16 variantes, control de velocidad, posición, par y corriente, conmutación, arranque, frenado e inversión; protecciones eléctricas, térmicas, mecánicas, de realimentación y alimentación; configuración, diagnóstico, comunicaciones, API, interfaz, reportes, ingeniería de proyectos, dimensionamiento, aplicaciones, sintonización, secuencias SFC/GRAFCET y puesta en marcha virtual. La matriz completa está en el Anexo C."),
        P("La Tabla 19 resume las aplicaciones industriales modeladas. Las leyes de carga son deterministas y parametrizables; no sustituyen la curva de un fabricante ni la validación de una instalación concreta."),
    ]
    out += TBL([
        ["Aplicación", "Modelo", "Uso potencial"],
        ["Transportador", "masa, fricción, inclinación, polea, reductor", "manejo de materiales"],
        ["Bomba centrífuga", "Q∝n; H∝n²; P∝QH", "bombeo industrial"],
        ["Ventilador", "Q∝n; Δp∝n²; P∝QΔp", "ventilación y extracción"],
        ["Compresor", "isentrópico/politrópico; QΔp delimitado", "aire comprimido"],
        ["Elevación", "gravedad, radio, contrapeso, freno", "grúas y elevadores"],
        ["Posicionamiento", "perfil trapezoidal/S-curve, precisión", "máquinas y ejes"],
        ["Bobinado", "radio variable, tensión, ancho, conicidad", "textil y cables"],
        ["Multieje", "offset, ratio, acoplamiento flexible", "sincronización coordinada"],
    ], [90, 255, 125], "Tabla 19. Aplicaciones industriales modeladas y uso potencial.", font=6.6)
    out += [
        P("La Tabla 20 delimita las tres capacidades que no alcanzan cobertura computacional completa. No son fallas del código: requieren calibración experimental, HIL físico o acceso a una edición normativa."),
    ]
    out += TBL([
        ["Capacidad", "Límite", "Evidencia requerida"],
        ["SEN-05", "Calibración experimental de sensores", "Banco físico, patrones e incertidumbre"],
        ["FW-04", "HIL físico y adaptación de hardware", "Placa, instrumentación y ensayo no energizado"],
        ["COM-04", "Conformidad PROFINET", "Edición y texto de la especificación"],
    ], [85, 210, 175], "Tabla 20. Capacidades delimitadas por acceso físico o normativo.", font=6.8)
    out += [
        P("Las aplicaciones son virtuales y los parámetros son de referencia o virtuales. No se declara aptitud para una máquina, instalación o proceso específico. La integración real requiere análisis de riesgos, protecciones eléctricas, EMC, térmica, validación HIL y ensayos físicos."),
    ]
    return out

def fundamentals_section() -> list:
    out = [H1("12. Los seis fundamentos de calidad de makeAutomatic")]
    out += [
        P("Los seis fundamentos son la metodología institucional de ingeniería y calidad de makeAutomatic. No son un checklist: cada uno exige evidencia verificable, límites declarados y decisiones arquitectónicas coherentes. La Tabla 21 resume la evidencia cuantitativa y la sección desarrolla su significado."),
    ]
    out += TBL([
        ["Fundamento", "Materialización", "Evidencia cuantitativa"],
        ["I. Corrección técnica y funcional", "Modelos, control, protecciones, estados y API", "133 registros (91+42); 41 C + 1 C*; 23/359 protección; 13/484 firmware"],
        ["II. Eficiencia computacional", "Núcleo determinista, paso fijo, 0 asignaciones en control", "p95 0,969 ms; snapshot 4,33 µs; RSS 18,4 MB"],
        ["III. Calidad arquitectónica", "Separación de capas, contratos, HAL, persistencia pasiva", "16 variantes; 0 cambios de código; 29 manifiestos y 128 archivos verificados"],
        ["IV. Fundamentación y validación científica", "Fuentes, ecuaciones, contraste externo y revalidación", "35 formulación; 32 salida; 42 directos; máximo m 0,583/0,947"],
        ["V. Integridad y persistencia", "SHA-256, doble ranura, auditoría append-only, PostgreSQL", "128 archivos únicos, 0 discrepancias; 39 pruebas PostgreSQL"],
        ["VI. Seguridad y resiliencia", "Protecciones, watchdog, estados seguros, fallas", "272 comprobaciones de escenarios; 49 de robustez"],
    ], [130, 190, 160], "Tabla 21. Evidencia de los seis fundamentos permanentes.", font=6.7)
    out += [
        H2("12.1 Corrección técnica y funcional"),
        P("La corrección se demuestra con modelos que reproducen formas estándar, control que sigue referencias dentro de banda, protecciones que disparan y rearman con evidencia, y estados que no reanudan automáticamente. La campaña no encontró defectos funcionales nuevos en el alcance computacional; las tres NC-B fueron de métrica y se revalidaron. La corrección no se declara para hardware real ni para una instalación específica."),
        H2("12.2 Eficiencia computacional"),
        P("El núcleo usa tiempo entero, paso fijo y RK4; la tarea de control no asigna memoria dinámica. El avance de 1 ms tiene p95 0,969 ms y el snapshot 4,33 µs en host. Los benchmarks históricos reportan 600.000 ciclos en 10 min virtuales, 0 asignaciones y ≈30,2 ns/ciclo. No se declara WCET ni jitter físico."),
        H2("12.3 Calidad arquitectónica"),
        P("La arquitectura separa núcleo, modelos, potencia, control, protecciones, estados, comunicaciones, API, UI y persistencia. Los contratos B6/B13 fijan el modelo físico, el reloj, la adquisición, el encoder, la actuación y la comunicación; los adaptadores HAL permiten host, ESP32-S3 y SCL sin introducir dependencias en el núcleo. El ciclo crítico no depende de la API, la UI ni PostgreSQL: el controlador conserva autonomía si la base de datos no está disponible, y B17 bloquea cambios críticos cuando no puede auditarlos. La campaña no modificó código funcional, conservó los contratos y verificó 128 archivos únicos mediante 29 manifiestos. La matriz de 103 capacidades permite auditar la trazabilidad."),
        H2("12.4 Fundamentación y validación científica"),
        P("Cada ecuación relevante tiene fuente autorizada o derivación formal; cada experimento declara comparador, condiciones, métrica y tolerancia. La campaña histórica combinó 35 contrastes externos de la formulación, 25 controles analíticos, 14 pruebas funcionales o sondas, 13 controles numéricos y 4 auditorías. CC-IVV-21 añadió 42 contrastes directos del código productivo, de los cuales 32 ejecutan una biblioteca externa y 10 una referencia analítica o independiente. La distinción impide inflar el número de contrastes independientes. Los máximos son 0,583 histórico y 0,947 directo."),
        H2("12.5 Integridad y persistencia"),
        P("La configuración usa SHA-256 y doble ranura; la auditoría es append-only y encadenada; PostgreSQL usa migraciones, transacciones, FKs y bloqueos. La campaña verificó 128 archivos únicos mediante 29 manifiestos, sin discrepancias. Las pruebas PostgreSQL históricas cubren atomicidad, concurrencia, retención, archivo, respaldo y PITR. No se declara AWS desplegado ni tolerancia a fallos físicos."),
        H2("12.6 Seguridad y resiliencia"),
        P("Las protecciones tienen prioridad sobre el control; el watchdog y los estados seguros evitan la reanudación automática; las fallas de sensores, alimentación y comunicaciones se tratan explícitamente. La campaña ejecutó 23 casos/359 comprobaciones de protección, 272 comprobaciones de escenarios, 13/484 de firmware y 6/49 de robustez. No se declara seguridad funcional certificada, PL/SIL ni conformidad IEC 61508/ISO 13849."),
    ]
    return out

def discussion_section() -> list:
    out = [H1("13. Discusión científica")]
    out += [
        P("La campaña permite afirmar que, dentro de los dominios y condiciones declarados, los modelos y algoritmos de ControlCore reproducen formas estándar, conservan magnitudes y energía, mantienen márgenes de estabilidad y se comportan de forma determinista. No permite afirmar que el producto sea seguro, apto para una instalación industrial o conforme a una norma. La diferencia entre ambas afirmaciones es el núcleo de este white paper."),
        P("El resultado más relevante no es un número aislado, sino la coherencia de la cadena de evidencia. Las transformadas se contrastan con identidades exactas; los circuitos con ngspice y balances; las máquinas con ecuaciones de régimen y snapshots de FamilyRuntime; el control con python-control y Octave; las protecciones con suites C++ y fallas; la integridad con SHA-256 y PostgreSQL. Cada eslabón tiene un nivel de evidencia y una independencia declarada."),
        P("Las tres NC-B iniciales ilustran el valor del método. Una lectura apresurada habría concluido que el paso a paso perdía velocidad. El análisis de la velocidad instantánea, la media de régimen y la derivada de posición mostró que el movimiento cumplía y que la métrica era incorrecta para un requisito de régimen. La revalidación no cambió el código ni la tolerancia: cambió la métrica por la que estaba pre-registrada. Los resultados originales se conservaron. Esta es la conducta científica esperada: no ocultar la discrepancia, identificar la causa y separar el fenómeno físico de la medición."),
        P("La distinción entre 35 contrastes externos de la formulación, 25 controles analíticos, 14 pruebas funcionales o sondas, 13 controles numéricos y 4 auditorías evita una conclusión inflada. Los 91 registros históricos no son 91 validaciones independientes. CC-IVV-21 añade 42 contrastes directos, pero tampoco son 42 validaciones experimentales: 32 ejecutan una biblioteca y 10 una referencia analítica o independiente. La mayor parte de la evidencia sigue siendo computacional; no hay evidencia experimental física. El white paper no convierte la cantidad de registros en una garantía de calidad."),
        P("La comparación internacional mejoró con CC-IVV-21. motulator 0.30.0 se ejecutó en cinco experimentos de PMSM e inducción mediante sus funciones magnéticas; no se ejecutó un accionamiento completo de motulator ni se le atribuye control o modulación. OpenModelica no se utilizó. Las herramientas ejecutadas tienen independencia numérica y de implementación, pero comparten literatura y supuestos. La coincidencia con una herramienta no demuestra que el modelo sea la realidad; demuestra que dos implementaciones independientes coinciden dentro de una banda. La validación experimental sigue siendo el eslabón ausente."),
        P("En términos de ingeniería, el producto está preparado para una siguiente fase: identificación de parámetros de fabricante, HIL, ensayos térmicos y EMC, análisis de riesgos y evaluación normativa. La campaña no autoriza a omitir esos pasos. Su aportación es reducir la incertidumbre computacional antes de gastar recursos en el banco físico."),
    ]
    return out

def limits_section() -> list:
    out = [H1("14. Alcance, limitaciones y validaciones experimentales pendientes")]
    out += [
        P("El alcance de este documento es la evidencia computacional, numérica, funcional y de rendimiento en host. Las limitaciones se declaran como delimitaciones objetivas del alcance tecnológico, no como condiciones editoriales."),
    ]
    out += TBL([
        ["Límite", "Descripción", "Consecuencia"],
        ["SEN-05", "Calibración experimental de sensores", "No se declara exactitud metrológica"],
        ["FW-04", "HIL físico y adaptación de hardware", "No se declara comportamiento en placa"],
        ["COM-04", "Conformidad PROFINET", "No se declara conformidad normativa"],
        ["Térmica", "Sin ensayo térmico experimental", "Coeficientes a identificar"],
        ["EMC", "Sin ensayo electromagnético", "No se declara robustez EMC"],
        ["Seguridad funcional", "Sin análisis de riesgos ni certificación", "No se declara PL/SIL"],
        ["Hardware", "ESP32-S3 compilado, no flasheado", "Sin WCET, jitter ni validación física"],
        ["Datos de fabricante", "Parámetros virtuales o de referencia", "Conclusiones condicionales"],
        ["motulator", "Ejecutado en 5 contrastes de PMSM e inducción", "Solo modelo magnético, no accionamiento completo"],
        ["OpenModelica", "No utilizado", "Sin resultados atribuidos"],
        ["Variantes sin contraste individual", "Shunt, rotor bobinado, PM, VR, mapa tabulado", "Se declaran informativas; no se extrapola conformidad"],
    ], [95, 220, 145], "Tabla 22. Delimitaciones del alcance científico y tecnológico.", font=6.8)
    out += [
        P("No se declara certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL, aval universitario ni aptitud industrial. No se atribuye revisión científica humana externa. La publicación y el uso comercial corresponden a makeAutomatic; este documento no sustituye un proceso de certificación."),
        P("Las validaciones pendientes para una aplicación industrial son: identificación de parámetros de fabricante; ensayos térmicos y de pérdidas; EMC; HIL con hardware real; análisis de riesgos conforme a la norma aplicable; evaluación de seguridad funcional; y validación en la instalación. Cada una exige instrumentación, condiciones controladas y evidencia propia."),
    ]
    return out

def conclusions_section() -> list:
    out = [H1("15. Conclusiones")]
    out += [
        P("ControlCore dispone de una base científica trazable para siete familias y 16 variantes de máquinas, electrónica de potencia, control vectorial, MTPA, debilitamiento, observadores, protecciones, estados, dimensionamiento y multieje. La campaña CC-IVV inventarió 103 capacidades, ejecutó 91 registros históricos y cubrió 100 capacidades con experimento directo; tres quedan delimitadas por calibración experimental, HIL físico o conformidad PROFINET. CC-IVV-21 añadió 42 contrastes directos del código productivo: 41 estrictos y uno con salvedad metodológica."),
        P("Los 91 registros históricos son conformes después de la revalidación CC-IVV-20. La evidencia histórica incluye 35 contrastes externos de la formulación, 25 controles analíticos, 14 pruebas funcionales o sondas, 13 controles numéricos y 4 auditorías. CC-IVV-21 aporta 42 contrastes directos: 32 ejecutan una biblioteca externa (motulator, SciPy, mpmath, python-control, Octave o ngspice) y 10 una referencia analítica o una implementación independiente. El margen máximo histórico es 0,583; el máximo directo es 0,947. Los márgenes del lazo B14 son 61,617° y 11,310 dB, reproducidos por Python Control y GNU Octave. La convergencia RK4 tiene orden 4,015. La integridad de 128 archivos únicos verificados por 29 manifiestos SHA-256 no presenta discrepancias."),
        P("Las tres no conformidades iniciales se explican por el uso de velocidad instantánea frente a una tolerancia de régimen; la media de 200 ms y la posición cumplen. Los resultados originales se conservan y la revalidación aplica la métrica pre-registrada. La sonda aislada del observador back-EMF resolvió IVV-11-05 con error de ángulo 0,0087 rad y de velocidad 0,4895 rad/s. No se modificó código funcional."),
        P("El producto no se declara certificado, seguro para una instalación concreta ni apto para uso industrial. La validación experimental, térmica, EMC, HIL, de seguridad funcional y normativa sigue siendo necesaria. La contribución de este white paper es demostrar que la base computacional es rigurosa, reproducible y honesta sobre sus límites, y que está preparada para la siguiente fase de validación física."),
    ]
    return out

def bibliography_section() -> list:
    out = [H1("16. Bibliografía científica")]
    refs = [
        ("J. L. Kirtley, <i>MIT 6.685 Electric Machines</i>, Class Notes 4, 6, 7, 9 y 10, MIT OpenCourseWare, otoño 2013."),
        ("D. J. Perreault, <i>MIT 6.622 Power Electronics</i>, lecciones 5–8, 15–17, 20 y 23, MIT OpenCourseWare, primavera 2023."),
        ("K. J. Åström y R. M. Murray, <i>Feedback Systems: An Introduction for Scientists and Engineers</i>, 2.ª ed., 2020, §5.3, §10.3, §11.3–11.5."),
        ("K. M. Lynch y F. C. Park, <i>Modern Robotics: Mechanics, Planning, and Control</i>, Cambridge University Press, preprint 2017, §3.3.1, §5.2, §8.9.1, §9.2.2."),
        ("T. A. Driscoll y R. J. Braun, <i>Fundamentals of Numerical Computation</i>, SIAM, 2018, §3.2, §4.2, §5.2, §6.2, §6.4, §11.3."),
        ("R. W. Erickson y D. Maksimović, <i>Fundamentals of Power Electronics</i>, 3.ª ed., Springer, 2020."),
        ("P. C. Krause, O. Wasynczuk, S. D. Sudhoff y S. Pekarek, <i>Analysis of Electric Machinery and Drive Systems</i>, 3.ª ed., Wiley–IEEE Press, 2013."),
        ("R. Krishnan, <i>Permanent Magnet Synchronous and Brushless DC Motor Drives</i>, CRC Press, 2010."),
        ("R. Krishnan, <i>Switched Reluctance Motor Drives: Modeling, Simulation, Analysis, Design, and Applications</i>, CRC Press, 2001."),
        ("C. Canudas de Wit, H. Olsson, K. J. Åström y P. Lischinsky, «A new model for control of systems with friction», <i>IEEE Transactions on Automatic Control</i>, 40(3):419–425, 1995, DOI 10.1109/9.376053."),
        ("J. Nocedal y S. J. Wright, <i>Numerical Optimization</i>, 2.ª ed., Springer, 2006, DOI 10.1007/978-0-387-40065-5."),
        ("G. H. Golub y C. F. Van Loan, <i>Matrix Computations</i>, 4.ª ed., Johns Hopkins University Press, 2013, ISBN 978-1-4214-0794-4."),
        ("BIPM, <i>The International System of Units (SI Brochure)</i>, 9.ª ed., 2019, §2.3.3–2.3.4."),
        ("JCGM, <i>JCGM 100:2008 — Evaluation of measurement data: Guide to the expression of uncertainty in measurement</i>, 2008, §5.1.2 y §5.2.2."),
        ("JCGM, <i>JCGM 106:2012 — The role of measurement uncertainty in conformity assessment</i>, 2012, §8.2–8.3."),
        ("JCGM, <i>JCGM 101:2008 — Propagation of distributions using a Monte Carlo method</i>, 2008."),
        ("NIST, <i>NIST Special Publication 811 — Guide for the Use of the International System of Units</i>, 2008, cap. 7."),
        ("NIST/SEMATECH, <i>e-Handbook of Statistical Methods</i>, §1.3.5."),
        ("U.S. Department of Energy, <i>DOE-HDBK-1012-92 — Thermodynamics, Heat Transfer, and Fluid Flow</i>, vols. 1–3, 1992."),
        ("NASA Glenn Research Center, <i>Compressor Thermodynamics</i>, 2021."),
        ("J. A. Gubner, <i>An Introduction to Discrete-Time Signal Processing</i>, University of Wisconsin, 2007, §7."),
        ("Modbus Organization, <i>MODBUS Application Protocol Specification V1.1b3</i>, 2012."),
        ("OPC Foundation, <i>OPC UA Specifications</i>, referencia en línea vigente."),
        ("NIST, <i>FIPS 180-4 — Secure Hash Standard (SHS)</i>, 2015, §5.1.1 y §6.2.2."),
        ("IETF, <i>RFC 8785 — JSON Canonicalization Scheme</i>, 2020, §3.2.2.3."),
        ("PostgreSQL Global Development Group, <i>PostgreSQL 18 Documentation</i>, 2026, §5.5, §13.2, §13.3, §19.4, §24.1, §25.3, §32.1, §41.10 y §9.21."),
        ("Aalto University, <i>motulator 0.30.0 — Motor Drive and Grid Converter Simulator</i>, documentación oficial, 2026."),
        ("SciPy Developers, <i>SciPy 1.18.1 Documentation</i>, 2026."),
        ("Python Control Developers, <i>Python Control Systems Library 0.10.2 Documentation</i>, 2026."),
        ("GNU Octave, <i>GNU Octave 11.3.0</i> y <i>control 4.3.0</i>, documentación oficial, 2026."),
        ("ngspice, <i>ngspice-47 User Manual</i>, 2026."),
        ("mpmath Developers, <i>mpmath 1.4.1 Documentation</i>, 2026."),
        ("IEEE, <i>IEEE 754-2019 — Standard for Floating-Point Arithmetic</i>, 2019."),
        ("IEC, <i>IEC 60034 — Rotating electrical machines</i>; <i>IEC 61800 — Adjustable speed electrical power drive systems</i>, familias de referencia, edición no registrada."),
        ("IEC, <i>IEC 61508 — Functional safety</i>; ISO, <i>ISO 13849 — Safety-related parts of control systems</i>, familias de referencia, edición no registrada."),
    ]
    TAGS = ["C","C","C","C","C","T","T","T","T","T","T","T","C","C","C","T","C","C","C","C","C","C","C","C","C","C","H","H","H","H","H","H","N","N","N"]
    URLS = [
        "https://ocw.mit.edu/courses/6-685-electric-machines-fall-2013/",
        "https://ocw.mit.edu/courses/6-622-power-electronics-spring-2023/",
        "https://fbswiki.org/", "https://modernrobotics.northwestern.edu/", "https://fncbook.com/",
        "https://doi.org/10.1007/978-3-030-43881-4", "", "", "",
        "https://doi.org/10.1109/9.376053", "https://doi.org/10.1007/978-0-387-40065-5",
        "https://doi.org/10.56021/9781421407944", "https://www.bipm.org/en/publications/si-brochure",
        "https://www.bipm.org/en/committees/jc/jcgm", "https://www.bipm.org/en/committees/jc/jcgm",
        "https://www.bipm.org/en/committees/jc/jcgm", "", "https://www.itl.nist.gov/div898/handbook/",
        "", "", "", "", "https://reference.opcfoundation.org/", "",
        "https://www.rfc-editor.org/rfc/rfc8785", "https://www.postgresql.org/docs/18/",
        "https://aalto-electric-drives.github.io/motulator/", "https://docs.scipy.org/doc/scipy/",
        "https://python-control.readthedocs.io/", "https://gnu-octave.github.io/pkg-control/",
        "https://ngspice.sourceforge.io/", "https://mpmath.org/",
        "https://standards.ieee.org/ieee/754/6210/", "", "",
    ]
    out.append(P("Etiquetas: C consultada, T contextual, N norma, H herramienta. Los enlaces se incluyen cuando fueron verificados; una etiqueta no implica que toda la obra haya sido consultada.", SMALL))
    for i, ref in enumerate(refs, 1):
        suffix = f' <font size="6.5" color="#5C6675">[{TAGS[i-1]}]</font>'
        if URLS[i-1]:
            suffix += f' <a href="{URLS[i-1]}"><font size="6.5" color="#0B1F3A">enlace</font></a>'
        out.append(Paragraph(f'<a name="ref-{i}"/><b>[{i}]</b>&nbsp;{ref}{suffix}', ParagraphStyle(
            f"Ref{i}", parent=BODY, fontSize=8.2, leading=11.2, leftIndent=14,
            firstLineIndent=-14, spaceAfter=4)))
    out.append(Spacer(1, 6))
    out.append(P("Las fuentes comerciales sin texto accesible se citan por edición y sección cuando la cadena de contraste lo permite. Las normas IEC/ISO se mantienen como familias de referencia y no como base de conformidad, porque no se dispone de edición y texto para todas ellas. Las herramientas se citan por su documentación oficial; su inclusión no implica aval institucional.", SMALL))
    return out

def annex_a() -> list:
    out = [H1("Anexo A. Glosario de símbolos, abreviaturas y unidades")]
    out += [P("La Tabla A.1 reúne los símbolos principales. Las unidades son SI; los ángulos se expresan en radianes salvo indicación en grados. Los subíndices d/q se refieren al marco síncrono; α/β al marco estacionario. Se usa minúscula para magnitudes instantáneas y mayúscula para límites o constantes; T<sub>e</sub> denota par electromagnético, ω<sub>m</sub>/ω<sub>e</sub> velocidad mecánica/eléctrica y m el índice de modulación. La masa se denota m<sub>m</sub> cuando coincide con m. Las unidades compuestas usan el punto medio (N·m, rad/s); la temperatura se expresa en K en las ecuaciones y en °C en la interfaz cuando se indica.")]
    rows = [
        ["Símbolo", "Significado", "Unidad"],
        ["i<sub>a</sub>, i<sub>b</sub>, i<sub>c</sub>", "corrientes de fase", "A"],
        ["i<sub>d</sub>, i<sub>q</sub>", "corrientes en el marco dq", "A"],
        ["v<sub>d</sub>, v<sub>q</sub>", "tensiones en el marco dq", "V"],
        ["ψ", "flujo magnético", "Wb"],
        ["λ", "flujo de imán permanente", "Wb"],
        ["R, L", "resistencia e inductancia", "Ω, H"],
        ["ω<sub>m</sub>, ω<sub>e</sub>", "velocidad mecánica y eléctrica", "rad/s"],
        ["θ<sub>m</sub>, θ<sub>e</sub>", "ángulo mecánico y eléctrico", "rad"],
        ["T<sub>e</sub>, T<sub>carga</sub>", "par electromagnético y de carga", "N·m"],
        ["J, B", "inercia y fricción viscosa", "kg·m², N·m·s/rad"],
        ["T<sub>seca</sub>, ε", "fricción seca y regularización", "N·m, rad/s"],
        ["p", "pares de polos", "—"],
        ["C, G", "capacidad y conductancia térmica", "J/K, W/K"],
        ["V<sub>bus</sub>, D", "tensión de bus y ciclo de trabajo", "V, —"],
        ["m", "índice de modulación o margen normalizado", "—"],
        ["a<sub>tol</sub>, r<sub>tol</sub>", "tolerancia absoluta y relativa", "unidad, —"],
        ["u<sub>c</sub>, U", "incertidumbre combinada y expandida", "unidad"],
        ["Δt, h", "paso temporal", "s"],
        ["N<sub>r</sub>", "número de dientes del rotor", "—"],
        ["I<sub>max</sub>", "corriente máxima", "A"],
        ["E3-S / E3-C", "simulación interna / contraste externo", "—"],
        ["N/I/M", "independencia numérica / implementación / modelo", "—"],
    ]
    out += TBL(rows, [110, 240, 100], "Tabla A.1. Símbolos, significados y unidades.", font=6.8)
    return out

def annex_b() -> list:
    out = [H1("Anexo B. Reproducibilidad y trazabilidad documental")]
    out += [
        P("La evidencia se conserva en validation/ivv/. Cada oleada contiene resultados.json, informe.md, crudo/ y manifiesto.sha256. Las dos últimas rutas de la tabla son relativas a validation/ivv/. Los documentos metodológicos están en docs/05-validacion/ivv/; las fuentes científicas, en docs/scientific/."),
        P("El manifiesto SHA-256 se calcula sobre todos los archivos de la oleada, incluidos los datos crudos comprimidos. El Anexo G y la sección 10 separan el tamaño en disco del tamaño presupuestado. La diferencia 73/74 se explica por una versión intermedia que incluía el binario compilado de la sonda del observador; el binario se retiró para no distribuir artefactos ejecutables y se conservaron el fuente y la salida. El conteo histórico final es 73 archivos verificados: 63 de las oleadas 01–19 y 10 de CC-IVV-20. CC-IVV-21 añade 8 manifiestos de oleada y 1 global. Los 8 manifiestos de oleada contienen 24 entradas; el global contiene 55. En conjunto son 79 entradas y 55 archivos únicos: la diferencia de 24 son entradas redundantes, porque esos 24 artefactos aparecen en su manifiesto de oleada y en el global. Los 24 artefactos tienen cobertura múltiple; los 8 manifiestos de oleada son archivos distintos, listados solo en el global, y no son entradas redundantes. En total: 29 archivos de manifiesto, 152 entradas (73 históricas + 79 de CC-IVV-21) y 128 archivos únicos verificados (73 + 55); el manifiesto global se excluye a sí mismo. La evidencia CC-IVV-21 ocupa 56 archivos y 345,4 KiB."),
        P("Los resultados originales de las oleadas 05, 06 y 11 se conservan con sus NC-B. La revalidación CC-IVV-20 añade registros nuevos; no sobrescribe los anteriores. Las tolerancias no se modificaron. La métrica de régimen de 200 ms es la pre-registrada en la aceptación de familias."),
    ]
    out += TBL([
        ["Elemento", "Ubicación", "Verificación"],
        ["Protocolo", "CC-IVV-00-PROTOCOLO.md", "Revisión documental"],
        ["Inventario", "CC-IVV-00-INVENTARIO.md", "103 capacidades"],
        ["Trazabilidad", "CC-IVV-00.1-TRAZABILIDAD.md", "103/103"],
        ["Tolerancias", "CC-IVV-00.1-TOLERANCIAS.md", "P1–P13"],
        ["Resultados", "CC-IVV-*/resultados.json", "91 históricos + 42 directos"],
        ["Manifiestos históricos", "CC-IVV-*/manifiesto.sha256", "20 archivos; 73 entradas; 0 discrepancias"],
        ["Manifiestos CC-IVV-21", "CC-IVV-21/*/manifiesto.sha256 + global", "9 archivos; 79 entradas; 0 discrepancias"],
        ["Dictamen", "CC-IVV-20-DICTAMEN.md", "Actualizado"],
        ["Contraste directo", "CC-IVV-21/CC-IVV-21.0-PROTOCOLO.md", "42 experimentos pre-registrados"],
        ["Resultados directos", "CC-IVV-21/CC-IVV-21.1–21.8/resultados.json", "41/42 estrictos; 1 con salvedad"],
        ["Cobertura múltiple", "manifiestos de oleada + global", "24 artefactos; 24 entradas redundantes"],
    ], [95, 250, 120], "Tabla B.1. Trazabilidad documental de la evidencia.", font=6.8)
    return out

def annex_c() -> list:
    out = [H1("Anexo C. Matriz completa de las 103 capacidades tecnológicas")]
    inv = load_inventory()
    blocked = {"SEN-05", "FW-04", "COM-04"}
    rows = [["ID", "Capacidad", "Evidencia / estado"]]
    for r in inv:
        state = "Delimitada" if r["id"] in blocked else "Con experimento"
        rows.append([r["id"], r["capability"], f'{r["evidence"]}; {state}'])
    out += [P("La matriz se organiza por identificador, capacidad y evidencia. Las tres capacidades delimitadas no son fallas: requieren calibración experimental, HIL físico o una edición normativa.")]
    out += TBL(rows, [40, 210, 210], "Tabla C.1. Matriz de 103 capacidades.", font=6.2)
    return out

def annex_d() -> list:
    out = [H1("Anexo D. Resultados individuales de experimentos y auditorías")]
    ids, recs = load_results()
    rows = [["ID", "Clase", "Orig.", "Final", "Comparador", "Resultado"]]
    corrected = {"IVV-05-06", "IVV-06-01", "IVV-11-06", "IVV-11-05", "IVV-19-02"}
    for e in ids:
        r = recs.get(e, {})
        cls = evidence_class(e, r)
        status = r.get("status", "—")
        final = "C" if e in corrected else status
        tool = r.get("comparator", {}).get("tool", "—")
        if e == "IVV-11-05":
            tool = "Sonda C++ aislada; original B"
        result = metric_summary(r)
        if e == "IVV-19-02":
            tool = "Auditoría CC-IVV-20"
            result = "0 NC tras revalidación"
        if e == "IVV-19-04":
            result = "Dictamen consolidado"
        if e == "IVV-19-01":
            result = "91 planificados; 87 ejecutados; 4 auditorías"
        if e == "IVV-19-03":
            result = "Sin certificación, PL/SIL, conformidad ni aptitud industrial; validación física no ejecutada"
        if e == "IVV-18-06":
            result = "UI: 111 pruebas superadas"
        rows.append([e, cls, status, final, tool, result])
    out += [P("La tabla contiene los 91 registros planificados y conserva el estado original de cada uno. Las filas IVV-05-06, IVV-06-01 e IVV-11-06 se revalidan en el Anexo F; IVV-11-05 se resuelve con la sonda de CC-IVV-20; IVV-19-02 conserva el NC-B de la auditoría previa y pasa a C tras la revalidación. La columna Final refleja la clasificación después de la revalidación; la original se conserva.")]
    out += TBL(rows, [48, 74, 26, 26, 120, 162], "Tabla D.1. Resultados individuales de los 91 registros.", font=5.6)
    out.append(H2("D.2 Detalle cuantitativo de los 35 contrastes externos de la formulación"))
    out.append(P("La tabla conserva la magnitud, el resultado de ControlCore o de la formulación, la referencia independiente, el error o margen y la tolerancia. Los valores proceden de los resultados originales de cada oleada; no se reconstruyen muestras."))
    detail_rows = [
        ["ID", "Dominio", "Comparador", "Magnitud", "ControlCore", "Referencia", "Error / m", "Tol.", "Dict."],
        ["01-01", "Álgebra", "mpmath 1.4.1", "Identidad Park", "0", "0", "0", "1e−30", "C"],
        ["01-02", "Ángulos", "mpmath 1.4.1", "Envoltura 2π", "1,6e−50", "0", "1,6e−50", "1e−30", "C"],
        ["01-04", "Geometría", "mpmath 1.4.1", "Distancia afín", "1,4e−51", "0", "1,4e−51", "1e−9", "C"],
        ["01-05", "Integridad", "OpenSSL SHA-256", "Hash", "hash", "OpenSSL", "igual", "exacto", "C"],
        ["02-01", "Numérico", "SciPy DOP853", "Orden RK4", "4,015", "analítico", "7,56e−11", "4±0,2", "C"],
        ["02-02", "Numérico", "SciPy Radau", "EDO conmutada", "1,648515", "1,648721", "1,25e−4", "5e−2", "C"],
        ["02-03", "Numérico", "SciPy/mpmath", "Par SRM", "m 2,73e−9", "coenergía", "2,73e−9", "P4", "C"],
        ["02-04", "Numérico", "mpmath 1.4.1", "Suma", "1,644929", "mpmath", "2,51e−17", "1e−12", "C"],
        ["02-05", "Numérico", "SciPy optimize", "KKT", "x [0,0909;0,6364]", "analítico", "2,77e−9", "1e−6", "C"],
        ["03-01", "Circuito", "ngspice 47", "Rectificador", "7,6367 V", "7,6394 V", "m 0,0064", "5 %", "C"],
        ["03-02", "Circuito", "ngspice 47", "RC", "V(t)", "24e−t/RC", "NRMSE 5,55e−6", "10 %", "C"],
        ["03-03", "Circuito", "ngspice 47", "Buck", "11,987 V", "12 V", "m 0,0186", "5 %", "C"],
        ["03-04", "Circuito", "ngspice 47", "Puente H", "14,4477 V", "14,4 V", "m 0,0582", "5 %", "C"],
        ["03-05", "Energía", "ngspice 47", "Descarga RC", "0,54096 J", "0,54144 J", "2,2e−4", "0,5 %", "C"],
        ["04-03", "Mecánica", "SciPy/brentq", "Fricción", "2593,56", "2600", "0,00248", "1 %", "C"],
        ["04-04", "Térmica", "SciPy solve_ivp", "Equilibrio", "317,149/313,149 K", "317,15/313,15 K", "3,5e−6", "1 %", "C"],
        ["04-05", "Multieje", "SciPy solve_ivp", "Energía final", "1,886e−21 J", "0", "1,886e−21", "1e−9", "C"],
        ["07-01", "Potencia", "ngspice 47", "Boost", "47,979 V", "48 V", "m 0,0072", "5 %", "C"],
        ["07-02", "Falla", "ngspice 47", "Interruptor abierto", "ratio 7,49e−5", "0", "7,49e−5", "firma", "C"],
        ["07-03", "Frenado", "ngspice 47", "Energía", "0,54096 J", "0,54144 J", "8,8e−4", "0,5 %", "C"],
        ["07-04", "Bus", "SciPy solve_ivp", "Equilibrio", "47,57965 V", "47,57965 V", "3,4e−9", "1 %", "C"],
        ["08-01", "PWM", "SciPy FFT", "SPWM", "9,6048 V", "9,6 V", "m 0,0090", "5 %", "C"],
        ["08-02", "PWM", "SciPy FFT", "Six-step", "15,2789 V", "15,2789 V", "2,2e−7", "5 %", "C"],
        ["08-03", "PWM", "SciPy", "Microstepping", "i(t)", "i<sub>ref</sub>", "NRMSE 0,0465", "10 %", "C"],
        ["10-01", "Control", "python-control", "B14", "61,617°/11,310 dB", "61,6°/11,3 dB", "0,017°/0,010 dB", "2 %", "C"],
        ["10-02", "Discreto", "python-control", "Radio espectral", "1,00000000001", "marginal", "1e−11", "z=1", "C"],
        ["10-03", "Identificación", "SciPy OLS", "ARX", "a=0,9000; b=0,1000", "0,9; 0,1", "~1e−8", "1 %", "C"],
        ["10-04", "Control", "python-control", "Escalón", "5,77 %; 0,093 s", "≤10 %; ≤2 s", "—", "TC", "C"],
        ["12-01", "MTPA", "SciPy SLSQP", "id", "−0,11957105", "−0,11957108", "2,77e−7", "1e−6", "C"],
        ["12-02", "MTPA", "SciPy SLSQP", "Restricciones", "id −3,549; iq 1", "KKT", "6,4e−9", "1e−6", "C"],
        ["14-01", "Robustez", "python-control", "PM/GM", "48,788°/7,610 dB", "≥45°/≥6 dB", "—", "TC", "C"],
        ["14-02", "Monte Carlo", "SciPy", "p05", "51,686°/8,301 dB", "≥45°/≥6 dB", "—", "P8", "C"],
        ["14-03", "Retardo", "python-control", "Radio", "0,99999999993", "<1", "—", "P6", "C"],
        ["14-04", "No lineal", "SciPy solve_ivp", "Velocidad", "0,999999998", "1,0", "1,7e−9", "2 %", "C"],
        ["18-04", "Precisión", "mpmath 1.4.1", "Suma", "1,6449240669", "mpmath", "4,55e−17", "1e−12", "C"],
    ]
    out += TBL(detail_rows, [30, 48, 66, 60, 56, 54, 54, 46, 30], "Tabla D.2. Detalle de los 35 contrastes externos de la formulación.", font=5.3)
    out.append(H2("D.3 Resultados individuales de los 42 contrastes directos CC-IVV-21"))
    out.append(P("Cada fila corresponde a un experimento pre-registrado en CC-IVV-21. La columna m es el máximo margen normalizado del experimento; cuando la comparación es una clasificación o una serie, se indica el criterio. El comparador se cita tal como se ejecutó; los casos de referencia analítica o implementación independiente se identifican en la sección 7.2. C* indica conformidad con salvedad metodológica: CC21-2-03 requirió un horizonte de 300 s no pre-registrado; la tolerancia P4 no cambió."))
    rows21 = [["ID", "Oleada", "Comparador", "Métrica principal", "m / criterio", "Perfil", "Dict."]]
    cc21 = {}
    for path in sorted((VAL_IVV / "CC-IVV-21").glob("CC-IVV-21.*/resultados.json")):
        for r in json.loads(path.read_text(encoding="utf-8"))["results"]:
            cc21.setdefault(r["experiment"], r)
    def max_m(obj):
        best = 0.0
        if isinstance(obj, dict):
            for key in ("E", "max_E", "nrms", "nrms_id", "nrms_iq", "max_abs", "max_id", "max_iq", "angle_error_rad"):
                if isinstance(obj.get(key), (int, float)):
                    best = max(best, float(obj[key]))
            for v in obj.values():
                best = max(best, max_m(v))
        elif isinstance(obj, list):
            for v in obj:
                best = max(best, max_m(v))
        return best
    def short_metric(r):
        m = r.get("metrics", {})
        for key in ("max_E", "nrms", "max_abs", "angle_error_rad", "overshoot"):
            if key in m and isinstance(m[key], (int, float)):
                return f"{key} {m[key]:.3g}"
        for key in ("E", "abs_error", "value"):
            if key in m and isinstance(m[key], (int, float)):
                return f"{key} {m[key]:.3g}"
        mm = max_m(m)
        return f"m max {mm:.3g}" if mm else "clasificación"
    for e, r in sorted(cc21.items()):
        if e.startswith("CC21-8"):
            continue
        wave = e.split("-")[1]
        tool = r.get("comparator", {}).get("tool", "—")
        if e in {"CC21-2-01", "CC21-2-05", "CC21-4-03", "CC21-4-04", "CC21-6-04"}:
            tool = "analítica"
        if e in {"CC21-2-06", "CC21-6-01", "CC21-6-02", "CC21-6-05", "CC21-7-05"}:
            tool = "Python independiente"
        profile = r.get("tolerance", {}).get("profile",
                    r.get("tolerance", {}).get("criterion", "—"))
        metric = short_metric(r)
        mm = max_m(r.get("metrics", {}))
        mlabel = "clasificación" if metric == "clasificación" else (
            f"{mm:.3g}" if mm else "0")
        status = "C" if r.get("status") == "conforme" else "NC"
        if e == "CC21-3-04":
            mtr = r.get("metrics", {})
            metric = (f"NRMS id {mtr.get('nrms_id', 0):.2g}; "
                      f"iq {mtr.get('nrms_iq', 0):.2g}; max "
                      f"{mtr.get('max_id', 0):.2g}/{mtr.get('max_iq', 0):.2g}")
            mlabel = f"{max(mtr.get('nrms_id', 0), mtr.get('nrms_iq', 0)):.2g}"
        if e == "CC21-1-06":
            mtr = r.get("metrics", {})
            metric = (f"NRMS {mtr.get('nrms', 0):.2g}; "
                      f"max {mtr.get('max_abs', 0):.2g}")
            mlabel = "0.244"
        if e == "CC21-2-03":
            status = "C*"
        rows21.append([e, f"21.{wave}", tool, metric, mlabel, str(profile),
                       status])
    out += TBL(rows21, [52, 38, 70, 112, 60, 40, 30],
               "Tabla D.3. Resultados individuales de los 42 contrastes directos CC-IVV-21.", font=5.8)
    return out

def annex_e() -> list:
    out = [H1("Anexo E. Comparativas internacionales detalladas")]
    out += [
        P("La Tabla E.1 detalla las herramientas históricas, los experimentos en los que participaron y el tipo de contraste. Las listas pueden solaparse. OpenModelica no se incluye como ejecutado. motulator sí se ejecutó en CC-IVV-21 y se detalla en la Tabla E.3."),
    ]
    rows = [
        ["Herramienta", "Experimentos", "Tipo de contraste"],
        ["mpmath 1.4.1", "01-01, 01-02, 01-04, 02-03, 02-04, 18-04", "Identidad, coenergía, precisión"],
        ["SciPy 1.18.1", "02-01, 02-02, 02-03, 02-05, 04-03, 04-04, 04-05, 07-04, 08-01, 08-02, 08-03, 10-03, 12-01, 12-02, 14-02, 14-04", "ODE, optimización, FFT, estadística"],
        ["Python Control 0.10.2", "10-01, 10-02, 10-04, 14-01, 14-03", "Márgenes, discretización, respuesta"],
        ["GNU Octave 11.3.0 + Control 4.3.0", "20-04", "Márgenes complementarios"],
        ["ngspice 47", "03-01, 03-02, 03-03, 03-04, 03-05, 07-01, 07-02, 07-03", "Circuitos, conmutación, energía"],
        ["OpenSSL", "01-05", "SHA-256"],
        ["motulator 0.30.0", "— (histórico)", "Verificado; ejecutado en CC-IVV-21"],
        ["OpenModelica", "—", "No utilizado"],
    ]
    out += TBL(rows, [120, 245, 100], "Tabla E.1. Comparativas internacionales históricas y experimentos asociados.", font=6.5)
    out += TBL([
        ["Herramienta", "Modelo / condiciones", "Resultado contrastado"],
        ["mpmath 1.4.1", "Identidad Park, 50 dígitos", "error 0; potencia 0"],
        ["SciPy 1.18.1", "RK4, Radau, SLSQP, FFT, OLS", "orden 4,015; errores 1e−4–1e−9"],
        ["Python Control 0.10.2", "B14, T=1 ms, bus 24 V", "PM 61,617°; GM 11,310 dB"],
        ["GNU Octave 11.3.0/4.3.0", "B14, bus 24 V", "PM 61,6174°; GM 11,3096 dB"],
        ["ngspice 47", "Rectificador, buck, puente, boost", "m 0,0064–0,0186; energía 2,2e−4"],
        ["OpenSSL", "SHA-256 de serialización", "hash idéntico"],
    ], [95, 185, 185], "Tabla E.2. Condiciones y resultados de las comparativas internacionales.", font=6.5)
    out += [
        P("La independencia se declara en los ejes N/I/M. mpmath, SciPy, python-control y Octave son N2/I2; ngspice es N2/I2/M1; OpenSSL es N2/I2. La coincidencia de literatura se declara como riesgo residual. Las herramientas no se incorporan al producto."),
        P("Los resultados numéricos completos están en el Anexo D y en validation/ivv/. No se atribuye ningún resultado a OpenModelica. motulator se ejecutó en los cinco experimentos de CC-IVV-21 que se detallan en la Tabla E.3."),
        P("La Tabla E.3 clasifica los 42 contrastes directos por herramienta efectivamente ejecutada. Los diez casos de referencia analítica o implementación independiente en Python se agrupan aparte: no ejecutan el modelo de una biblioteca."),
    ]
    out += TBL([
        ["Herramienta / referencia", "Experimentos CC-IVV-21", "Tipo", "Resultado"],
        ["motulator 0.30.0", "3-01, 3-02, 3-03, 3-05, 3-06", "Modelo magnético PMSM/IM", "m ≤ 0,684"],
        ["ngspice 47", "5-04, 5-05, 5-06", "Circuito conmutado", "m ≤ 0,209"],
        ["GNU Octave 11.3.0 + 4.3.0", "5-01, 5-02, 5-03, 5-07, 6-06", "PWM, SVM, rizado, autovalores", "P1 / radios < 1"],
        ["Python Control 0.10.2", "6-03", "Lazo cerrado LTI", "m 0,618"],
        ["SciPy 1.18.1", "1-04, 1-05, 2-02, 2-03, 2-04, 3-04, 4-01, 4-02, 7-01, 7-03", "ODE, raíces, optimización", "m ≤ 0,179"],
        ["mpmath 1.4.1", "1-01, 1-02, 1-03, 1-06, 4-05, 4-06, 7-02, 7-04", "Álgebra, cuadratura, forma cerrada", "m ≤ 0,25 (NRMS 3,3×10⁻⁴)"],
        ["Referencia analítica / Python independiente", "2-01, 2-05, 2-06, 4-03, 4-04, 6-01, 6-02, 6-04, 6-05, 7-05", "Fórmula o integración propia", "m ≤ 0,947"],
    ], [105, 180, 105, 75], "Tabla E.3. Contraste directo CC-IVV-21 por herramienta efectivamente ejecutada.", font=6.2)
    out += [
        P("La independencia se declara en los ejes N/I/M. motulator y ngspice añaden M1; SciPy, mpmath y python-control son N2/I2; Octave es N1/I2. La coincidencia de literatura se declara como riesgo residual. Las herramientas no se incorporan al producto."),
    ]
    return out

def annex_f() -> list:
    out = [H1("Anexo F. Discrepancias científicas y revalidaciones")]
    out += [
        P("Las tres NC-B originales se documentan sin ocultarlas. La Tabla F.1 registra la causa, la revalidación y el estado final. Los resultados originales permanecen en CC-IVV-05, CC-IVV-06 y CC-IVV-11."),
    ]
    out += TBL([
        ["ID", "Original", "Causa demostrada", "Revalidación", "Final"],
        ["IVV-05-06", "NC-B", "Velocidad instantánea (13,14–110,61 rpm) frente a tolerancia de régimen", "Media 200 ms 60,000 rpm; posición 59,580 rpm", "C"],
        ["IVV-06-01", "NC-B (14/16)", "Misma causa en híbrido/PM", "16/16 con media 200 ms", "C"],
        ["IVV-11-06", "NC-B", "Misma causa en híbrido", "Media 60,000 rpm", "C"],
        ["IVV-11-05", "B", "Observador no expuesto en FamilyRuntime", "Sonda C++; ángulo 0,0087 rad; velocidad 0,4895 rad/s", "C"],
    ], [58, 55, 130, 160, 50], "Tabla F.1. Discrepancias, causa y revalidación.", font=6.6)
    out += [
        P("La Figura 5 muestra el rango instantáneo, la media y la derivada de posición. La media de 200 ms es la métrica de régimen pre-registrada; la muestra instantánea no era adecuada para un requisito de régimen. No se relajó la tolerancia. La revalidación aplica la misma banda del 5 %."),
        P("La sonda del observador back-EMF es un programa aislado que incluye el encabezado del observador y un PMSM sintético. No modifica interfaces productivas. La corroboración de márgenes con GNU Octave 11.3.0 + Control 4.3.0 reproduce los valores de Python Control (61,6174° y 11,3096 dB)."),
        P("La diferencia 73/74 de manifiestos se reconcilia en el Anexo B: el binario de la sonda se retiró y se conservaron fuente y salida; el conteo final es 73 archivos, 63 de 01–19 y 10 de CC-IVV-20."),
    ]
    return out

def annex_g() -> list:
    out = [H1("Anexo G. Resultados detallados de rendimiento y eficiencia computacional")]
    out += [
        P("La Tabla G.1 reproduce las mediciones de CC-IVV-18. La Tabla G.2 recupera mediciones históricas de B27 y CC-PROD. La Tabla G.3 recoge las mediciones de la sonda de CC-IVV-21. No se repitieron benchmarks en esta campaña."),
    ]
    out += TBL([
        ["Métrica", "p50", "p95", "Máximo"],
        ["Avance 1 ms (ms)", "0,929", "0,969", "1,010"],
        ["Snapshot (µs)", "3,667", "4,333", "31,583"],
    ], [140, 90, 90, 90], "Tabla G.1. FamilyRuntime, CC-IVV-18.", font=7.0)
    out += TBL([
        ["Componente", "Métrica", "Condición"],
        ["B27", "600.000 ciclos/10 min virtuales; 0 asignaciones; ≈30,2 ns/ciclo", "Host"],
        ["API CC-PROD", "898 rps; p99 74,7 ms", "10 conexiones"],
        ["Persistencia", "242,4 proyectos/s; 238,2 revisiones/s", "100 activos, 8 hilos"],
        ["Informes", "138,2–138,4 exportaciones/s; p95 65,5/68,8 ms", "8 hilos"],
        ["PostgreSQL", "3.932 op/s; p95 3,6 ms", "Pool 10"],
        ["Respaldo", "pg_dump/restore 0,097 s; PITR 0,245 s", "Local"],
    ], [95, 250, 120], "Tabla G.2. Mediciones históricas y condiciones.", font=6.6)
    out += TBL([
        ["Escenario", "Pasos", "Pared (s)", "RSS (MB)", "Condición"],
        ["PMSM", "20.000", "0,014", "1,85", "Sonda, código original, Apple M2"],
        ["Inducción", "10.000", "0,007", "1,85", "Sonda, código original, Apple M2"],
        ["DC", "10.000", "0,014", "2,02", "Sonda, código original, Apple M2"],
    ], [85, 55, 65, 65, 150], "Tabla G.3. Sonda CC-IVV-21 sobre el código original.", font=6.7)
    out += [
        P("La ventana de reloj de la campaña fue 28 min 54 s; los timestamps JSON cubren 28 min 21 s y los 33 s restantes corresponden a preparación. El almacenamiento final es 5,8 MB en disco; el informe previo a CC-IVV-20 registró 5,7 MB. No se midió tiempo acumulado de CPU por oleada; por tanto, no se calcula un ahorro comparando horas presupuestadas con tiempo de reloj."),
        P("Los benchmarks no permiten declarar WCET, jitter, tiempo real duro ni comportamiento en hardware objetivo. El firmware ESP32-S3 se compiló y enlazó, pero no se flasheó ni se energizó. Los tiempos de la sonda CC-IVV-21 son de pared y no incluyen los comparadores ni el análisis."),
    ]
    return out

def _flatten(seq):
    for item in seq:
        if isinstance(item, list):
            yield from _flatten(item)
        else:
            yield item


def make_story(static_toc: bool = False) -> list:
    HEADINGS.clear()
    toc = TableOfContents()
    toc.levelStyles = [TOC1, TOC2]
    if static_toc:
        rows = []
        for h in HEADINGS_FIRST:
            rows.append([Paragraph(h, TOC1), Paragraph(str(PAGE_MAP.get(h, "—")), TOCPAGE)])
        tt = Table(rows, colWidths=[420, 40])
        tt.setStyle(TableStyle([
            ("VALIGN", (0, 0), (-1, -1), "TOP"),
            ("LEFTPADDING", (0, 0), (-1, -1), 0),
            ("RIGHTPADDING", (0, 0), (-1, -1), 0),
            ("TOPPADDING", (0, 0), (-1, -1), 3),
            ("BOTTOMPADDING", (0, 0), (-1, -1), 3),
            ("LINEBELOW", (0, 0), (-1, -1), 0.25, colors.HexColor("#D8DDE5")),
        ]))
        toc_block = [PageBreak(), Paragraph("Contenido", TOCTITLE), Spacer(1, 8), tt, PageBreak()]
    else:
        toc_block = [PageBreak(), Paragraph("Contenido", TOCTITLE), Spacer(1, 8), Spacer(1, 500), PageBreak()]
    story = [NextPageTemplate("Body"), PageBreak()]
    story += summary()
    story += toc_block
    story += intro()
    story += foundations()
    story += foundations2()
    story += references_section()
    story += architecture_section()
    story += methodology_section()
    story += results_section()
    story += benchmarking_section()
    story += precision_section()
    story += performance_section()
    story += capabilities_section()
    story += fundamentals_section()
    story += discussion_section()
    story += limits_section()
    story += conclusions_section()
    story += bibliography_section()
    story += annex_a()
    story += annex_b()
    story += annex_c()
    story += annex_d()
    story += annex_e()
    story += annex_f()
    story += annex_g()
    return list(_flatten(story))


def extract_page_map() -> dict:
    from pypdf import PdfReader
    r = PdfReader(str(PDF))
    pages = []
    for p in r.pages:
        text = (p.extract_text() or "")
        pages.append(" ".join(text.split()))
    out = {}
    for h in HEADINGS_FIRST:
        needle = " ".join(h.split())
        for i, text in enumerate(pages, 1):
            if needle in text:
                out[h] = i
                break
    return out


def build() -> None:
    global HEADINGS_FIRST, PAGE_MAP
    OUT.mkdir(parents=True, exist_ok=True)
    # First pass: placeholder table of contents with fixed one-page space.
    doc = Doc(str(PDF))
    doc.build(make_story(False))
    HEADINGS_FIRST = list(HEADINGS)
    PAGE_MAP = extract_page_map()
    # Second pass: static TOC with the page numbers from the first pass.
    doc = Doc(str(PDF))
    doc.build(make_story(True))
    print(PDF)


if __name__ == "__main__":
    build()
