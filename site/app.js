(() => {
  const shell = document.getElementById('game-shell');
  const canvas = document.getElementById('race-scene');
  const ctx = canvas.getContext('2d', { alpha: false });
  const menuScreen = document.getElementById('menu-screen');
  const pauseScreen = document.getElementById('pause-screen');
  const finishScreen = document.getElementById('finish-screen');
  const raceHud = document.getElementById('race-hud');
  const raceActions = document.getElementById('race-actions');
  const touchControls = document.getElementById('touch-controls');
  const helpBackdrop = document.getElementById('help-backdrop');
  const orientationShield = document.getElementById('orientation-shield');
  const reduceMotion = window.matchMedia('(prefers-reduced-motion: reduce)');

  const ui = {
    start: document.getElementById('start-button'),
    menuHelp: document.getElementById('menu-help-button'),
    help: document.getElementById('help-button'),
    closeHelp: document.getElementById('close-help-button'),
    gotIt: document.getElementById('got-it-button'),
    fullscreen: document.getElementById('fullscreen-button'),
    pause: document.getElementById('pause-button'),
    quit: document.getElementById('quit-button'),
    resume: document.getElementById('resume-button'),
    restart: document.getElementById('restart-button'),
    again: document.getElementById('again-button'),
    finishMenu: document.getElementById('finish-menu-button'),
    continuePortrait: document.getElementById('continue-portrait-button'),
    time: document.getElementById('time-value'),
    herring: document.getElementById('herring-value'),
    best: document.getElementById('best-value'),
    status: document.getElementById('status-text'),
    finishHerring: document.getElementById('finish-herring'),
    finishSummary: document.getElementById('finish-summary'),
  };

  const input = { left: false, right: false, paddle: false, brake: false, jump: false, trick: false };
  const runSeconds = 60;
  const storageKey = 'tux-racer-browser-best-v1';
  const state = {
    mode: 'menu',
    elapsed: 0,
    herring: 0,
    best: loadBest(),
    playerX: 0.5,
    steer: 0,
    scroll: 0,
    jumpStarted: 0,
    jumpUntil: 0,
    jumpDuration: 0,
    trickStarted: 0,
    trickUntil: 0,
    pauseStarted: 0,
    orientationDismissed: false,
    gamepadJump: false,
    gamepadTrick: false,
    gamepadPause: false,
    fishes: [],
    snow: [],
    lastFrame: 0,
  };

  let width = 1;
  let height = 1;
  let pixelRatio = 1;
  let previousFocus = null;

  function loadBest() {
    try {
      const value = Number(window.localStorage.getItem(storageKey));
      return Number.isFinite(value) && value > 0 ? value : 0;
    } catch (_) {
      return 0;
    }
  }

  function saveBest(value) {
    try { window.localStorage.setItem(storageKey, String(value)); } catch (_) { /* Storage can be disabled. */ }
  }

  function clamp(value, min, max) { return Math.max(min, Math.min(max, value)); }
  function formatTime(seconds) {
    const safe = Math.max(0, Math.floor(seconds));
    return `${String(Math.floor(safe / 60)).padStart(2, '0')}:${String(safe % 60).padStart(2, '0')}`;
  }

  function setMode(mode) {
    state.mode = mode;
    shell.dataset.mode = mode;
    menuScreen.hidden = mode !== 'menu';
    pauseScreen.hidden = mode !== 'paused';
    finishScreen.hidden = mode !== 'finished';
    raceActions.hidden = mode !== 'racing';
    touchControls.hidden = mode !== 'racing';
    raceHud.setAttribute('aria-hidden', 'false');
    ui.status.textContent = ({ menu: 'READY TO RACE', racing: 'IN THE RUN', paused: 'PAUSED', finished: 'FINISH LINE' })[mode];
  }

  function resetInput() {
    for (const key of Object.keys(input)) input[key] = false;
  }

  function makeFish() {
    const lanes = [-0.68, -0.35, 0.02, 0.39, 0.68];
    state.fishes = Array.from({ length: 7 }, (_, index) => ({
      z: (index * 0.151 + 0.075) % 0.95,
      lane: lanes[(index * 3 + 1) % lanes.length],
      spin: index * 1.7,
      caught: false,
    }));
  }

  function startRace() {
    state.elapsed = 0;
    state.herring = 0;
    state.playerX = 0.5;
    state.steer = 0;
    state.scroll = 0;
    state.jumpStarted = 0;
    state.jumpUntil = 0;
    state.trickStarted = 0;
    state.trickUntil = 0;
    resetInput();
    makeFish();
    setMode('racing');
    updateHud();
  }

  function pauseRace() {
    if (state.mode !== 'racing') return;
    state.pauseStarted = performance.now();
    resetInput();
    setMode('paused');
    ui.resume.focus({ preventScroll: true });
  }

  function resumeRace() {
    if (state.mode !== 'paused') return;
    setMode('racing');
    ui.pause.focus({ preventScroll: true });
  }

  function exitToMenu() {
    resetInput();
    state.elapsed = 0;
    state.herring = 0;
    state.playerX = 0.5;
    setMode('menu');
    updateHud();
    ui.start.focus({ preventScroll: true });
  }

  function finishRace() {
    if (state.mode !== 'racing') return;
    resetInput();
    if (!state.best || state.elapsed < state.best) {
      state.best = state.elapsed;
      saveBest(state.best);
    }
    ui.finishHerring.textContent = String(state.herring).padStart(3, '0');
    ui.finishSummary.textContent = `You made it down Bunny Hill in ${formatTime(state.elapsed)}.`;
    setMode('finished');
    updateHud();
    document.getElementById('again-button').focus({ preventScroll: true });
  }

  function updateHud() {
    ui.time.textContent = formatTime(state.elapsed);
    ui.herring.textContent = String(state.herring).padStart(3, '0');
    ui.best.textContent = state.best ? formatTime(state.best) : '—';
  }

  function openHelp() {
    previousFocus = document.activeElement;
    helpBackdrop.hidden = false;
    helpBackdrop.querySelector('[role="dialog"]').focus({ preventScroll: true });
  }

  function closeHelp() {
    if (helpBackdrop.hidden) return;
    helpBackdrop.hidden = true;
    if (previousFocus && typeof previousFocus.focus === 'function') previousFocus.focus({ preventScroll: true });
  }

  function triggerJump() {
    const now = performance.now();
    state.jumpStarted = now;
    state.jumpDuration = 720;
    state.jumpUntil = now + state.jumpDuration;
    state.trickUntil = 0;
  }

  function releaseJump() {
    if (!state.jumpStarted) return;
    const held = clamp((performance.now() - state.jumpStarted) / 1000, 0, 1.15);
    state.jumpDuration = 520 + held * 500;
    state.jumpUntil = performance.now() + state.jumpDuration;
    state.jumpStarted = 0;
  }

  function triggerTrick() {
    const now = performance.now();
    state.trickStarted = now;
    state.trickUntil = now + 900;
    state.jumpDuration = 900;
    state.jumpUntil = now + 900;
  }

  function resizeCanvas() {
    const rect = canvas.getBoundingClientRect();
    width = Math.max(1, rect.width);
    height = Math.max(1, rect.height);
    pixelRatio = Math.min(window.devicePixelRatio || 1, 2);
    const targetWidth = Math.round(width * pixelRatio);
    const targetHeight = Math.round(height * pixelRatio);
    if (canvas.width !== targetWidth || canvas.height !== targetHeight) {
      canvas.width = targetWidth;
      canvas.height = targetHeight;
    }
    ctx.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
    seedSnow();
  }

  function seedSnow() {
    let seed = 41;
    const random = () => { seed = (seed * 16807) % 2147483647; return (seed - 1) / 2147483646; };
    state.snow = Array.from({ length: Math.min(78, Math.max(34, Math.round(width / 15))) }, (_, index) => ({
      x: random() * width,
      y: random() * height,
      depth: 0.3 + random() * 0.9,
      drift: random() * Math.PI * 2,
      size: 0.7 + random() * 1.8,
      phase: index * 0.3,
    }));
  }

  function drawCloud(x, y, scale, alpha) {
    ctx.save();
    ctx.globalAlpha = alpha;
    ctx.fillStyle = '#f4fbff';
    ctx.beginPath();
    ctx.ellipse(x, y, scale * 0.72, scale * 0.23, 0, 0, Math.PI * 2);
    ctx.ellipse(x - scale * 0.29, y - scale * 0.11, scale * 0.31, scale * 0.22, 0, 0, Math.PI * 2);
    ctx.ellipse(x + scale * 0.05, y - scale * 0.19, scale * 0.36, scale * 0.3, 0, 0, Math.PI * 2);
    ctx.ellipse(x + scale * 0.38, y - scale * 0.07, scale * 0.29, scale * 0.2, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.restore();
  }

  function drawMountain(points, base, color, snowColor, peakIndexes) {
    ctx.beginPath();
    ctx.moveTo(0, height * base);
    points.forEach(([x, y]) => ctx.lineTo(width * x, height * y));
    ctx.lineTo(width, height * base);
    ctx.closePath();
    const gradient = ctx.createLinearGradient(0, height * 0.2, 0, height * base);
    gradient.addColorStop(0, color);
    gradient.addColorStop(1, '#315778');
    ctx.fillStyle = gradient;
    ctx.fill();

    ctx.fillStyle = snowColor;
    peakIndexes.forEach(([x, y, size]) => {
      ctx.beginPath();
      ctx.moveTo(width * (x - size), height * (y + size * 1.12));
      ctx.lineTo(width * x, height * y);
      ctx.lineTo(width * (x + size), height * (y + size * 1.16));
      ctx.lineTo(width * (x + size * 0.2), height * (y + size * .83));
      ctx.lineTo(width * (x + size * .05), height * (y + size * 1.02));
      ctx.lineTo(width * (x - size * .2), height * (y + size * .79));
      ctx.closePath();
      ctx.globalAlpha = .78;
      ctx.fill();
      ctx.globalAlpha = 1;
    });
  }

  function drawPine(x, y, size, opacity = 1) {
    ctx.save();
    ctx.globalAlpha = opacity;
    ctx.fillStyle = '#e8f7ff';
    ctx.beginPath();
    ctx.moveTo(x, y - size);
    ctx.lineTo(x - size * .42, y + size * .15);
    ctx.lineTo(x + size * .42, y + size * .15);
    ctx.closePath();
    ctx.fill();
    ctx.fillStyle = '#286081';
    ctx.beginPath();
    ctx.moveTo(x, y - size * .76);
    ctx.lineTo(x - size * .36, y + size * .07);
    ctx.lineTo(x + size * .36, y + size * .07);
    ctx.closePath();
    ctx.fill();
    ctx.fillStyle = '#183e5a';
    ctx.fillRect(x - size * .055, y + size * .02, size * .11, size * .24);
    ctx.restore();
  }

  function horizonRatio() {
    return shell.dataset.camera === '3' ? .39 : shell.dataset.camera === '2' ? .5 : .47;
  }

  function roadAt(depth, curve) {
    const horizon = height * horizonRatio();
    const center = width * (.51 + Math.sin(state.scroll * .001 + depth * 2.7) * .035) + curve * depth * .3;
    const half = width * (.025 + depth * .63);
    return { x: center, y: horizon + Math.pow(depth, 1.56) * (height - horizon), half };
  }

  function drawHerring(x, y, size, spin) {
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(Math.sin(spin) * .12);
    ctx.shadowColor = 'rgba(255, 202, 81, .7)';
    ctx.shadowBlur = size * .9;
    ctx.fillStyle = '#ffd96e';
    ctx.beginPath();
    ctx.ellipse(0, 0, size * .64, size * .29, 0, 0, Math.PI * 2);
    ctx.moveTo(-size * .49, 0);
    ctx.lineTo(-size, -size * .39);
    ctx.lineTo(-size * .91, 0);
    ctx.lineTo(-size, size * .39);
    ctx.closePath();
    ctx.fill();
    ctx.shadowBlur = 0;
    ctx.fillStyle = '#f69f39';
    ctx.beginPath();
    ctx.arc(size * .36, -size * .035, Math.max(1, size * .05), 0, Math.PI * 2);
    ctx.fill();
    ctx.strokeStyle = 'rgba(255,255,255,.65)';
    ctx.lineWidth = Math.max(1, size * .055);
    ctx.beginPath();
    ctx.moveTo(-size * .17, -size * .2);
    ctx.lineTo(-size * .08, size * .2);
    ctx.stroke();
    ctx.restore();
  }

  function drawPenguin(x, y, size, steer, now) {
    const jumping = state.jumpUntil > now;
    let lift = 0;
    if (jumping && state.jumpDuration > 0) {
      const elapsed = 1 - (state.jumpUntil - now) / state.jumpDuration;
      lift = Math.sin(clamp(elapsed, 0, 1) * Math.PI) * size * .82;
    }
    let tilt = -steer * .14;
    if (state.trickUntil > now) tilt += ((now - state.trickStarted) / 900) * Math.PI * 2;
    x += steer * width * .015;
    y -= lift;

    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(tilt);
    ctx.scale(size, size);

    ctx.fillStyle = 'rgba(5, 22, 37, .25)';
    ctx.beginPath();
    ctx.ellipse(0, .43, .48, .12, 0, 0, Math.PI * 2);
    ctx.fill();

    // Flippers and feet sit behind the belly-down body.
    ctx.fillStyle = '#101d2c';
    ctx.beginPath();
    ctx.ellipse(-.39, .08, .12, .28, -.62, 0, Math.PI * 2);
    ctx.ellipse(.39, .08, .12, .28, .62, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#f5a43d';
    ctx.beginPath();
    ctx.ellipse(-.22, .38, .18, .075, -.17, 0, Math.PI * 2);
    ctx.ellipse(.22, .38, .18, .075, .17, 0, Math.PI * 2);
    ctx.fill();

    ctx.fillStyle = '#111c2b';
    ctx.beginPath();
    ctx.ellipse(0, .02, .44, .42, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#f4fbff';
    ctx.beginPath();
    ctx.ellipse(0, .12, .29, .27, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#101b29';
    ctx.beginPath();
    ctx.ellipse(0, -.17, .32, .29, 0, Math.PI, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#f8fcff';
    ctx.beginPath();
    ctx.ellipse(-.12, -.2, .052, .067, 0, 0, Math.PI * 2);
    ctx.ellipse(.12, -.2, .052, .067, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#152334';
    ctx.beginPath();
    ctx.arc(-.112, -.194, .025, 0, Math.PI * 2);
    ctx.arc(.128, -.194, .025, 0, Math.PI * 2);
    ctx.fill();
    ctx.fillStyle = '#ffad46';
    ctx.beginPath();
    ctx.moveTo(-.075, -.09);
    ctx.lineTo(.075, -.09);
    ctx.lineTo(0, .015);
    ctx.closePath();
    ctx.fill();
    ctx.restore();
  }

  function drawScene(now) {
    const t = now * .001;
    const running = state.mode === 'racing';
    const motion = reduceMotion.matches ? 0 : t;
    const sky = ctx.createLinearGradient(0, 0, 0, height);
    sky.addColorStop(0, '#56a8d4');
    sky.addColorStop(.37, '#bde5f5');
    sky.addColorStop(.62, '#dceef6');
    sky.addColorStop(1, '#84b5ce');
    ctx.fillStyle = sky;
    ctx.fillRect(0, 0, width, height);

    const sunX = width * .79;
    const sunY = height * .19;
    const sunGlow = ctx.createRadialGradient(sunX, sunY, 3, sunX, sunY, Math.min(width, height) * .21);
    sunGlow.addColorStop(0, 'rgba(255, 250, 218, .92)');
    sunGlow.addColorStop(.18, 'rgba(255, 244, 201, .47)');
    sunGlow.addColorStop(1, 'rgba(255, 240, 194, 0)');
    ctx.fillStyle = sunGlow;
    ctx.fillRect(sunX - height * .3, sunY - height * .3, height * .6, height * .6);
    ctx.fillStyle = 'rgba(255, 250, 225, .86)';
    ctx.beginPath(); ctx.arc(sunX, sunY, Math.min(width, height) * .027, 0, Math.PI * 2); ctx.fill();

    drawCloud(width * (.21 + Math.sin(motion * .04) * .015), height * .18, Math.min(width, height) * .12, .37);
    drawCloud(width * (.58 - Math.sin(motion * .025) * .016), height * .27, Math.min(width, height) * .087, .22);

    drawMountain([[0, .47], [.09, .34], [.17, .42], [.29, .20], [.38, .39], [.50, .16], [.62, .41], [.74, .22], [.85, .42], [.94, .27], [1, .43]], .53, '#769fbc', '#f0f9fc', [[.29, .20, .10], [.50, .16, .12], [.74, .22, .10], [.94, .27, .07]]);
    drawMountain([[0, .56], [.10, .42], [.20, .51], [.34, .31], [.45, .48], [.58, .28], [.72, .49], [.83, .33], [1, .51]], .58, '#426f92', '#e7f5fb', [[.34, .31, .095], [.58, .28, .105], [.83, .33, .09]]);

    const horizon = height * horizonRatio();
    const ridge = ctx.createLinearGradient(0, horizon, 0, height);
    ridge.addColorStop(0, '#eaf8fc');
    ridge.addColorStop(.36, '#b7d9e8');
    ridge.addColorStop(1, '#6a99b5');
    ctx.fillStyle = ridge;
    ctx.beginPath();
    ctx.moveTo(0, horizon + height * .035);
    ctx.bezierCurveTo(width * .2, horizon - height * .055, width * .34, horizon + height * .07, width * .5, horizon + height * .015);
    ctx.bezierCurveTo(width * .68, horizon - height * .04, width * .83, horizon + height * .075, width, horizon + height * .01);
    ctx.lineTo(width, height);
    ctx.lineTo(0, height);
    ctx.closePath();
    ctx.fill();

    const curve = Math.sin((running ? state.scroll : motion * 115) * .004) * width * .095;
    const topCenter = width * .51 + curve * .22;
    const bottomCenter = width * .5 - curve * .32;
    const track = ctx.createLinearGradient(0, horizon, 0, height);
    track.addColorStop(0, '#f8fdff');
    track.addColorStop(.45, '#eaf7fc');
    track.addColorStop(1, '#c5e3f0');
    ctx.beginPath();
    ctx.moveTo(topCenter - width * .025, horizon);
    ctx.bezierCurveTo(topCenter - width * .08, height * .63, bottomCenter - width * .34, height * .79, bottomCenter - width * .76, height * 1.03);
    ctx.lineTo(bottomCenter + width * .76, height * 1.03);
    ctx.bezierCurveTo(bottomCenter + width * .34, height * .79, topCenter + width * .08, height * .63, topCenter + width * .025, horizon);
    ctx.closePath();
    ctx.fillStyle = track;
    ctx.fill();

    // Soft blue shadows make the course read like a shallow, groomed half-pipe.
    ctx.strokeStyle = 'rgba(75, 130, 164, .28)';
    ctx.lineWidth = Math.max(2, width * .006);
    ctx.beginPath();
    ctx.moveTo(topCenter - width * .03, horizon);
    ctx.bezierCurveTo(topCenter - width * .1, height * .63, bottomCenter - width * .35, height * .82, bottomCenter - width * .76, height * 1.02);
    ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(topCenter + width * .03, horizon);
    ctx.bezierCurveTo(topCenter + width * .1, height * .63, bottomCenter + width * .35, height * .82, bottomCenter + width * .76, height * 1.02);
    ctx.stroke();

    // Perspective snow grooves scroll toward the player during a run.
    for (let index = 0; index < 18; index++) {
      let depth = ((index / 18) + ((running ? state.scroll : motion * 120) * .0012)) % 1;
      depth = (depth + 1) % 1;
      if (depth < .025) continue;
      const road = roadAt(depth, curve);
      const alpha = .06 + depth * .16;
      ctx.strokeStyle = `rgba(102, 154, 181, ${alpha})`;
      ctx.lineWidth = .6 + depth * 1.2;
      ctx.beginPath();
      ctx.moveTo(road.x - road.half * .78, road.y);
      ctx.lineTo(road.x + road.half * .78, road.y);
      ctx.stroke();
    }

    // Small firs along the banks give the trail scale.
    for (let side of [-1, 1]) {
      for (let index = 0; index < 12; index++) {
        const base = index / 12;
        const depth = (base + (running ? state.scroll * .00018 : motion * .018)) % 1;
        if (depth < .035) continue;
        const road = roadAt(depth, curve);
        const x = road.x + side * (road.half + width * (.025 + depth * .055));
        const size = Math.min(width, height) * (.009 + depth * .055);
        drawPine(x, road.y + size * .6, size, .34 + depth * .62);
      }
    }

    // A pair of course flags, planted near the horizon.
    const gate = roadAt(.15, curve);
    for (const side of [-1, 1]) {
      const gx = gate.x + side * gate.half * .74;
      const gy = gate.y;
      const gh = Math.min(width, height) * .07;
      ctx.strokeStyle = 'rgba(34, 66, 86, .8)';
      ctx.lineWidth = Math.max(1, gh * .045);
      ctx.beginPath(); ctx.moveTo(gx, gy); ctx.lineTo(gx, gy - gh); ctx.stroke();
      ctx.fillStyle = side < 0 ? '#ef6864' : '#ffda6b';
      ctx.beginPath(); ctx.moveTo(gx, gy - gh); ctx.lineTo(gx + side * gh * .44, gy - gh * .81); ctx.lineTo(gx, gy - gh * .62); ctx.closePath(); ctx.fill();
    }

    // Floating herrings move toward Tux; nearby ones are collected.
    for (const fish of state.fishes) {
      const road = roadAt(fish.z, curve);
      const x = road.x + fish.lane * road.half * .82;
      const size = Math.max(4, Math.min(width, height) * (.009 + fish.z * .022));
      if (!fish.caught && fish.z > .1 && fish.z < .99) drawHerring(x, road.y - size * .45, size, motion + fish.spin);
    }

    // Snow in the foreground; muted when the user has asked for reduced motion.
    for (const flake of state.snow) {
      const drift = reduceMotion.matches ? 0 : Math.sin(motion * .55 + flake.phase) * 8;
      const y = (flake.y + (reduceMotion.matches ? 0 : motion * 13 * flake.depth)) % (height + 10);
      const x = (flake.x + drift + width) % width;
      ctx.fillStyle = `rgba(248, 253, 255, ${.2 + flake.depth * .42})`;
      ctx.beginPath(); ctx.arc(x, y, flake.size, 0, Math.PI * 2); ctx.fill();
    }

    const camera = shell.dataset.camera || '1';
    const baseTuxSize = clamp(Math.min(width * .14, height * .22), 58, 142);
    const tuxSize = baseTuxSize * (camera === '2' ? 1.14 : camera === '3' ? .78 : 1);
    const tuxX = width * state.playerX;
    const tuxY = height * (camera === '2' ? .81 : camera === '3' ? .84 : .79);
    drawPenguin(tuxX, tuxY, tuxSize, state.steer, now);
  }

  function readGamepad() {
    const empty = { steer: 0, paddle: false, brake: false, jump: false, trick: false, pause: false };
    if (typeof navigator.getGamepads !== 'function') return empty;
    const pads = navigator.getGamepads();
    const pad = pads && Array.from(pads).find(Boolean);
    if (!pad) return empty;
    const button = (index) => Boolean(pad.buttons[index] && pad.buttons[index].pressed);
    const axis = Number.isFinite(pad.axes[0]) ? pad.axes[0] : 0;
    const dpad = (button(15) ? 1 : 0) - (button(14) ? 1 : 0);
    return {
      steer: Math.abs(axis) > .16 ? axis : dpad,
      paddle: button(0),
      brake: button(1),
      jump: button(2),
      trick: button(3),
      pause: button(9),
    };
  }

  function update(dt, now) {
    const pad = readGamepad();
    if (state.mode === 'racing') {
      if (pad.jump && !state.gamepadJump) triggerJump();
      if (pad.trick && !state.gamepadTrick) triggerTrick();
      if (pad.pause && !state.gamepadPause) pauseRace();
    } else if (state.mode === 'paused' && pad.pause && !state.gamepadPause) {
      resumeRace();
    }
    state.gamepadJump = pad.jump;
    state.gamepadTrick = pad.trick;
    state.gamepadPause = pad.pause;

    const keySteer = (input.right ? 1 : 0) - (input.left ? 1 : 0);
    const steer = Math.abs(pad.steer) > .01 ? pad.steer : keySteer;
    state.steer += (steer - state.steer) * Math.min(1, dt * 8);

    if (state.mode !== 'racing') return;
    state.elapsed += dt;
    const speed = 1 + (input.paddle || pad.paddle ? .42 : 0) - (input.brake || pad.brake ? .46 : 0);
    state.scroll += dt * 250 * speed;
    state.playerX = clamp(state.playerX + state.steer * dt * .42, .22, .78);

    for (const fish of state.fishes) {
      fish.z += dt * .2 * speed;
      if (!fish.caught && fish.z > .73 && fish.z < .9 && Math.abs(fish.lane * .42 - (state.playerX - .5)) < .13) {
        fish.caught = true;
        state.herring += 1;
      }
      if (fish.z > 1.08) {
        fish.z = -.03 - Math.random() * .32;
        fish.lane = [-.68, -.35, .02, .39, .68][Math.floor(Math.random() * 5)];
        fish.spin = Math.random() * 5;
        fish.caught = false;
      }
    }
    if (state.jumpUntil <= now) state.jumpUntil = 0;
    if (state.trickUntil <= now) state.trickUntil = 0;
    updateHud();
    if (state.elapsed >= runSeconds) finishRace();
  }

  function frame(now) {
    if (!state.lastFrame) state.lastFrame = now;
    const dt = Math.min(.05, Math.max(0, (now - state.lastFrame) / 1000));
    state.lastFrame = now;
    update(dt, now);
    drawScene(now);
    window.requestAnimationFrame(frame);
  }

  function updateOrientation() {
    const portraitPhone = window.innerWidth <= 760 && window.innerHeight > window.innerWidth;
    if (!portraitPhone) state.orientationDismissed = false;
    orientationShield.hidden = !portraitPhone || state.orientationDismissed;
  }

  function beginTouch(button, name) {
    button.addEventListener('pointerdown', (event) => {
      event.preventDefault();
      input[name] = true;
      button.classList.add('is-pressed');
      if (button.setPointerCapture) button.setPointerCapture(event.pointerId);
    });
    const end = (event) => {
      if (event) event.preventDefault();
      input[name] = false;
      button.classList.remove('is-pressed');
    };
    button.addEventListener('pointerup', end);
    button.addEventListener('pointercancel', end);
    button.addEventListener('lostpointercapture', end);
    button.addEventListener('keydown', (event) => {
      if ((event.key === ' ' || event.key === 'Enter') && !event.repeat) {
        event.preventDefault();
        input[name] = true;
        button.classList.add('is-pressed');
      }
    });
    button.addEventListener('keyup', end);
    button.addEventListener('blur', end);
    button.addEventListener('contextmenu', (event) => event.preventDefault());
  }

  ui.start.addEventListener('click', startRace);
  ui.menuHelp.addEventListener('click', openHelp);
  ui.help.addEventListener('click', openHelp);
  ui.closeHelp.addEventListener('click', closeHelp);
  ui.gotIt.addEventListener('click', closeHelp);
  ui.fullscreen.addEventListener('click', async () => {
    try {
      if (!document.fullscreenElement) await shell.requestFullscreen();
      else await document.exitFullscreen();
    } catch (_) {
      ui.fullscreen.title = 'Fullscreen is not available in this browser';
    }
  });
  ui.pause.addEventListener('click', pauseRace);
  ui.quit.addEventListener('click', exitToMenu);
  ui.resume.addEventListener('click', resumeRace);
  ui.restart.addEventListener('click', startRace);
  ui.again.addEventListener('click', startRace);
  ui.finishMenu.addEventListener('click', exitToMenu);
  ui.continuePortrait.addEventListener('click', () => { state.orientationDismissed = true; orientationShield.hidden = true; });

  document.querySelectorAll('[data-control]').forEach((button) => beginTouch(button, button.dataset.control));
  document.querySelectorAll('[data-action="jump"]').forEach((button) => {
    button.addEventListener('pointerdown', (event) => { event.preventDefault(); triggerJump(); button.classList.add('is-pressed'); });
    button.addEventListener('pointerup', (event) => { event.preventDefault(); releaseJump(); button.classList.remove('is-pressed'); });
    button.addEventListener('pointercancel', () => { releaseJump(); button.classList.remove('is-pressed'); });
    button.addEventListener('click', (event) => { if (event.detail === 0) triggerJump(); });
  });
  document.querySelectorAll('[data-action="trick"]').forEach((button) => button.addEventListener('click', triggerTrick));

  helpBackdrop.addEventListener('click', (event) => { if (event.target === helpBackdrop) closeHelp(); });
  window.addEventListener('keydown', (event) => {
    const key = event.key;
    const lower = key.toLowerCase();
    if (key === 'Escape' && !helpBackdrop.hidden) { event.preventDefault(); closeHelp(); return; }
    if (key === 'Escape' && (state.mode === 'racing' || state.mode === 'paused')) { event.preventDefault(); exitToMenu(); return; }
    if (!helpBackdrop.hidden) return;
    const focusedControl = event.target instanceof Element && event.target.closest('button, a, [role="button"]');
    if (key === ' ' && focusedControl) return;

    if (['ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown', ' '].includes(key)) event.preventDefault();
    if ((key === 'Enter' || key === ' ') && state.mode === 'menu' && helpBackdrop.hidden) {
      if (event.target && event.target.tagName !== 'BUTTON') startRace();
    }
    if (state.mode === 'racing' || state.mode === 'paused') {
      if (key === 'ArrowLeft' || lower === 'j' || lower === 'a') input.left = true;
      if (key === 'ArrowRight' || lower === 'l') input.right = true;
      if (key === 'ArrowUp' || lower === 'i' || lower === 'w') input.paddle = true;
      if (key === 'ArrowDown' || key === ' ' || lower === 'k' || lower === 's') input.brake = true;
      if (lower === 'e' && !event.repeat && state.mode === 'racing') { state.jumpStarted = performance.now(); input.jump = true; }
      if (lower === 'd' && !event.repeat) {
        input.trick = true;
        if (state.mode === 'racing' && (input.left || input.right)) triggerTrick();
      }
      if ((key === 'ArrowLeft' || key === 'ArrowRight' || lower === 'j' || lower === 'l' || lower === 'a') && input.trick && state.mode === 'racing') triggerTrick();
      if (['1', '2', '3'].includes(key)) shell.dataset.camera = key;
      if (lower === 'p' && state.mode === 'racing') pauseRace();
      else if (lower === 'p' && state.mode === 'paused') resumeRace();
      if (lower === 'q' && (state.mode === 'racing' || state.mode === 'paused')) exitToMenu();
    }
  }, { passive: false });

  window.addEventListener('keyup', (event) => {
    const key = event.key;
    const lower = key.toLowerCase();
    if (key === 'ArrowLeft' || lower === 'j' || lower === 'a') input.left = false;
    if (key === 'ArrowRight' || lower === 'l') input.right = false;
    if (key === 'ArrowUp' || lower === 'i' || lower === 'w') input.paddle = false;
    if (key === 'ArrowDown' || key === ' ' || lower === 'k' || lower === 's') input.brake = false;
    if (lower === 'e') { input.jump = false; releaseJump(); }
    if (lower === 'd') input.trick = false;
  });

  window.addEventListener('resize', () => { resizeCanvas(); updateOrientation(); });
  window.addEventListener('orientationchange', updateOrientation);
  document.addEventListener('fullscreenchange', () => {
    ui.fullscreen.setAttribute('aria-label', document.fullscreenElement ? 'Exit fullscreen' : 'Enter fullscreen');
  });

  state.best = loadBest();
  makeFish();
  updateHud();
  resizeCanvas();
  updateOrientation();
  setMode('menu');
  window.requestAnimationFrame(frame);
})();
