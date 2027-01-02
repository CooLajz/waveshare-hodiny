"""Douglas–Peucker simplification of Natural Earth outlines for the radar."""

def simplify(points, tolerance=0.008):
    a, b = points[0], points[-1]
    dx, dy = b[0]-a[0], b[1]-a[1]
    def distance(p):
        t = max(0, min(1, ((p[0]-a[0])*dx+(p[1]-a[1])*dy)/(dx*dx+dy*dy))) if dx or dy else 0
        return ((p[0]-a[0]-t*dx)**2+(p[1]-a[1]-t*dy)**2)**.5
    if len(points) < 3:
        return points
    i = max(range(1, len(points)-1), key=lambda i: distance(points[i]))
    return simplify(points[:i+1])+simplify(points[i:])[1:] if distance(points[i]) > tolerance else [a,b]
