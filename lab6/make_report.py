import pathlib
import subprocess
import sys
import ctypes as ct
import numpy as np
import uno
from com.sun.star.sheet import SolverConstraint

ROOT = pathlib.Path(__file__).resolve().parent
sys.dont_write_bytecode = True
from solve import A, B, C, RECIPES, experiment
sys.path.insert(0, str(ROOT.parent/"lab4"))
from make_reports import Report, connect, file_url, prop, save_as
from make_report import PORT

NAMES = ["Алкилат","Крекинг-бензин","Бензин прямой перегонки","Изопентон"]

def native_solver(matrix, rhs, objective, maximize):
    """Call the same lp_solve engine when the Calc adapter cannot load."""
    lib=ct.CDLL("liblpsolve55.so")
    ptr=ct.c_void_p
    vector=ct.POINTER(ct.c_double)
    signatures={
        "make_lp":([ct.c_int,ct.c_int],ptr),
        "set_obj_fn":([ptr,vector],ct.c_ubyte),
        "add_constraint":([ptr,vector,ct.c_int,ct.c_double],ct.c_ubyte),
        "set_maxim":([ptr],None),"set_minim":([ptr],None),
        "set_verbose":([ptr,ct.c_int],None),"solve":([ptr],ct.c_int),
        "get_variables":([ptr,vector],ct.c_ubyte),
        "get_objective":([ptr],ct.c_double),"delete_lp":([ptr],None),
    }
    for name,(args,result) in signatures.items():
        function=getattr(lib,name)
        function.argtypes,function.restype=args,result
    n=len(objective)
    lp=lib.make_lp(0,n)
    if not lp:
        raise RuntimeError("lp_solve allocation failed")
    try:
        coefficients=ct.c_double*(n+1)
        assert lib.set_obj_fn(lp,coefficients(0,*objective))
        for a,b in zip(matrix,rhs):
            assert lib.add_constraint(lp,coefficients(0,*a),1 if maximize else 2,b)
        (lib.set_maxim if maximize else lib.set_minim)(lp)
        lib.set_verbose(lp,0)
        if lib.solve(lp)!=0:
            raise RuntimeError("lp_solve did not find an optimum")
        solution=(ct.c_double*n)()
        assert lib.get_variables(lp,solution)
        return tuple(solution),lib.get_objective(lp)
    finally:
        lib.delete_lp(lp)

