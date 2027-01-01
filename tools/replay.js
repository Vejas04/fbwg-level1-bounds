// replay.js - replay a recorded tool-assisted run of Level 1 of "Fireboy & Watergirl: Fairy Tales",
// tick by tick, inside the web build of the game. TOOL-ASSISTED: never submit such runs as human runs.
//
// Use: open the game page, set the browser viewport to 1280x1040 (the mouse coordinates of the fairy
// drags are converted through the current viewport), paste this file into the developer console, then
//   const run = await (await fetch(URL_OF_THE_RUN_JSON)).json();   // results/run_771.json, or paste the object
//   await FBWG.replay(run);          // -> {finished: true, ticks: 771, ...}
//
// A run file holds {ticks, actions, ev}: actions[t] = 6*fireboy + watergirl with the codes
// 0 left, 1 none, 2 right, 3 left+jump, 4 jump, 5 right+jump; ev = [[tick, type, x, y], ...] with
// type 0 mouse down, 1 mouse move, 2 mouse up, and x, y in level coordinates (pixels).
(() => {
  const top = window;
  const w = top.frames.length && top.frames[0].Phaser ? top.frames[0] : top;   // the game window
  const g = w.Phaser.GAMES[0];
  const LevelClass = top.__FBWG_Level || (top.__FBWG_Level = g.state.states.level.constructor);
  const LEVEL1 = { id: 1, x: 0.5, y: 0.4667, filename: 'tutorials/levels/fairies_000.json', time: 999,
    mobileTime: 999, required: 0, type: 'normal', _id: '1', initial: true, locked: false, state: 4,
    totalDiamonds: 2 };
  const ACT = [[-1, 0], [0, 0], [1, 0], [-1, 1], [0, 1], [1, 1]];
  const TYPES = ['mousedown', 'mousemove', 'mouseup'];
  const KEYS = { fb: { l: ['ArrowLeft', 37, 'ArrowLeft'], r: ['ArrowRight', 39, 'ArrowRight'], u: ['ArrowUp', 38, 'ArrowUp'] },
                 wg: { l: ['KeyA', 65, 'a'], r: ['KeyD', 68, 'd'], u: ['KeyW', 87, 'w'] } };
  const mul = a => () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a);
    t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };

  const F = { w, g, T: 0, tick: 0, ACT };
  F.L = () => g.state.states.level;
  F.ob = i => Object.values(F.L().objects)[i];
  F.fairy = i => { const f = F.L().fairies[i], p = f.body.data.GetPosition(), v = f.body.data.GetLinearVelocity();
    return { x: -p.x * 32, y: -p.y * 32, vx: -v.x * 32, vy: -v.y * 32, f }; };
  F.client = (wx, wy) => { const r = F.L().root, c = g.camera.scale, W = w.innerWidth, H = w.innerHeight;
    const cx = (wx * r.scale.x + r.x + g.realWidth / 2) * c.x, cy = (wy * r.scale.y + r.y + g.realHeight / 2) * c.y;
    return { clientX: Math.max(1, Math.min(W - 1, cx)), clientY: Math.max(1, Math.min(H - 1, cy)) }; };
  F.mouse = (type, wx, wy) => {
    const p = F.client(wx, wy);
    const e = new w.MouseEvent(type, { clientX: p.clientX, clientY: p.clientY, button: 0,
      buttons: type === 'mouseup' ? 0 : 1, bubbles: true, cancelable: true });
    w.document.getElementById('hammer').dispatchEvent(e);
  };
  F.key = (who, k, on) => { const c = who === 'fb' ? F.L().pers1 : F.L().pers2, n = { l: 'left', r: 'right', u: 'up' }[k];
    if (c.cursors[n].isDown === on) return; const [code, keyCode, key] = KEYS[who][k];
    w.document.body.dispatchEvent(new w.KeyboardEvent(on ? 'keydown' : 'keyup',
      { key, code, keyCode, which: keyCode, bubbles: true, cancelable: true })); };
  F.setKeys = (fb, wg) => { for (const [who, a] of [['fb', fb], ['wg', wg]]) { const [d, u] = ACT[a];
    F.key(who, 'l', d < 0); F.key(who, 'r', d > 0); F.key(who, 'u', u === 1); } };
  // advance the game by exactly one 60 Hz logic tick (the game's own animation loop is stopped)
  F.advance = () => { F.T += 1000 / 60; const t = g.time; t.time = t.now = F.T; t.elapsed = t.elapsedMS = 1000 / 60;
    t.physicsElapsed = 1 / 60; t.physicsElapsedMS = 1000 / 60; g._paused = false; g.updateLogic(t.desiredFpsMult); };
  F.load = async (seed = 7) => {
    g.raf.stop();
    const o = F.L();
    try { ['fb', 'wg'].forEach(x => ['l', 'r', 'u'].forEach(k => F.key(x, k, false))); } catch (e) {}
    try { o.ui && o.ui.clock && o.ui.clock.destroy(true); } catch (e) {}
    try { g.AdManager.unregisterTimedAdListener(o.showPauseMenu); } catch (e) {}
    // keep repeated reloads from piling up listeners (each level adds a window keydown handler that
    // keeps the whole old level alive: about 20 MB per reload if it is not removed)
    w.$(w).off('keydown'); w.$(w).on('keydown', a => { if (a.keyCode === 40 || a.keyCode === 38) a.preventDefault(); });
    w.$('#hammer').off('mousemove touchmove');
    const tm = (g.TouchManager && g.TouchManager.events) || {}; Object.keys(tm).forEach(k => tm[k] = []);
    const snd = g.sound._sounds; if (snd.length > 60) snd.splice(30, snd.length - 60);
    [g.onPause, g.onResume].forEach(s => { const b = s && s._bindings; if (b && b.length > 6) b.splice(3, b.length - 6); });
    F.T = 1e7; g.time.time = g.time.now = 1e7;
    const Lv = new LevelClass(), done = Lv.loadComplete;
    Lv.loadComplete = function () { w.Math.random = mul(seed); g.rnd.sow([seed]); F.T = 2e7; g.time.time = g.time.now = 2e7;
      return done.apply(this, arguments); };
    g.state.add('level', Lv); g._paused = false; g.state.start('level', true, false, { ...LEVEL1 });
    const t0 = performance.now();
    while (!(g.state.current === 'level' && F.L() === Lv && Lv.loadCompleted && Lv.pers1 && Lv.levelStarted)) {
      F.advance(); await new Promise(r => setTimeout(r, 4));
      if (performance.now() - t0 > 20000) throw new Error('load timeout');
    }
    Lv.gameOver = () => { Lv.__dead = true; }; g.sound.mute = true; Lv.camManager.camFreeze = false;
    g.physics.box2d.paused = false; F.T = 3e7; g.time.time = g.time.now = 3e7; F.tick = 0;
  };
  // one tick of a run: mouse events of this tick, key states, one logic tick, timers
  F.step = (evs, fb, wg) => {
    for (const [type, x, y] of evs || []) { if (type === 0) g.stage.updateTransform(); F.mouse(TYPES[type], x, y); }
    F.setKeys(fb, wg); F.advance(); try { g.time.events.update(F.T); } catch (e) {} F.tick++;
  };
  F.byTick = ev => { const M = []; for (const [t, type, x, y] of ev) (M[t] || (M[t] = [])).push([type, x, y]); return M; };
  F.char = who => { const c = who === 'fb' ? F.L().pers1 : F.L().pers2, p = c.body.data.GetPosition(), v = c.body.data.GetLinearVelocity();
    return { x: -p.x * 32, y: -p.y * 32, vx: -v.x * 32, vy: -v.y * 32, c }; };
  F.status = () => { const L = F.L(), d = p => !!(p.data && p.data.diamonds > 0);
    return { tick: F.tick, fbDiamond: d(L.pers1), wgDiamond: d(L.pers2), fbInDoor: !!L.door1.isOpen, wgInDoor: !!L.door2.isOpen,
      fbDone: !!L.door1.isUp, wgDone: !!L.door2.isUp, dead: !!(L.pers1.isDead || L.pers2.isDead) }; };
  F.replay = async (run, opts = {}) => {
    await F.load(opts.seed ?? 7);
    const M = F.byTick(run.ev), n = opts.ticks ?? run.actions.length, log = {};
    for (let t = 0; t < n; t++) {
      const a = run.actions[t] ?? 7;
      F.step(M[t], Math.floor(a / 6), a % 6);
      const s = F.status();
      for (const k of Object.keys(s)) if (s[k] === true && !(k in log)) log[k] = F.tick;
      if (opts.onTick) await opts.onTick(t, s);
      if (s.dead) return { finished: false, dead: true, ticks: F.tick, log };
      if (s.fbDone && s.wgDone) return { finished: true, ticks: F.tick, seconds: F.tick / 60, log };
    }
    return { finished: false, ticks: F.tick, log };
  };
  top.FBWG = F;
  return 'FBWG ready';
})();
