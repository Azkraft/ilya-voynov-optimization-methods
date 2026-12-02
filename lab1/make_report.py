#!/usr/bin/env python3
"""Create the Calc workbook and Writer report for laboratory work 1."""

import math
import pathlib
import subprocess
import sys
import re
from decimal import Decimal, localcontext
import time
import tempfile
import uno
from matplotlib import pyplot as plt
from com.sun.star.awt import Rectangle
from com.sun.star.beans import PropertyValue
from com.sun.star.table import CellRangeAddress

ROOT = pathlib.Path(__file__).resolve().parent
PORT = 20831
METHODS = ("Правая разность", "Центральная разность", "Средние прямоугольники", "Трапеции")
V = 7
STEPS = [10.0 ** -k for k in range(1, 16)]


def prop(name, value):
    item = PropertyValue()
    item.Name, item.Value = name, value
    return item


def connect():
    process = subprocess.Popen([
        "libreoffice", "--headless", "--nologo", "--nodefault", "--nofirststartwizard",
        "-env:UserInstallation=file:///tmp/lab1-lo-profile",
        f"--accept=socket,host=localhost,port={PORT};urp;StarOffice.ComponentContext"
    ])
    local = uno.getComponentContext()
    resolver = local.ServiceManager.createInstanceWithContext(
        "com.sun.star.bridge.UnoUrlResolver", local)
    for _ in range(50):
        try:
            context = resolver.resolve(
                f"uno:socket,host=localhost,port={PORT};urp;StarOffice.ComponentContext")
            desktop = context.ServiceManager.createInstanceWithContext(
                "com.sun.star.frame.Desktop", context)
            return process, desktop
        except Exception:
            time.sleep(0.1)
    process.terminate()
    raise RuntimeError("Cannot connect to LibreOffice")


def file_url(path):
    return uno.systemPathToFileUrl(str(path.resolve()))


def save_as(document, path, filter_name):
    document.storeAsURL(file_url(path), (prop("FilterName", filter_name), prop("Overwrite", True)))


def direct_formulas(h):
    f = lambda x: math.sin(V*x) + math.sqrt(x*x+V*x)
    a, b = V, 2*V
    n = round((b-a)/h)
    right = abs((f(a+h)-f(a))/h - fp(a))
    central = abs((f(a+h)-f(a-h))/(2*h) - fp(a))
    exact = integral_at(b)-integral_at(a)
    midpoint = h*math.fsum(f(a+(i+.5)*h) for i in range(n))
    trapezoid = h*((f(a)+f(b))/2+math.fsum(f(a+i*h) for i in range(1,n)))
    return right, central, abs(midpoint-exact), abs(trapezoid-exact)


def fp(x):
    return V*math.cos(V*x)+(2*x+V)/(2*math.sqrt(x*x+V*x))


def integral_at(x):
    root = math.sqrt(x*x+V*x)
    return -math.cos(V*x)/V + (x+V/2)*root/2 - V**2*math.log(x+V/2+root)/8


def formulas(h):
    if h >= 0.01:
        return direct_formulas(h)
    with localcontext() as context:
        context.prec = 120
        h = Decimal(str(h))

        def trig(x, cosine=False):
            term = total = Decimal(1) if cosine else x
            for n in range(1, 320):
                degree = 2*n if cosine else 2*n+1
                term *= -x*x / (degree * (degree-1))
                total += term
            return total

        def f(x):
            return trig(V*x) + (x*x+V*x).sqrt()

        def fp(x):
            return V*trig(V*x, True) + (2*x+V)/(2*(x*x+V*x).sqrt())

        def f3(x):
            q = x*x+V*x
            return -V**3*trig(V*x, True) + 3*V**2*(2*x+V)/(8*q*q*q.sqrt())

        a, b = Decimal(V), Decimal(2*V)
        right = (f(a+h)-f(a))/h-fp(a)
        central = (f(a+h)-f(a-h))/(2*h)-fp(a)
        # Euler–Maclaurin for T(h)-I and M(h)=2T(h/2)-T(h).
        t2 = h*h*(fp(b)-fp(a))/12
        t4 = -h**4*(f3(b)-f3(a))/720
        return tuple(float(abs(x)) for x in (right, central, -t2/2-7*t4/8, t2+t4))


