#!/usr/bin/env python3
"""Build the C++ experiment, figures, and editable Writer report."""
import pathlib
import subprocess
import sys
import tempfile

import matplotlib.pyplot as plt
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT.parent / "lab1"))
from make_report import add_image, add_table, add_text, connect, equation, file_url, prop, save_as


def plots(folder):
    def polynomial(x):
        return x**6-7*x**5+7*x**3-10*x*x+x

    fig, axes = plt.subplots(1, 2, figsize=(9, 4), layout="constrained")
    for ax, limits, roots, title in [
        (axes[0], (-1.65, 1.25), [-1.00906828, .05292781], "Левый минимум и максимум"),
        (axes[1], (4.6, 6.6), [5.74470731], "Правый минимум"),
    ]:
        x = np.linspace(*limits, 500)
        ax.plot(x, polynomial(x), label="$F(x)$")
        ax.scatter(roots, polynomial(np.array(roots)), color="tab:red", label="Экстремумы", zorder=3)
        ax.set(title=title, xlabel="$x$", ylabel="$F(x)$")
        ax.grid(alpha=.35)
        ax.legend()
    fig.savefig(folder / "polynomial.png", dpi=220)
    plt.close(fig)

    fig, ax = plt.subplots(figsize=(7, 3.3), layout="constrained")
    t = np.linspace(-2, 0, 400)
    ax.plot(t, 29*t*t+53*t-37, label=r"$\varphi(t)$")
    ax.scatter([-53/58], [-7101/116], color="tab:red", label="Минимум", zorder=3)
    ax.set(xlabel="$t$", ylabel=r"$\varphi(t)$")
    ax.grid(alpha=.35)
    ax.legend()
    fig.savefig(folder / "direction.png", dpi=220)
    plt.close(fig)


