





(function (raiz, fabrica) {
  if (typeof module === "object" && module.exports) module.exports = fabrica();
  else raiz.Particulas = fabrica();
})(typeof self !== "undefined" ? self : this, function () {
  "use strict";

  const TAU = Math.PI * 2;
  const clamp = (x, a, b) => (x < a ? a : x > b ? b : x);

  function generador(semilla) {
    let s = semilla >>> 0;
    return () => ((s = (Math.imul(s, 1664525) + 1013904223) >>> 0) / 4294967296);
  }


  const AJUSTES = {
    reposo:     { giro: 0.55, radio: 1.00, brillo: 0.62, calor: 0.00, torsion: 0.0, orbita: 0.7 },
    escuchando: { giro: 0.90, radio: 0.92, brillo: 0.85, calor: 0.14, torsion: 0.0, orbita: 1.7 },
    pensando:   { giro: 2.20, radio: 0.97, brillo: 0.95, calor: 0.34, torsion: 1.5, orbita: 2.8 },
    hablando:   { giro: 1.00, radio: 1.00, brillo: 0.92, calor: 0.22, torsion: 0.3, orbita: 1.3 },
  };


  const PALETAS = {
    dorado: [[255, 112, 12], [255, 170, 34], [255, 224, 118], [255, 248, 214]],
    azul:   [[18, 110, 255], [60, 175, 255], [150, 225, 255], [225, 247, 255]],
    negro:  [[82, 92, 108], [142, 154, 170], [202, 210, 220], [246, 248, 252]],
    gris:   [[84, 96, 110], [140, 152, 166], [196, 204, 214], [242, 244, 248]],
    morado: [[94, 45, 168], [145, 85, 220], [198, 150, 255], [242, 226, 255]],
    rosado: [[178, 48, 104], [232, 86, 148], [255, 150, 196], [255, 230, 242]],
    amarillo: [[188, 126, 12], [238, 188, 38], [255, 224, 92], [255, 250, 212]],
    verde:  [[25, 126, 68], [46, 185, 105], [110, 232, 158], [222, 255, 235]],
  };

  function crear(opciones) {
    const azar = generador(opciones && opciones.semilla != null ? opciones.semilla : 20150501);
    const LAT = 12, LON = 72, MER = 16, PMER = 48, ARCOS = 5, PARC = 140;
    const BASE_ARCOS = LAT * LON + MER * PMER;
    const ESTRUCT = BASE_ARCOS + ARCOS * PARC;
    const N_POLVO_ESF = 1400, N_NUBE = 1800, N_POLVO = 500;
    const N = ESTRUCT + N_POLVO_ESF + N_NUBE + N_POLVO;


    const tipo = new Uint8Array(N);
    const bx = new Float32Array(N), by = new Float32Array(N), bz = new Float32Array(N);
    const dx = new Float32Array(N), dy = new Float32Array(N), dz = new Float32Array(N);
    const par = new Float32Array(N), fase = new Float32Array(N), vel = new Float32Array(N);
    const tam = new Float32Array(N), calor = new Float32Array(N), alea = new Float32Array(N);
    const ox = new Float32Array(N), oy = new Float32Array(N), oz = new Float32Array(N);
    const vx = new Float32Array(N), vy = new Float32Array(N), vz = new Float32Array(N);
    const curvas = [], arcos = [];
    let k = 0;

    function punto(i, t, x, y, z) {
      tipo[i] = t; bx[i] = x; by[i] = y; bz[i] = z;
      const l = Math.hypot(x, y, z) || 1;
      dx[i] = x / l; dy[i] = y / l; dz[i] = z / l;
      fase[i] = azar() * TAU; alea[i] = azar();
    }


    const lats = [];
    for (let j = 0; j < LAT; j++) {
      const lat = ((-72 + (144 * j) / (LAT - 1)) * Math.PI) / 180;
      lats.push(lat);
      curvas.push({ ini: k, n: LON, cerrada: true, alfa: 0.3, ancho: 0.7, color: 1 });
      for (let m = 0; m < LON; m++, k++) {
        const lon = (m / LON) * TAU;
        punto(k, 0, Math.cos(lat) * Math.cos(lon), Math.sin(lat), Math.cos(lat) * Math.sin(lon));
        tam[k] = 1.4 + azar() * 0.8; calor[k] = Math.pow(azar(), 2.2) * 0.55;
      }
    }

    for (let j = 0; j < MER; j++) {
      const lon = (j / MER) * TAU;
      curvas.push({ ini: k, n: PMER, cerrada: false, alfa: 0.26, ancho: 0.7, color: 1 });
      for (let p = 0; p < PMER; p++, k++) {
        const lat = ((-84 + (168 * p) / (PMER - 1)) * Math.PI) / 180;
        punto(k, 1, Math.cos(lat) * Math.cos(lon), Math.sin(lat), Math.cos(lat) * Math.sin(lon));
        tam[k] = 1.3 + azar() * 0.8; calor[k] = Math.pow(azar(), 2.2) * 0.5;
      }
    }

    for (let a = 0; a < ARCOS; a++) {
      let nx = azar() * 2 - 1, ny = azar() * 2 - 1, nz = azar() * 2 - 1;
      const ln = Math.hypot(nx, ny, nz) || 1; nx /= ln; ny /= ln; nz /= ln;
      let ux = -nz, uy = 0, uz = nx;
      const lu = Math.hypot(ux, uy, uz) || 1; ux /= lu; uz /= lu;
      const vx2 = ny * uz - nz * uy, vy2 = nz * ux - nx * uz, vz2 = nx * uy - ny * ux;
      arcos.push({
        U: [ux, uy, uz], V: [vx2, vy2, vz2], radio: 1.04 + a * 0.055,
        inicio: azar() * TAU, largo: 2.3 + azar() * 1.8, w: (azar() < 0.5 ? -1 : 1) * (0.25 + azar() * 0.5),
      });
      curvas.push({ ini: k, n: PARC, cerrada: false, alfa: 0.8, ancho: 1.1, color: 1, arco: a });
      for (let p = 0; p < PARC; p++, k++) {
        punto(k, 2, 1, 0, 0);
        par[k] = p / (PARC - 1);
        tam[k] = 1.6 + azar() * 1.0; calor[k] = 0.5 + azar() * 0.4;
        ox[k] = oy[k] = oz[k] = 0;
      }
    }

    for (let n = 0; n < N_POLVO_ESF; n++, k++) {
      let lat, lon;
      if (azar() < 0.6) { lat = lats[Math.floor(azar() * LAT)] + (azar() - 0.5) * 0.07; lon = azar() * TAU; }
      else { lat = (azar() - 0.5) * 2.9; lon = (Math.floor(azar() * MER) / MER) * TAU + (azar() - 0.5) * 0.07; }
      const r = 1 + (azar() - 0.5) * 0.04;
      punto(k, 3, r * Math.cos(lat) * Math.cos(lon), r * Math.sin(lat), r * Math.cos(lat) * Math.sin(lon));
      tam[k] = 0.9 + azar() * 1.2; calor[k] = Math.pow(azar(), 2) * 0.7;
    }

    for (let n = 0; n < N_NUBE; n++, k++) {
      const z = azar() * 2 - 1, f = azar() * TAU, s = Math.sqrt(1 - z * z);
      const r = 0.28 + 0.68 * Math.cbrt(azar());
      punto(k, 4, r * s * Math.cos(f), r * z, r * s * Math.sin(f));
      vel[k] = (azar() < 0.5 ? -1 : 1) * (0.15 + azar() * 0.65);
      tam[k] = 0.8 + azar() * 1.6; calor[k] = Math.pow(azar(), 1.8) * 0.8;
    }

    for (let n = 0; n < N_POLVO; n++, k++) {
      const z = azar() * 2 - 1, f = azar() * TAU, s = Math.sqrt(1 - z * z);
      punto(k, 5, s * Math.cos(f), z, s * Math.sin(f));
      par[k] = azar(); vel[k] = 0.05 + azar() * 0.1;
      tam[k] = 0.8 + azar() * 1.0; calor[k] = azar() * 0.6;
    }



    const patada = new Float32Array(N);
    for (let i = 0; i < N; i++) {
      patada[i] = tipo[i] <= 2 ? 0.75 + 0.5 * Math.sin(4 * dx[i] + 2.3 * dy[i] + 3.1 * dz[i] + 0.7 + (tipo[i] === 2 ? par[i] * 7 : 0))
                               : 0.4 + alea[i] * 1.2;
    }

    const S = {
      N, tipo, curvas, arcos, azar,
      baseArcos: BASE_ARCOS, parcArco: PARC,
      t: 0, rotY: 0.6, rotX: 0.38, estado: "reposo",
      voz: 0, vozObjetivo: 0, pulso: 0, paleta: "dorado",
      m: Object.assign({}, AJUSTES.reposo),
      sx: new Float32Array(N), sy: new Float32Array(N), ss: new Float32Array(N),
      sa: new Float32Array(N), sc: new Uint8Array(N),
      _: { bx, by, bz, dx, dy, dz, par, fase, vel, tam, calor, alea, ox, oy, oz, vx, vy, vz },
    };


    S.impulso = function (fuerza) {
      const a = clamp(fuerza == null ? 0.6 : fuerza, 0, 1.5);
      S.pulso = Math.min(1.2, S.pulso + 0.7 * a);
      for (let i = 0; i < N; i++) {
        const q = 0.3 * a * patada[i] * (tipo[i] === 5 ? 0.5 : 1);
        vx[i] += dx[i] * q; vy[i] += dy[i] * q; vz[i] += dz[i] * q;
      }
    };

    S.actualizar = function (dt) {
      dt = Math.min(dt, 0.05);
      S.t += dt;
      const objetivo = AJUSTES[S.estado] || AJUSTES.reposo;
      const suave = 1 - Math.exp(-dt * 3);
      for (const clave in objetivo) S.m[clave] += (objetivo[clave] - S.m[clave]) * suave;
      S.voz += (S.vozObjetivo - S.voz) * (1 - Math.exp(-dt * 14));
      S.pulso *= Math.exp(-dt * 3.2);
      S.rotY += dt * 0.32 * S.m.giro;
      S.rotX = 0.38 + 0.1 * Math.sin(S.t * 0.23);

      const K = 16, C = 3.8, agita = S.voz * 2.2 * dt;
      for (let i = 0; i < N; i++) {
        if (agita > 0.0004 && tipo[i] >= 3) { vx[i] += (azar() - 0.5) * agita; vy[i] += (azar() - 0.5) * agita; vz[i] += (azar() - 0.5) * agita; }
        vx[i] += (-K * ox[i] - C * vx[i]) * dt; ox[i] += vx[i] * dt;
        vy[i] += (-K * oy[i] - C * vy[i]) * dt; oy[i] += vy[i] * dt;
        vz[i] += (-K * oz[i] - C * vz[i]) * dt; oz[i] += vz[i] * dt;
      }
    };


    S.proyectar = function (lado) {
      const R = lado * 0.325, c = lado / 2, D = 3.6, escala = lado / 520;
      const cx = Math.cos(S.rotX), sx_ = Math.sin(S.rotX);
      const { m } = S, v = S.voz, t = S.t, pulso = S.pulso;
      const brillo = m.brillo * (1 + 0.3 * v + 0.2 * pulso);

      for (let i = 0; i < N; i++) {
        let x = bx[i], y = by[i], z = bz[i], alfaTipo = 0.5, deriva = 1;
        const ti = tipo[i];

        if (ti === 2) {
          const ar = arcos[Math.floor((i - S.baseArcos) / S.parcArco)];
          const ini = ar.inicio + ar.w * t * m.orbita;
          const ang = ini + par[i] * ar.largo * (0.85 + 0.15 * Math.sin(t * 0.6 + ar.inicio));
          const co = Math.cos(ang) * ar.radio, si = Math.sin(ang) * ar.radio;
          x = ar.U[0] * co + ar.V[0] * si; y = ar.U[1] * co + ar.V[1] * si; z = ar.U[2] * co + ar.V[2] * si;
          dx[i] = x / ar.radio; dy[i] = y / ar.radio; dz[i] = z / ar.radio;
          alfaTipo = 0.6 * Math.sin(Math.PI * par[i]) ** 0.6;
        } else if (ti === 5) {
          const f = (par[i] + t * vel[i]) % 1;
          deriva = 1.02 + f * 0.7;
          alfaTipo = 0.4 * Math.sin(Math.PI * f);
        } else if (ti === 4) {
          const a = vel[i] * t, ca = Math.cos(a), sa = Math.sin(a);
          const nx = x * ca - z * sa; z = x * sa + z * ca; x = nx;
          const l = Math.hypot(x, y, z) || 1; dx[i] = x / l; dy[i] = y / l; dz[i] = z / l;
          alfaTipo = 0.55;
        } else {
          alfaTipo = ti === 3 ? 0.5 : 0.62;
        }



        const fz = ti === 2 ? par[i] * 6 + fase[i - Math.round(par[i] * (S.parcArco - 1))] : ti <= 1 ? 3 * dx[i] + 2 * dy[i] + 4 * dz[i] : fase[i];
        let s = m.radio * (1 + 0.04 * Math.sin(t * 1.3 + fz) + 0.04 * v + 0.05 * pulso);
        if (ti !== 5) s *= 1 + 0.05 * v * Math.sin(5 * y - 8 * t);
        s *= deriva;
        x = x * s + ox[i]; y = y * s + oy[i]; z = z * s + oz[i];


        const ang = S.rotY + m.torsion * y * 1.2, ca = Math.cos(ang), sa = Math.sin(ang);
        const X = x * ca - z * sa, Y = y, Z = x * sa + z * ca;


        const Y2 = Y * cx - Z * sx_, Z2 = Y * sx_ + Z * cx;
        const kp = D / (D - Z2), prof = clamp((Z2 + 1.4) / 2.8, 0, 1);
        S.sx[i] = c + X * kp * R;
        S.sy[i] = c - Y2 * kp * R;
        S.ss[i] = tam[i] * kp * escala * (1 + 0.3 * pulso);
        S.sa[i] = clamp(alfaTipo * (0.28 + 0.72 * prof) * brillo, 0, 1);
        const titileo = 0.5 + 0.5 * Math.sin(t * (2 + alea[i] * 5) + fase[i]);
        const h = calor[i] + m.calor + 0.55 * v * alea[i] + 0.22 * titileo * alea[i];
        S.sc[i] = h < 0.3 ? 0 : h < 0.62 ? 1 : h < 0.9 ? 2 : 3;
      }
    };

    return S;
  }



  function crearSprites(nombre) {
    const paleta = PALETAS[nombre] || PALETAS.dorado;
    return paleta.map(([r, g, b]) => {
      const cv = document.createElement("canvas");
      cv.width = cv.height = 48;
      const x = cv.getContext("2d");
      const gr = x.createRadialGradient(24, 24, 0, 24, 24, 24);
      gr.addColorStop(0, `rgba(${Math.min(255, r + 40)},${Math.min(255, g + 40)},${Math.min(255, b + 40)},1)`);
      gr.addColorStop(0.25, `rgba(${r},${g},${b},0.75)`);
      gr.addColorStop(1, `rgba(${r},${g},${b},0)`);
      x.fillStyle = gr; x.fillRect(0, 0, 48, 48);
      return cv;
    });
  }

  function pintar(ctx, S, sprites, lado, paso) {
    const escala = lado / 520, paleta = PALETAS[S.paleta] || PALETAS.dorado;
    ctx.globalCompositeOperation = "lighter";


    const [rr, gg, bb] = paleta[0], cc = lado / 2, nuc = lado * 0.36;
    const gn = ctx.createRadialGradient(cc, cc, 0, cc, cc, nuc);
    const fuerza = clamp(0.1 + 0.12 * S.voz + 0.1 * S.pulso, 0, 0.4);
    gn.addColorStop(0, `rgba(${rr},${gg},${bb},${fuerza})`);
    gn.addColorStop(1, `rgba(${rr},${gg},${bb},0)`);
    ctx.fillStyle = gn; ctx.fillRect(0, 0, lado, lado);


    ctx.lineCap = "round"; ctx.lineJoin = "round";
    for (const cu of S.curvas) {
      const [r, g, b] = paleta[cu.color];
      ctx.globalAlpha = clamp(S.m.brillo * (1 + 0.6 * S.voz), 0, 1)                                 ;
      ctx.lineWidth = cu.ancho * escala;
      ctx.strokeStyle = `rgba(${r},${g},${b},${cu.alfa})`;
      ctx.beginPath();
      for (let j = 0; j < cu.n; j++) {
        const i = cu.ini + j;
        if (j === 0) ctx.moveTo(S.sx[i], S.sy[i]); else ctx.lineTo(S.sx[i], S.sy[i]);
      }
      if (cu.cerrada) ctx.closePath();
      ctx.stroke();
    }


    for (let i = 0; i < S.N; i += paso) {
      const a = S.sa[i];
      if (a < 0.02) continue;
      const d = S.ss[i] * 3.4;
      ctx.globalAlpha = a;
      ctx.drawImage(sprites[S.sc[i]], S.sx[i] - d / 2, S.sy[i] - d / 2, d, d);
    }
    ctx.globalAlpha = 1;
  }

  return { crear, crearSprites, pintar, PALETAS };
});