def calc(desktop, x, value, y, rows):
    doc = desktop.loadComponentFromURL("private:factory/scalc","_blank",0,())
    sheet = doc.Sheets.getByIndex(0)
    sheet.Name = "Модель ЛП"
    cell = sheet.getCellRangeByName

    def row(n, values):
        for j,v in enumerate(values):
            target=sheet.getCellByPosition(j,n-1)
            if isinstance(v,str) and v.startswith("="):
                target.Formula=v
            elif isinstance(v,str):
                target.String=v
            else:
                target.Value=float(v)

    row(1, ["Максимум B9 по B7:D7 при E3:E6 ≤ F3:F6, переменные ≥ 0"])
    row(2, ["Ресурс","А","B","C","Расход","Запас","Остаток"])
    for i,(name,b,recipe) in enumerate(zip(NAMES,B,RECIPES),3):
        row(i,[name,*(f"={v}/{d}" for v,d in zip(recipe, RECIPES.sum(axis=0))),
               f"=SUMPRODUCT(B{i}:D{i};B$7:D$7)",b,f"=F{i}-E{i}"])
    row(7, ["Выпуск, тыс. л",0,0,0])
    row(8, ["Цена, руб./тыс. л",*C])
    row(9, ["Выручка","=SUMPRODUCT(B7:D7;B8:D8)"])
    row(11, ["Минимум B18 по B13:B16 при D13:D15 ≥ E13:E15, переменные ≥ 0"])
    row(12, ["Ресурс","Теневая цена","Сорт","Оценка","Цена"])
    for j,name in enumerate(NAMES):
        i=13+j
        row(i,[name,0])
        if j<3:
            col="BCD"[j]
            cell(f"C{i}").String="ABC"[j]
            cell(f"D{i}").Formula=f"=SUMPRODUCT({col}3:{col}6;$B$13:$B$16)"
            cell(f"E{i}").Formula=f"={col}8"
    row(18, ["Двойственное значение","=SUMPRODUCT(B13:B16;F3:F6)"])
    row(20, ["Ресурс","Вариация","Выпуск A","Выпуск B","Выпуск C","Факт","Прогноз"])
    for j,(i,delta,plan,actual,forecast) in enumerate(rows,21):
        row(j,[NAMES[i],delta,*plan,actual,"=B%d*B$%d"%(j,13+i)])
    for j,width in enumerate([6000,3200,2700,2700,2700,3000,3000]):
        sheet.Columns.getByIndex(j).Width=width
    for i in (2,12,20):
        header=cell(f"A{i}:G{i}")
        header.CellBackColor=0xD9EAF7
        header.CharWeight=150

    local=uno.getComponentContext()
    resolver=local.ServiceManager.createInstanceWithContext("com.sun.star.bridge.UnoUrlResolver",local)
    context=resolver.resolve(f"uno:socket,host=localhost,port={PORT};urp;StarOffice.ComponentContext")

    def optimize(goal,variables,limits,maximize):
        solver=context.ServiceManager.createInstanceWithContext("com.sun.star.comp.Calc.LpsolveSolver",context)
        solver.Document=doc
        solver.Objective=cell(goal).CellAddress
        solver.Variables=tuple(cell(name).CellAddress for name in variables)
        solver.Maximize=maximize
        constraints=[]
        for left,op,right in limits+[(name,"GREATER_EQUAL",0.0) for name in variables]:
            item=SolverConstraint()
            item.Left=cell(left).CellAddress
            item.Operator=uno.Enum("com.sun.star.sheet.SolverConstraintOperator",op)
            item.Right=cell(right).CellAddress if isinstance(right,str) else right
            constraints.append(item)
        solver.Constraints=tuple(constraints)
        solver.solve()
        if not solver.Success:
            raise RuntimeError(solver.getStatusDescription())
        for name,v in zip(variables,solver.Solution):
            cell(name).Value=v
        return solver.Solution,solver.ResultValue

    engine="Calc «Поиск решения» (lp_solve)"
    try:
        cx,cv=optimize("B9",["B7","C7","D7"],
            [(f"E{i}","LESS_EQUAL",f"F{i}") for i in range(3,7)],True)
        cy,dv=optimize("B18",["B13","B14","B15","B16"],
            [(f"D{i}","GREATER_EQUAL",f"E{i}") for i in range(13,16)],False)
    except uno.getClass("com.sun.star.loader.CannotActivateFactoryException"):
        engine="lp_solve напрямую"
        matrix=np.array([[cell(f"{c}{i}").Value for c in "BCD"] for i in range(3,7)])
        stock=[cell(f"F{i}").Value for i in range(3,7)]
        price=[cell(f"{c}8").Value for c in "BCD"]
        cx,cv=native_solver(matrix,stock,price,True)
        cy,dv=native_solver(matrix.T,price,stock,False)
        for name,v in zip(["B7","C7","D7","B13","B14","B15","B16"],(*cx,*cy)):
            cell(name).Value=v
    np.testing.assert_allclose(cx,x,atol=1e-8)
    np.testing.assert_allclose(cy,y,atol=1e-8)
    np.testing.assert_allclose([cv,dv],value,atol=1e-8)
    doc.calculateAll()
    save_as(doc,ROOT/"План_смешения_вариант_7.ods","calc8")
    doc.close(True)
    return cx,cv,cy,engine