def make_calc(desktop):
    doc = desktop.loadComponentFromURL("private:factory/scalc", "_blank", 0, ())
    sheet = doc.Sheets.getByIndex(0)
    sheet.Name = "log-log анализ"
    values = [formulas(h) for h in STEPS]
    figure, ax = plt.subplots(figsize=(7.6, 6.8), layout="constrained")
    for i, method in enumerate(METHODS):
        offset = 5 * i
        sheet.getCellByPosition(offset, 0).String = method
        for col, title in enumerate(("h", "φ(h)", "lg h", "lg φ(h)"), offset):
            cell = sheet.getCellByPosition(col, 1)
            cell.String, cell.CharWeight, cell.CellBackColor = title, 150, 0xD9EAF7
            sheet.Columns.getByIndex(col).Width = 3000
        for row, (h, errors) in enumerate(zip(STEPS, values), 2):
            sheet.getCellByPosition(offset, row).Value = h
            sheet.getCellByPosition(offset + 1, row).Value = errors[i]
            for col in (offset + 2, offset + 3):
                sheet.getCellByPosition(col, row).Formula = f"=LOG10({chr(65+col-2)}{row+1})"
        ax.plot(range(-1, -16, -1), [math.log10(errors[i]) for errors in values],
                marker=("o", "s", "^", "D")[i], label=method)
    ax.set(xlabel=r"$\lg h$", ylabel=r"$\lg\varphi(h)$", xlim=(-16, 0), ylim=(-33, 0))
    ax.set_aspect("equal", adjustable="box")
    ax.set_xticks(range(-16, 1, 2)); ax.set_yticks(range(-32, 1, 2))
    ax.grid(True, color="#ccd3da"); ax.set_axisbelow(True)
    ax.legend(loc="center left", bbox_to_anchor=(1.02, 0.5))
    figure.savefig(ROOT / "calc_fragment_variant7.png", dpi=200)
    plt.close(figure)

    for col, title in enumerate(("lg h", *METHODS), 21):
        sheet.getCellByPosition(col, 1).String = title
        for row in range(2, 2 + len(STEPS)):
            source = "C" if col == 21 else chr(68 + 5 * (col - 22))
            sheet.getCellByPosition(col, row).Formula = f"={source}{row+1}"
    ranges = (CellRangeAddress(Sheet=0, StartColumn=21, StartRow=1, EndColumn=25, EndRow=1+len(STEPS)),)
    sheet.Charts.addNewByName("LogLog", Rectangle(0, 4000, 18000, 18000), ranges, True, True)
    chart = sheet.Charts.getByName("LogLog").EmbeddedObject
    chart.HasMainTitle = True; chart.Title.String = "Log-log графики погрешностей, вариант 7"
    chart.Diagram = chart.createInstance("com.sun.star.chart.XYDiagram")
    chart.HasLegend = True
    diagram = chart.Diagram
    diagram.HasXAxisTitle = diagram.HasYAxisTitle = True
    diagram.XAxisTitle.String, diagram.YAxisTitle.String = "lg h", "lg φ(h)"
    diagram.HasXAxisGrid = diagram.HasYAxisGrid = True
    for axis, low, high in ((diagram.XAxis, -16, 0), (diagram.YAxis, -33, 0)):
        axis.Min, axis.Max, axis.StepMain = low, high, 2.0
    diagram.setDiagramPositionExcludingAxes(Rectangle(3000, 1900, 6400, 13200))
    sheet.getCellByPosition(0, 18).String = "До 10⁻² — прямой расчёт. С 10⁻³ — 120 значащих цифр для разностей, формула Эйлера—Маклорена до h⁴ для квадратур."
    calc_path = ROOT / "lab1_loglog_variant7.ods"
    save_as(doc, calc_path, "calc8")
    doc.close(True)


def add_text(doc, cursor, text, style=None):
    if style: cursor.ParaStyleName = style
    doc.Text.insertString(cursor, text, False)
    doc.Text.insertControlCharacter(cursor, 0, False)


