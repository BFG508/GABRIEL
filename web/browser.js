// The part of the game that only a browser can do: the canvas, the keys, the
// fingers, the sound and the saves. The functions are for the C files of this
// folder, which Emscripten joins with this one.
addToLibrary({
  $page: {
    canvas: null,
    phone: false,
    events: [],             // What the player did since the last image: [kind, ...numbers].
    size: null,             // A new size for the canvas: [width, height, left, top, right, bottom].
    wantsFull: false,       // The next touch fills the screen.
    leaving: false,         // The game itself asked to leave the full screen.
    marks: [],              // Milliseconds between the last images of the screen.
    lastMark: 0,
    turn: null,             // A channel that gives the turn back to the browser for a moment.
    gravity: null,
    sound: null,
    soundState: '',
    soundRate: 0,
    soundEnd: 0,            // When the sound that is already waiting ends.
    soundLead: 0.08,        // Seconds of sound that wait their turn.
    kind: { KEY: 1, LETTER: 2, POINT: 3, WHEEL: 4, FOCUS: 5, FULL: 6 },

    // The same numbers as KeyboardKey in raylib. They are places on the keyboard, whatever its
    // language. F11 is not here, because every browser already fills the screen with it.
    keys: (() => {
      const keys = { Space: 32, Minus: 45, Period: 46, Escape: 256, Enter: 257, Tab: 258, Backspace: 259, Delete: 261, ArrowRight: 262, ArrowLeft: 263, ArrowDown: 264, ArrowUp: 265, PageUp: 266, PageDown: 267, NumpadEnter: 335, ShiftLeft: 340, ShiftRight: 344 };
      for (let i = 0; i < 26; i++) keys['Key' + String.fromCharCode(65 + i)] = 65 + i;
      for (let i = 0; i < 10; i++) keys['Digit' + i] = 48 + i;
      return keys;
    })(),

    // The edges that a notch or a rounded corner hides.
    readEdge: (side) => parseFloat(getComputedStyle(document.documentElement).getPropertyValue('--edge-' + side)) || 0,

    measure: () => {
      const scale = window.devicePixelRatio || 1, box = page.canvas.getBoundingClientRect();
      const width = Math.max(Math.round(box.width * scale), 1), height = Math.max(Math.round(box.height * scale), 1);
      page.size = [width, height, page.readEdge('left') * scale, page.readEdge('top') * scale, page.readEdge('right') * scale, page.readEdge('bottom') * scale];
    },

    point: (event, down) => {
      const box = page.canvas.getBoundingClientRect();
      const x = (event.clientX - box.left) * page.canvas.width / box.width, y = (event.clientY - box.top) * page.canvas.height / box.height;
      page.events.push([page.kind.POINT, down, page.phone ? event.pointerId : -1, x, y, event.pointerType === 'mouse' ? event.button : 0]);
    },

    isFull: () => !!(document.fullscreenElement || document.webkitFullscreenElement),

    fill: () => {
      const root = document.documentElement, ask = root.requestFullscreen || root.webkitRequestFullscreen;
      if (!ask || page.isFull()) return;
      Promise.resolve(ask.call(root, { navigationUI: 'hide' })).then(() => {
        // Escape pauses the flight instead of leaving the full screen, and a phone stays on its side.
        if (navigator.keyboard && navigator.keyboard.lock) navigator.keyboard.lock(['Escape']).catch(() => {});
        if (page.phone && screen.orientation && screen.orientation.lock) screen.orientation.lock('landscape').catch(() => {});
      }).catch(() => page.events.push([page.kind.FULL, 0, 1]));
    },

    wakeSound: () => { if (page.sound && page.sound.state !== 'running' && !document.hidden) page.sound.resume().catch(() => {}); },

    // While it works, a phone does not switch its screen off.
    keepAwake: () => { if (page.phone && navigator.wakeLock && !document.hidden) navigator.wakeLock.request('screen').catch(() => {}); },

    listen: () => {
      const canvas = page.canvas, options = { passive: false };
      window.addEventListener('keydown', (event) => {
        page.wakeSound();
        if (event.ctrlKey || event.metaKey || event.altKey) return;     // They belong to the browser.
        const key = page.keys[event.code];
        if (key !== undefined) event.preventDefault();
        if (event.repeat) return;
        if (key !== undefined) page.events.push([page.kind.KEY, 1, key]);
        if (event.key.length === 1) page.events.push([page.kind.LETTER, event.key.charCodeAt(0)]);
      });
      window.addEventListener('keyup', (event) => {
        const key = page.keys[event.code];
        if (key !== undefined) page.events.push([page.kind.KEY, 0, key]);
      });
      canvas.addEventListener('pointerdown', (event) => {
        event.preventDefault();
        window.focus();
        canvas.setPointerCapture(event.pointerId);
        page.point(event, 1);
      });
      canvas.addEventListener('pointermove', (event) => page.point(event, 2));
      canvas.addEventListener('pointerup', (event) => {
        page.point(event, 0);
        page.wakeSound();
        if (!page.wantsFull) return;
        page.wantsFull = false;
        page.fill();
      });
      canvas.addEventListener('pointercancel', (event) => page.point(event, 0));
      canvas.addEventListener('touchend', () => page.wakeSound());
      canvas.addEventListener('wheel', (event) => {
        event.preventDefault();
        const step = event.deltaMode === 0 ? 100 : event.deltaMode === 1 ? 3 : 1;
        page.events.push([page.kind.WHEEL, -event.deltaY / step]);
      }, options);
      for (const name of ['contextmenu', 'touchstart', 'touchmove', 'gesturestart']) canvas.addEventListener(name, (event) => event.preventDefault(), options);

      window.addEventListener('blur', () => page.events.push([page.kind.FOCUS, 0]));
      window.addEventListener('focus', () => page.events.push([page.kind.FOCUS, 1]));
      document.addEventListener('visibilitychange', () => {
        page.lastMark = 0;
        if (document.hidden) {
          page.events.push([page.kind.FOCUS, 0]);
          if (page.sound) page.sound.suspend().catch(() => {});
        } else {
          page.events.push([page.kind.FOCUS, document.hasFocus() ? 1 : 0]);
          page.wakeSound();
          page.keepAwake();
        }
      });
      const onFull = () => {
        const full = page.isFull();
        page.events.push([page.kind.FULL, full ? 1 : 0, full || page.leaving ? 1 : 0]);
        page.leaving = false;
        page.measure();
      };
      document.addEventListener('fullscreenchange', onFull);
      document.addEventListener('webkitfullscreenchange', onFull);
      new ResizeObserver(page.measure).observe(canvas);
      window.addEventListener('resize', page.measure);         // Moving to another screen can change only the scale.
      // Phones take the graphics card away from a page that waits for a long time.
      canvas.addEventListener('webglcontextlost', (event) => { event.preventDefault(); Module.showProblem('The Browser Closed the Graphics of the Game. Your Times Are Safe.', true); });

      // An iPhone asks the player for permission first, so there the stick is the only steering.
      const motion = window.DeviceMotionEvent;
      if (page.phone && motion && !motion.requestPermission) {
        window.addEventListener('devicemotion', (event) => {
          const now = event.accelerationIncludingGravity;
          if (!now || now.x === null) return;
          const old = page.gravity || [now.x, now.y, now.z];
          page.gravity = [now.x, now.y, now.z].map((value, i) => old[i] + (value - old[i]) * 0.16);
        });
      }
      page.keepAwake();
    },
  },

  // --- Canvas ---

  WebOpen__deps: ['$page', '$GL'],
  WebOpen: () => {
    page.canvas = Module.canvas;
    page.phone = window.matchMedia('(pointer: coarse)').matches && navigator.maxTouchPoints > 0;
    const context = GL.createContext(page.canvas, { majorVersion: 2, minorVersion: 0, alpha: false, depth: true, stencil: false, antialias: false, powerPreference: 'high-performance' });
    if (!context) return 0;
    GL.makeContextCurrent(context);
    GLctx.getExtension('EXT_texture_filter_anisotropic');
    page.turn = new MessageChannel();
    page.listen();
    page.measure();
    return 1;
  },

  WebGetSharpness: () => {
    const extension = GLctx.getExtension('EXT_texture_filter_anisotropic');
    return extension ? GLctx.getParameter(extension.MAX_TEXTURE_MAX_ANISOTROPY_EXT) : 0;
  },

  WebIsPhone__deps: ['$page'],
  WebIsPhone: () => page.phone ? 1 : 0,

  // The size changes just before drawing, because it erases the canvas.
  WebTakeSize__deps: ['$page'],
  WebTakeSize: (data) => {
    if (!page.size) return 0;
    const [width, height] = page.size;
    if (page.canvas.width !== width) page.canvas.width = width;
    if (page.canvas.height !== height) page.canvas.height = height;
    HEAPF32.set(page.size, data >> 2);
    page.size = null;
    return 1;
  },

  WebTakeEvent__deps: ['$page'],
  WebTakeEvent: (data) => {
    const event = page.events.shift();
    if (!event) return 0;
    HEAPF32.set(event.slice(1), data >> 2);
    return event[0];
  },

  WebSetCursor__deps: ['$page'],
  WebSetCursor: (visible) => { page.canvas.style.cursor = visible ? 'default' : 'none'; },

  WebCanFill: () => document.fullscreenEnabled || document.webkitFullscreenEnabled ? 1 : 0,

  WebFill__deps: ['$page'],
  WebFill: (full) => {
    if (full) { page.fill(); return; }
    if (!page.isFull()) return;
    page.leaving = true;
    (document.exitFullscreen || document.webkitExitFullscreen).call(document);
  },

  // Someone who opens the game from an icon already has the whole screen.
  WebFillOnTouch__deps: ['$page'],
  WebFillOnTouch: () => { page.wantsFull = page.phone && !window.matchMedia('(display-mode: standalone), (display-mode: fullscreen)').matches; },

  WebShowProblem: (text) => Module.showProblem(UTF8ToString(text), false),
  WebShowGame: () => Module.showGame(),

  // --- Time ---

  WebWaitForScreen__deps: ['$page', '$Asyncify'],
  WebWaitForScreen__async: true,
  WebWaitForScreen: () => Asyncify.handleSleep((wakeUp) => {
    requestAnimationFrame((time) => {
      if (page.lastMark > 0) page.marks.push(time - page.lastMark);
      if (page.marks.length > 60) page.marks.shift();
      page.lastMark = time;
      wakeUp();
    });
  }),

  // The quickest images are the ones that tell the rhythm, because the others may have been late.
  WebGetPeriod__deps: ['$page'],
  WebGetPeriod: () => {
    const marks = page.marks.filter((mark) => mark > 2).sort((a, b) => a - b);
    return marks.length < 8 ? 0 : marks[Math.floor(marks.length * 0.3)] / 1000;
  },

  // A timer of a browser needs four milliseconds at least, and a message needs almost none.
  WebRest__deps: ['$page', '$Asyncify'],
  WebRest__async: true,
  WebRest: (milliseconds) => Asyncify.handleSleep((wakeUp) => {
    if (milliseconds >= 4) { setTimeout(wakeUp, milliseconds); return; }
    page.turn.port1.onmessage = () => wakeUp();
    page.turn.port2.postMessage(0);
  }),

  // --- Hands ---

  // One gamepad: six axes and then the buttons, in the standard order of the browsers.
  WebReadPad: (index, data) => {
    const pads = navigator.getGamepads ? navigator.getGamepads() : [], pad = pads[index];
    if (!pad || !pad.connected || pad.axes.length < 2) return 0;
    const press = (i) => pad.buttons[i] ? pad.buttons[i].value : 0;
    for (let i = 0; i < 4; i++) HEAPF32[(data >> 2) + i] = pad.axes[i] || 0;
    HEAPF32[(data >> 2) + 4] = press(6) * 2 - 1;
    HEAPF32[(data >> 2) + 5] = press(7) * 2 - 1;
    for (let i = 0; i < 17; i++) HEAPF32[(data >> 2) + 6 + i] = pad.buttons[i] && pad.buttons[i].pressed ? 1 : 0;
    return 1;
  },

  WebShakePad: (index, weak, strong, milliseconds) => {
    const pad = navigator.getGamepads()[index], motor = pad && pad.vibrationActuator;
    if (motor && motor.playEffect) motor.playEffect('dual-rumble', { duration: milliseconds, weakMagnitude: weak, strongMagnitude: strong }).catch(() => {});
  },

  WebVibrate: (milliseconds) => { if (navigator.vibrate) navigator.vibrate(milliseconds); },

  // Gravity in the axes of the screen, however the phone is turned.
  WebReadTilt__deps: ['$page'],
  WebReadTilt: (data) => {
    if (!page.gravity) return 0;
    const [x, y, z] = page.gravity, angle = (screen.orientation ? screen.orientation.angle : 0) * Math.PI / 180;
    HEAPF32.set([x * Math.cos(angle) - y * Math.sin(angle), x * Math.sin(angle) + y * Math.cos(angle), z], data >> 2);
    return 1;
  },

  // --- Sound ---

  WebOpenSound__deps: ['$page'],
  WebOpenSound: (rate) => {
    const Context = window.AudioContext || window.webkitAudioContext;
    if (!Context) return 0;
    try { page.sound = new Context({ sampleRate: rate, latencyHint: 'interactive' }); } catch { return 0; }
    page.soundRate = rate;
    page.soundEnd = 0;
    return 1;
  },

  // How many samples are missing until the sound that waits is long enough. A
  // browser keeps the sound off until the first key or touch. The game goes on
  // mixing it, so that everything does not sound at once later.
  WebCountMissing__deps: ['$page'],
  WebCountMissing: () => {
    const now = page.sound.state === 'running' ? page.sound.currentTime : performance.now() / 1000;
    if (page.sound.state !== page.soundState) { page.soundState = page.sound.state; page.soundEnd = 0; }
    page.soundLead = Math.max(page.soundLead - 0.00005, 0.06);
    if (page.soundEnd < now) {
      if (page.soundEnd > now - 1) page.soundLead = Math.min(page.soundLead + 0.02, 0.16);      // It fell silent: keep more of it for some seconds.
      page.soundEnd = now + 0.01;
    }
    return Math.floor((now + page.soundLead - page.soundEnd) * page.soundRate);
  },

  WebAddSound__deps: ['$page'],
  WebAddSound: (samples, frames) => {
    if (page.sound.state === 'running') {
      const piece = page.sound.createBuffer(2, frames, page.soundRate), left = piece.getChannelData(0), right = piece.getChannelData(1), at = samples >> 2;
      for (let i = 0; i < frames; i++) { left[i] = HEAPF32[at + i * 2]; right[i] = HEAPF32[at + i * 2 + 1]; }
      const source = page.sound.createBufferSource();
      source.buffer = piece;
      source.connect(page.sound.destination);
      source.start(page.soundEnd);
    }
    page.soundEnd += frames / page.soundRate;
  },

  WebCloseSound__deps: ['$page'],
  WebCloseSound: () => { if (page.sound) page.sound.close(); page.sound = null; },

  // --- Saves ---
  // The files of the game only exist in memory, and a copy of each one stays in the browser.

  WebLoadSaves__deps: ['$FS'],
  WebLoadSaves: () => {
    try {
      for (const folder of ['/GABRIEL', '/GABRIEL/scores']) if (!FS.analyzePath(folder).exists) FS.mkdir(folder);
      for (const key of Object.keys(localStorage)) if (/^GABRIEL\/[\w/.-]+\.save$/.test(key)) FS.writeFile('/' + key, localStorage.getItem(key));
    } catch (error) { console.warn('GABRIEL: the browser does not let the game keep the times', error); }
  },

  WebKeepSave__deps: ['$FS'],
  WebKeepSave: (path) => {
    const name = UTF8ToString(path);
    try { localStorage.setItem(name.slice(1), FS.readFile(name, { encoding: 'utf8' })); return 1; } catch { return 0; }
  },
});
