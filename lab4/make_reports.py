#!/usr/bin/env python3
"""Compile both experiments and create their reports and Calc workbooks."""
import itertools
import pathlib
import subprocess
import sys
import tempfile

import matplotlib.pyplot as plt
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "lab1"))
from make_report import add_image, add_table, add_text, connect, equation, file_url, prop, save_as

A = np.array([[-1,3],[2,5],[3,2],[1,-3],[-2,-5],[-5,-1],[-1,0],[0,-1]])
B = np.array([12,30,22,0,-10,-5,0,0])
XSTAR = np.array([30,10])/11


def experiment(number, folder):
    exe = folder / f"lab{number}"
    flags = ["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "main.cpp", "-o"]
    subprocess.run([*flags, exe], cwd=ROOT/f"lab{number}", check=True)
    result = subprocess.check_output([exe], text=True)
    protocol = "$ "+" ".join(flags)+f" lab{number}\n$ ./lab{number} --test\n"
    protocol += subprocess.check_output([exe,"--test"], text=True)
    return protocol+f"$ ./lab{number}\n", result


def figures(folder):
    fig = plt.figure(figsize=(9,4.8), layout="constrained")
    ax = fig.add_subplot(121, projection="3d")
    level = fig.add_subplot(122)
    x,y = np.meshgrid(np.linspace(-2.5,2.5,151),np.linspace(-2.5,2.5,151))
    z = -x*x*np.exp(1-x*x-(x-y)**2)
    ax.plot_surface(x,y,z,cmap="viridis",alpha=.88)
    ax.scatter([-1,1],[-1,1],[-1,-1],color="red",depthshade=False)
    ax.set(xlabel="$x_1$",ylabel="$x_2$",zlabel="$f$")
    contours=level.contour(x,y,z,levels=[-.95,-.8,-.6,-.4,-.2,-.05])
    level.clabel(contours,fontsize=8)
    level.scatter([-1,1],[-1,1],color="red",label="Минимумы")
    level.axvline(0,color="gray",linestyle="--",label="Линия максимумов")
    level.set(xlabel="$x_1$",ylabel="$x_2$",aspect="equal")
    level.legend(fontsize=8)
    level.grid(alpha=.25)
    fig.savefig(folder/"surface.png",dpi=210)
    plt.close(fig)

    points=[]
    for i,j in itertools.combinations(range(8),2):
        block=A[[i,j]]
        if abs(np.linalg.det(block))<1e-12:
            continue
        p=np.linalg.solve(block,B[[i,j]])
        if np.all(A@p<=B+1e-10):
            points.append(p)
    points=np.array(points)
    center=points.mean(axis=0)
    points=points[np.argsort(np.arctan2(points[:,1]-center[1],points[:,0]-center[0]))]
    fig,ax=plt.subplots(figsize=(8,5.8),layout="constrained")
    ax.fill(*points.T,alpha=.24,edgecolor="tab:blue",label="Допустимая область")
    x,y=np.meshgrid(np.linspace(-.4,7.4,300),np.linspace(-.45,5.8,300))
    cs=ax.contour(x,y,(x-5)**2+(y+10)**2,[110,15025/121,150,180,210],colors="gray")
    ax.clabel(cs,fmt="%.1f",fontsize=8)
    ax.scatter(*XSTAR,color="tab:red",label="Условный минимум",zorder=5)
    for i in (3,4):
        row=A[i]
        x=np.linspace(-.4,7.4,100)
        ax.plot(x,(B[i]-row[0]*x)/row[1],linestyle="--",label=f"Граница {i+1}")
    ax.set(xlim=(-.4,7.4),ylim=(-.45,5.8),xlabel="$x_1$",ylabel="$x_2$",aspect="equal")
    ax.grid(alpha=.3)
    ax.legend(fontsize=9,loc="upper right")
    fig.savefig(folder/"feasible.png",dpi=210)
    plt.close(fig)
    return points


def calc4(desktop):
    doc=desktop.loadComponentFromURL("private:factory/scalc","_blank",0,())
    sheet=doc.Sheets.getByIndex(0)
    sheet.Name="Сетка поверхности"
    sheet.getCellRangeByName("A1").String="x₂ \\ x₁"
    for i,x in enumerate(np.linspace(-2.5,2.5,51),1):
        sheet.getCellByPosition(i,0).Value=float(x)
        sheet.getCellByPosition(0,i).Value=float(x)
    for col in range(1,52):
        i=col+1
        address=(chr(64+(i-1)//26) if i>26 else "")+chr(65+(i-1)%26)
        for row in range(1,52):
            x=f"{address}$1"
            y=f"$A{row+1}"
            sheet.getCellByPosition(col,row).Formula=f"=-({x}^2)*EXP(1-{x}^2-({x}-{y})^2)"
    assert abs(sheet.getCellByPosition(36,36).Value+1)<1e-12
    save_as(doc,ROOT/"lab4"/"Сетка_поверхности_вариант_7.ods","calc8")
    doc.close(True)


def calc5(desktop):
    doc=desktop.loadComponentFromURL("private:factory/scalc","_blank",0,())
    sheet=doc.Sheets.getByIndex(0)
    sheet.Name="Седловая система"
    sheet.getCellRangeByName("A1").String="Система для x₁, x₂, λ₄, λ₅. Решение по правилу Крамера"
    mat=np.array([[2,0,1,-2],[0,2,-3,-5],[1,-3,0,0],[-2,-5,0,0]])
    rhs=[10,-20,0,-10]
    names=["x₁","x₂","λ₄","λ₅"]
    for j,name in enumerate([*names,"Правая часть","Решение","Невязка"]):
        sheet.getCellByPosition(j,2).String=name
        sheet.Columns.getByIndex(j).Width=3000
    for i in range(4):
        for j in range(4):
            sheet.getCellByPosition(j,i+3).Value=int(mat[i,j])
        sheet.getCellByPosition(4,i+3).Value=rhs[i]
        start=12+6*i
        sheet.getCellByPosition(0,start-1).String=f"Замена столбца {names[i]}"
        for r in range(4):
            for j in range(4):
                source="E" if j==i else chr(65+j)
                sheet.getCellByPosition(j,start+r).Formula=f"={source}{4+r}"
        sheet.getCellByPosition(5,3+i).Formula=(
            f"=MDETERM(A{start+1}:D{start+4})/MDETERM($A$4:$D$7)")
        row=i+4
        sheet.getCellByPosition(6,3+i).Formula=(
            f"=A{row}*F$4+B{row}*F$5+C{row}*F$6+D{row}*F$7-E{row}")
    sheet.getCellRangeByName("A39").String="Проверка ограничений: A, b, запас b−Ax, множитель, произведение"
    for j,label in enumerate(("a₁","a₂","b","Запас","λ","Запас × λ")):
        sheet.getCellByPosition(j,39).String=label
    for i,(a,b) in enumerate(zip(A,B),40):
        for j,value in enumerate([*a,b]):
            sheet.getCellByPosition(j,i).Value=int(value)
        row=i+1
        sheet.getCellByPosition(3,i).Formula=f"=C{row}-A{row}*$F$4-B{row}*$F$5"
        sheet.getCellByPosition(4,i).Formula={43:"=F6",44:"=F7"}.get(i,"=0")
        sheet.getCellByPosition(5,i).Formula=f"=D{row}*E{row}"
    doc.calculateAll()
    assert abs(sheet.getCellRangeByName("F4").Value-30/11)<1e-12
    assert max(abs(sheet.getCellByPosition(6,i).Value) for i in range(3,7))<1e-12
    assert min(sheet.getCellByPosition(3,i).Value for i in range(40,48))>=-1e-12
    save_as(doc,ROOT/"lab5"/"СЛАУ_седловая_точка_вариант_7.ods","calc8")
    doc.close(True)


class Report:
    def __init__(self, desktop, number, title):
        self.number=number
        self.doc=desktop.loadComponentFromURL("private:factory/swriter","_blank",0,())
        self.cursor=self.doc.Text.createTextCursor()
        body=self.doc.StyleFamilies.getByName("ParagraphStyles").getByName("Standard")
        body.CharFontName="Liberation Serif"
        body.CharHeight=12
        self.cursor.ParaAdjust=3
        self.p("Уральский федеральный университет имени первого Президента России Б. Н. Ельцина")
        self.p("Институт радиоэлектроники и информационных технологий — РТФ")
        for _ in range(6): self.p("")
        self.p(f"ОТЧЁТ ПО ЛАБОРАТОРНОЙ РАБОТЕ № {number}","Title")
        self.p(title)
        self.p("Дисциплина «Методы оптимизации»")
        self.p("Вариант 7")
        for _ in range(4): self.p("")
        self.cursor.ParaAdjust=0
        self.p("Выполнил И. Войнов")
        self.p("Группа ____________________")
        self.p("Проверил __________________")
        for _ in range(4): self.p("")
        self.cursor.ParaAdjust=3
        self.p("Екатеринбург, 2026")
        self.cursor.ParaAdjust=0
        self.cursor.BreakType=4
        self.heading("Цель работы")
        self.cursor.BreakType=0

    def p(self,text,style="Standard"):
        add_text(self.doc,self.cursor,text,style)

    def heading(self,text):
        self.p(text,"Heading 1")

    def eq(self,latex):
        equation(self.doc,self.cursor,latex,font_size=14,extra_symbols={
            "le":"<=","ge":">=","lambda":"%lambda","Delta":"%DELTA",
            "kappa":"%kappa","varepsilon":"%varepsilon","to":"rightarrow",
            "pm":"+-","infty":"infinity","ne":"<>","exp":"exp",
            "max":'"max"',"min":'"min"',"delta":"%delta"})

    def table(self,headers,rows):
        add_table(self.doc,self.cursor,headers,rows)

    def figure(self,path,caption,height):
        add_image(self.doc,self.cursor,path,15800,height)
        self.p(caption)

    def listing(self,files):
        for file in files:
            self.p(file.name,"Heading 2")
            self.cursor.CharFontName="Liberation Mono"
            self.cursor.CharHeight=8
            for line in file.read_text().splitlines():
                self.p(line)
        self.cursor.CharFontName="Liberation Serif"
        self.cursor.CharHeight=12

    def protocol(self,output):
        self.cursor.CharFontName="Liberation Mono"
        self.cursor.CharHeight=9
        for line in output.splitlines():
            self.p(line)
        self.cursor.CharFontName="Liberation Serif"
        self.cursor.CharHeight=12

    def save(self):
        self.p("Источник заданий — методические указания «Задачи без ограничений. Задачи с ограничениями», разделы лабораторных работ № 2 и № 3 по нумерации методички.")
        path=ROOT/f"lab{self.number}"/f"Отчёт_лабораторная_работа_{self.number}_вариант_7"
        save_as(self.doc,path.with_suffix(".odt"),"writer8")
        self.doc.storeToURL(file_url(path.with_suffix(".pdf")),
            (prop("FilterName","writer_pdf_Export"),prop("Overwrite",True)))
        self.doc.close(True)


def report4(desktop,folder,protocol,result):
    r=Report(desktop,4,"Методы безусловной оптимизации")
    r.p("Найти и классифицировать стационарные точки, установить области выпуклости и вогнутости и исследовать сходимость метода Нелдера—Мида.")
    r.heading("1. Аналитическое исследование")
    r.eq(r"f(x_1,x_2)=-x_1^2e^{1-x_1^2-(x_1-x_2)^2}")
    r.p("Вводим обратимую линейную замену координат. В этих координатах производные имеют простой вид.")
    r.eq(r"u=x_1,\quad v=x_1-x_2,\quad E=e^{1-u^2-v^2}")
    r.eq(r"f_u=2u(u^2-1)E,\quad f_v=2u^2vE")
    r.p("При u = 0 обе производные равны нулю на всей прямой. Если u отлично от нуля, второе равенство требует v = 0, а первое даёт u = ±1. Следовательно, стационарное множество состоит из прямой и двух изолированных точек.")
    r.p("Функция неположительна, поэтому вся прямая x₁ = 0 состоит из нестрогих глобальных максимумов со значением 0. Вдоль этой прямой гессиан в координатах u, v имеет одну отрицательную и одну нулевую кривизну. Максимум следует из знака самой функции.")
    r.eq(r"-f=u^2e^{1-u^2}e^{-v^2}\le 1")
    r.p("Множитель с v не превосходит единицы. Функция t·exp(1−t) при t ≥ 0 увеличивается до t = 1 и затем убывает. Равенство в оценке достигается только при v = 0 и u = ±1. Обе точки являются строгими локальными минимумами и достигают одного глобального минимального значения.")
    r.eq(r"x^{(1)}=(1,1),\quad x^{(2)}=(-1,-1),\quad f=-1")
    r.heading("2. Гессиан, области кривизны и обусловленность")
    r.p("Разделим гессиан по u, v на положительный множитель E. Обозначим его диагонали через A и D и внедиагональный элемент через B.")
    r.eq(r"A=-2+10u^2-4u^4,\quad D=2u^2(1-2v^2)")
    r.eq(r"B=-4uv(u^2-1),\quad \Delta=AD-B^2")
    r.p("Область положительно полуопределённого гессиана задают три неравенства A ≥ 0, D ≥ 0, Δ ≥ 0. Область отрицательно полуопределённого — A ≤ 0, D ≤ 0, Δ ≥ 0. При Δ < 0 гессиан неопределён. Эти условия описывают области через координаты x₁, x₂ после подстановки u и v. Выпуклость и вогнутость следуют на выпуклых подмножествах соответствующих областей. Для строгой знакоопределённости достаточно Δ > 0 и строгого знака A.")
    r.p("В обоих минимумах гессиан в исходных координатах имеет диагональ 6, 2 и внедиагональные элементы −2. Он положительно определён. Собственные числа и число обусловленности равны")
    r.eq(r"\lambda_{1,2}=4\pm2\sqrt{2},\quad \kappa_2=\frac{4+2\sqrt{2}}{4-2\sqrt{2}}\approx5.828427")
    r.p("Отношение полуосей локальных эллипсов уровня равно квадратному корню из числа обусловленности, около 2,41. Овражность умеренная. Нелдер—Мид не требует обращения гессиана, но выбор начального треугольника влияет на найденный минимум.")
    r.figure(folder/"surface.png","Рисунок 1 — Поверхность и линии уровня. Для построения также приложены сетка Calc и сценарий MATLAB.",8427)
    r.heading("3. Численный эксперимент")
    r.p("Стартовый симплекс состоит из начальной точки и двух её сдвигов на 0,5 вдоль координат. Коэффициенты отражения, растяжения, сжатия и редукции равны 1, 2, 0,5 и 0,5. Значения функции в вершинах кешируются. Счётчик включает три начальных вычисления и каждое последующее обращение к функции.")
    r.eq(r"d\le\varepsilon,\quad f_{\max}-f_{\min}\le\varepsilon")
    r.p("Здесь d — наибольшее расстояние между двумя вершинами. Требуются оба условия. Защитный предел равен 500 итерациям. Ошибка координат измерена до ближайшего аналитического минимума, ошибка функции — относительно −1.")
    rows=[]
    for line in result.splitlines():
        x,y,eps,x1,x2,f,err,df,k,n,ok=line.split()
        assert ok=="1"
        rows.append([f"({float(x):g}, {float(y):g})",f"{float(eps):.0e}",
                     f"({float(x1):.7f}, {float(x2):.7f})",f"{float(err):.2e}",
                     f"{float(df):.2e}",k,n])
    r.table(["Старт","Допуск","Найденная точка","Ошибка x","Ошибка f","Итер.","Вызовы"],rows)
    r.p("При ужесточении допуска с 10⁻² до 10⁻⁶ число вычислений растёт с 36–42 до 92–100. Для трёх стартов достигнут положительный минимум, для старта (−2, −1) — отрицательный. Из (2, 2) точная вершина появляется до сжатия симплекса, поэтому число вызовов продолжает расти даже при нулевой ошибке лучшей вершины.")
    r.heading("4. Контрольные вопросы")
    r.p("Хук—Дживс проверяет координатные сдвиги и после успешного исследования делает шаг по направлению от старой базы к новой. При отсутствии улучшения уменьшает пробный шаг.")
    r.p("Нелдер—Мид сортирует вершины симплекса. Худшую отражает через центр остальных. В зависимости от значения пробует растяжение или сжатие. Если сжатие не помогает, стягивает симплекс к лучшей вершине.")
    r.p("Наискорейший спуск идёт вдоль антиградиента с одномерной минимизацией вдоль направления. Сопряжённые направления используют ортогональность в метрике квадратичной формы. Нелинейные варианты обновляют направление из нового антиградиента и предыдущего направления, с перезапуском при потере спуска.")
    r.p("Метод Ньютона решает систему с гессианом и правой частью минус градиент. Демпфирование ограничивает шаг, регуляризация корректирует гессиан. При дроблении шага пробный шаг последовательно уменьшают до достаточного убывания.")
    r.heading("Протокол и исходный код")
    r.protocol(protocol+"Колонки: x₀ y₀ eps x y f err_x err_f iter eval ok\nЧисленные строки приведены в таблице выше.")
    r.listing([ROOT/"lab4"/"geometry.h",ROOT/"lab4"/"main.cpp"])
    r.heading("Вывод")
    r.p("Нелдер—Мид достиг одного из двух глобальных минимумов во всех 12 запусках. В исследованном диапазоне число вычислений растёт с ужесточением допуска, а найденная ветвь зависит от начальной точки.")
    r.save()


def report5(desktop,folder,points,protocol,result):
    r=Report(desktop,5,"Методы условной оптимизации")
    r.p("Решить задачу квадратичного программирования с помощью условий Куна—Таккера, седловой системы и проекции градиента. Проверить чувствительность к правой части ограничения.")
    r.heading("1. Постановка и допустимая область")
    r.eq(r"F(x)=(x_1-5)^2+(x_2+10)^2")
    r.p("Записываем все ограничения в форме aᵢ·x ≤ bᵢ, включая неотрицательность обеих координат. Линии уровня — окружности с центром (5, −10).")
    slacks=["12","20","12","0","0","105/11","30/11","10/11"]
    r.table(["№","a₁","a₂","b","Запас в минимуме","Множитель"],[
        [i+1,*a,b,slacks[i],{3:"730/121",4:"90/121"}.get(i,"0")]
        for i,(a,b) in enumerate(zip(A,B))])
    vertices=", ".join(f"({p[0]:.5f}, {p[1]:.5f})" for p in points)
    r.p("Вершины допустимого многоугольника по обходу: "+vertices+".")
    r.figure(folder/"feasible.png","Рисунок 1 — Допустимый многоугольник, линии уровня и две активные границы.",11455)
    r.heading("2. Множители Лагранжа и глобальный минимум")
    r.eq(r"L(x,\lambda)=F(x)+\lambda^{T}(Ax-b)")
    r.eq(r"2(x-c)+A^{T}\lambda=0,\quad c=(5,-10)")
    r.eq(r"Ax\le b,\quad \lambda\ge0,\quad \lambda_i(a_i\cdot x-b_i)=0")
    r.p("Центр окружностей недопустим. Проекция на границу 4 даёт точку (1,5; 0,5), нарушающую ограничение 5. Проекция на границу 5 даёт отрицательную вторую координату. Проверим совместную активность этих двух ограничений.")
    r.eq(r"x_1-3x_2=0,\quad -2x_1-5x_2=-10")
    r.eq(r"x_m=(30/11,10/11),\quad F(x_m)=15025/121\approx124.17355372")
    r.eq(r"\lambda_4-2\lambda_5=50/11,\quad 3\lambda_4+5\lambda_5=240/11")
    r.eq(r"\lambda_4=730/121,\quad \lambda_5=90/121")
    r.p("Таблица показывает положительные запасы у ограничений 1, 2, 3, 6, 7, 8 и нулевые запасы у ограничений 4 и 5. Активные нормали линейно независимы, их определитель равен −11. Условие регулярности выполнено. При этих множителях стационарность и дополняющая нежёсткость выполнены.")
    r.p("Гессиан лагранжиана по x равен удвоенной единичной матрице. Он положительно определён, что даёт достаточное условие строгого минимума. Цель строго выпукла, допустимая область выпукла, поэтому условно-стационарная точка минимума единственна и глобальна.")
    r.heading("3. Седловая точка и СЛАУ в Calc")
    r.p("В обозначениях системы (14)–(17) методички вектор v — остаток стационарности по координатам, а y — запас первых шести ограничений. Обе координаты решения положительны, значит v = 0. Запасы ограничений 4 и 5 равны нулю, остальные множители равны нулю.")
    r.eq(r"v=2(x-c)+A^{T}\lambda,\quad y=b-Ax")
    r.eq(r"v\ge0,\quad y\ge0,\quad x_jv_j=0,\quad \lambda_i y_i=0")
    r.p("В этой записи для v и y матрица A включает первые шесть ограничений. С учётом активного набора система сводится к четырём линейным уравнениям.")
    r.table(["x₁","x₂","λ₄","λ₅","Правая часть"],[
        [2,0,1,-2,10],[0,2,-3,-5,-20],[1,-3,0,0,0],[-2,-5,0,0,-10]])
    r.p("В приложенной книге LibreOffice Calc СЛАУ решена по правилу Крамера функцией MDETERM. Замены столбцов ссылаются на исходную матрицу и правую часть. Проверочные столбцы вычисляют невязки, запасы и произведения запаса на множитель.")
    r.eq(r"L(x_m,\lambda)\le L(x_m,\lambda_m)\le L(x,\lambda_m)")
    r.p("Левое неравенство следует из допустимости xₘ и неотрицательности любого λ. Равенство в центре следует из дополняющей нежёсткости. Правое неравенство следует из строгой выпуклости L по x и его нулевого градиента в xₘ. Следовательно, найдена седловая точка.")
    r.heading("4. Чувствительность к правой части")
    r.p("Меняем b₅ в форме −2x₁−5x₂ ≤ −10 на −10 + δ. Для δ = ±0,1 сохраняются активный набор, допустимость и положительные множители. Новые координаты получаем из двух активных уравнений.")
    r.eq(r"x_1(\delta)=(30-3\delta)/11,\quad x_2(\delta)=(10-\delta)/11")
    r.eq(r"\Delta F=-90\delta/121+10\delta^2/121")
    r.p("При принятом лагранжиане с ограничением Ax−b ≤ 0 производная оптимального значения по b равна минус множителю. Если изменять нижнюю границу исходного неравенства 2x₁+5x₂ ≥ 10, знак линейной оценки меняется на плюс. Это объясняет знак оценки в зависимости от записи правой части.")
    r.table(["δ","Точное изменение","Линейное","Остаток"],[
        [f"{d:+.1f}",f"{(-90*d+10*d*d)/121:+.10f}",f"{-90*d/121:+.10f}",f"{10*d*d/121:.10f}"]
        for d in [-.1,.1]])
    r.heading("5. Численное решение")
    r.p("Выбран метод проекции градиента с шагом 0,25. Сначала проектируем стартовую точку. Для проекции проверяем саму точку, основания перпендикуляров на допустимых частях границ и допустимые вершины. Выбираем кандидат с минимальным евклидовым расстоянием.")
    r.p("Остановка по норме изменения координат при допуске 10⁻¹⁰. Предел — 100 итераций. Поскольку градиент равен удвоенной разности x и центра окружностей, шаг до проекции перемещает текущую точку ровно на половину отрезка к центру.")
    r.protocol(protocol+result)
    r.p("Из трёх стартов метод пришёл в аналитическую точку за 2–3 итерации. В двух возмущённых задачах численно получены те же параметры и изменения целевой функции, что и из активной системы.")
    r.heading("Контрольные вопросы")
    r.p("Активное ограничение выполняется как равенство, пассивное имеет положительный запас. В используемом условии регулярности градиенты активных ограничений линейно независимы. При регулярности в минимуме выполняются условия Куна—Таккера: допустимость, неотрицательность множителей, стационарность и дополняющая нежёсткость.")
    r.p("В выпуклой задаче условия Куна—Таккера достаточны для глобального минимума. Строго выпуклая цель обеспечивает единственность. Седло лагранжиана минимально по x при фиксированных множителях и максимально по допустимым множителям при фиксированном x. В квадратичном программировании выбор активного набора превращает стационарность и активные равенства в СЛАУ с последующей проверкой знаков и дополняющей нежёсткости.")
    r.heading("Исходный код")
    r.listing([ROOT/"lab5"/"main.cpp",ROOT/"lab4"/"geometry.h"])
    r.heading("Вывод")
    r.p("Аналитический поиск, решение седловой системы в Calc и проекция градиента дали одну точку глобального минимума. Остаток линейной оценки чувствительности квадратичен по приращению правой части.")
    r.save()


def main():
    with tempfile.TemporaryDirectory() as scratch:
        folder=pathlib.Path(scratch)
        protocol4,result4=experiment(4,folder)
        protocol5,result5=experiment(5,folder)
        points=figures(folder)
        process,desktop=connect()
        try:
            calc4(desktop)
            calc5(desktop)
            report4(desktop,folder,protocol4,result4)
            report5(desktop,folder,points,protocol5,result5)
        finally:
            desktop.terminate()
            process.wait(timeout=10)


if __name__=="__main__":
    main()
