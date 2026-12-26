"""Desenha a chave única dos baús de Armas e de Equipamentos (item 1002, a antiga chave roxa).

Grava a fonte em docs/development/source-art/keys e os ícones icon_key.png e it_1002.webp em
offline/assets/ui, nos tamanhos dos originais. Usa Chrome ou Edge sem janela para renderizar o SVG.
Uso: python tools/assets/make_chest_key.py
"""
import os, pathlib, subprocess, tempfile
from PIL import Image

HEAD = "M42 668 C36 480 100 300 215 185 C330 95 480 82 640 100 C760 112 850 150 890 215 C950 330 950 480 905 640 C885 720 830 800 765 832 L575 808 L450 858 L420 915 L545 940 Q566 950 560 980 L530 1070 Q522 1088 500 1084 L352 1060 L338 1096 L478 1112 Q500 1118 494 1142 L462 1236 Q452 1256 430 1250 L165 1208 Q112 1185 128 1120 L250 735 Z"
HORN_L = "M222 262 C150 210 110 130 118 42 C190 78 290 88 385 142 C340 170 270 205 222 262 Z"
HORN_R = "M690 128 C780 110 860 70 912 26 C960 110 955 215 905 300 C860 215 780 160 690 128 Z"
# losango do medalhão: topo, direita, base, esquerda
T, R, B, L = (530, 172), (800, 440), (470, 735), (205, 420)
IT, IR, IB, IL = (522, 292), (668, 440), (482, 604), (335, 424)
SLIT = "M548 225 C600 330 570 520 452 690 C410 560 440 350 548 225 Z"
P = lambda *v: 'M' + ' L'.join(f'{x} {y}' for x, y in v) + ' Z'

def gem():
    s = f'<path d="{P(T, IT, IL, L)}" fill="#ff7a5c"/><path d="{P(L, IL, IB, B)}" fill="#8e0a20"/>'
    s += f'<path d="{P(T, R, IR, IT)}" fill="#35c9f5"/><path d="{P(R, B, IB, IR)}" fill="#1262d6"/>'
    s += f'<path d="{P(IT, IB, IL)}" fill="#ff4038"/><path d="{P(IT, IR, IB)}" fill="#6be6ff"/>'
    return s + f'<path d="{SLIT}" fill="#0a0820"/>'

def svg():
    body = ('#fffbe8', '#f8e3b0', '#dcae68', '#c98f45', '#e2b973', '#ffffff')  # marfim: não some no botão amarelo
    sil = f'<path d="{HEAD}"/><path d="{HORN_L}"/><path d="{HORN_R}"/>'
    ink = 'stroke-width="76" stroke-linejoin="round"'
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1070 1400" width="1070" height="1400">
<defs>
<linearGradient id="g" x1="0" y1="0" x2="1" y2=".25"><stop offset="0" stop-color="{body[0]}"/><stop offset=".45" stop-color="{body[1]}"/><stop offset="1" stop-color="{body[2]}"/></linearGradient>
<linearGradient id="h" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5340"/><stop offset="1" stop-color="#b80f26"/></linearGradient>
<clipPath id="c"><path d="{HEAD}"/></clipPath></defs>
<g transform="translate(22 48) scale(.945)">
<g fill="#000" stroke="#000" {ink}>
<g opacity=".62" transform="translate(74 92)">{sil}</g>
<g transform="translate(48 58)">{sil}</g><g transform="translate(24 29)">{sil}</g>{sil}</g>
<path d="{HORN_L}" fill="url(#h)"/><path d="{HORN_R}" fill="url(#h)"/>
<path d="M150 82 C160 140 185 190 225 232 C205 170 195 130 205 100 Z" fill="#ff9a80"/>
<path d="M905 75 C925 140 922 200 900 258 C935 180 940 130 905 75 Z" fill="#ff9a80"/>
<path d="{HEAD}" fill="none" stroke="#000" stroke-width="44" stroke-linejoin="round"/>
<path d="{HEAD}" fill="url(#g)"/>
<g clip-path="url(#c)">
<path d="M300 700 L440 880 L600 800 L770 840 L960 640 L960 200 L800 110 L820 440 L500 760 Z" fill="{body[3]}"/>
<path d="M765 832 L575 808 L600 796 L745 802 C820 760 865 690 885 600 C915 470 915 340 868 200 L960 200 L960 640 Z" fill="{body[5]}"/>
<path d="M415 918 L520 936 L490 1046 L375 1048 Q325 1030 325 980 Q340 922 415 918 Z" fill="{body[4]}"/>
<path d="M340 1104 L458 1120 L418 1240 L285 1200 Q240 1180 245 1145 Q265 1104 340 1104 Z" fill="{body[4]}"/>
<path d="M530 936 L566 945 L528 1088 L380 1062 L492 1050 Z" fill="{body[5]}"/><path d="M464 1110 L500 1116 L458 1256 L410 1246 Z" fill="{body[5]}"/>
</g>
<path d="{P(T, R, B, L)}" fill="#000" stroke="#000" stroke-width="84" stroke-linejoin="round"/>
{gem()}
<ellipse cx="205" cy="272" rx="52" ry="92" transform="rotate(38 205 272)" fill="#fff"/>
<ellipse cx="395" cy="345" rx="70" ry="38" transform="rotate(-46 395 345)" fill="#fff"/>
<circle cx="325" cy="440" r="26" fill="#fff"/><circle cx="160" cy="1142" r="32" fill="#fff"/>
</g></svg>'''

def browser():
    for p in (r'C:\Program Files\Google\Chrome\Application\chrome.exe', r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'):
        if os.path.exists(p):
            return p
    raise SystemExit('Chrome ou Edge não encontrado')

def main():
    repo = pathlib.Path(__file__).resolve().parents[2]
    src, ui = repo / 'docs/development/source-art/keys', repo / 'offline/assets/ui'
    text = svg()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as t:
        page, shot = pathlib.Path(t, 'k.html'), pathlib.Path(t, 'k.png')
        page.write_text(f'<!doctype html><style>body{{margin:0}}svg{{display:block}}</style>{text}', encoding='utf8')
        subprocess.run([browser(), '--headless=new', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000',
                        '--window-size=1070,1400', f'--user-data-dir={t}/p', f'--screenshot={shot}', page.as_uri()],
                       check=True, capture_output=True, timeout=60)
        im = Image.open(shot).convert('RGBA')
    if im.size != (1070, 1400):
        raise SystemExit(f'Captura com tamanho inesperado: {im.size}')
    small = lambda s: im.convert('RGBa').resize(s, Image.LANCZOS).convert('RGBA')
    src.mkdir(parents=True, exist_ok=True)
    (src / 'chave_baus.svg').write_text(text, encoding='utf8')
    im.save(src / 'chave_baus.png', optimize=True)
    small((107, 140)).save(ui / 'icon_key.png', optimize=True)
    small((98, 128)).save(ui / 'it_1002.webp', quality=92, method=6)


if __name__ == '__main__':
    main()
