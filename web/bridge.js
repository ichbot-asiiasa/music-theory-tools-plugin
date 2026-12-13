/* Music Theory Tools — plugin bridge
   - Adds a top bar: tool switcher, 中文/English toggle, plugin options
   - Inside the JUCE plugin: turns every note the tools play into MIDI events
     for the host, and mutes the page's own Web Audio (the plugin's built-in
     synth renders the sound into the DAW instead). */
(function () {
  "use strict";
  var TOOLS = [
    ["theory-lab", "理论入门", "Theory Lab"],
    ["circle-of-fifths", "五度圈", "Circle of Fifths"],
    ["voicing-lab", "和弦排列", "Voicing Lab"],
    ["reharm-roulette", "重配和声", "Reharm Roulette"],
    ["negative-harmony", "负和声", "Negative Harmony"],
    ["tension-stacker", "张力叠加", "Tension Stacker"],
    ["chord-scale-mapper", "和弦-音阶", "Chord-Scale Mapper"],
    ["mode-mixer", "调式色彩", "Mode Mixer"],
    ["cadence-lab", "终止式", "Cadence Lab"],
    ["euclid-rhythm", "欧几里得节奏", "Euclid Rhythm"],
    ["groove-swing", "摇摆律动", "Groove Swing"],
    ["interval-ear-trainer", "音程听辨", "Interval Ear Trainer"]
  ];
  var parts = location.pathname.split("/").filter(Boolean);
  var file = (parts[parts.length - 1] || "").replace(/\.html$/, "");
  var lang = parts[parts.length - 2] === "en" ? "en" : "zh";
  var L = lang === "zh" ? 1 : 2;
  var J = window.__JUCE__ && window.__JUCE__.backend ? window.__JUCE__.backend : null;

  var TXT = {
    zh: { internal: "内置音色", midi: "MIDI 输出", vol: "音量", plugin: "插件" },
    en: { internal: "Built-in sound", midi: "MIDI out", vol: "Volume", plugin: "Plugin" }
  }[lang];

  /* ---------- top bar ---------- */
  var css = document.createElement("style");
  css.textContent =
    "#mtt-bar{position:fixed;top:0;left:0;right:0;z-index:99999;height:40px;display:flex;align-items:center;gap:10px;padding:0 12px;" +
    "background:#0d0f14;border-bottom:1px solid #262a35;font:13px/1 -apple-system,'PingFang SC','Microsoft YaHei','Noto Sans CJK SC',sans-serif;color:#e9e9ec}" +
    "#mtt-bar select,#mtt-bar button{font:inherit;color:#e9e9ec;background:#181b23;border:1px solid #2c3140;border-radius:6px;height:28px;padding:0 8px;cursor:pointer}" +
    "#mtt-bar select{-webkit-appearance:none;appearance:none;padding-right:26px;background:#181b23 url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='10' height='6'%3E%3Cpath d='M0 0h10L5 6z' fill='%23aeb2bf'/%3E%3C/svg%3E\") no-repeat right 9px center}" +
    "#mtt-bar option{background:#181b23;color:#e9e9ec}" +
    "#mtt-bar{color-scheme:dark}" +
    "#mtt-bar button[aria-pressed=true]{background:#c8a76a;color:#14110b;border-color:#c8a76a}" +
    "#mtt-bar .sp{flex:1}#mtt-bar label{display:flex;align-items:center;gap:6px;color:#aeb2bf}" +
    "#mtt-bar input[type=range]{width:90px;accent-color:#c8a76a}" +
    "#mtt-bar .grp{display:flex;gap:4px}" +
    "html{scroll-padding-top:44px}body{padding-top:40px!important}" +
    (lang === "zh" ? "body{font-family:-apple-system,'PingFang SC','Microsoft YaHei','Noto Sans CJK SC',sans-serif}" : "");
  document.head.appendChild(css);

  var bar = document.createElement("div");
  bar.id = "mtt-bar";
  var opts = TOOLS.map(function (t) {
    return '<option value="' + t[0] + '"' + (t[0] === file ? " selected" : "") + ">" + t[L] + "</option>";
  }).join("");
  bar.innerHTML =
    '<select id="mtt-tool" aria-label="Tool">' + opts + "</select>" +
    '<div class="grp"><button id="mtt-zh" aria-pressed="' + (lang === "zh") + '">中文</button>' +
    '<button id="mtt-en" aria-pressed="' + (lang === "en") + '">EN</button></div>' +
    '<span class="sp"></span>' +
    (J
      ? '<button id="mtt-internal" aria-pressed="true">' + TXT.internal + "</button>" +
        '<button id="mtt-midi" aria-pressed="true">' + TXT.midi + "</button>" +
        '<label>' + TXT.vol + ' <input id="mtt-vol" type="range" min="0" max="1" step="0.01" value="0.8"></label>'
      : "");
  document.body.insertBefore(bar, document.body.firstChild);

  function go(tool, lg) { location.href = "../" + lg + "/" + tool + ".html"; }
  document.getElementById("mtt-tool").onchange = function () { go(this.value, lang); };
  document.getElementById("mtt-zh").onclick = function () { go(file, "zh"); };
  document.getElementById("mtt-en").onclick = function () { go(file, "en"); };

  if (!J) return; /* plain browser: navigation only, page plays its own sound */

  /* ---------- plugin options ---------- */
  function setParam(id, value) { J.emitEvent("param", { id: id, value: value }); }
  function toggle(btn, id) {
    btn.onclick = function () {
      var on = btn.getAttribute("aria-pressed") !== "true";
      btn.setAttribute("aria-pressed", String(on));
      setParam(id, on ? 1 : 0);
    };
  }
  var bInt = document.getElementById("mtt-internal"), bMidi = document.getElementById("mtt-midi"),
      vol = document.getElementById("mtt-vol");
  toggle(bInt, "internal");
  toggle(bMidi, "midiOut");
  vol.oninput = function () { setParam("volume", +vol.value); };
  J.addEventListener("state", function (s) {
    if (!s) return;
    bInt.setAttribute("aria-pressed", String(!!s.internal));
    bMidi.setAttribute("aria-pressed", String(!!s.midiOut));
    vol.value = s.volume;
  });
  J.emitEvent("page", { path: lang + "/" + file + ".html" });

  /* ---------- notes → native ---------- */
  function send(evts) { if (evts.length) J.emitEvent("notes", { events: evts }); }

  /* Tone.js tools */
  if (window.Tone) {
    var T = window.Tone;
    try { T.Destination.mute = true; } catch (e) {}
    var toSec = function (x, dflt) {
      if (x === undefined || x === null) return dflt;
      try { return T.Time(x).toSeconds(); } catch (e) { return dflt; }
    };
    var toMidi = function (n) {
      try { return Math.round(T.Frequency(n).toMidi()); } catch (e) { return null; }
    };
    var emit = function (kind, a, b, c, d) {
      var now = T.now(), evts = [];
      if (kind === "melodic") {
        var notes = Array.isArray(a) ? a : [a];
        var dur = toSec(b, 0.5), t = toSec(c, now), vel = typeof d === "number" ? d : 0.8;
        notes.forEach(function (n) {
          var m = toMidi(n);
          if (m !== null && m >= 0 && m < 128)
            evts.push({ note: m, drum: false, delay: Math.max(0, t - now), dur: dur, vel: vel });
        });
      } else {
        var note = kind === "kick" ? 36 : kind === "snare" ? 38 : 42;
        var args = kind === "kick" ? [b, c, d] : [a, b, c];
        evts.push({ note: note, drum: true, delay: Math.max(0, toSec(args[1], now) - now),
                    dur: Math.max(0.05, toSec(args[0], 0.1)), vel: typeof args[2] === "number" ? args[2] : 0.9 });
      }
      send(evts);
    };
    var wrap = function (cls, kind) {
      if (!cls || !cls.prototype) return;
      var orig = cls.prototype.triggerAttackRelease;
      if (!orig || orig.__mtt) return;
      var w = function (a, b, c, d) {
        try { emit(kind, a, b, c, d); } catch (e) {}
        return orig.call(this, a, b, c, d);
      };
      w.__mtt = true;
      cls.prototype.triggerAttackRelease = w;
    };
    wrap(T.PolySynth, "melodic");
    wrap(T.Sampler, "melodic");
    wrap(T.MembraneSynth, "kick");
    wrap(T.NoiseSynth, "snare");
    wrap(T.MetalSynth, "hat");
  }

  /* theory-lab: raw Web Audio voice(midi, t, dur, gainScale) */
  if (typeof window.voice === "function" && typeof window.audio === "function") {
    window.voice = function (midi, t, dur, gainScale) {
      window.audio();
      var ac = null;
      try { ac = AC; } catch (e) {} /* `let AC` lives in the shared global scope, not on window */
      var delay = ac ? Math.max(0, t - ac.currentTime) : 0;
      send([{ note: midi, drum: false, delay: delay, dur: dur, vel: Math.min(1, 0.85 * (gainScale || 1)) }]);
      /* page sound stays silent inside the plugin */
    };
  }
})();
