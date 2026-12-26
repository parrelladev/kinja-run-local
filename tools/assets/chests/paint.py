"""Pintura vetorial dos baús: peças com volume, material, sombra de contato e fio de luz.

Gera SVG (gradientes, recortes, desfoques e filtros de luz) para abrir no VectorCraft.
"""
import math
import re

# nome: (desfoque do relevo, altura, grão, freq. do grão, força do brilho, expoente, cor do brilho, piso da sombra)
MATERIALS = {
    'rubber':  (8.0, 12, 0.026, '0.5', 0.40, 7, '#ffdcb8', 0.56),
    'olive':   (8.0, 12, 0.028, '0.5', 0.34, 7, '#e6e6b0', 0.60),
    'lacquer': (4.5, 9, 0.0, '0.5', 0.75, 26, '#ffd8d0', 0.50),
    'ivory':   (3.0, 7, 0.005, '0.12', 0.55, 20, '#fff6e0', 0.55),
    'gold':    (3.0, 7, 0.010, '0.10', 0.55, 16, '#fff6b0', 0.58),
    'gem':     (2.5, 6, 0.0, '0.5', 0.80, 28, '#ffffff', 0.62),
}


def flatten(d, n=14):
    """Caminho absoluto M/L/C/Q/Z -> pontos."""
    t = re.findall(r'[MLCQZ]|-?\d+\.?\d*', d)
    out, i, cmd = [], 0, None
    def pt():
        nonlocal i
        p = (float(t[i]), float(t[i + 1])); i += 2
        return p
    while i < len(t):
        if t[i].isalpha():
            cmd = t[i]; i += 1
            if cmd == 'Z':
                continue
        if cmd in 'ML':
            out.append(pt())
        elif cmd == 'C':
            a, b, c, e = out[-1], pt(), pt(), pt()
            for k in range(1, n + 1):
                s = k / n; r = 1 - s
                out.append(tuple(r**3*a[j] + 3*r*r*s*b[j] + 3*r*s*s*c[j] + s**3*e[j] for j in (0, 1)))
        elif cmd == 'Q':
            a, b, e = out[-1], pt(), pt()
            for k in range(1, n + 1):
                s = k / n; r = 1 - s
                out.append(tuple(r*r*a[j] + 2*r*s*b[j] + s*s*e[j] for j in (0, 1)))
    return out


def R(points, r=8):
    """Polígono com cantos arredondados."""
    p = [tuple(map(float, q.split(','))) for q in points.split()] if isinstance(points, str) else points
    d, n = '', len(p)
    for i in range(n):
        a, b, c = p[i - 1], p[i], p[(i + 1) % n]
        def toward(q):
            l = math.dist(b, q) or 1
            k = min(r, l * .45) / l
            return b[0] + (q[0] - b[0]) * k, b[1] + (q[1] - b[1]) * k
        s, e = toward(a), toward(c)
        d += f"{'L' if d else 'M'}{s[0]:.1f} {s[1]:.1f} Q{b[0]:.1f} {b[1]:.1f} {e[0]:.1f} {e[1]:.1f} "
    return d + 'Z'


def P(points):
    return 'M' + ' L'.join(q.replace(',', ' ') for q in points.split()) + ' Z'


def L(points):
    return P(points)[:-2]


