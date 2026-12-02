"""Linear program and sensitivity experiment for variant 7."""
import numpy as np
from scipy.optimize import linprog

RECIPES = np.array([[2,3,2], [3,1,2], [5,2,1], [2,1,3]])
A = RECIPES / RECIPES.sum(axis=0)
B = np.array([400,250,350,100])
C = np.array([120,100,150])


def solve(b):
    result = linprog(-C, A_ub=A, b_ub=b, bounds=(0,None), method="highs-ds")
    if not result.success:
        raise RuntimeError(result.message)
    return result.x, -result.fun, -result.ineqlin.marginals


def experiment():
    x, value, y = solve(B)
    slack = B-A@x
    reduced = A.T@y-C
    np.testing.assert_allclose(x, [600,0,0], atol=1e-8)
    np.testing.assert_allclose(y, [0,0,0,720], atol=1e-8)
    assert min(slack) >= -1e-8 and min(reduced) >= -1e-8
    assert abs(B@y-value) < 1e-8
    np.testing.assert_allclose(slack*y, 0, atol=1e-8)
    np.testing.assert_allclose(reduced*x, 0, atol=1e-8)
    rows = []
    for resource, delta in [(i, sign*B[i]/10) for i in range(4) for sign in (-1,1)] + [(3,50),(2,-110)]:
        updated = B.astype(float)
        updated[resource] += delta
        plan, new_value, _ = solve(updated)
        rows.append((resource,delta,plan,new_value-value,y[resource]*delta))
    np.testing.assert_allclose([r[3] for r in rows[:8]], [r[4] for r in rows[:8]], atol=1e-8)
    np.testing.assert_allclose([r[3] for r in rows[8:]], [35000,-400], atol=1e-8)
    return x, value, y, rows


if __name__ == "__main__":
    x, value, y, rows = experiment()
    print("Plan:", x, "revenue:", value, "shadow prices:", y)
    print("Slack:", B-A@x, "dual surplus:", A.T@y-C)
    for i, delta, plan, actual, predicted in rows:
        print(f"{i+1} {delta:+.0f}  {plan}  {actual:+.2f}  {predicted:+.2f}")
    print("All feasibility, duality and sensitivity checks passed.")
