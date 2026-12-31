/* =========================================================
   Kinja Run — Animação de abertura de baús (×1 / ×10)
   Depende de: GSAP 3 (gsap.min.js local) + chest_open.css
   API:  window.openChest({ chestType, title, rewards:[...], again:{...} })
         -> Promise<{ ok, action: 'again' | 'close' }>
   Integração offline (shop.html): os arquivos ficam no nível de assets/ui
   (o build empacota só esse nível), os textos e raridades chegam já
   traduzidos pela Loja, e os sons vão para KinjaBridge.chestSound(nome).
   ========================================================= */
(function () {
  'use strict';

  if (!window.gsap) {
    console.error('[ChestFX] GSAP não carregado. Inclua libs/gsap.min.js antes deste arquivo.');
    return;
  }
  var gsap = window.gsap;

  /* ---------------- Configuração ---------------- */
  var CONFIG = {
    assetsPath: '',                   // sprites dos baús: <dir>_<1|2|3>.webp em assets/ui
    itemsPath: '',                    // sprites dos itens: eq_*/it_*.webp em assets/ui
    autoOpenDelay: 0,                 // ms. 0 = espera o toque do jogador
    maxDpr: 1.5,                      // limite de resolução do canvas (GPUs Mali)
    particleBudget: 0,                // 0 = automático
    vibrate: true,
    texts: {
      tapToOpen: 'Toque para abrir',
      skip: 'Pular ▸▸',
      close: 'Fechar',
      again: 'Usar novamente'
    }
  };

  /* Raridades — cores do Design System Kinja Run.
     c1/c2/bd = partículas e losango reserva (o fundo do item é o do jogo), tx = cor do texto inline, glow = luz/partículas.
     "common" e "divine" não existem na tabela do DS: são extensões desta tela. */
  var RARITY = {
    common:    { rank: 0, label: 'Comum',    c1: '#5a72ab', c2: '#3c4f80', bd: '#1d2642', tx: '#dce6ff', glow: '#cfe0ff' },
    superior:  { rank: 1, label: 'Superior', c1: '#3ec955', c2: '#1c8532', bd: '#7cf08f', tx: '#6eff3d', glow: '#7cf08f' },
    rare:      { rank: 2, label: 'Raro',     c1: '#369cff', c2: '#1a5cd6', bd: '#7cc4ff', tx: '#54a8ff', glow: '#7cc4ff' },
    epic:      { rank: 3, label: 'Épico',    c1: '#c64cff', c2: '#7d1fd9', bd: '#e599ff', tx: '#f55cff', glow: '#e599ff' },
    legendary: { rank: 4, label: 'Lendário', c1: '#ffae19', c2: '#d46b00', bd: '#ffd24d', tx: '#ffd43b', glow: '#ffd24d' },
    mythic:    { rank: 5, label: 'Mítico',   c1: '#e82222', c2: '#9c0d14', bd: '#ff5c5c', tx: '#ff453a', glow: '#ff5c5c' },
    divine:    { rank: 6, label: 'Divino',   c1: '#fff1b0', c2: '#d08a1c', bd: '#fff6cf', tx: '#fff1b0', glow: '#ffffff' }
  };
  RARITY.uncommon = RARITY.superior;   // apelido
  function rarityKey(k) { return RARITY[k] ? (k === 'uncommon' ? 'superior' : k) : 'common'; }

  var CHESTS = {
    bronze:  { dir: 'bau_madeira',      tint: '#ffb050', title: 'Baú de Madeira' },
    diamond: { dir: 'bau_equipamentos', tint: '#7fe6ff', title: 'Baú de Equipamentos' },
    weapon:  { dir: 'bau_armamentos',   tint: '#ff7a2e', title: 'Baú de Armamentos' }
  };
  var FRAMES = ['_1.webp', '_2.webp', '_3.webp'];

  /* ---------------- Utilidades ---------------- */
  function rnd(a, b) { return a + Math.random() * (b - a); }
  function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }
  function hexToRgb(h) {
    h = h.replace('#', '');
    if (h.length === 3) h = h[0] + h[0] + h[1] + h[1] + h[2] + h[2];
    var n = parseInt(h, 16);
    return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
  }
  function rgba(hex, a) { var c = hexToRgb(hex); return 'rgba(' + c[0] + ',' + c[1] + ',' + c[2] + ',' + a + ')'; }
  function el(tag, cls, parent) {
    var e = document.createElement(tag);
    if (cls) e.className = cls;
    if (parent) parent.appendChild(e);
    return e;
  }
  function loadImg(src, timeout) {
    return new Promise(function (resolve) {
      if (!src) return resolve(null);
      var done = false;
      var img = new Image();
      var t = setTimeout(function () { if (!done) { done = true; resolve(null); } }, timeout || 2500);
      img.onload = function () {
        var fin = function () { if (!done) { done = true; clearTimeout(t); resolve(img); } };
        if (img.decode) img.decode().then(fin, fin); else fin();
      };
      img.onerror = function () { if (!done) { done = true; clearTimeout(t); resolve(null); } };
      img.src = src;
    });
  }
  function itemSrc(sprite) {
    if (!sprite) return null;
    if (/^(\.{0,2}\/|data:|https?:|file:)/.test(sprite)) return sprite;
    return CONFIG.itemsPath + sprite;
  }

  /* ---------------- Partículas (Canvas 2D) ---------------- */
  var FX = (function () {
    var cv, ctx, W = 0, H = 0, dpr = 1;
    var parts = [], emitters = [], sprites = {};
    var budget = 300, frameAvg = 16, adaptCount = 0;

    function sprite(color) {
      var s = sprites[color];
      if (s) return s;
      s = document.createElement('canvas');
      s.width = s.height = 64;
      var g = s.getContext('2d');
      var gr = g.createRadialGradient(32, 32, 0, 32, 32, 32);
      gr.addColorStop(0, 'rgba(255,255,255,1)');
      gr.addColorStop(0.16, rgba(color, 1));
      gr.addColorStop(0.42, rgba(color, 0.35));
      gr.addColorStop(1, rgba(color, 0));
      g.fillStyle = gr;
      g.fillRect(0, 0, 64, 64);
      sprites[color] = s;
      return s;
    }

    function init(canvas) {
      cv = canvas;
      ctx = cv.getContext('2d', { alpha: true });
      var cores = navigator.hardwareConcurrency || 4;
      var mem = navigator.deviceMemory || 4;
      budget = CONFIG.particleBudget || (cores <= 4 || mem <= 2 ? 180 : 320);
    }
    function resize(w, h) {
      W = w; H = h;
      dpr = Math.min(window.devicePixelRatio || 1, CONFIG.maxDpr);
      cv.width = Math.round(W * dpr);
      cv.height = Math.round(H * dpr);
    }
    function add(p) {
      if (parts.length >= budget) return;
      p.t = 0;
      parts.push(p);
    }
    function addEmitter(fn) { var e = { fn: fn, alive: true }; emitters.push(e); return e; }
    function clear() { parts.length = 0; emitters.length = 0; if (ctx) ctx.clearRect(0, 0, cv.width, cv.height); }

    function tick(dtMs) {
      var dt = Math.min(dtMs / 1000, 0.05);
      // adaptação: se o FPS cair, reduz o orçamento
      frameAvg = frameAvg * 0.92 + dtMs * 0.08;
      if (++adaptCount > 30) {
        adaptCount = 0;
        if (frameAvg > 24 && budget > 90) budget = Math.round(budget * 0.75);
      }
      for (var e = emitters.length - 1; e >= 0; e--) {
        if (!emitters[e].alive || emitters[e].fn(dt) === false) emitters.splice(e, 1);
      }
      ctx.setTransform(1, 0, 0, 1, 0, 0);
      ctx.clearRect(0, 0, cv.width, cv.height);
      if (!parts.length) return;
      ctx.globalCompositeOperation = 'lighter';
      for (var i = parts.length - 1; i >= 0; i--) {
        var p = parts[i];
        p.t += dt;
        if (p.t >= p.life) { parts[i] = parts[parts.length - 1]; parts.pop(); continue; }
        var drag = 1 - (p.drag || 0) * dt;
        p.vx *= drag; p.vy *= drag;
        p.vy += (p.g || 0) * dt;
        if (p.sway) p.vx += Math.sin((p.t + p.seed) * 5) * p.sway * dt;
        p.x += p.vx * dt; p.y += p.vy * dt;
        var k = p.t / p.life;
        var a = p.fadeIn ? Math.min(1, k * 6) * (1 - k) : (1 - k * k);
        if (a <= 0.01) continue;
        ctx.globalAlpha = a * (p.alpha || 1);
        var size = p.size * (p.shrink ? (1 - k * 0.7) : 1) * dpr;
        var img = p.img;
        if (p.streak) {
          var sp = Math.sqrt(p.vx * p.vx + p.vy * p.vy);
          var len = clamp(sp * 0.05 * dpr, size, size * 7);
          var c = p.vx / (sp || 1), s = p.vy / (sp || 1);
          ctx.setTransform(c, s, -s, c, p.x * dpr, p.y * dpr);
          ctx.drawImage(img, -len * 0.5, -size * 0.5, len, size);
          ctx.setTransform(1, 0, 0, 1, 0, 0);
        } else {
          ctx.drawImage(img, p.x * dpr - size * 0.5, p.y * dpr - size * 0.5, size, size);
        }
      }
      ctx.globalAlpha = 1;
      ctx.globalCompositeOperation = 'source-over';
    }

    return { init: init, resize: resize, add: add, addEmitter: addEmitter, clear: clear, tick: tick, sprite: sprite,
             count: function () { return parts.length; } };
  })();

  /* Predefinições de partículas (u = 1% do menor lado da tela, em px) */
  var P = {
    burst: function (x, y, colors, n, power, upBias) {
      for (var i = 0; i < n; i++) {
        var col = colors[i % colors.length];
        var ang = upBias ? rnd(-Math.PI * 1.05, 0.05) : rnd(0, Math.PI * 2);
        var sp = rnd(0.35, 1) * power * U;
        FX.add({ x: x + rnd(-2, 2) * U, y: y + rnd(-1, 1) * U, vx: Math.cos(ang) * sp, vy: Math.sin(ang) * sp,
                 life: rnd(0.55, 1.25), size: rnd(1.6, 4.2) * U, img: FX.sprite(col), drag: 2.2, g: 55 * U,
                 streak: i % 2 === 0, shrink: true });
      }
    },
    sparkle: function (x, y, color, n) {
      for (var i = 0; i < n; i++) {
        var ang = rnd(0, Math.PI * 2), sp = rnd(8, 30) * U;
        FX.add({ x: x, y: y, vx: Math.cos(ang) * sp, vy: Math.sin(ang) * sp, life: rnd(0.3, 0.6),
                 size: rnd(1.2, 2.6) * U, img: FX.sprite(color), drag: 4, g: 0, shrink: true });
      }
    },
    dust: function (x, y, w) {
      for (var i = 0; i < 22; i++) {
        var dir = i % 2 ? 1 : -1;
        FX.add({ x: x + dir * rnd(0, w * 0.4), y: y + rnd(-1, 1) * U, vx: dir * rnd(20, 60) * U, vy: rnd(-14, -3) * U,
                 life: rnd(0.4, 0.8), size: rnd(3, 7) * U, img: FX.sprite('#8a7a66'), alpha: 0.35, drag: 3.5, g: 0, fadeIn: true });
      }
    },
    motes: function (cx, cy, radius, color, rate) {
      var acc = 0;
      return FX.addEmitter(function (dt) {
        acc += dt * rate;
        while (acc >= 1) {
          acc--;
          FX.add({ x: cx() + rnd(-radius, radius), y: cy() + rnd(-radius * 0.2, radius * 0.4),
                   vx: 0, vy: -rnd(6, 16) * U, life: rnd(1.2, 2.4), size: rnd(0.9, 2.2) * U,
                   img: FX.sprite(color), sway: 6 * U, seed: Math.random() * 10, fadeIn: true });
        }
      });
    },
    suck: function (tx, ty, radius, color, rateFn) {
      var acc = 0;
      return FX.addEmitter(function (dt) {
        acc += dt * rateFn();
        while (acc >= 1) {
          acc--;
          var ang = rnd(0, Math.PI * 2), r = radius * rnd(0.7, 1.1), life = rnd(0.35, 0.6);
          var x = tx() + Math.cos(ang) * r, y = ty() + Math.sin(ang) * r;
          FX.add({ x: x, y: y, vx: (tx() - x) / life, vy: (ty() - y) / life, life: life,
                   size: rnd(1.2, 2.6) * U, img: FX.sprite(color), streak: true, fadeIn: true });
        }
      });
    },
    trail: function (target, color, dur) {
      var t = 0;
      return FX.addEmitter(function (dt) {
        t += dt;
        if (t > dur) return false;
        var x = W2 + gsap.getProperty(target, 'x'), y = H2 + gsap.getProperty(target, 'y');
        FX.add({ x: x + rnd(-1.5, 1.5) * U, y: y + rnd(-1.5, 1.5) * U, vx: rnd(-6, 6) * U, vy: rnd(-6, 6) * U,
                 life: rnd(0.25, 0.5), size: rnd(1.5, 3) * U, img: FX.sprite(color), drag: 3, shrink: true });
      });
    }
  };

  /* ---------------- Raios pré-renderizados ---------------- */
  var rayCache = {};
  function drawRays(canvas, color, count, widthMin, widthMax, seed) {
    var S = 512;
    canvas.width = canvas.height = S;
    var g = canvas.getContext('2d');
    g.clearRect(0, 0, S, S);
    g.translate(S / 2, S / 2);
    var gr = g.createRadialGradient(0, 0, 0, 0, 0, S / 2);
    gr.addColorStop(0, rgba(color, 0.85));
    gr.addColorStop(0.25, rgba(color, 0.45));
    gr.addColorStop(0.65, rgba(color, 0.12));
    gr.addColorStop(1, rgba(color, 0));
    g.fillStyle = gr;
    var r = seed || 1;
    function prand() { r = (r * 9301 + 49297) % 233280; return r / 233280; }
    for (var i = 0; i < count; i++) {
      var a = (i / count) * Math.PI * 2 + (prand() - 0.5) * 0.15;
      var w = widthMin + prand() * (widthMax - widthMin);
      g.beginPath();
      g.moveTo(0, 0);
      g.arc(0, 0, S / 2, a - w / 2, a + w / 2);
      g.closePath();
      g.fill();
    }
    g.setTransform(1, 0, 0, 1, 0, 0);
  }
  function haloURL(color) {
    if (rayCache[color]) return rayCache[color];
    var c = document.createElement('canvas');
    drawRays(c, color, 16, 0.07, 0.16, 7);
    var g = c.getContext('2d');
    var gr = g.createRadialGradient(256, 256, 0, 256, 256, 256);
    gr.addColorStop(0, rgba(color, 0.9));
    gr.addColorStop(0.18, rgba(color, 0.35));
    gr.addColorStop(0.5, rgba(color, 0));
    g.fillStyle = gr;
    g.fillRect(0, 0, 512, 512);
    rayCache[color] = c.toDataURL('image/png');
    return rayCache[color];
  }

  /* ---------------- DOM ---------------- */
  var D = null;          // referências aos elementos
  var U = 4, W2 = 0, H2 = 0, VW = 0, VH = 0;   // unidade e centro da tela

  function buildDom() {
    if (D) return D;
    D = {};
    var root = D.root = el('div', 'cfx');
    root.id = 'cfx';
    el('div', 'cfx-bg', root);
    D.shake = el('div', 'cfx-shake', root);
    var c = D.center = el('div', 'cfx-center', D.shake);
    D.auraChest = el('div', 'cfx-aura', c);
    D.auraRar = el('div', 'cfx-aura', c);
    D.band = el('div', 'cfx-band', c);
    D.rays = el('div', 'cfx-rays', c);
    D.rayA = el('canvas', '', D.rays);
    D.rayB = el('canvas', '', D.rays);
    D.beam = el('div', 'cfx-beam', c);
    D.chest = el('div', 'cfx-chest', c);
    D.shadow = el('div', 'cfx-shadow', D.chest);
    D.body = el('div', 'cfx-chest-body', D.chest);
    D.frames = [0, 1, 2].map(function () { var i = el('img', '', D.body); i.alt = ''; i.draggable = false; return i; });
    D.ring = el('div', 'cfx-ring', c);
    D.ring2 = el('div', 'cfx-ring', c);
    D.cards = el('div', 'cfx-cards', c);
    D.particles = el('canvas', 'cfx-particles', root);
    el('div', 'cfx-vignette', root);
    D.flash = el('div', 'cfx-flash', root);
    var top = el('div', 'cfx-top', root);
    D.title = el('div', 'cfx-title cfx-display', top);
    D.skip = el('button', 'cfx-skip cfx-btn', root);
    D.skip.type = 'button';
    D.hint = el('div', 'cfx-hint', root);
    var bottom = el('div', 'cfx-bottom', root);
    D.collect = el('div', 'cfx-actions', bottom);
    D.btnClose = el('button', 'cfx-close cfx-btn', D.collect);
    D.btnClose.type = 'button';
    D.btnAgain = el('button', 'cfx-again cfx-btn', D.collect);
    D.btnAgain.type = 'button';
    document.body.appendChild(root);

    FX.init(D.particles);

    root.addEventListener('pointerdown', onTap);
    D.skip.addEventListener('pointerdown', function (e) { e.stopPropagation(); doSkip(); });
    D.btnClose.addEventListener('click', function (e) { e.stopPropagation(); if (S.onCollect) S.onCollect('close'); });
    D.btnAgain.addEventListener('click', function (e) {
      e.stopPropagation();
      if (D.btnAgain.disabled) return;
      if (S.onCollect) S.onCollect('again');
    });
    D.collect.addEventListener('pointerdown', function (e) { e.stopPropagation(); });
    window.addEventListener('resize', onResize);
    return D;
  }

  /* ---------------- Layout ---------------- */
  var L = {};    // posições calculadas
  function measure() {
    VW = window.innerWidth; VH = window.innerHeight;
    W2 = VW / 2; H2 = VH / 2;
    U = Math.min(VW, VH) / 100;
    D.root.style.setProperty('--u', U + 'px');
    FX.resize(VW, VH);
  }

  function rowsFor(n) {
    if (n <= 1) return [1];
    var rc = Math.ceil(n / 5), base = Math.floor(n / rc), rem = n - base * rc, rows = [];
    for (var i = 0; i < rc; i++) rows.push(base + (i < rem ? 1 : 0));
    return rows;
  }

  function computeLayout(n) {
    // espaço reservado para título (topo) e botões (base)
    var topR = Math.max(18, 6.4 * U) * 1.3 + 5 * U;
    var botR = Math.max(20, 6.2 * U) * 2.2 + 7 * U;
    var availH = VH - topR - botR;
    var midY = (topR - botR) / 2;
    L.chestSize = Math.min(86 * U, VH * 0.6, VW * 0.94);
    L.chestY = 4 * U;
    L.mouthY = L.chestY - L.chestSize * 0.04;
    L.slots = [];
    if (n <= 1) {
      var capS = 0.5;                                   // nome + raridade
      L.cw = Math.min(54 * U, (availH * 0.9) / (1 + capS), VW * 0.6);
      L.cap = L.cw * capS;
      L.slots.push({ x: 0, y: midY - L.cap / 2 });
      L.gridY = L.slots[0].y;
      return;
    }
    var rows = rowsFor(n);
    var maxCols = Math.max.apply(null, rows);
    var gap = 2.6 * U, capM = 0.32;                     // legenda de 1 linha
    var cw = Math.min((VW * 0.94 - gap * (maxCols - 1)) / maxCols,
                      ((availH - gap * (rows.length - 1)) / rows.length) / (1 + capM),
                      24 * U);
    L.cw = cw; L.cap = cw * capM;
    var pitch = cw + L.cap + gap;
    var totalH = rows.length * (cw + L.cap) + (rows.length - 1) * gap;
    var y0 = midY - totalH / 2 + cw / 2;
    L.gridY = midY;
    var idx = 0;
    rows.forEach(function (cols, r) {
      var rowW = cols * cw + (cols - 1) * gap;
      for (var c = 0; c < cols; c++) {
        L.slots[idx++] = { x: -rowW / 2 + cw / 2 + c * (cw + gap), y: y0 + r * pitch };
      }
    });
  }

  function applyStaticLayout() {
    var s = L.chestSize;
    gsap.set(D.chest, { width: s, height: s, marginLeft: -s / 2, marginTop: -s / 2 });
    var bw = s * 0.62, bh = VH * 1.1;
    gsap.set(D.beam, { width: bw, height: bh, marginLeft: -bw / 2, marginTop: -bh });
    D.cards.style.setProperty('--cw', L.cw + 'px');
  }

  function onResize() {
    if (!S.busy) return;
    measure();
    computeLayout(S.cards.length);
    applyStaticLayout();
    if (S.phase === 'collect' || S.phase === 'reveal') {
      S.cards.forEach(function (c, i) { gsap.set(c.el, { x: L.slots[i].x, y: L.slots[i].y }); });
      gsap.set(D.rays, { y: L.gridY });
      gsap.set(D.auraRar, { y: L.gridY });
    } else {
      gsap.set(D.chest, { y: L.chestY });
      gsap.set(D.band, { y: L.chestY });
    }
  }

  /* ---------------- Estado ---------------- */
  var S = { busy: false, token: 0, speed: 1, tl: null, loops: [], emit: [], cards: [], phase: 'idle',
            onTap: null, onCollect: null, resolve: null, data: null };

  function emit(evt, payload) {
    var msg = { event: evt };
    if (payload) for (var k in payload) msg[k] = payload[k];
    try { if (typeof ChestFX.onEvent === 'function') ChestFX.onEvent(evt, msg); } catch (e) { console.error(e); }
  }
  function sfx(name) {
    emit('sfx', { name: name });
    // Ponte da OfflineActivity: o nativo só toca nomes de uma lista fixa (sons do jogo).
    try {
      if (window.KinjaBridge && typeof window.KinjaBridge.chestSound === 'function') window.KinjaBridge.chestSound(String(name));
    } catch (e) { /* ignora */ }
  }
  function vibrate(ms) { if (CONFIG.vibrate && navigator.vibrate) { try { navigator.vibrate(ms); } catch (e) {} } }

  function loop(tween) { S.loops.push(tween); return tween; }

  function play(tl, token) {
    S.tl = tl;
    tl.timeScale(S.speed);
    return new Promise(function (res) {
      tl.eventCallback('onComplete', function () { if (token === S.token) res(); });
    });
  }

  function shake(power, dur) {
    if (S.shakeTw) S.shakeTw.kill();
    var o = { k: 1 };
    S.shakeTw = gsap.to(o, {
      k: 0, duration: dur, ease: 'power2.out',
      onUpdate: function () {
        var a = power * U * o.k;
        gsap.set(D.shake, { x: rnd(-a, a), y: rnd(-a, a) });
      },
      onComplete: function () { gsap.set(D.shake, { x: 0, y: 0 }); }
    });
    S.shakeTw.timeScale(S.speed);
  }

  function setFrame(i) {
    for (var k = 0; k < 3; k++) D.frames[k].style.visibility = k === i ? 'visible' : 'hidden';
  }

  function onTap() {
    if (S.phase === 'wait' && S.onTap) { S.onTap(); return; }
    if (S.phase === 'reveal' || S.phase === 'opening' || S.phase === 'intro') speedUp(3);
  }
  function doSkip() {
    speedUp(6);
    if (S.phase === 'wait' && S.onTap) S.onTap();
    gsap.to(D.skip, { autoAlpha: 0, duration: 0.2 });
  }
  function speedUp(v) {
    if (S.speed >= v) return;
    S.speed = v;
    if (S.tl) S.tl.timeScale(v);
  }

  /* ---------------- Cartas ---------------- */
  function compactQty(q) {
    if (q >= 1e6) return (Math.round(q / 1e5) / 10) + 'M';
    if (q >= 1e4) return Math.round(q / 1e3) + 'K';
    return String(q);
  }

  // Fundos originais do jogo em item_frames.webp (grade 5x5, tools/assets/extract_ui_sprites.py):
  // quality_1..6, S_quality_1..6 (Sanguis), item_kuang, quality_part1..6 e equip_part1..6.
  function frameTile(parent, index) {
    var t = el('div', 'cfx-frame', parent);
    t.style.backgroundPosition = (index % 5) * 25 + '% ' + Math.floor(index / 5) * 25 + '%';
  }
  function drawFrame(front, r) {
    var m = /^([qs])([1-6])$/.exec(r.frame || '');
    var tier = m ? +m[2] : 0;
    front.classList.add(!m ? 'f-item' : m[1] === 's' ? 'f-hex' : 'f-equip');
    // Itens sem raridade de peça (chaves, manual): o item_kuang do jogo é roxo e some nesta tela;
    // usam o azul quality_3, sem o losango (decisão do usuário).
    frameTile(front, !m ? 2 : (m[1] === 's' ? 5 : -1) + tier);
    return tier;
  }

  function buildCards(rewards, icons) {
    D.cards.innerHTML = '';
    D.cards.classList.toggle('solo', rewards.length === 1);
    S.cards = rewards.map(function (r, i) {
      var key = rarityKey(r.rarity), R = RARITY[key];
      var card = el('div', 'cfx-card r-' + key, D.cards);
      card.style.setProperty('--c1', R.c1);
      card.style.setProperty('--c2', R.c2);
      card.style.setProperty('--bd', R.bd);
      card.style.setProperty('--tx', R.tx);
      card.style.setProperty('--glow', R.glow);
      var halo = el('div', 'cfx-halo', card);
      if (R.rank >= 3) halo.style.backgroundImage = 'url(' + haloURL(R.glow) + ')';
      var flip = el('div', 'cfx-flip', card);
      var back = el('div', 'cfx-back', flip);
      frameTile(back, 0);   // quality_1, o fundo cinza do jogo
      el('div', 'cfx-back-q cfx-display', back).textContent = '?';
      var backGlow = el('div', 'cfx-back-glow', back);
      var front = el('div', 'cfx-front', flip);
      var tier = drawFrame(front, r);
      if (icons[i]) {
        var im = el('img', 'cfx-item', front);
        im.src = icons[i].src; im.alt = ''; im.draggable = false;
      } else {
        var fb = el('div', 'cfx-item-fallback', front);
        el('span', 'cfx-display', fb).textContent = (r.name || '?').trim().charAt(0).toUpperCase();
      }
      if (tier && r.part >= 1 && r.part <= 6) {   // losango com o tipo da peça
        frameTile(front, 12 + tier);
        frameTile(front, 18 + r.part);
      }
      var shine = el('div', 'cfx-shine', el('div', 'cfx-shine-clip', front));
      var qty = null;
      if (r.qty && r.qty > 1) { qty = el('div', 'cfx-qty cfx-display', flip); qty.textContent = compactQty(r.qty); }
      var cap = el('div', 'cfx-caption', card);
      el('div', 'cfx-name', cap).textContent = r.name || '';
      el('div', 'cfx-rarity', cap).textContent = (CONFIG.rarityLabels && CONFIG.rarityLabels[key]) || R.label;
      gsap.set(card, { x: 0, y: L.mouthY, scale: 0.1, opacity: 0 });
      return { el: card, flip: flip, back: back, front: front, backGlow: backGlow, halo: halo, shine: shine,
               qty: qty, cap: cap, r: R, key: key, data: r };
    });
  }

  function flipTL(c, solo) {
    var R = c.r, tl = gsap.timeline();
    var sx = function () { return W2 + gsap.getProperty(c.el, 'x'); };
    var sy = function () { return H2 + gsap.getProperty(c.el, 'y'); };
    // suspense para raridades altas
    if (R.rank >= 3) tl.to(c.backGlow, { opacity: 1, duration: 0.22 });
    if (R.rank >= 4) {
      tl.call(function () { sfx('tease'); P.sparkle(sx(), sy(), R.glow, 14); vibrate(20); })
        .to(c.el, { rotation: 5, duration: 0.05, yoyo: true, repeat: 7, ease: 'sine.inOut' })
        .to(c.el, { rotation: 0, scale: 1.08, duration: 0.12 });
    }
    tl.to(c.flip, { scaleX: 0, duration: 0.1, ease: 'power2.in' })
      .call(function () {
        c.back.style.visibility = 'hidden';
        c.front.style.visibility = 'visible';
        if (c.qty) c.qty.style.visibility = 'visible';
        var n = solo ? 70 : 18 + R.rank * 6;
        P.burst(sx(), sy(), [R.glow, R.c1, '#ffffff'], n, solo ? 110 : 60 + R.rank * 8, false);
        sfx('reveal_' + c.key);
        emit('reward_revealed', { id: c.data.id, rarity: c.key });
        if (R.rank >= 5 || solo && R.rank >= 4) { shake(1.2 + R.rank * 0.2, 0.35); vibrate(40); }
      })
      .to(c.flip, { scaleX: 1, duration: 0.28, ease: 'back.out(2.4)' })
      .fromTo(c.el, { scale: R.rank >= 4 ? 1.22 : 1.12 }, { immediateRender: false, scale: 1, duration: 0.5, ease: 'elastic.out(1, 0.5)' }, '<')
      .fromTo(c.cap, { opacity: 0, y: 1.5 * U }, { immediateRender: false, opacity: 1, y: 0, duration: 0.3, ease: 'power2.out' }, '<0.08');
    if (R.rank >= 3) {
      tl.fromTo(c.halo, { opacity: 0, scale: 0.4 }, { immediateRender: false, opacity: R.rank >= 5 ? 1 : 0.8, scale: 1, duration: 0.4, ease: 'back.out(1.6)' }, '<')
        .call(function () {
          loop(gsap.to(c.halo, { rotation: 360, duration: R.rank >= 6 ? 7 : 11, ease: 'none', repeat: -1 }));
        }, null, '<');
    }
    if (R.rank >= 4) {
      tl.call(function () {
        loop(gsap.fromTo(c.shine, { xPercent: -160 }, { immediateRender: false, xPercent: 330, duration: 0.9, ease: 'power2.inOut', repeat: -1, repeatDelay: 1.4 }));
      }, null, '<');
    }
    if (R.rank >= 6) {   // divino: flash colorido extra
      tl.call(function () {
        gsap.fromTo(D.flash, { opacity: solo ? 0.75 : 0.3, backgroundColor: R.c1 }, { immediateRender: false, opacity: 0, duration: 0.6, ease: 'power2.out' });
        P.burst(sx(), sy(), ['#ffffff', '#7fe6ff', '#fff3b8', '#ff9af0'], solo ? 60 : 30, solo ? 140 : 90, false);
      }, null, '<');
    }
    return tl;
  }

  /* ---------------- Fases ---------------- */
  function introTL(chest) {
    var tl = gsap.timeline();
    var s = L.chestSize;
    tl.to(D.root, { autoAlpha: 1, duration: 0.25 }, 0)
      .fromTo(D.auraChest, { scale: 0.4, opacity: 0 }, { scale: 1, opacity: 0.55, duration: 0.7, ease: 'power2.out' }, 0)
      .fromTo(D.title, { opacity: 0, y: -2 * U }, { opacity: 1, y: 0, duration: 0.35 }, 0.1)
      .fromTo(D.band, { opacity: 0, scaleY: 0, rotation: -9, y: L.chestY }, { opacity: 1, scaleY: 1, duration: 0.4, ease: 'back.out(2)' }, 0.05)
      .fromTo(D.skip, { autoAlpha: 0 }, { autoAlpha: 1, duration: 0.3 }, 0.2)
      .fromTo(D.chest, { y: -VH * 0.85, rotation: -6 }, { y: L.chestY, rotation: 0, duration: 0.42, ease: 'power3.in' }, 0.12)
      .fromTo(D.shadow, { scale: 0.25, opacity: 0 }, { scale: 1, opacity: 0.8, duration: 0.42, ease: 'power3.in' }, 0.12)
      .call(function () {
        shake(1.6, 0.35);
        P.dust(W2, H2 + L.chestY + s * 0.3, s * 0.7);
        sfx('land'); vibrate(25);
      }, null, 0.54)
      .to(D.body, { scaleX: 1.2, scaleY: 0.8, duration: 0.07, ease: 'power1.out' }, 0.54)
      .to(D.body, { scaleX: 1, scaleY: 1, duration: 0.65, ease: 'elastic.out(1.1, 0.35)' }, 0.61);
    return tl;
  }

  function startIdle(chest) {
    S.phase = 'wait';
    gsap.fromTo(D.hint, { opacity: 0 }, { opacity: 1, duration: 0.3 });
    loop(gsap.to(D.hint, { opacity: 0.45, duration: 0.7, yoyo: true, repeat: -1, ease: 'sine.inOut', delay: 0.3 }));
    loop(gsap.to(D.body, { scaleY: 1.03, scaleX: 0.985, duration: 0.85, yoyo: true, repeat: -1, ease: 'sine.inOut' }));
    var rattle = gsap.timeline({ repeat: -1, repeatDelay: 1.1, delay: 0.8 });
    rattle.to(D.chest, { y: L.chestY - 3 * U, duration: 0.12, ease: 'power2.out' })
          .to(D.chest, { rotation: -4, duration: 0.06 }, '<')
          .to(D.chest, { rotation: 4, duration: 0.08 })
          .to(D.chest, { rotation: 0, y: L.chestY, duration: 0.2, ease: 'bounce.out' });
    loop(rattle);
    S.motes = P.motes(function () { return W2; }, function () { return H2 + L.chestY; }, L.chestSize * 0.4, chest.tint, 14);
  }
  function stopIdle() {
    S.loops.forEach(function (t) { t.kill(); });
    S.loops.length = 0;
    if (S.motes) { S.motes.alive = false; S.motes = null; }
    gsap.killTweensOf(D.hint);
    gsap.to(D.hint, { opacity: 0, duration: 0.15 });
    gsap.set(D.body, { scaleX: 1, scaleY: 1 });
    gsap.set(D.chest, { y: L.chestY, rotation: 0 });
  }

  function openTL(chest, best) {
    S.phase = 'opening';
    var tl = gsap.timeline();
    var charge = 0.55 + best.rank * 0.12;
    var mx = function () { return W2; }, my = function () { return H2 + L.mouthY; };
    var k = { p: 0 };
    D.auraRar.style.background = 'radial-gradient(circle at 50% 50%, ' + rgba(best.glow, 0.75) + ' 0%, ' +
      rgba(best.c1, 0.28) + ' 35%, ' + rgba(best.c1, 0) + ' 68%)';
    drawRays(D.rayA, best.rank >= 3 ? best.glow : chest.tint, 12, 0.08, 0.2, 3);
    drawRays(D.rayB, best.rank >= 3 ? best.c1 : '#ffffff', 20, 0.03, 0.08, 11);
    var bc = best.rank >= 3 ? best.glow : chest.tint, bc2 = best.rank >= 3 ? best.c1 : chest.tint;
    D.beam.style.background =
      'radial-gradient(ellipse 18% 100% at 50% 100%, rgba(255,255,255,.9) 0%, ' + rgba(bc, 0.5) + ' 45%, ' + rgba(bc, 0) + ' 100%),' +
      'radial-gradient(ellipse 50% 100% at 50% 100%, ' + rgba(bc2, 0.55) + ' 0%, ' + rgba(bc2, 0.15) + ' 50%, ' + rgba(bc2, 0) + ' 100%)';
    D.ring.style.borderColor = best.glow;
    D.ring2.style.borderColor = best.rank >= 3 ? best.c1 : chest.tint;
    gsap.set([D.ring, D.ring2], { x: 0, y: L.mouthY });
    gsap.set(D.beam, { x: 0, y: L.mouthY });
    gsap.set([D.rays, D.auraRar], { x: 0, y: L.mouthY - 4 * U });

    var suckRate = 0;
    var suck = null;
    tl.call(function () {
        sfx('charge');
        suck = P.suck(mx, my, L.chestSize * 0.75, best.rank >= 3 ? best.glow : chest.tint, function () { return suckRate; });
      }, null, 0)
      .to(D.chest, { scale: 1.1, duration: charge, ease: 'power2.in' }, 0)
      .to(D.auraChest, { opacity: 0.9, scale: 1.15, duration: charge, ease: 'power2.in' }, 0)
      .to(D.auraRar, { opacity: best.rank >= 3 ? 0.5 : 0.25, scale: 0.6, duration: charge, ease: 'power2.in' }, 0)
      .to(k, {
        p: 1, duration: charge, ease: 'none',
        onUpdate: function () {
          var p = k.p, a = (0.25 + 1.6 * p * p) * U;
          suckRate = 20 + 140 * p;
          gsap.set(D.chest, { x: rnd(-a, a), rotation: rnd(-1, 1) * p * 3.5 });
        }
      }, 0);
    // "batidas" da tampa (mais para raridades altas)
    var bumps = best.rank >= 4 ? [0.35, 0.7] : best.rank >= 2 ? [0.6] : [];
    bumps.forEach(function (f) {
      tl.call(function () { setFrame(1); P.sparkle(mx(), my(), best.glow, 10); sfx('bump'); }, null, charge * f)
        .call(function () { setFrame(0); }, null, charge * f + 0.07);
    });

    tl.addLabel('pop', charge)
      .call(function () {
        if (suck) suck.alive = false;
        setFrame(1);
        gsap.set(D.chest, { x: 0, rotation: 0 });
      }, null, 'pop')
      .call(function () {
        setFrame(2);
        var cols = [best.glow, best.c1, chest.tint, '#ffffff'];
        P.burst(mx(), my(), cols, 90 + best.rank * 12, 120 + best.rank * 10, true);
        shake(2.4 + best.rank * 0.25, 0.5);
        sfx('open'); vibrate(60);
      }, null, 'pop+=0.05')
      .to(D.chest, { scale: 1, duration: 0.45, ease: 'back.out(3)' }, 'pop')
      .fromTo(D.body, { scaleX: 0.86, scaleY: 1.2 }, { immediateRender: false, scaleX: 1, scaleY: 1, duration: 0.8, ease: 'elastic.out(1, 0.4)' }, 'pop+=0.05')
      .fromTo(D.flash, { opacity: 0.95, backgroundColor: '#ffffff' }, { immediateRender: false, opacity: 0, duration: 0.5, ease: 'power2.out' }, 'pop+=0.05')
      .fromTo(D.ring, { scale: 0.2, opacity: 1 }, { immediateRender: false, scale: 4.4, opacity: 0, duration: 0.7, ease: 'power2.out' }, 'pop+=0.05')
      .fromTo(D.ring2, { scale: 0.2, opacity: 0.8 }, { immediateRender: false, scale: 3.2, opacity: 0, duration: 0.8, ease: 'power2.out' }, 'pop+=0.15')
      .fromTo(D.beam, { scaleY: 0, scaleX: 0.4, opacity: 1 }, { immediateRender: false, scaleY: 1, scaleX: 1, duration: 0.35, ease: 'power3.out' }, 'pop+=0.05')
      .to(D.beam, { opacity: 0.55, scaleX: 0.75, duration: 0.6 }, 'pop+=0.4')
      .fromTo(D.rays, { opacity: 0, scale: 0.5 }, { immediateRender: false, opacity: 1, scale: 1, duration: 0.6, ease: 'back.out(1.7)' }, 'pop+=0.05')
      .to(D.auraRar, { opacity: 0.9, scale: 1.1, duration: 0.5 }, 'pop+=0.05')
      .to(D.auraChest, { opacity: 0.35, scale: 1, duration: 0.6 }, 'pop+=0.05')
      .call(function () {
        loop(gsap.to(D.rayA, { rotation: 360, duration: 16, ease: 'none', repeat: -1 }));
        loop(gsap.to(D.rayB, { rotation: -360, duration: 24, ease: 'none', repeat: -1 }));
      }, null, 'pop')
      .to({}, { duration: 0.25 });
    return tl;
  }

  function revealSingleTL(chest) {
    S.phase = 'reveal';
    var c = S.cards[0], pos = L.slots[0];
    var tl = gsap.timeline();
    tl.to(D.chest, { y: L.chestY + 30 * U, scale: 0.7, opacity: 0.9, duration: 0.6, ease: 'power3.inOut' }, 0)
      .to(D.band, { opacity: 0.55, y: pos.y, duration: 0.6, ease: 'power3.inOut' }, 0)
      .to(D.beam, { opacity: 0, duration: 0.4 }, 0)
      .to([D.rays, D.auraRar], { y: pos.y, duration: 0.6, ease: 'power3.inOut' }, 0)
      .set(c.el, { opacity: 1, rotation: -25 }, 0.05)
      .call(function () { P.trail(c.el, c.r.glow, 0.5); sfx('fly'); }, null, 0.05)
      .to(c.el, { x: pos.x, duration: 0.6, ease: 'power2.out' }, 0.05)
      .to(c.el, { y: pos.y, duration: 0.6, ease: 'back.out(1.6)' }, 0.05)
      .to(c.el, { scale: 1, rotation: 0, duration: 0.6, ease: 'back.out(1.6)' }, 0.05)
      .to({}, { duration: 0.2 + c.r.rank * 0.04 })
      .add(flipTL(c, true))
      .to(D.chest, { opacity: 0.35, duration: 0.4 }, '<');
    return tl;
  }

  function revealMultiTL(chest) {
    S.phase = 'reveal';
    var tl = gsap.timeline();
    var n = S.cards.length;
    tl.to(D.beam, { opacity: 0, duration: 0.4 }, 0.3)
      .to(D.band, { opacity: 0, scaleY: 0.3, duration: 0.5, ease: 'power2.in' }, 0.3)
      .to(D.chest, { y: L.chestY + 36 * U, scale: 0.55, opacity: 0, duration: 0.7, ease: 'power2.in' }, 0.25 + n * 0.07)
      .to(D.rays, { opacity: 0.45, y: L.gridY, scale: 1.3, duration: 0.8, ease: 'power2.inOut' }, 0.2)
      .to(D.auraRar, { opacity: 0.45, y: L.gridY, scale: 1.4, duration: 0.8, ease: 'power2.inOut' }, 0.2);
    S.cards.forEach(function (c, i) {
      var t = 0.05 + i * 0.07, pos = L.slots[i];
      tl.set(c.el, { opacity: 1, rotation: rnd(-40, 40) }, t)
        .call(function () { P.trail(c.el, c.r.rank >= 3 ? c.r.glow : chest.tint, 0.45); if (i % 3 === 0) sfx('fly'); }, null, t)
        .to(c.el, { x: pos.x, duration: 0.55, ease: 'power2.out' }, t)
        .to(c.el, { y: pos.y, duration: 0.55, ease: 'back.out(1.3)' }, t)
        .to(c.el, { scale: 1, rotation: 0, duration: 0.55, ease: 'back.out(1.5)' }, t)
        .call(function () { P.sparkle(W2 + pos.x, H2 + pos.y, chest.tint, 6); }, null, t + 0.5);
    });
    var t = 0.05 + n * 0.07 + 0.55 + 0.25;
    S.cards.forEach(function (c) {
      tl.add(flipTL(c, false), t);
      t += 0.13 + (c.r.rank >= 4 ? 0.5 : c.r.rank >= 3 ? 0.15 : 0);
    });
    tl.to({}, { duration: 0.35 }, t);
    return tl;
  }

  function closeTL() {
    var tl = gsap.timeline();
    tl.to(D.collect, { autoAlpha: 0, duration: 0.15 }, 0)
      .to(S.cards.map(function (c) { return c.el; }), { y: '-=' + 8 * U, opacity: 0, scale: 0.85, duration: 0.3, stagger: 0.025, ease: 'power2.in' }, 0)
      .to(D.root, { autoAlpha: 0, duration: 0.3 }, 0.2 + S.cards.length * 0.02);
    return tl;
  }

  /* ---------------- Limpeza ---------------- */
  function cleanup() {
    S.loops.forEach(function (t) { t.kill(); });
    S.loops.length = 0;
    if (S.tl) S.tl.kill();
    if (S.shakeTw) S.shakeTw.kill();
    if (S.motes) S.motes.alive = false;
    if (S.autoT) clearTimeout(S.autoT);
    gsap.ticker.remove(tickFn);
    FX.clear();
    D.cards.innerHTML = '';
    var all = [D.root, D.shake, D.band, D.chest, D.body, D.shadow, D.auraChest, D.auraRar, D.rays, D.rayA, D.rayB, D.beam,
               D.ring, D.ring2, D.flash, D.title, D.hint, D.skip, D.collect];
    gsap.killTweensOf(all);
    gsap.set(all, { clearProps: 'transform,opacity,visibility' });
    S.cards = [];
    S.phase = 'idle';
    S.onTap = S.onCollect = null;
    S.busy = false;
  }
  function tickFn(time, deltaMs) { FX.tick(deltaMs); }

  /* ---------------- API principal ---------------- */
  function openChest(input) {
    var data = input;
    if (typeof data === 'string') { try { data = JSON.parse(data); } catch (e) { console.error('[ChestFX] JSON inválido', e); return Promise.resolve({ ok: false }); } }
    data = data || {};
    buildDom();
    if (S.busy) {
      var prev = S.resolve;
      cleanup();
      if (prev) prev({ ok: false, interrupted: true });
    }
    S.busy = true;
    S.speed = 1;
    S.action = null;
    var token = ++S.token;
    S.chestType = data.chestType;
    var chest = CHESTS[data.chestType] || CHESTS.bronze;
    var rewards = (data.rewards || []).slice(0, 20);
    var best = rewards.reduce(function (b, r) {
      var R = RARITY[rarityKey(r.rarity)];
      return R.rank > b.rank ? R : b;
    }, RARITY.common);

    D.title.innerHTML = '';
    D.title.appendChild(document.createTextNode(data.title || chest.title));
    if (rewards.length > 1) { var sm = document.createElement('small'); sm.textContent = '×' + rewards.length; D.title.appendChild(sm); }
    D.skip.textContent = CONFIG.texts.skip;
    D.hint.textContent = CONFIG.texts.tapToOpen;
    D.btnClose.textContent = CONFIG.texts.close;
    var again = data.again || {};
    D.btnAgain.innerHTML = '';
    var againLabel = el('span', 'cfx-again-label', D.btnAgain);
    againLabel.textContent = CONFIG.texts.again;
    if (again.icon && again.cost) {
      var price = el('span', 'cfx-again-price', D.btnAgain);
      var pim = el('img', '', price); pim.src = again.icon; pim.alt = ''; pim.draggable = false;
      price.appendChild(document.createTextNode(' ' + again.cost));
    }
    D.btnAgain.disabled = again.enabled === false;
    D.btnAgain.classList.toggle('is-off', again.enabled === false);
    D.auraChest.style.background = 'radial-gradient(circle at 50% 50%, ' + rgba(chest.tint, 0.55) + ' 0%, ' +
      rgba(chest.tint, 0.16) + ' 38%, ' + rgba(chest.tint, 0) + ' 68%)';

    var base = CONFIG.assetsPath + chest.dir;
    var pFrames = Promise.all(FRAMES.map(function (f) { return loadImg(base + f); }));
    var pIcons = Promise.all(rewards.map(function (r) { return loadImg(itemSrc(r.sprite), 2000); }));

    var pTiles = loadImg(CONFIG.assetsPath + 'item_frames.webp', 2000);

    return Promise.all([pFrames, pIcons, pTiles]).then(function (res) {
      if (token !== S.token) return { ok: false, interrupted: true };
      var frames = res[0], icons = res[1];
      frames.forEach(function (img, i) { D.frames[i].src = img ? img.src : base + FRAMES[i]; });
      setFrame(0);
      measure();
      computeLayout(rewards.length);
      applyStaticLayout();
      buildCards(rewards, icons);
      gsap.set(D.chest, { x: 0, y: -VH, scale: 1, opacity: 1 });
      gsap.set([D.rays, D.auraRar, D.beam, D.ring, D.ring2], { opacity: 0 });
      gsap.set(D.collect, { autoAlpha: 0 });
      FX.clear();
      gsap.ticker.add(tickFn);

      return new Promise(function (resolve) {
        S.resolve = resolve;
        run(token, chest, best, rewards).catch(function (e) { console.error('[ChestFX]', e); });
      });
    });
  }

  function run(token, chest, best, rewards) {
    S.phase = 'intro';
    emit('open_start', { chestType: S.chestType, count: rewards.length });
    return play(introTL(chest), token)
      .then(function () {
        startIdle(chest);
        return new Promise(function (res) {
          S.onTap = function () { S.onTap = null; res(); };
          if (CONFIG.autoOpenDelay > 0) S.autoT = setTimeout(function () { if (S.onTap) S.onTap(); }, CONFIG.autoOpenDelay);
        });
      })
      .then(function () {
        if (token !== S.token) return;
        stopIdle();
        return play(openTL(chest, best), token);
      })
      .then(function () {
        if (token !== S.token) return;
        emit('chest_opened');
        if (!S.cards.length) return;
        return play(rewards.length === 1 ? revealSingleTL(chest) : revealMultiTL(chest), token);
      })
      .then(function () {
        if (token !== S.token) return;
        S.phase = 'collect';
        gsap.to(D.skip, { autoAlpha: 0, duration: 0.2 });
        gsap.fromTo(D.collect, { autoAlpha: 0, y: 4 * U, scale: 0.8 }, { autoAlpha: 1, y: 0, scale: 1, duration: 0.4, ease: 'back.out(2.2)' });
        return new Promise(function (res) {
          S.onCollect = function (action) { S.onCollect = null; S.action = action || 'close'; sfx('collect'); res(); };
        });
      })
      .then(function () {
        if (token !== S.token) return;
        S.phase = 'closing';
        S.speed = 1;
        return play(closeTL(), token);
      })
      .then(function () {
        if (token !== S.token) return;
        var resolve = S.resolve, action = S.action || 'close';
        S.resolve = null;
        cleanup();
        emit('closed', { action: action });
        if (resolve) resolve({ ok: true, action: action });
      });
  }

  /* fecha na hora (ex.: botão voltar do Android) */
  function closeChest() {
    if (!S.busy) return;
    var resolve = S.resolve;
    S.resolve = null;
    S.token++;
    cleanup();
    emit('closed', { forced: true });
    if (resolve) resolve({ ok: false, closed: true });
  }

  /* pré-carrega os sprites dos baús (chame na abertura da Loja) */
  function preload() {
    var list = [];
    Object.keys(CHESTS).forEach(function (k) {
      FRAMES.forEach(function (f) { list.push(loadImg(CONFIG.assetsPath + CHESTS[k].dir + f)); });
    });
    list.push(loadImg(CONFIG.assetsPath + 'item_frames.webp'));
    return Promise.all(list);
  }

  var ChestFX = {
    config: CONFIG,
    rarities: RARITY,
    chests: CHESTS,
    open: openChest,
    close: closeChest,
    preload: preload,
    skip: doSkip,
    isOpen: function () { return S.busy; },
    onEvent: null       // function (eventName, payload) {}
  };
  window.ChestFX = ChestFX;
  window.openChest = openChest;
  window.closeChest = closeChest;
})();
