/**
 * DataForge — Studio-Grade Fluid Analytics Canvas (60fps)
 * Smooth indigo, cobalt & cyan silk ribbons with subtle pointer parallax,
 * calibrated for both Light Mode and Dark Mode.
 */
(function () {
  var reduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  function init() {
    if (document.getElementById('df-ambient-canvas')) return;

    var canvas = document.createElement('canvas');
    canvas.id = 'df-ambient-canvas';
    canvas.setAttribute('aria-hidden', 'true');
    canvas.style.cssText = 'position:fixed;inset:0;width:100%;height:100%;z-index:0;pointer-events:none;display:block;';
    document.body.insertBefore(canvas, document.body.firstChild);

    var ctx = canvas.getContext('2d', { alpha: false });
    var w = 0, h = 0, dpr = 1;
    var mx = 0.5, my = 0.5, tx = 0.5, ty = 0.5;

    function resize() {
      dpr = Math.min(window.devicePixelRatio || 1, 2);
      w = window.innerWidth;
      h = window.innerHeight;
      canvas.width = Math.floor(w * dpr);
      canvas.height = Math.floor(h * dpr);
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    }

    resize();
    window.addEventListener('resize', resize);
    window.addEventListener('mousemove', function (e) {
      tx = e.clientX / Math.max(w, 1);
      ty = e.clientY / Math.max(h, 1);
    }, { passive: true });

    function isDark() {
      return document.documentElement.getAttribute('data-theme') === 'dark';
    }

    var ribbons = [
      { yBase: 0.25, amp1: 56, amp2: 30, freq1: 0.0018, freq2: 0.0036, speed1: 0.00052, speed2: -0.00036, thickness: 260, phase: 0.0 },
      { yBase: 0.50, amp1: 68, amp2: 36, freq1: 0.0014, freq2: 0.0028, speed1: -0.00044, speed2: 0.00031, thickness: 320, phase: 2.1 },
      { yBase: 0.75, amp1: 50, amp2: 26, freq1: 0.0020, freq2: 0.0040, speed1: 0.00039, speed2: 0.00025, thickness: 240, phase: 4.3 }
    ];

    var start = performance.now();

    function drawFrame(now) {
      var t = reduced ? 0 : (now - start);
      var dark = isDark();

      mx += (tx - mx) * 0.035;
      my += (ty - my) * 0.035;
      var px = (mx - 0.5) * 34;
      var py = (my - 0.5) * 24;

      var bg = ctx.createLinearGradient(0, 0, w, h);
      if (dark) {
        bg.addColorStop(0, '#050814');
        bg.addColorStop(0.5, '#090f24');
        bg.addColorStop(1, '#071326');
      } else {
        bg.addColorStop(0, '#f8faff');
        bg.addColorStop(0.5, '#f1f5fe');
        bg.addColorStop(1, '#f4f8ff');
      }
      ctx.fillStyle = bg;
      ctx.fillRect(0, 0, w, h);

      var blobs = dark ? [
        { x: 0.18, y: 0.20, r: 0.52, c0: 'rgba(59, 130, 246, 0.24)', c1: 'rgba(59, 130, 246, 0)', sx: 0.00022, sy: 0.00017, ph: 0.4 },
        { x: 0.82, y: 0.24, r: 0.50, c0: 'rgba(99, 102, 241, 0.24)', c1: 'rgba(99, 102, 241, 0)', sx: -0.00018, sy: 0.00021, ph: 1.9 },
        { x: 0.52, y: 0.84, r: 0.56, c0: 'rgba(6, 182, 212, 0.18)', c1: 'rgba(6, 182, 212, 0)', sx: 0.00016, sy: -0.00019, ph: 3.7 },
        { x: 0.76, y: 0.74, r: 0.40, c0: 'rgba(139, 92, 246, 0.15)', c1: 'rgba(139, 92, 246, 0)', sx: -0.00024, sy: -0.00014, ph: 5.1 }
      ] : [
        { x: 0.16, y: 0.18, r: 0.52, c0: 'rgba(59, 130, 246, 0.20)', c1: 'rgba(59, 130, 246, 0)', sx: 0.00022, sy: 0.00017, ph: 0.4 },
        { x: 0.84, y: 0.22, r: 0.48, c0: 'rgba(99, 102, 241, 0.18)', c1: 'rgba(99, 102, 241, 0)', sx: -0.00018, sy: 0.00021, ph: 1.9 },
        { x: 0.50, y: 0.85, r: 0.55, c0: 'rgba(14, 165, 233, 0.16)', c1: 'rgba(14, 165, 233, 0)', sx: 0.00016, sy: -0.00019, ph: 3.7 },
        { x: 0.78, y: 0.70, r: 0.42, c0: 'rgba(168, 85, 247, 0.12)', c1: 'rgba(168, 85, 247, 0)', sx: -0.00024, sy: -0.00014, ph: 5.1 }
      ];

      var maxDim = Math.max(w, h);
      for (var b = 0; b < blobs.length; b++) {
        var bl = blobs[b];
        var bx = (bl.x + Math.sin(t * bl.sx + bl.ph) * 0.11) * w + px * (0.4 + b * 0.15);
        var by = (bl.y + Math.cos(t * bl.sy + bl.ph) * 0.09) * h + py * (0.4 + b * 0.15);
        var br = bl.r * maxDim;
        var g = ctx.createRadialGradient(bx, by, 0, bx, by, br);
        g.addColorStop(0, bl.c0);
        g.addColorStop(1, bl.c1);
        ctx.fillStyle = g;
        ctx.beginPath();
        ctx.arc(bx, by, br, 0, Math.PI * 2);
        ctx.fill();
      }

      var ribbonStyles = dark ? [
        { fill0: 'rgba(59, 130, 246, 0.17)', fill1: 'rgba(59, 130, 246, 0)', stroke: 'rgba(96, 165, 250, 0.30)' },
        { fill0: 'rgba(99, 102, 241, 0.16)', fill1: 'rgba(99, 102, 241, 0)', stroke: 'rgba(129, 140, 248, 0.26)' },
        { fill0: 'rgba(6, 182, 212, 0.13)', fill1: 'rgba(6, 182, 212, 0)', stroke: 'rgba(34, 211, 238, 0.22)' }
      ] : [
        { fill0: 'rgba(37, 99, 235, 0.12)', fill1: 'rgba(37, 99, 235, 0)', stroke: 'rgba(37, 99, 235, 0.24)' },
        { fill0: 'rgba(99, 102, 241, 0.11)', fill1: 'rgba(99, 102, 241, 0)', stroke: 'rgba(99, 102, 241, 0.20)' },
        { fill0: 'rgba(14, 165, 233, 0.10)', fill1: 'rgba(14, 165, 233, 0)', stroke: 'rgba(14, 165, 233, 0.18)' }
      ];

      var step = Math.max(18, Math.floor(w / 64));
      for (var r = 0; r < ribbons.length; r++) {
        var rb = ribbons[r];
        var st = ribbonStyles[r];
        var baseY = rb.yBase * h + py * (0.5 + r * 0.2);

        ctx.beginPath();
        for (var x = -step; x <= w + step; x += step) {
          var y = baseY
            + Math.sin(x * rb.freq1 + t * rb.speed1 + rb.phase) * rb.amp1
            + Math.cos(x * rb.freq2 + t * rb.speed2 + rb.phase * 1.4) * rb.amp2;
          if (x === -step) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }

        ctx.strokeStyle = st.stroke;
        ctx.lineWidth = 1.4;
        ctx.stroke();

        ctx.lineTo(w + step, baseY + rb.thickness);
        ctx.lineTo(-step, baseY + rb.thickness);
        ctx.closePath();

        var rg = ctx.createLinearGradient(0, baseY - rb.amp1, 0, baseY + rb.thickness);
        rg.addColorStop(0, st.fill0);
        rg.addColorStop(1, st.fill1);
        ctx.fillStyle = rg;
        ctx.fill();
      }

      var gridSize = 48;
      var gxOff = ((t * 0.008) % gridSize) + px * 0.15;
      var gyOff = ((t * 0.005) % gridSize) + py * 0.15;
      ctx.strokeStyle = dark ? 'rgba(148, 163, 184, 0.045)' : 'rgba(15, 23, 42, 0.035)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      for (var gx = -gridSize + (gxOff % gridSize); gx < w + gridSize; gx += gridSize) {
        ctx.moveTo(gx, 0);
        ctx.lineTo(gx, h);
      }
      for (var gy = -gridSize + (gyOff % gridSize); gy < h + gridSize; gy += gridSize) {
        ctx.moveTo(0, gy);
        ctx.lineTo(w, gy);
      }
      ctx.stroke();

      if (!reduced) {
        requestAnimationFrame(drawFrame);
      }
    }

    requestAnimationFrame(drawFrame);
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();