// Draws one hero of the game in 3D on a canvas: standing still, breathing, and turning with the finger.
// The heroes are in hero3d_<id>.js (tools/assets/make_hero_3d.py). No library, no file request: pages of the app
// cannot read files, so mesh, paint and movement come inside those scripts.
//   Hero3D.start(canvas, {onready, onfail}) -> true if this device can draw it;  Hero3D.show(id) loads and shows a hero;
//   Hero3D.stop() when the page is done. onready(id) comes with the first picture of a hero.
// The feet always stand at FLOOR of the canvas height, so the page can put a pedestal there.
window.Hero3D = (function () {
  'use strict';
  var heroes = {}, gl = null, canvas = null, body = null, lines = null, ready = {}, now = null, frame = 0, fail = null;
  var turn = 0, speed = 0, finger = null, last = 0, wanted = 0, told = 0, onready = null, FLOOR = 0.16, HEAD = 0.03;
  var calm = window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches;

  // Unity looks along +z with y up: the same numbers are used here, without mirroring the hero.
  var SKIN = 'in vec3 position;in vec3 normal;in vec2 uv;in vec4 joint;in vec4 weight;' +
    'uniform vec4 bones[165];uniform vec4 view[3];uniform vec4 lens;uniform float size;out vec2 paint;out vec3 face;' +
    'vec3 put(vec4 p){vec3 r=vec3(0.);for(int k=0;k<4;k++){int b=int(joint[k])*3;r+=weight[k]*vec3(dot(bones[b],p),dot(bones[b+1],p),dot(bones[b+2],p));}return r;}' +
    'vec3 see(vec4 p){return vec3(dot(view[0],p),dot(view[1],p),dot(view[2],p));}';
  var BODY_V = '#version 300 es\nprecision highp float;' + SKIN +
    'void main(){vec3 p=see(vec4(put(vec4(position*size,1.)),1.));face=see(vec4(put(vec4(normal,0.)),0.));paint=uv;' +
    'gl_Position=vec4(p.x*lens.x,p.y*lens.y,p.z*lens.z+lens.w,p.z);}';
  var LINE_V = '#version 300 es\nprecision highp float;' + SKIN + 'uniform float width;' +
    'void main(){vec3 p=see(vec4(put(vec4(position*size,1.)),1.));vec3 n=normalize(see(vec4(put(vec4(normal,0.)),0.))+1e-5);' +
    'p+=n*width*p.z;p.z+=width*2.;paint=uv;face=n;gl_Position=vec4(p.x*lens.x,p.y*lens.y,p.z*lens.z+lens.w,p.z);}';
  var BODY_F = '#version 300 es\nprecision mediump float;in vec2 paint;in vec3 face;uniform sampler2D colour;out vec4 seen;' +
    'void main(){vec3 n=normalize(face);vec3 c=texture(colour,paint).rgb;float lit=smoothstep(-.06,.06,dot(n,normalize(vec3(-.45,.62,-.64)))+.08);' +
    'float rim=smoothstep(.62,.9,1.+n.z)*lit;vec3 shade=c*vec3(.62,.56,.74);seen=vec4(mix(shade,c*1.08,lit)+rim*.14,1.);}';
  var LINE_F = '#version 300 es\nprecision mediump float;in vec2 paint;in vec3 face;out vec4 seen;void main(){seen=vec4(.07,.04,.1,1.);}';

  function bytes(text) {
    var raw = atob(text), out = new Uint8Array(raw.length);
    for (var i = 0; i < raw.length; i++) out[i] = raw.charCodeAt(i);
    return out;
  }
  function program(vertex, fragment) {
    var p = gl.createProgram();
    [[gl.VERTEX_SHADER, vertex], [gl.FRAGMENT_SHADER, fragment]].forEach(function (s) {
      var shader = gl.createShader(s[0]);
      gl.shaderSource(shader, s[1]);
      gl.compileShader(shader);
      if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader));
      gl.attachShader(p, shader);
    });
    ['position', 'normal', 'uv', 'joint', 'weight'].forEach(function (name, n) { gl.bindAttribLocation(p, n, name); });
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p));
    var at = {};
    ['bones', 'view', 'lens', 'size', 'colour', 'width'].forEach(function (name) { at[name] = gl.getUniformLocation(p, name); });
    return { program: p, at: at };
  }

  function prepare(id) {
    var h = heroes[id], r = { hero: h, vao: gl.createVertexArray(), texture: gl.createTexture(), painted: false, skin: new Int16Array(bytes(h.skin).buffer), pose: new Float32Array(h.bones * 12) };
    gl.bindVertexArray(r.vao);
    [[h.position, 3, gl.SHORT, true], [h.normal, 3, gl.BYTE, true], [h.uv, 2, gl.UNSIGNED_SHORT, true], [h.joint, 4, gl.UNSIGNED_BYTE, false], [h.weight, 4, gl.UNSIGNED_BYTE, true]].forEach(function (a, n) {
      gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
      gl.bufferData(gl.ARRAY_BUFFER, bytes(a[0]), gl.STATIC_DRAW);
      gl.enableVertexAttribArray(n);
      gl.vertexAttribPointer(n, a[1], a[2], a[3], 0, 0);
    });
    var index = bytes(h.index);
    r.count = index.length / 2;
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer());
    gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, index, gl.STATIC_DRAW);
    gl.bindVertexArray(null);
    var image = new Image();
    image.onload = function () {
      if (!gl || gl.isContextLost()) return;
      gl.bindTexture(gl.TEXTURE_2D, r.texture);
      gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, image);
      gl.generateMipmap(gl.TEXTURE_2D);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
      r.painted = true;
    };
    image.onerror = function () { if (fail) fail(); };
    image.src = h.paint;
    return r;
  }

  function pose(r, time) {
    var h = r.hero, at = (time / h.seconds % 1) * h.frames, a = Math.floor(at) % h.frames, b = (a + 1) % h.frames, t = at - Math.floor(at), n = h.bones * 12;
    for (var i = 0; i < n; i++) r.pose[i] = (r.skin[a * n + i] * (1 - t) + r.skin[b * n + i] * t) / h.unit;
  }

  function draw(stamp) {
    frame = requestAnimationFrame(draw);
    if (!now || !now.painted) return;
    var ratio = Math.min(window.devicePixelRatio || 1, 2), w = Math.round(canvas.clientWidth * ratio), h = Math.round(canvas.clientHeight * ratio);
    if (!w || !h) return;
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
    var step = Math.min((stamp - last) / 1000, 0.1);
    last = stamp;
    if (finger === null) {  // let go: it slows down and comes back to the front, the short way
      turn += speed * step;
      speed *= Math.pow(0.02, step);
      if (Math.abs(speed) < 0.4) { turn = Math.atan2(Math.sin(turn), Math.cos(turn)); turn -= turn * (1 - Math.pow(0.03, step)); }
    }
    pose(now, calm ? 0 : stamp / 1000);
    var box = now.hero, m = box.middle, tall = box.top - box.floor, away = 3;
    var share = Math.min(1 - FLOOR - HEAD, w / h * 0.94 * tall / (2 * box.reach));  // part of the canvas height the hero takes
    var focus = 2 * away * share / tall, a = turn + box.turn, c = Math.cos(a), s = Math.sin(a), rise = (1 - 2 * FLOOR) * away / focus;
    var view = new Float32Array([c, 0, s, -c * m[0] - s * m[2], 0, 1, 0, -box.floor - rise, -s, 0, c, away + s * m[0] - c * m[2]]), near = 1, far = 6;
    gl.viewport(0, 0, w, h);
    gl.clearColor(0, 0, 0, 0);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.enable(gl.DEPTH_TEST);
    gl.bindVertexArray(now.vao);
    gl.bindTexture(gl.TEXTURE_2D, now.texture);
    [lines, body].forEach(function (p) {
      gl.useProgram(p.program);
      gl.uniform4fv(p.at.bones, now.pose);
      gl.uniform4fv(p.at.view, view);
      gl.uniform4f(p.at.lens, focus * h / w, focus, (far + near) / (far - near), -2 * far * near / (far - near));
      gl.uniform1f(p.at.size, box.size);
      if (p === lines) { gl.uniform1f(p.at.width, 0.0011); gl.enable(gl.CULL_FACE); gl.cullFace(gl.BACK); gl.frontFace(gl.CCW); } else gl.disable(gl.CULL_FACE);
      gl.drawElements(gl.TRIANGLES, now.count, gl.UNSIGNED_SHORT, 0);
    });
    if (told !== wanted) { told = wanted; if (onready) onready(told); }
  }

  function touch() {
    var moved = 0;
    canvas.addEventListener('pointerdown', function (e) { finger = e.clientX; speed = 0; last = performance.now(); try { canvas.setPointerCapture(e.pointerId); } catch (_) {} });
    canvas.addEventListener('pointermove', function (e) { if (finger === null) return; var by = -(e.clientX - finger) * 0.011, t = performance.now(); speed = Math.max(-9, Math.min(9, by / Math.max(t - moved, 8) * 1000)); moved = t; turn += by; finger = e.clientX; });
    ['pointerup', 'pointercancel'].forEach(function (name) { canvas.addEventListener(name, function () { finger = null; }); });
  }

  var api = {
    heroes: heroes,
    add: function (id, data) { heroes[id] = data; },
    start: function (target, options) {
      fail = options && options.onfail;
      onready = options && options.onready;
      canvas = target;
      try {
        gl = canvas.getContext('webgl2', { alpha: true, antialias: true, premultipliedAlpha: true });
        if (!gl || gl.getParameter(gl.MAX_VERTEX_UNIFORM_VECTORS) < 175) return false;
        body = program(BODY_V, BODY_F);
        lines = program(LINE_V, LINE_F);
      } catch (e) { console.error('hero3d', e); gl = null; return false; }
      canvas.addEventListener('webglcontextlost', function (e) { e.preventDefault(); if (fail) fail(); });
      touch();
      frame = requestAnimationFrame(draw);
      return true;
    },
    show: function (id) {
      if (!gl) return;
      wanted = id;
      if (!frame) frame = requestAnimationFrame(draw);
      if (!heroes[id]) {
        now = null;
        var script = document.createElement('script');
        script.src = 'hero3d_' + id + '.js';
        script.onload = function () { if (wanted === id) api.show(id); };
        script.onerror = function () { if (wanted === id && fail) fail(); };
        document.head.appendChild(script);
        return;
      }
      if (!ready[id]) ready[id] = prepare(id);
      now = ready[id];
      told = 0;
      turn = calm ? 0 : 1.5;  // comes in turning to the front
      speed = 0;
    },
    stop: function () { cancelAnimationFrame(frame); frame = 0; now = null; }
  };
  return api;
})();
