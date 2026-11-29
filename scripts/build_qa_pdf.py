#!/usr/bin/env python3
"""Build the combined Vietnamese oral-defense PDF from the Markdown sources."""

from __future__ import annotations

import re
from pathlib import Path

from fpdf import FPDF


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs" / "VAN_DAP_8_LABS.pdf"
GUIDES = [
    ROOT / "Lab1" / "VAN_DAP_LAB1.md",
    ROOT / "Lab2" / "VAN_DAP_LAB2.md",
    ROOT / "Lab3" / "VAN_DAP_LAB3.md",
    ROOT / "Lab4" / "docs" / "VAN_DAP_LAB4_CG.md",
    ROOT / "Lab5" / "VAN_DAP_LAB5.md",
    ROOT / "Lab6" / "VAN_DAP_LAB6.md",
    ROOT / "Lab7" / "VAN_DAP_LAB7.md",
    ROOT / "Lab8" / "VAN_DAP_LAB8.md",
    ROOT / "docs" / "SOURCE_MAP.md",
]


def register_fonts(pdf: FPDF) -> None:
    font_dir = Path(r"C:\Windows\Fonts")
    sans = font_dir / "arial.ttf"
    sans_bold = font_dir / "arialbd.ttf"
    mono = font_dir / "consola.ttf"
    if not sans.is_file() or not sans_bold.is_file() or not mono.is_file():
        raise FileNotFoundError(
            "Arial and Consolas fonts are required for Vietnamese text and code."
        )
    pdf.add_font("Arial", "", str(sans), uni=True)
    pdf.add_font("Arial", "B", str(sans_bold), uni=True)
    pdf.add_font("Consolas", "", str(mono), uni=True)


class GuidePDF(FPDF):
    def header(self) -> None:
        if self.page_no() == 1:
            return
        self.set_y(8)
        self.set_font("Arial", "B", 8)
        self.set_text_color(62, 85, 108)
        self.cell(0, 5, "CHAM_8LAB_CG  |  SO TAY VAN DAP", 0, 1, "L")
        self.set_draw_color(210, 221, 231)
        self.line(self.l_margin, 14, self.w - self.r_margin, 14)
        self.set_y(18)

    def footer(self) -> None:
        self.set_y(-13)
        self.set_draw_color(210, 221, 231)
        self.line(self.l_margin, self.h - 17, self.w - self.r_margin, self.h - 17)
        self.set_font("Arial", "", 8)
        self.set_text_color(104, 119, 137)
        self.cell(0, 5, "Cham_8Lab_CG  |  Trang %d" % self.page_no(), 0, 0, "R")


def clean_inline(text: str) -> str:
    text = re.sub(r"!\[([^\]]*)\]\([^)]+\)", r"\1", text)
    text = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", text)
    text = re.sub(r"`([^`]+)`", r"\1", text)
    text = re.sub(r"\*\*(.+?)\*\*", r"\1", text)
    text = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"\1", text)
    return text.replace("\t", "    ").strip()


def paragraph(pdf: GuidePDF, text: str, size: float = 9, bold: bool = False) -> None:
    text = clean_inline(text)
    if not text:
        return
    pdf.set_font("Arial", "B" if bold else "", size)
    pdf.set_text_color(35, 47, 62)
    pdf.multi_cell(0, max(4.0, size * 0.48), text, 0, "J")
    pdf.set_x(pdf.l_margin)
    pdf.ln(1.0)


def draw_table_row(pdf: GuidePDF, cells: list[str], header: bool) -> None:
    label = "  |  ".join(clean_inline(cell) for cell in cells)
    pdf.set_font("Arial", "B" if header else "", 7.6)
    if header:
        pdf.set_fill_color(23, 70, 107)
        pdf.set_text_color(255, 255, 255)
    else:
        pdf.set_fill_color(245, 248, 251)
        pdf.set_text_color(35, 47, 62)
    pdf.multi_cell(0, 4.4, label, 1, "L", True)