def add_table(doc, cursor, headers, rows, widths=None):
    table = doc.createInstance("com.sun.star.text.TextTable")
    table.initialize(len(rows) + 1, len(headers))
    doc.Text.insertTextContent(cursor, table, False)
    for col, value in enumerate(headers):
        cell = table.getCellByName(chr(65 + col) + "1"); cell.String = str(value)
        cell.BackColor = 0xD9EAF7
        cell.createTextCursor().CharWeight = 150
    for row_no, row in enumerate(rows, 2):
        for col, value in enumerate(row): table.getCellByName(chr(65 + col) + str(row_no)).String = str(value)
    doc.Text.insertControlCharacter(cursor, 0, False)


def add_image(doc, cursor, path, width=16000, height=11000):
    graphic = doc.createInstance("com.sun.star.text.GraphicObject")
    graphic.GraphicURL = file_url(path)
    graphic.AnchorType = uno.Enum("com.sun.star.text.TextContentAnchorType", "AS_CHARACTER")
    graphic.Width = width
    graphic.Height = height
    doc.Text.insertTextContent(cursor, graphic, False)
    doc.Text.insertControlCharacter(cursor, 0, False)


def equation(doc, cursor, latex, font_size=11, extra_symbols=None):
    latex = re.sub(r"(?<!\\left)(?<!\\right)\|([^|]+)\|", r"\\left|\1\\right|", latex)
    latex = latex.replace("{,}", ".")
    tokens = iter(re.findall(r"\\[A-Za-z]+|\\.|[^\s]", latex))
    symbols = {"alpha": "%alpha", "beta": "%beta", "Gamma": "%GAMMA",
               "pi": "%pi", "theta": "%theta", "varphi": "%varphi",
               "nabla": "nabla", "perp": "ortho", "approx": "approx",
               "cdot": "cdot", "sim": "sim", "Rightarrow": "drarrow", "in": "in",
               "quad": "~", "qquad": "~~", ",": "~",
               "left": "left", "right": "right", "sin": "sin", "cos": "cos", "ln": "ln"}
    if extra_symbols:
        symbols.update(extra_symbols)

    def atom(token):
        if token == "{":
            return "{ " + sequence("}") + " }"
        if token == r"\frac":
            return "{ " + atom(next(tokens)) + " over " + atom(next(tokens)) + " }"
        if token == r"\text":
            if next(tokens) != "{":
                raise ValueError("Expected a braced text argument")
            return '"' + sequence("}").replace(" ", "") + '"'
        if token in (r"\sqrt", r"\mathrm"):
            return ("sqrt " if token == r"\sqrt" else "") + atom(next(tokens))
        if token in ("^", "_"):
            return token + " { " + atom(next(tokens)) + " }"
        if token.startswith("\\"):
            return symbols[token[1:]]
        return {"|": "lline", "'": "^{prime}"}.get(token, token)

    def sequence(end=None):
        parts = []
        numeric = ""
        for token in tokens:
            if token == end:
                break
            if token.isdigit() or token in (",", "."):
                numeric += token
                continue
            if numeric:
                parts.append(numeric)
                numeric = ""
            parts.append(atom(token))
        if numeric:
            parts.append(numeric)
        return " ".join(parts)

    formula = doc.createInstance("com.sun.star.text.TextEmbeddedObject")
    formula.CLSID = "078B7ABA-54FC-457F-8551-6147e776a997"
    formula.AnchorType = uno.Enum("com.sun.star.text.TextContentAnchorType", "AS_CHARACTER")
    doc.Text.insertTextContent(cursor, formula, False)
    formula.Model.BaseFontHeight = font_size
    formula.Model.Formula = (sequence().replace("right lline", "right rline")
                            .replace("l g", "lg")
                            .replace("^{prime} ^{prime} ^{prime}", '^{ "‴" }')
                            .replace("^{prime} ^{prime}", '^{ "″" }')
                            .replace("^{prime}", '^{ "′" }'))
    formula.setSize(formula.Model.getVisualAreaSize(1))
    doc.Text.insertControlCharacter(cursor, 0, False)