def writer(desktop, folder, protocol):
    doc = desktop.loadComponentFromURL("private:factory/swriter", "_blank", 0, ())
    cursor = doc.Text.createTextCursor()
    body = doc.StyleFamilies.getByName("ParagraphStyles").getByName("Standard")
    body.CharFontName = "Liberation Serif"
    body.CharHeight = 12

    def p(value, style="Standard"):
        add_text(doc, cursor, value, style)

    def eq(value):
        equation(doc, cursor, value, font_size=14, extra_symbols={
            "varepsilon": "%varepsilon", "ge": ">=", "le": "<=",
            "varphi": "%varphi", "cdot": "cdot",
        })

    def plot(name, caption, height):
        add_image(doc, cursor, folder / name, 15800, height)
        p(caption)

    cursor.ParaAdjust = 3
    p("Уральский федеральный университет имени первого Президента России Б. Н. Ельцина")
    p("Институт радиоэлектроники и информационных технологий — РТФ")
    for _ in range(6):
        p("")
    p("ОТЧЁТ ПО ЛАБОРАТОРНОЙ РАБОТЕ № 3", "Title")
    p("Методы одномерной минимизации")
    p("Дисциплина «Методы оптимизации»")
    p("Вариант 7")
    for _ in range(4):
        p("")
    cursor.ParaAdjust = 0
    p("Выполнил И. Войнов")
    p("Группа ____________________")
    p("Проверил __________________")
    for _ in range(4):
        p("")
    cursor.ParaAdjust = 3
    p("Екатеринбург, 2026")
    cursor.ParaAdjust = 0
    cursor.BreakType = 4
    p("Цель работы", "Heading 1")
    cursor.BreakType = 0
    p("Реализовать метод одномерной минимизации с численной производной и критериями останова. Применить его к многочлену и к ограничению функции трёх переменных на заданную прямую.")

    p("Выбор метода и конфигурация", "Heading 1")
    p("В методичке четыре метода. Циклическая нумерация начинается с единицы. Для варианта 7 получаем номер 3, соответствующий методу касательных. Реализован поиск нуля производной секущими с защитой интервалом. Целевая функция передаётся в конструктор как std::function, конфигурация имеет значения по умолчанию.")
    eq(r"g(x)=\frac{f(x+h)-f(x-h)}{2h}")
    p("Шаг центральной разности равен указанной ниже величине, умноженной на максимум из единицы и модуля аргумента. При достаточной гладкости ошибка аппроксимации центральной разности имеет второй порядок по шагу.")
    eq(r"h_0=10^{-5},\quad \varepsilon_x=10^{-9},\quad \varepsilon_g=10^{-8}")
    p("На концах интервала для минимума производная меняет знак с минуса на плюс. На каждой итерации пересекаем секущую графика численной производной с горизонтальной осью.")
    eq(r"x=a-\frac{g(a)(b-a)}{g(b)-g(a)}")
    p("Если предложенная точка лежит в крайних 10 процентах интервала, берём середину. По знаку производной заменяем один конец и сохраняем локализацию. Каждый шаг сокращает интервал как минимум на 10 процентов. Останов происходит при достижении допуска по модулю производной или ширине интервала. Лимит в 100 итераций возвращает признак отсутствия сходимости.")
    p("Разность значений функции полезна как дополнительный индикатор. На пологом участке или при округлении она может стать малой далеко от минимума, поэтому здесь останов определяют два критерия выше. Допуск по ширине интервала относится к нулю численной производной. Погрешность аппроксимации производной отдельно влияет на положение этого нуля.")

    p("1. Одномерная оптимизация", "Heading 1")
    eq(r"F(x)=x^6-7x^5+7x^3-10x^2+x")
    eq(r"P(x)=F'(x)=6x^5-35x^4+21x^2-20x+1")
    eq(r"F''(x)=30x^4-140x^3+42x-20")
    p("Проверим полноту локализации. Для отрицательной полуоси многочлен P(−x) имеет одну смену знака коэффициентов, поэтому по правилу Декарта имеется ровно один отрицательный корень. Значения производной в −1,1 и −0,9 имеют разные знаки.")
    p("На отрезке от 0 до 0,1 вторая производная отрицательна. Производная уменьшается от положительного значения до отрицательного, поэтому там один корень.")
    p("Для интервала от 0,1 до 1 используем верхнюю оценку")
    eq(r"P(x)\le -29x^4+21x^2-20x+1")
    p("На отрезке от 0,1 до 0,8 квадратичная часть оценки отрицательна, поскольку она выпукла и отрицательна на концах. На отрезке от 0,8 до 1 её максимум равен 2, а отрицательная часть не больше −29·0,8⁴. Для аргументов от 1 до 5 рассмотрим другое представление.")
    eq(r"\frac{P(x)}{x^4}=6x-35+\frac{21}{x^2}-\frac{20}{x^3}+\frac{1}{x^4}")
    p("На отрезке от 1 до 5 функция 6x−35+21/x² выпукла и отрицательна на обоих концах. Оставшаяся сумма также отрицательна. При x ≥ 5 производная выражения P(x)/x⁴ положительна, поскольку 6−42/x³−4/x⁵ > 0, а пропущенное слагаемое 60/x⁴ положительно. Значение P меняет знак между 5,5 и 6. Значит, положительных корней ровно два.")
    p("На двух интервалах с переходом производной от минуса к плюсу минимизируем F. На интервале с обратной сменой знака минимизируем −F. Аналитическая вторая производная используется для классификации, а программа при поиске вычисляет производную разностями.")
    add_table(doc, cursor, ["Интервал", "Аргумент", "Значение F", "Тип"], [
        ("[−1,1; −0,9]", "−1,00906828", "−10,00456543", "Локальный минимум"),
        ("[0; 0,1]", "0,05292781", "0,02594928", "Локальный максимум"),
        ("[5,5; 6]", "5,74470731", "−6851,06258703", "Глобальный минимум"),
    ])
    p("Вторая производная положительна в обоих минимумах и отрицательна в максимуме. Многочлен стремится к плюс бесконечности на обоих концах вещественной оси, поэтому меньший из двух минимумов глобален. Глобального максимума нет.")
    plot("polynomial.png", "Рисунок 1 — График многочлена в двух диапазонах, содержащих найденные экстремумы.", 7022)

    p("2. Многомерная оптимизация по направлению", "Heading 1")
    eq(r"x_0=(2,1,7),\quad r=(-1,2,1)")
    eq(r"x(t)=x_0+tr=(2-t,1+2t,7+t)")
    eq(r"F(x)=x_1^2+7x_2^2+x_3^2+3x_1x_2-7x_1x_3-x_2x_3+x_1-7x_2+x_3")
    p("Подставляем координаты прямой и группируем по степеням t. Для наглядности вклад квадратов, смешанных и линейных слагаемых показан отдельно.")
    add_table(doc, cursor, ["Группа", "При t²", "При t", "Константа"], [
        ("Квадраты", 30, 38, 60),
        ("Смешанные", -1, 29, -99),
        ("Линейные", 0, -14, 2),
        ("Всего", 29, 53, -37),
    ])
    eq(r"\varphi(t)=29t^2+53t-37,\quad \varphi'(t)=58t+53,\quad \varphi''(t)=58")
    eq(r"t_m=-\frac{53}{58},\quad x_m=(169/58,-24/29,353/58)")
    eq(r"F(x_m)=-\frac{7101}{116}\approx-61.21551724")
    p("Положительная вторая производная гарантирует единственный строгий минимум на заданной прямой. Интервал для численного метода берём от −2 до 0. Численная производная квадратичной функции почти линейна, поэтому секущая находит решение за один шаг с заданным допуском.")
    plot("direction.png", "Рисунок 2 — Ограничение функции на прямую и точка минимума.", 7449)

    p("Тесты и протокол", "Heading 1")
    p("Проверены минимум параболы, минимум экспоненциальной функции с линейным членом, обработка неверного интервала, достижение лимита итераций, значения ограничения в трёх точках и совпадение найденного параметра с точным решением.")
    cursor.CharFontName = "Liberation Mono"
    cursor.CharHeight = 9
    for row in protocol.splitlines():
        p(row)
    for filename in ("minimizer.h", "main.cpp"):
        p(filename, "Heading 2")
        cursor.CharFontName = "Liberation Mono"
        cursor.CharHeight = 8
        for row in (ROOT / filename).read_text().splitlines():
            p(row)
    cursor.CharFontName = "Liberation Serif"
    cursor.CharHeight = 12
    p("Вывод", "Heading 1")
    p("В варианте 7 у многочлена найдены два минимума и один максимум. Найден единственный минимум функции на заданной прямой. Результат численного поиска согласуется с аналитическим решением. В одном из запусков для многочлена сработал критерий по ширине интервала, в остальных — по модулю численной производной.")
    p("Источник заданий — С. П. Трофимов, «Методы одномерной минимизации», УрФУ, 2024.")
    output = ROOT / "Отчёт_лабораторная_работа_3_вариант_7"
    save_as(doc, output.with_suffix(".odt"), "writer8")
    doc.storeToURL(file_url(output.with_suffix(".pdf")),
                   (prop("FilterName", "writer_pdf_Export"), prop("Overwrite", True)))
    doc.close(True)


def main():
    with tempfile.TemporaryDirectory() as scratch:
        folder = pathlib.Path(scratch)
        executable = folder / "lab3"
        flags = ["g++", "-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-O2", "main.cpp", "-o"]
        subprocess.run([*flags, executable], cwd=ROOT, check=True)
        protocol = "$ " + " ".join(flags) + " lab3\n$ ./lab3 --test\n"
        protocol += subprocess.check_output([executable, "--test"], text=True)
        protocol += "$ ./lab3\n" + subprocess.check_output([executable], text=True)
        plots(folder)
        process, desktop = connect()
        try:
            writer(desktop, folder, protocol)
        finally:
            desktop.terminate()
            process.wait(timeout=10)


if __name__ == "__main__":
    main()