def add_markdown(pdf: GuidePDF, source: Path) -> None:
    lines = source.read_text(encoding="utf-8").splitlines()
    paragraph_lines: list[str] = []
    code_lines: list[str] = []
    in_code = False

    def flush_paragraph() -> None:
        if paragraph_lines:
            paragraph(pdf, " ".join(line.strip() for line in paragraph_lines))
            paragraph_lines.clear()

    index = 0
    while index < len(lines):
        raw = lines[index]
        line = raw.strip()

        if line.startswith("```"):
            flush_paragraph()
            if in_code:
                pdf.set_font("Consolas", "", 7.2)
                pdf.set_text_color(50, 67, 87)
                pdf.set_fill_color(240, 244, 248)
                for code_line in code_lines:
                    pdf.multi_cell(0, 4, code_line, 0, "L", True)
                pdf.ln(1)
                code_lines.clear()
                in_code = False
            else:
                in_code = True
            index += 1
            continue

        if in_code:
            code_lines.append(raw)
            index += 1
            continue

        if not line:
            flush_paragraph()
            index += 1
            continue

        if line.startswith("|"):
            flush_paragraph()
            rows = []
            while index < len(lines) and lines[index].strip().startswith("|"):
                row = lines[index].strip()
                cells = [cell.strip() for cell in row.strip("|").split("|")]
                if cells and not all(
                    cell.replace(":", "").replace("-", "").strip() == ""
                    for cell in cells
                ):
                    rows.append(cells)
                index += 1
            for row_index, cells in enumerate(rows):
                draw_table_row(pdf, cells, row_index == 0)
            pdf.ln(2)
            continue

        heading = re.match(r"^(#{1,3})\s+(.+)$", line)
        if heading:
            flush_paragraph()
            level = len(heading.group(1))
            size = 17 if level == 1 else 13 if level == 2 else 10.5
            pdf.ln(2 if level == 1 else 1)
            pdf.set_font("Arial", "B", size)
            pdf.set_text_color(18, 55, 90)
            pdf.multi_cell(0, size * 0.58, clean_inline(heading.group(2)), 0, "L")
            pdf.ln(2)
            index += 1
            continue

        if line in {"---", "***", "___"}:
            flush_paragraph()
            pdf.ln(2)
            index += 1
            continue

        if line.startswith(">"):
            flush_paragraph()
            pdf.set_x(pdf.l_margin + 4)
            paragraph(pdf, line.lstrip("> ").strip(), 8.3)
            index += 1
            continue

        list_match = re.match(r"^(?:[-*]\s+|\d+[.)]\s+)(.+)$", line)
        if list_match:
            flush_paragraph()
            pdf.set_x(pdf.l_margin + 4)
            paragraph(pdf, "- " + list_match.group(1), 8.7)
            index += 1
            continue

        paragraph_lines.append(line)
        index += 1

    flush_paragraph()
    if in_code and code_lines:
        pdf.set_font("Consolas", "", 7.2)
        for code_line in code_lines:
            pdf.multi_cell(0, 4, code_line, 0, "L")


def main() -> None:
    for guide in GUIDES:
        if not guide.is_file():
            raise FileNotFoundError("Missing guide: %s" % guide)

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    pdf = GuidePDF(format="A4")
    pdf.set_margins(18, 18, 18)
    pdf.set_auto_page_break(auto=True, margin=20)
    register_fonts(pdf)
    pdf.set_title("Van dap 8 Labs Do hoa may tinh")
    pdf.set_author("Cham_8Lab_CG")

    pdf.add_page()
    pdf.set_fill_color(18, 55, 90)
    pdf.rect(0, 0, pdf.w, 72, "F")
    pdf.set_y(25)
    pdf.set_font("Arial", "B", 25)
    pdf.set_text_color(255, 255, 255)
    pdf.multi_cell(0, 13, "SỔ TAY VẤN ĐÁP", 0, "C")
    pdf.set_font("Arial", "", 13)
    pdf.multi_cell(0, 8, "8 LAB ĐỒ HỌA MÁY TÍNH", 0, "C")
    pdf.set_y(88)
    pdf.set_text_color(82, 100, 122)
    pdf.set_font("Arial", "", 11)
    pdf.multi_cell(
        0,
        7,
        "Tổng hợp câu hỏi, trả lời, từ khóa Ctrl+F và bản đồ dòng mã nguồn "
        "cho các bài thực hành C++ / OpenGL.",
        0,
        "C",
    )
    pdf.ln(12)
    topics = [
        ("LAB 1", "Bresenham, Midpoint, đường cong cơ bản"),
        ("LAB 2", "Clipping, boundary fill, scanline"),
        ("LAB 3", "Ma trận biến đổi 2D"),
        ("LAB 4", "Camera và viewing 3D"),
        ("LAB 5", "Lưới tham số và Bézier"),
        ("LAB 6", "Khử mặt khuất"),
        ("LAB 7", "Lambert, Gouraud, Phong-like CPU"),
        ("LAB 8", "Chóp tam giác S.ABC"),
    ]
    for code, topic in topics:
        pdf.set_x(37)
        pdf.set_font("Arial", "B", 9.5)
        pdf.set_text_color(23, 70, 107)
        pdf.cell(25, 7, code, 1, 0, "C", True)
        pdf.set_font("Arial", "", 9.5)
        pdf.set_text_color(35, 47, 62)
        pdf.cell(120, 7, topic, 1, 1, "L", True)
    pdf.add_page()

    for guide in GUIDES:
        if guide != GUIDES[0]:
            pdf.add_page()
        add_markdown(pdf, guide)

    pdf.output(str(OUTPUT))
    print("Created %s (%d pages)" % (OUTPUT, pdf.page_no()))


if __name__ == "__main__":
    main()