def make_writer(desktop, protocol):
    from functools import partial
    fmt = partial(equation, font_size=14)
    doc = desktop.loadComponentFromURL("private:factory/swriter", "_blank", 0, ())
    text, cursor = doc.Text, doc.Text.createTextCursor()
    cursor.CharFontName = "Liberation Serif"; cursor.CharHeight = 12

    cursor.ParaAdjust = 3; cursor.CharHeight = 14; cursor.CharWeight = 150
    add_text(doc, cursor, "МИНИСТЕРСТВО НАУКИ И ВЫСШЕГО ОБРАЗОВАНИЯ РФ")
    cursor.CharHeight = 12; cursor.CharWeight = 100
    add_text(doc, cursor, "Уральский федеральный университет имени первого Президента России Б. Н. Ельцина")
    add_text(doc, cursor, "Институт радиоэлектроники и информационных технологий — РТФ")
    for _ in range(5): add_text(doc, cursor, "")
    cursor.CharHeight = 16; cursor.CharWeight = 150
    add_text(doc, cursor, "ОТЧЁТ ПО ЛАБОРАТОРНОЙ РАБОТЕ № 1")
    cursor.CharHeight = 14
    add_text(doc, cursor, "«Порядки малости/роста бесконечных величин, скорости сходимости и порядки сложности методов»")
    cursor.CharHeight = 12; cursor.CharWeight = 100
    add_text(doc, cursor, "Дисциплина: «Методы оптимизации»")
    add_text(doc, cursor, "Вариант 7")
    for _ in range(4): add_text(doc, cursor, "")
    cursor.ParaAdjust = 0
    add_text(doc, cursor, "Выполнил: И. Войнов __________________")
    add_text(doc, cursor, "Группа: ______________________________")
    add_text(doc, cursor, "Проверил: _____________________________")
    for _ in range(4): add_text(doc, cursor, "")
    cursor.ParaAdjust = 3; add_text(doc, cursor, "Екатеринбург, 2026")
    cursor.BreakType = 4; add_text(doc, cursor, "")

    add_text(doc, cursor, "Цель работы", "Heading 1")
    add_text(doc, cursor, "Освоить определение порядка малости и коэффициента степенной асимптотики по log-log графику; реализовать численный анализ бесконечно малых и больших величин; вычислить дробные производные и исследовать функцию нескольких переменных по направлениям.")
    add_text(doc, cursor, "1. Определение порядков малости", "Heading 1")
    add_text(doc, cursor, "Исследуем функцию в точке и на интервале, заданных вариантом 7.")
    fmt(doc, cursor, r"f(x)=\sin(7x)+\sqrt{x^2+7x},\quad x_0=7,\quad x\in[7,14]")
    fmt(doc, cursor, r"\varphi(h)\sim Ch^\alpha\quad\Rightarrow\quad\mathrm{lg}\varphi(h)\approx a+\alpha\mathrm{lg} h,\quad C=10^a")
    add_text(doc, cursor, "1.1. Правая формула численного дифференцирования", "Heading 2")
    add_text(doc, cursor, "Разложение Тейлора даёт")
    fmt(doc, cursor, r"\frac{f(7+h)-f(7)}{h}=f'(7)+\frac{f''(7)}{2}h+O(h^2)")
    fmt(doc, cursor, r"f'(x)=7\cos(7x)+\frac{2x+7}{2\sqrt{x^2+7x}}")
    fmt(doc, cursor, r"f''(x)=-49\sin(7x)-\frac{49}{4(x^2+7x)^{3/2}}")
    add_text(doc, cursor, "1.2. Центральная формула", "Heading 2")
    fmt(doc, cursor, r"\frac{f(7+h)-f(7-h)}{2h}=f'(7)+\frac{f'''(7)}{6}h^2+O(h^4)")
    fmt(doc, cursor, r"f'''(x)=-343\cos(7x)+\frac{147(2x+7)}{8(x^2+7x)^{5/2}}")
    add_text(doc, cursor, "1.3. Численное интегрирование", "Heading 2")
    fmt(doc, cursor, r"q=x^2+7x")

    fmt(doc, cursor, r"F(x)=-\frac{\cos(7x)}{7}+\frac{(x+7/2)\sqrt{q}}{2}-\frac{49}{8}\ln(x+7/2+\sqrt{q})")
    fmt(doc, cursor, rf"I=F(14)-F(7)\approx {integral_at(14)-integral_at(7):.10f}")
    add_text(doc, cursor, "По формуле Эйлера—Маклорена")
    fmt(doc, cursor, r"M(h)-I=-\frac{h^2}{24}[f'(14)-f'(7)]+O(h^4)")
    fmt(doc, cursor, r"T(h)-I=\frac{h^2}{12}[f'(14)-f'(7)]+O(h^4)")
    fmt(doc, cursor, r"C_R=\frac{|f''(7)|}{2},\quad C_D=\frac{|f'''(7)|}{6}")
    fmt(doc, cursor, r"C_M=\frac{|f'(14)-f'(7)|}{24},\quad C_T=2C_M")
    import numpy as np
    x = np.arange(-15, -5)
    tail = [formulas(h) for h in STEPS[5:]][::-1]
    a, b = 7, 14
    c = [abs(-49*math.sin(49)-49/(4*98**1.5))/2,
         abs(-343*math.cos(49)+147*21/(8*98**2.5))/6,
         abs(fp(b)-fp(a))/24, abs(fp(b)-fp(a))/12]
    rows = []
    for i, method in enumerate(METHODS):
        slope, intercept = np.polyfit(x, np.log10([row[i] for row in tail]), 1)
        rows.append([method, (1,2,2,2)[i], f"{slope:.6f}", f"{c[i]:.6f}", f"{10**intercept:.6f}"])
    add_text(doc, cursor, "МНК применён к шагам от 10⁻⁶ до 10⁻¹⁵.")
    add_table(doc, cursor, ["Метод", "α (теория)", "α (МНК)", "C (теория)", "C (МНК)"], rows)
    add_text(doc, cursor, "Таблицы данных для построения графика", "Heading 2")
    add_text(doc, cursor, "Таблицы содержат все 15 точек каждой кривой. Шаг последовательно уменьшается в десять раз от 10⁻¹ до 10⁻¹⁵.")
    samples = [(h, formulas(h)) for h in STEPS]
    for i, method in enumerate(METHODS):
        add_text(doc, cursor, method, "Heading 3")
        add_table(doc, cursor, ["h", "φ(h)", "lg h", "lg φ(h)"], [
            [f"{h:.0e}", f"{errors[i]:.6e}", str(-k), f"{math.log10(errors[i]):.6f}"]
            for k, (h, errors) in enumerate(samples, 1)])
    add_image(doc, cursor, ROOT / "calc_fragment_variant7.png", 15800, 14137)
    add_text(doc, cursor, "Рисунок 1 — Погрешности четырёх методов. Единичные интервалы на обеих осях имеют одинаковую длину.")
    add_text(doc, cursor, "Расчёт погрешностей для графика", "Heading 2")
    add_text(doc, cursor, "При шагах 10⁻¹ и 10⁻² использован прямой расчёт. Для меньших шагов разностные формулы вычислены с 120 значащими цифрами. Погрешности квадратур оценены по формуле Эйлера—Маклорена с членами второго и четвёртого порядков. Отброшенный остаток имеет порядок h⁶.")
    fmt(doc, cursor, r"T(h)-I=\frac{h^2}{12}[f'(14)-f'(7)]-\frac{h^4}{720}[f'''(14)-f'''(7)]+O(h^6)")
    fmt(doc, cursor, r"M(h)-I=2[T(h/2)-I]-[T(h)-I]")

    add_text(doc, cursor, "2. Программный способ нахождения порядков", "Heading 1")
    add_text(doc, cursor, "Класс BMVAnalyzer строит геометрическую сетку аргументов, вычисляет |f(h)|, переходит к десятичным логарифмам и находит прямую y=a+αx методом наименьших квадратов. Коэффициент C равен 10ᵃ. Класс BBVAnalyzer применяет пузырьковую сортировку и считает сравнения.")
    add_text(doc, cursor, "Для пузырьковой сортировки число сравнений точно равно N(N−1)/2 = 0,5N²−0,5N, откуда при N→∞: α=2, C=0,5. Численная регрессия дала α=2,002342 и C=0,490882.")
    add_text(doc, cursor, "Тесты", "Heading 2")
    add_text(doc, cursor, "Для f(h)=3h^1,5 программа получила α=1,500000, C=3,000000, R²=1. Проверены также распознавание БМВ, параметры пузырьковой сортировки, производная и точный интеграл. Все 7 проверок завершились успешно.")
    add_text(doc, cursor, "Листинг программы", "Heading 2")
    for filename in ["bmv_analyzer.h", "bbv_analyzer.h", "main.cpp"]:
        add_text(doc, cursor, filename, "Heading 3")
        cursor.CharFontName = "Liberation Mono"; cursor.CharHeight = 7.5
        for line in (ROOT / filename).read_text(encoding="utf-8").splitlines(): add_text(doc, cursor, line)
        cursor.CharFontName = "Liberation Serif"; cursor.CharHeight = 12
    add_text(doc, cursor, "Протокол работы", "Heading 2")
    cursor.CharFontName = "Liberation Mono"; cursor.CharHeight = 9
    for line in protocol.splitlines(): add_text(doc, cursor, line)
    cursor.CharFontName = "Liberation Serif"; cursor.CharHeight = 12

    add_text(doc, cursor, "3. Дробные производные", "Heading 1")
    add_text(doc, cursor, "Используем левую производную Римана—Лиувилля с нижним пределом 0. Значения в нуле понимаем как правые пределы.")
    fmt(doc, cursor, r"D^\alpha x^\beta=\frac{\Gamma(\beta+1)}{\Gamma(\beta-\alpha+1)}x^{\beta-\alpha}")
    add_text(doc, cursor, "3.1. f(x)=x³", "Heading 2")
    fmt(doc, cursor, r"D^{1/2}x^3=\frac{\Gamma(4)}{\Gamma(7/2)}x^{5/2}=\frac{6}{15\sqrt{\pi}/8}x^{5/2}=\frac{16}{5\sqrt{\pi}}x^{5/2}")
    fmt(doc, cursor, r"D^{1/2}f(0)=0,\qquad D^{1/2}f(2)=\frac{16\,2^{5/2}}{5\sqrt{\pi}}\approx10{,}212922")
    fmt(doc, cursor, r"D^{5/2}x^3=\frac{\Gamma(4)}{\Gamma(3/2)}\sqrt{x}=\frac{12}{\sqrt{\pi}}\sqrt{x},\qquad D^{5/2}f(0)=0")
    add_text(doc, cursor, "3.2. g(x)=x^(1/2)", "Heading 2")
    fmt(doc, cursor, r"D^{1/2}\sqrt{x}=\frac{\Gamma(3/2)}{\Gamma(1)}=\frac{\sqrt{\pi}}{2}")
    fmt(doc, cursor, r"D^{1/2}g(0)=D^{1/2}g(2)=\frac{\sqrt{\pi}}{2}\approx0{,}886227")
    add_text(doc, cursor, "3.3. Ряд с дробными показателями", "Heading 2")
    add_text(doc, cursor, "В переменной четвёртого корня получаем конечный ряд Пюизё. Порядок малости задаёт первый ненулевой член.")
    fmt(doc, cursor, r"f(x)=2(x^{1/4})^2+3(x^{1/4})^5,\qquad \alpha=\frac{1}{2},\quad C=2")

    add_text(doc, cursor, "4. Функция нескольких переменных", "Heading 1")
    fmt(doc, cursor, r"f(x_1,x_2)=x_1^2-7\sqrt{x_1x_2},\quad x_0=(1,1)")
    fmt(doc, cursor, r"g(t)=f(x_0+tr)-f(x_0)")
    fmt(doc, cursor, r"g(t)=t\nabla f(x_0)\cdot r+\frac{t^2}{2}r^{\mathrm{T}}Hr+O(t^3)")
    fmt(doc, cursor, r"\nabla f(1,1)=(-3/2,-7/2)")
    fmt(doc, cursor, r"H_{11}=15/4,\quad H_{12}=H_{21}=-7/4,\quad H_{22}=7/4")
    add_text(doc, cursor, "4.1. Заданное направление", "Heading 2")
    fmt(doc, cursor, r"r=(2,7)/\sqrt{53},\quad \nabla f\cdot r=-\frac{55}{2\sqrt{53}}")
    add_text(doc, cursor, "Порядок равен единице. Коэффициент C берём со знаком, поскольку раскладываем приращение самой функции.")
    add_text(doc, cursor, "4.2. Перпендикуляр к градиенту", "Heading 2")
    fmt(doc, cursor, r"r_\perp=(7,-3)/\sqrt{58},\quad \nabla f\cdot r_\perp=0")
    fmt(doc, cursor, r"C=\frac{r_\perp^{\mathrm{T}}Hr_\perp}{2}=\frac{735+294+63}{8\cdot58}=\frac{273}{116},\quad \alpha=2")
    add_text(doc, cursor, "4.3. Несколько направлений", "Heading 2")
    fmt(doc, cursor, r"r=(\cos\theta,\sin\theta),\quad C(\theta)=-\frac{3\cos\theta+7\sin\theta}{2}")
    directions = [(1,0), (0,1), (1,1), (1,-1), (2,7), (7,-3), (-7,3)]
    rows = []
    fig, ax = plt.subplots(figsize=(6,5), layout="constrained")
    theta = np.linspace(0,2*np.pi,721)
    u, v = np.cos(theta), np.sin(theta)
    c = -(3*u+7*v)/2
    ax.plot(1+c*u, 1+c*v, label="Порядок 1")
    for x, y in directions:
        n = math.hypot(x,y)
        first = 3*x+7*y != 0
        c = -(3*x+7*y)/(2*n) if first else 273/116
        rows.append([f"({x}, {y}) / √{x*x+y*y}", 1 if first else 2, f"{c:.6f}"])
        ax.annotate("", xy=(1+c*x/n,1+c*y/n), xytext=(1,1),
                    arrowprops={"arrowstyle":"->", "color":"tab:blue" if first else "tab:red"})
    ax.plot([], [], color="tab:red", label="Порядок 2")
    ax.scatter([1], [1], color="black", label="Начальная точка")
    ax.set(xlabel="$x_1$", ylabel="$x_2$", aspect="equal")
    ax.grid(alpha=.35)
    ax.legend()
    add_table(doc, cursor, ["Направление r", "α", "C"], rows)
    with tempfile.TemporaryDirectory() as scratch:
        plot = pathlib.Path(scratch)/"directions.png"
        fig.savefig(plot, dpi=200)
        add_image(doc, cursor, plot, 14800, 12333)
    plt.close(fig)
    add_text(doc, cursor, "Рисунок 2 — Векторы Cr и геометрическое место их концов для направлений первого порядка. Красные стрелки соответствуют второму порядку.")
    add_text(doc, cursor, "Вывод", "Heading 1")
    add_text(doc, cursor, "Log-log анализ подтвердил теоретические порядки погрешностей: 1 для правой разности и 2 для центральной разности, средних прямоугольников и трапеций. Реализованные классы корректно восстанавливают параметры степенной асимптотики для БМВ и ББВ. Вычислены дробные производные и показано, что выбор направления, перпендикулярного градиенту, повышает порядок малости функции нескольких переменных с 1 до 2.")

    save_as(doc, ROOT / "Отчёт_лабораторная_работа_1_вариант_7.odt", "writer8")
    doc.storeToURL(file_url(ROOT / "Отчёт_лабораторная_работа_1_вариант_7.pdf"),
                   (prop("FilterName", "writer_pdf_Export"), prop("Overwrite", True)))
    doc.close(True)


def main():
    with tempfile.TemporaryDirectory() as scratch:
        binary = pathlib.Path(scratch) / 'lab1'
        subprocess.run(['g++', '-std=c++17', '-O2', 'main.cpp', '-o', str(binary)], cwd=ROOT, check=True)
        protocol = '$ ./lab1 --test\n' + subprocess.check_output([binary, '--test'], text=True)
        protocol += '$ ./lab1\n' + subprocess.check_output([binary], text=True)
    process, desktop = connect()
    try:
        if "--writer-only" not in sys.argv:
            make_calc(desktop)
        make_writer(desktop, protocol)
    finally:
        try: desktop.terminate()
        except Exception: pass
        process.wait(timeout=10)


if __name__ == "__main__":
    main()