class Lab6Report(Report):
    def save(self):
        self.p("Источник задания — методические указания «Задача ЛП и симплекс-метод», индивидуальное задание 7.")
        path=ROOT/"Отчёт_лабораторная_работа_6_вариант_7"
        save_as(self.doc,path.with_suffix(".odt"),"writer8")
        self.doc.storeToURL(file_url(path.with_suffix(".pdf")),
            (prop("FilterName","writer_pdf_Export"),prop("Overwrite",True)))
        self.doc.close(True)


def report(desktop,x,value,y,rows,calc_result):
    r=Lab6Report(desktop,6,"Линейное программирование и симплекс-метод")
    r.p("Формализовать задачу смешения бензинов, найти оптимальный план и теневые цены, сравнить два решателя и проверить чувствительность выручки к изменению запасов.")
    r.heading("1. Задание и математическая модель")
    r.p("Из четырёх полуфабрикатов производят три сорта авиационного бензина. Рецепты фиксированы. Требуется выбрать объёмы выпуска, максимизирующие стоимость продукции. Запасы разрешено использовать частично.")
    r.table(["Компонент","Запас, тыс. л","Часть А","Часть B","Часть C"],[
        [name,b,*parts] for name,b,parts in zip(NAMES,B,RECIPES)])
    r.p("Переменные x₁, x₂, x₃ — выпуск А, B, C в тысячах литров. Цены за тысячу литров составляют 120, 100 и 150 руб. Деление частей на сумму 12, 7 или 8 даёт расход компонента на единицу продукции.")
    r.eq(r"Z=120x_1+100x_2+150x_3")
    r.table(["Ресурс","При x₁","При x₂","При x₃","Правая часть"],[
        [NAMES[0],"1/6","3/7","1/4",400],[NAMES[1],"1/4","1/7","1/4",250],
        [NAMES[2],"5/12","2/7","1/8",350],[NAMES[3],"1/6","1/7","3/8",100]])
    r.eq(r"Ax\le b,\quad x\ge0")
    r.p("Максимизируем Z при этих ограничениях. Для linprog минимизируем минус выручку. В канонической форме добавляем неотрицательные остатки s.")
    r.eq(r"Ax+s=b,\quad x\ge0,\quad s\ge0")
    r.heading("2. Симплекс-метод")
    r.p("Начальный базис состоит из четырёх остатков. Первой входит x₃ с наибольшей положительной оценкой 150. Отношения запасов к расходу по столбцу x₃ равны 1600, 1000, 2800 и 800/3. Минимум соответствует изопентону, поэтому s₄ выходит.")
    r.p("После первого поворота оценки x₁ и x₂ равны 160/3 и 300/7. Входит x₁. Из активного уравнения изопентона получаем")
    r.eq(r"x_3=800/3-4x_1/9-8x_2/21-8s_4/3")
    r.p("При x₂ = s₄ = 0 переменная x₃ обнуляется при x₁ = 600. Остатки остальных ресурсов в этой точке положительны, поэтому x₃ выходит из базиса.")
    r.eq(r"Z=72000-(20/7)x_2-120x_3-720s_4")
    r.p("Конечные оценки небазисных переменных строго отрицательны. Базисный план оптимален и единственен.")
    r.table(["Шаг","А","B","C","Выручка, руб."],[
        ["Начальный",0,0,0,0],["Первый поворот",0,0,"800/3",40000],
        ["Второй поворот",600,0,0,72000]])
    r.heading("3. Решатели и теневые цены")
    cx,cv,cy,engine=calc_result
    r.p("Модель решена функцией scipy.optimize.linprog с двойственным симплекс-методом HiGHS и движком "+engine+". Для MATLAB Optimization Toolbox приложен отдельный сценарий.")
    if engine=="lp_solve напрямую":
        r.p("Модуль «Поиск решения» LibreOffice не загрузился из-за отсутствующей библиотеки CoinMP. Коэффициенты прочитаны из ячеек Calc, прямая и двойственная задачи решены библиотекой lp_solve, результаты записаны в книгу.")
    r.p("Для теневых цен решена двойственная ЛП. В SciPy цены получены сменой знака производных по правой части, поскольку решатель минимизирует минус выручку.")
    r.eq(r"A^{T}y\ge c,\quad y\ge0,\quad W=b^{T}y")
    r.p("Двойственная задача минимизирует W. В оптимуме значения прямой и двойственной задач совпадают.")
    fmt=lambda values: ", ".join(f"{v:g}" for v in values)
    r.table(["Решатель","Выпуск А, B, C","Выручка, руб.","Теневые цены"],[
        ["SciPy linprog",fmt(x),f"{value:.2f}",fmt(y)],[engine,fmt(cx),f"{cv:.2f}",fmt(cy)]])
    r.table(["Ресурс","Расход, тыс. л","Остаток, тыс. л","Цена, руб./тыс. л"],[
        [name,f"{(A@x)[i]:.0f}",f"{abs(B[i]-(A@x)[i]):.0f}",f"{y[i]:.0f}"]
        for i,name in enumerate(NAMES)])
    r.p("Изопентон используется полностью. При его цене 720 руб. двойственные оценки продукции равны 120, 720/7 и 270 руб. Они не ниже цен продукции. Равенство выполняется для выпускаемого сорта А, а положительный множитель соответствует исчерпанному запасу. Дополняющая нежёсткость выполнена. Прямая и двойственная цели равны 72 000 руб.")
    r.p("В книге Calc прямая цель B9 максимизируется по B7:D7 при E3:E6 ≤ F3:F6. Двойственная цель B18 минимизируется по B13:B16 при D13:D15 ≥ E13:E15. Все переменные неотрицательны.")
    r.heading("4. Эксперимент по чувствительности")
    r.p("Меняем запасы по одному. В первых восьми опытах изменение составляет ±10 процентов. В двух последних пересекаем границу применимости исходных теневых цен. Факт получен повторным решением. Прогноз — скалярное произведение вектора теневых цен на изменение запасов.")
    def signed(v):
        return f"{v:+.2f}" if abs(v)>1e-8 else "0.00"
    r.table(["№","Вариация, тыс. л","План А, B, C","Факт, руб.","Прогноз, руб."],[
        [j,f"{NAMES[i]} {d:+.0f}",fmt(plan),signed(actual),signed(forecast)]
        for j,(i,d,plan,actual,forecast) in enumerate(rows,1)])
    r.p("При неизменных первых трёх запасах план с одним сортом А даёт выпуск 6b₄. Его допустимость требует b₄ ≤ 400 по алкилату, b₄ ≤ 500/3 по крекинг-бензину и b₄ ≤ 140 по бензину прямой перегонки. Поэтому прогноз с ценой 720 точен для изменения одного b₄ в диапазоне от 0 до 140 тыс. л. На границах цена имеет одностороннюю интерпретацию.")
    r.p("При запасе изопентона 150 тыс. л активным становится и запас бензина прямой перегонки. Прогноз завышает прирост на 1 000 руб. При уменьшении запаса бензина прямой перегонки до 240 тыс. л базовый выпуск также становится недопустимым, а прогноз с нулевой исходной теневой ценой завышает результат на 400 руб.")
    r.heading("Вывод")
    r.p("Оптимальный план — 600 тыс. л бензина А на 72 000 руб. Лимитирующий ресурс — изопентон с теневой ценой 720 руб. за тысячу литров. Во всех восьми малых вариациях прогноз совпал с фактическим изменением. При смене активных ограничений теневые цены нужно пересчитать.")
    r.heading("Протокол и тексты программ")
    output=subprocess.check_output([sys.executable,ROOT/"solve.py"],text=True)
    r.protocol("$ python3 solve.py\n"+output)
    r.listing([ROOT/"solve.py",ROOT/"solve_matlab.m"])
    r.save()


def main():
    x,value,y,rows=experiment()
    process,desktop=connect()
    try:
        report(desktop,x,value,y,rows,calc(desktop,x,value,y,rows))
    finally:
        desktop.terminate()
        process.wait(timeout=10)


if __name__=="__main__":
    main()