class Art:
    def __init__(self, title):
        self.title, self.defs, self.body, self.n, self.sil = title, [], [], 0, []
        self.used = set()

    def uid(self, p):
        self.n += 1
        return f'{p}{self.n}'

    def grad(self, spec):
        """'#hex' ou (x1,y1,x2,y2,[(offset,cor[,opac])]) ou ('r',cx,cy,raio,[...])"""
        if isinstance(spec, str):
            return spec
        g = self.uid('g')
        stops = ''.join(f'<stop offset="{s[0]}" stop-color="{s[1]}"' + (f' stop-opacity="{s[2]}"' if len(s) > 2 else '') + '/>' for s in spec[-1])
        if spec[0] == 'r':
            self.defs.append(f'<radialGradient id="{g}" gradientUnits="userSpaceOnUse" cx="{spec[1]}" cy="{spec[2]}" r="{spec[3]}">{stops}</radialGradient>')
        else:
            self.defs.append(f'<linearGradient id="{g}" gradientUnits="userSpaceOnUse" x1="{spec[0]}" y1="{spec[1]}" x2="{spec[2]}" y2="{spec[3]}">{stops}</linearGradient>')
        return f'url(#{g})'

    def blur(self, s):
        k = 'b' + str(s).replace('.', '_')
        if k not in self.used:
            self.used.add(k)
            self.defs.append(f'<filter id="{k}" filterUnits="userSpaceOnUse" x="-40" y="-40" width="720" height="720" color-interpolation-filters="sRGB"><feGaussianBlur stdDeviation="{s}"/></filter>')
        return f' filter="url(#{k})"'

    def mat(self, m):
        if m not in self.used:
            self.used.add(m)
            s, h, gr, fr, ks, ex, col, floor = MATERIALS[m]
            noise = (f'<feTurbulence type="fractalNoise" baseFrequency="{fr}" numOctaves="3" seed="7" result="n"/>'
                     f'<feColorMatrix in="n" type="matrix" values="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 {gr*1.5:.3f} 0 0 0 0" result="na"/>'
                     f'<feComposite in="b" in2="na" operator="arithmetic" k1="0" k2="0.84" k3="1" k4="0" result="h"/>') if gr else \
                    '<feOffset in="b" dx="0" dy="0" result="h"/>'
            light = '<feDistantLight azimuth="236" elevation="52"/>'
            self.defs.append(
                f'<filter id="{m}" filterUnits="userSpaceOnUse" x="0" y="0" width="640" height="640" color-interpolation-filters="sRGB">'
                f'<feGaussianBlur in="SourceAlpha" stdDeviation="{s}" result="b"/>{noise}'
                f'<feDiffuseLighting in="h" surfaceScale="{h}" diffuseConstant="1.27" lighting-color="#ffffff" result="d0">{light}</feDiffuseLighting>'
                f'<feComponentTransfer in="d0" result="d"><feFuncR type="linear" slope="{1-floor}" intercept="{floor}"/><feFuncG type="linear" slope="{1-floor}" intercept="{floor}"/><feFuncB type="linear" slope="{1-floor}" intercept="{floor}"/></feComponentTransfer>'
                f'<feBlend in="d" in2="SourceGraphic" mode="multiply" result="m"/>'
                f'<feSpecularLighting in="h" surfaceScale="{h}" specularConstant="{ks}" specularExponent="{ex}" lighting-color="{col}" result="s0">{light}</feSpecularLighting>'
                f'<feFlood flood-color="#000000" result="k"/><feComposite in="s0" in2="k" operator="over" result="s"/>'
                f'<feComposite in="m" in2="s" operator="arithmetic" k1="0" k2="1" k3="0.8" k4="{-.8*ks*SPEC_FLAT[m]*.92:.4f}" result="o"/>'
                f'<feComposite in="o" in2="SourceAlpha" operator="in"/></filter>')
        return f' filter="url(#{m})"'

    def _d(self, d):
        return P(d) if d[0] not in 'M' else d

    def piece(self, name, outline, fill, mat=None, facets=(), fx=(), rim=None, shadow=None):
        """fx: ('b', caminho, cor, opac, blur[, blend]) mancha · ('l', caminho, cor, larg, opac, blur[, blend]) traço
        rim: (cor luz, larg, opac) fio de luz na aresta de cima/esquerda e sombra embaixo/direita
        shadow: (dx, dy, blur, opac) sombra projetada só sobre o que já existe"""
        outline = self._d(outline)
        out = []
        if shadow and self.sil:
            c = self.uid('s')
            self.defs.append(f'<clipPath id="{c}"><path d="{" ".join(self.sil)}"/></clipPath>')
            dx, dy, bl, op = shadow
            out.append(f'<g clip-path="url(#{c})"><path d="{outline}" transform="translate({dx} {dy})" fill="#0c0406" opacity="{op}"{self.blur(bl)}/></g>')
        c = self.uid('c')
        self.defs.append(f'<clipPath id="{c}"><path d="{outline}"/></clipPath>')
        g = [f'<path d="{outline}" fill="{self.grad(fill)}"/>']
        for f in facets:
            col = self.grad(f[1])
            g.append(f'<path d="{self._d(f[0])}" fill="{col}"' + (f' stroke="{f[1]}" stroke-width="0.7"' if isinstance(f[1], str) else '') + '/>')
        for e in fx:
            if e[0] == 'b':
                _, d, col, op, bl = e[:5]; bm = e[5] if len(e) > 5 else None
                attr = f'fill="{self.grad(col)}"'
            else:
                _, d, col, w, op, bl = e[:6]; bm = e[6] if len(e) > 6 else None
                attr = f'fill="none" stroke="{col}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"'
                if d[0] != 'M':
                    d = L(d)
            g.append(f'<path d="{self._d(d)}" {attr} opacity="{op}"' + (f' style="mix-blend-mode:{bm}"' if bm else '') + (self.blur(bl) if bl else '') + '/>')
        if rim:
            col, w, op = rim
            g.append(f'<path d="{outline}" transform="translate(-1.6 -1.8)" fill="none" stroke="#120406" stroke-width="{w*1.7}" opacity="{op*.55:.2f}"{self.blur(1.6)}/>')
            g.append(f'<path d="{outline}" transform="translate(1.2 1.4)" fill="none" stroke="{col}" stroke-width="{w}" opacity="{op}"{self.blur(0.5)}/>')
        inner = f'<g clip-path="url(#{c})">' + ''.join(g) + '</g>'
        out.append(f'<g id="{name}"{self.mat(mat) if mat else ""}>{inner}</g>')
        self.body += out
        pts = flatten(outline)
        if sum(a[0]*b[1] - b[0]*a[1] for a, b in zip(pts, pts[1:] + pts[:1])) < 0:
            pts = pts[::-1]
        self.sil.append('M' + ' L'.join(f'{x:.1f} {y:.1f}' for x, y in pts) + ' Z')

    def save(self, path):
        with open(path, 'w', encoding='utf8') as f:
            f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="640" height="640" viewBox="0 0 640 640"><title>{self.title}</title><defs>'
                    + '\n'.join(self.defs) + '</defs>\n' + '\n'.join(self.body) + '\n</svg>\n')


# brilho especular de uma superfície plana (N=z, luz a 52 graus): é descontado para só as arestas brilharem
_half = math.sin(math.radians(52)) + 1
_ndoth = _half / math.hypot(_half, math.cos(math.radians(52)))
SPEC_FLAT = {m: _ndoth ** v[5] for m, v in MATERIALS.items()}
