// ---------------------------------------------------------------------------
// Travel Time - PebbleKit JS
//
// Responsibilities:
//   * Provide a settings page (self-contained data: URI, no hosting needed)
//     for picking which cities to show.
//   * Compute each selected city's CURRENT UTC offset (DST-aware, via Intl)
//     plus the phone's own timezone name, and push them to the watch.
// ---------------------------------------------------------------------------

// Master list of selectable cities.
//   tz: IANA timezone (used for accurate, DST-aware offsets via Intl)
//   fb: fallback offset in MINUTES east of UTC, used only if Intl/timeZone is
//       unavailable on the device (ignores DST).
var CITIES = [
  { name: 'Pago Pago',            tz: 'Pacific/Pago_Pago',               fb: -660 },
  { name: 'Honolulu',             tz: 'Pacific/Honolulu',                fb: -600 },
  { name: 'Anchorage',            tz: 'America/Anchorage',               fb: -540 },
  { name: 'Los Angeles',          tz: 'America/Los_Angeles',             fb: -480 },
  { name: 'Vancouver',            tz: 'America/Vancouver',               fb: -480 },
  { name: 'Phoenix',              tz: 'America/Phoenix',                 fb: -420 },
  { name: 'Denver',               tz: 'America/Denver',                  fb: -420 },
  { name: 'Chicago',              tz: 'America/Chicago',                 fb: -360 },
  { name: 'Mexico City',          tz: 'America/Mexico_City',             fb: -360 },
  { name: 'Guatemala City',       tz: 'America/Guatemala',               fb: -360 },
  { name: 'Costa Rica',           tz: 'America/Costa_Rica',              fb: -360 },
  { name: 'New York',             tz: 'America/New_York',                fb: -300 },
  { name: 'Toronto',              tz: 'America/Toronto',                 fb: -300 },
  { name: 'Havana',               tz: 'America/Havana',                  fb: -300 },
  { name: 'Panama City',          tz: 'America/Panama',                  fb: -300 },
  { name: 'Bogota',               tz: 'America/Bogota',                  fb: -300 },
  { name: 'Lima',                 tz: 'America/Lima',                    fb: -300 },
  { name: 'Quito',                tz: 'America/Guayaquil',               fb: -300 },
  { name: "St. John's",           tz: 'America/St_Johns',                fb: -210 },
  { name: 'Halifax',              tz: 'America/Halifax',                 fb: -240 },
  { name: 'Caracas',              tz: 'America/Caracas',                 fb: -240 },
  { name: 'La Paz',               tz: 'America/La_Paz',                  fb: -240 },
  { name: 'Asuncion',             tz: 'America/Asuncion',                fb: -240 },
  { name: 'Santiago',             tz: 'America/Santiago',                fb: -240 },
  { name: 'Sao Paulo',            tz: 'America/Sao_Paulo',               fb: -180 },
  { name: 'Buenos Aires',         tz: 'America/Argentina/Buenos_Aires',  fb: -180 },
  { name: 'Montevideo',           tz: 'America/Montevideo',              fb: -180 },
  { name: 'London',               tz: 'Europe/London',                   fb: 0 },
  { name: 'Dublin',               tz: 'Europe/Dublin',                   fb: 0 },
  { name: 'Lisbon',               tz: 'Europe/Lisbon',                   fb: 0 },
  { name: 'Reykjavik',            tz: 'Atlantic/Reykjavik',              fb: 0 },
  { name: 'Accra',                tz: 'Africa/Accra',                    fb: 0 },
  { name: 'Dakar',                tz: 'Africa/Dakar',                    fb: 0 },
  { name: 'Paris',                tz: 'Europe/Paris',                    fb: 60 },
  { name: 'Berlin',                tz: 'Europe/Berlin',                  fb: 60 },
  { name: 'Madrid',               tz: 'Europe/Madrid',                   fb: 60 },
  { name: 'Rome',                 tz: 'Europe/Rome',                     fb: 60 },
  { name: 'Amsterdam',            tz: 'Europe/Amsterdam',                fb: 60 },
  { name: 'Brussels',             tz: 'Europe/Brussels',                 fb: 60 },
  { name: 'Zurich',               tz: 'Europe/Zurich',                   fb: 60 },
  { name: 'Vienna',               tz: 'Europe/Vienna',                   fb: 60 },
  { name: 'Warsaw',               tz: 'Europe/Warsaw',                   fb: 60 },
  { name: 'Stockholm',            tz: 'Europe/Stockholm',                fb: 60 },
  { name: 'Copenhagen',           tz: 'Europe/Copenhagen',               fb: 60 },
  { name: 'Oslo',                 tz: 'Europe/Oslo',                     fb: 60 },
  { name: 'Budapest',             tz: 'Europe/Budapest',                 fb: 60 },
  { name: 'Prague',               tz: 'Europe/Prague',                   fb: 60 },
  { name: 'Belgrade',             tz: 'Europe/Belgrade',                 fb: 60 },
  { name: 'Casablanca',           tz: 'Africa/Casablanca',               fb: 60 },
  { name: 'Algiers',              tz: 'Africa/Algiers',                  fb: 60 },
  { name: 'Tunis',                tz: 'Africa/Tunis',                    fb: 60 },
  { name: 'Kinshasa',             tz: 'Africa/Kinshasa',                 fb: 60 },
  { name: 'Luanda',               tz: 'Africa/Luanda',                   fb: 60 },
  { name: 'Lagos',                tz: 'Africa/Lagos',                    fb: 60 },
  { name: 'Cairo',                tz: 'Africa/Cairo',                    fb: 120 },
  { name: 'Athens',               tz: 'Europe/Athens',                   fb: 120 },
  { name: 'Helsinki',             tz: 'Europe/Helsinki',                 fb: 120 },
  { name: 'Bucharest',            tz: 'Europe/Bucharest',                fb: 120 },
  { name: 'Kyiv',                 tz: 'Europe/Kyiv',                     fb: 120 },
  { name: 'Sofia',                tz: 'Europe/Sofia',                    fb: 120 },
  { name: 'Riga',                 tz: 'Europe/Riga',                     fb: 120 },
  { name: 'Vilnius',              tz: 'Europe/Vilnius',                  fb: 120 },
  { name: 'Tallinn',              tz: 'Europe/Tallinn',                  fb: 120 },
  { name: 'Johannesburg',         tz: 'Africa/Johannesburg',             fb: 120 },
  { name: 'Tripoli',              tz: 'Africa/Tripoli',                  fb: 120 },
  { name: 'Khartoum',             tz: 'Africa/Khartoum',                 fb: 120 },
  { name: 'Harare',               tz: 'Africa/Harare',                   fb: 120 },
  { name: 'Windhoek',             tz: 'Africa/Windhoek',                 fb: 120 },
  { name: 'Jerusalem',            tz: 'Asia/Jerusalem',                  fb: 120 },
  { name: 'Amman',                tz: 'Asia/Amman',                      fb: 120 },
  { name: 'Beirut',                tz: 'Asia/Beirut',                    fb: 120 },
  { name: 'Moscow',               tz: 'Europe/Moscow',                   fb: 180 },
  { name: 'Minsk',                tz: 'Europe/Minsk',                    fb: 180 },
  { name: 'Istanbul',             tz: 'Europe/Istanbul',                 fb: 180 },
  { name: 'Nairobi',              tz: 'Africa/Nairobi',                  fb: 180 },
  { name: 'Addis Ababa',          tz: 'Africa/Addis_Ababa',              fb: 180 },
  { name: 'Kampala',              tz: 'Africa/Kampala',                  fb: 180 },
  { name: 'Dar es Salaam',        tz: 'Africa/Dar_es_Salaam',            fb: 180 },
  { name: 'Riyadh',               tz: 'Asia/Riyadh',                     fb: 180 },
  { name: 'Doha',                 tz: 'Asia/Qatar',                      fb: 180 },
  { name: 'Baghdad',              tz: 'Asia/Baghdad',                    fb: 180 },
  { name: 'Kuwait City',          tz: 'Asia/Kuwait',                     fb: 180 },
  { name: 'Tehran',               tz: 'Asia/Tehran',                     fb: 210 },
  { name: 'Dubai',                tz: 'Asia/Dubai',                      fb: 240 },
  { name: 'Baku',                 tz: 'Asia/Baku',                       fb: 240 },
  { name: 'Tbilisi',              tz: 'Asia/Tbilisi',                    fb: 240 },
  { name: 'Muscat',               tz: 'Asia/Muscat',                     fb: 240 },
  { name: 'Kabul',                tz: 'Asia/Kabul',                      fb: 270 },
  { name: 'Karachi',              tz: 'Asia/Karachi',                    fb: 300 },
  { name: 'Tashkent',             tz: 'Asia/Tashkent',                   fb: 300 },
  { name: 'Yekaterinburg',        tz: 'Asia/Yekaterinburg',              fb: 300 },
  { name: 'Dushanbe',             tz: 'Asia/Dushanbe',                   fb: 300 },
  { name: 'Mumbai',               tz: 'Asia/Kolkata',                    fb: 330 },
  { name: 'Colombo',              tz: 'Asia/Colombo',                    fb: 330 },
  { name: 'Kathmandu',            tz: 'Asia/Kathmandu',                  fb: 345 },
  { name: 'Dhaka',                tz: 'Asia/Dhaka',                      fb: 360 },
  { name: 'Almaty',               tz: 'Asia/Almaty',                     fb: 360 },
  { name: 'Bishkek',              tz: 'Asia/Bishkek',                    fb: 360 },
  { name: 'Yangon',               tz: 'Asia/Yangon',                     fb: 390 },
  { name: 'Bangkok',              tz: 'Asia/Bangkok',                    fb: 420 },
  { name: 'Jakarta',              tz: 'Asia/Jakarta',                    fb: 420 },
  { name: 'Ho Chi Minh City',     tz: 'Asia/Ho_Chi_Minh',                fb: 420 },
  { name: 'Phnom Penh',           tz: 'Asia/Phnom_Penh',                 fb: 420 },
  { name: 'Novosibirsk',          tz: 'Asia/Novosibirsk',                fb: 420 },
  { name: 'Singapore',            tz: 'Asia/Singapore',                  fb: 480 },
  { name: 'Hong Kong',            tz: 'Asia/Hong_Kong',                  fb: 480 },
  { name: 'Beijing',              tz: 'Asia/Shanghai',                   fb: 480 },
  { name: 'Perth',                tz: 'Australia/Perth',                 fb: 480 },
  { name: 'Kuala Lumpur',         tz: 'Asia/Kuala_Lumpur',               fb: 480 },
  { name: 'Manila',               tz: 'Asia/Manila',                     fb: 480 },
  { name: 'Taipei',               tz: 'Asia/Taipei',                     fb: 480 },
  { name: 'Ulaanbaatar',          tz: 'Asia/Ulaanbaatar',                fb: 480 },
  { name: 'Bandar Seri Begawan',  tz: 'Asia/Brunei',                     fb: 480 },
  { name: 'Irkutsk',              tz: 'Asia/Irkutsk',                    fb: 480 },
  { name: 'Tokyo',                tz: 'Asia/Tokyo',                      fb: 540 },
  { name: 'Seoul',                tz: 'Asia/Seoul',                      fb: 540 },
  { name: 'Pyongyang',            tz: 'Asia/Pyongyang',                  fb: 540 },
  { name: 'Dili',                 tz: 'Asia/Dili',                       fb: 540 },
  { name: 'Adelaide',             tz: 'Australia/Adelaide',              fb: 570 },
  { name: 'Darwin',               tz: 'Australia/Darwin',                fb: 570 },
  { name: 'Brisbane',             tz: 'Australia/Brisbane',              fb: 600 },
  { name: 'Sydney',               tz: 'Australia/Sydney',                fb: 600 },
  { name: 'Melbourne',            tz: 'Australia/Melbourne',             fb: 600 },
  { name: 'Guam',                 tz: 'Pacific/Guam',                    fb: 600 },
  { name: 'Port Moresby',         tz: 'Pacific/Port_Moresby',            fb: 600 },
  { name: 'Vladivostok',          tz: 'Asia/Vladivostok',                fb: 600 },
  { name: 'Noumea',               tz: 'Pacific/Noumea',                  fb: 660 },
  { name: 'Honiara',              tz: 'Pacific/Guadalcanal',             fb: 660 },
  { name: 'Auckland',             tz: 'Pacific/Auckland',                fb: 720 },
  { name: 'Wellington',           tz: 'Pacific/Auckland',                fb: 720 },
  { name: 'Wanaka',               tz: 'Pacific/Auckland',                fb: 720 },
  { name: 'Suva',                 tz: 'Pacific/Fiji',                    fb: 720 },
  { name: "Nuku'alofa",           tz: 'Pacific/Tongatapu',               fb: 780 }
];

// Cities selected on first run, before the user opens settings.
var DEFAULT_SELECTION = ['Perth', 'Brisbane', 'Sydney'];

// Accent colour. Selectable from the settings page (a palette of Pebble Time 2
// band colours); defaults to the brand blue (GColorVividCerulean). Sent to the
// watch as a 0xRRGGBB integer. Only applies on the colour models.
var DEFAULT_ACCENT = '#00AAFF';

// --- Intl safety detection --------------------------------------------------
//
// The Pebble emulator's JS engine (pypkjs / STPyV8) ships without working ICU
// data: constructing an Intl.DateTimeFormat HARD-CRASHES the whole JS process
// (an out-of-memory abort, NOT a catchable exception), so a try/catch can't
// save us and no config is ever sent. Detect that environment up front via the
// watch model -- the emulator always reports a "qemu_*" model -- and avoid Intl
// there, falling back to each city's fixed offset. Real phones keep full,
// DST-aware accuracy via Intl.
var USE_INTL = true;          // assume a real device until told otherwise
var INTL_CHECKED = false;

function detectIntlSafety() {
  if (INTL_CHECKED) { return; }
  INTL_CHECKED = true;
  try {
    var info = Pebble.getActiveWatchInfo ? Pebble.getActiveWatchInfo() : null;
    if (info && typeof info.model === 'string' && info.model.indexOf('qemu') === 0) {
      USE_INTL = false;       // emulator: ICU/Intl is unsafe here
      console.log('Travel Time: emulator detected (' + info.model + ') - using fixed offsets, no Intl');
    }
  } catch (e) {
    // getActiveWatchInfo unavailable (older runtime): assume a real device.
  }
}

// --- offset computation -----------------------------------------------------

// Current UTC offset (seconds east of UTC) for an IANA timezone. DST-aware via
// Intl on real devices; falls back to `fbSec` (a snapshot offset in seconds,
// computed in the settings page where Intl works) when Intl is unsafe here.
function offsetSeconds(tz, fbSec) {
  if (USE_INTL && tz) {
    try {
      var now = new Date();
      var dtf = new Intl.DateTimeFormat('en-US', {
        timeZone: tz, hour12: false,
        year: 'numeric', month: 'numeric', day: 'numeric',
        hour: 'numeric', minute: 'numeric', second: 'numeric'
      });
      var p = {};
      dtf.formatToParts(now).forEach(function (part) { p[part.type] = part.value; });
      var hour = parseInt(p.hour, 10) % 24;   // Intl can emit "24" at midnight
      var asUTC = Date.UTC(p.year, p.month - 1, p.day, hour, p.minute, p.second);
      // Round to the whole minute: real TZ offsets are always whole minutes,
      // and asUTC (truncated to the second) vs now.getTime() (carries ms) would
      // otherwise drift by a second, breaking the watch's "same as local" test.
      return Math.round((asUTC - now.getTime()) / 60000) * 60;
    } catch (e) {
      /* fall through to the snapshot offset */
    }
  }
  return fbSec || 0;                         // fallback: snapshot offset, no live DST
}

// The phone's own timezone name -> a short label for the big clock.
function homeCityLabel() {
  if (USE_INTL) {
    try {
      var tz = Intl.DateTimeFormat().resolvedOptions().timeZone; // e.g. "Australia/Sydney"
      if (tz) {
        return tz.split('/').pop().replace(/_/g, ' ');
      }
    } catch (e) { /* fall through */ }
  }
  return 'LOCAL';
}

// --- selection storage ------------------------------------------------------
//
// A selection is an array of { name, tz, off }:
//   name : the label shown on the watch (editable -- defaults to the zone city)
//   tz   : IANA timezone id (used to recompute the live, DST-aware offset)
//   off  : snapshot offset in seconds, computed in the settings page; used as
//          the fallback when Intl is unavailable (e.g. the emulator).

// Map a curated-list city name to a {name,tz,off} entry (for defaults + the
// migration of the old name-only saved format).
function cityFromName(name) {
  for (var i = 0; i < CITIES.length; i++) {
    if (CITIES[i].name === name) {
      return { name: CITIES[i].name, tz: CITIES[i].tz, off: CITIES[i].fb * 60 };
    }
  }
  return null;
}

function defaultSelection() {
  var out = [];
  DEFAULT_SELECTION.forEach(function (n) {
    var c = cityFromName(n);
    if (c) { out.push(c); }
  });
  return out;
}

function loadSelection() {
  var raw = null;
  try { raw = localStorage.getItem('cities'); } catch (e) { /* ignore */ }
  if (raw == null) { return defaultSelection(); }      // first run only
  try {
    var arr = JSON.parse(raw);
    if (!Array.isArray(arr)) { return defaultSelection(); }
    if (arr.length && typeof arr[0] === 'object' && arr[0] && arr[0].tz) {
      return arr;                                       // new {name,tz,off} format
    }
    // Migrate the old format (array of plain city-name strings).
    var out = [];
    arr.forEach(function (n) { var c = cityFromName(n); if (c) { out.push(c); } });
    return out;                                         // may be [] if user cleared all
  } catch (e) {
    return defaultSelection();
  }
}

function saveSelection(sel) {
  try { localStorage.setItem('cities', JSON.stringify(sel)); } catch (e) { /* ignore */ }
}

function loadAccent() {
  try { var a = localStorage.getItem('accent'); if (a) { return a; } } catch (e) { /* ignore */ }
  return DEFAULT_ACCENT;
}

function saveAccent(hex) {
  try { localStorage.setItem('accent', hex); } catch (e) { /* ignore */ }
}

// --- send to watch ----------------------------------------------------------

function sendConfig() {
  detectIntlSafety();           // decide Intl-vs-snapshot before any Intl use
  var selected = loadSelection();
  var names = [];
  var offs = [];

  selected.forEach(function (c) {
    if (!c || !c.name) { return; }
    names.push(c.name);
    offs.push(String(offsetSeconds(c.tz, c.off)));   // live via Intl, else snapshot
  });

  var dict = {
    HomeCity: homeCityLabel(),
    CityCount: names.length,
    CityNames: names.join('|'),
    CityOffsets: offs.join('|'),
    AccentColor: parseInt(loadAccent().slice(1), 16)   // '#00AAFF' -> 0x00AAFF
  };

  Pebble.sendAppMessage(dict, function () {
    console.log('Travel Time: config sent (' + names.length + ' cities)');
  }, function (e) {
    console.log('Travel Time: send failed - ' + JSON.stringify(e));
  });
}

// --- settings page (self-contained) -----------------------------------------
//
// Search the full IANA timezone database (Intl.supportedValuesOf) for any city,
// tap to add, rename inline, remove with x. Falls back to the curated list on
// browsers without supportedValuesOf. Note: no apostrophes in any page text --
// the page source is embedded inside a single-quoted JS string here.

// City rows that fit beneath the clock on each platform. Mirrors max_rows in
// src/c/main.c (derived from the per-platform LAY_* metrics) -- keep in sync.
var ROWS_BY_PLATFORM = { aplite: 3, basalt: 3, chalk: 2, diorite: 3, emery: 3, gabbro: 2 };

function watchRows() {
  try {
    var info = Pebble.getActiveWatchInfo ? Pebble.getActiveWatchInfo() : null;
    if (info && ROWS_BY_PLATFORM[info.platform]) { return ROWS_BY_PLATFORM[info.platform]; }
  } catch (e) { /* older runtime: fall through */ }
  return 3;
}

function buildConfigPage(selected, accent) {
  var rows = watchRows();
  // Escape a JSON blob so it can sit safely inside the single-quoted page source.
  function esc(s) { return s.replace(/\\/g, '\\\\').replace(/'/g, "\\'"); }
  var selJson   = esc(JSON.stringify(selected));
  var accJson   = esc(JSON.stringify(accent || DEFAULT_ACCENT));
  var fbZonesJson = esc(JSON.stringify(CITIES.map(function (c) {
    return { name: c.name, tz: c.tz };
  })));

  var html =
    '<!DOCTYPE html><html><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width,initial-scale=1">' +
    '<meta name="color-scheme" content="light dark">' +
    '<title>Travel Time</title><style>' +
    ':root{color-scheme:light dark}' +
    'body{font-family:-apple-system,Roboto,Helvetica,sans-serif;margin:0;background:#f4f4f4;color:#222}' +
    'header{background:#000;color:#fff;padding:16px;font-size:20px;font-weight:600}' +
    'p.hint{padding:10px 16px;margin:0;color:#666;font-size:13px}' +
    '.sec{padding:8px 16px 4px;font-size:12px;color:#888;text-transform:uppercase;letter-spacing:.05em}' +
    'ul{list-style:none;margin:0;padding:0}' +
    'li{display:flex;align-items:center;padding:12px 16px;border-bottom:1px solid #e2e2e2;background:#fff;transition:transform .15s ease}' +
    '.sel li .nm{flex:1;font-size:17px;border:0;background:transparent;color:#111;padding:4px 0}' +
    '.sel li .tz{font-size:12px;color:#999;margin:0 10px;white-space:nowrap}' +
    '.sel li.off .nm{color:#999}' +
    '.sel li .tz.why{color:#b36b00}' +
    '.sel li .rm{border:0;background:#eee;color:#c00;font-size:18px;width:30px;height:30px;border-radius:15px;position:static}' +
    '.sel li .dh{border:0;background:none;color:#999;font-size:22px;line-height:1;width:44px;height:44px;flex-shrink:0;' +
    'display:flex;align-items:center;justify-content:center;margin-right:4px;cursor:grab;touch-action:none;position:static}' +
    '.dragging{transition:none;background:#eef7ff;box-shadow:0 6px 14px rgba(0,0,0,.2);position:relative;z-index:5}' +
    '.res li{cursor:pointer}' +
    '.res li .nm{flex:1;font-size:17px}' +
    '.res li .tm{font-size:13px;color:#0a86c8;margin-left:10px}' +
    '#q{box-sizing:border-box;width:calc(100% - 32px);margin:8px 16px;padding:12px;font-size:16px;' +
    'background:#fff;color:#222;border:1px solid #ccc;border-radius:8px}' +
    '#save{position:fixed;bottom:0;left:0;right:0;border:0;background:#0a86c8;color:#fff;font-size:18px;padding:16px;width:100%}' +
    '#results{margin-bottom:72px}' +
    '.empty{padding:10px 16px;color:#aaa;font-size:14px}' +
    '.bands{display:flex;flex-wrap:wrap;gap:12px;padding:12px 16px;background:#fff;border-bottom:1px solid #e2e2e2}' +
    '.sw{width:38px;height:38px;border-radius:19px;border:3px solid #fff;box-shadow:0 0 0 1px #ccc;cursor:pointer}' +
    '.sw.on{border-color:#111;box-shadow:0 0 0 2px #111}' +
    '@media (prefers-color-scheme:dark){' +
    'body{background:#1c1c1e;color:#f2f2f2}' +
    'p.hint{color:#9a9a9a}' +
    '.sec{color:#8e8e93}' +
    'li{background:#2c2c2e;border-bottom-color:#3a3a3c}' +
    '.sel li .nm{color:#f2f2f2}' +
    '.sel li .tz{color:#9a9a9a}' +
    '.sel li.off .nm{color:#8e8e93}' +
    '.sel li .tz.why{color:#ffb340}' +
    '.sel li .rm{background:#48484a;color:#ff453a}' +
    '.sel li .dh{color:#9a9a9a}' +
    '.dragging{background:#173a5c;box-shadow:0 6px 14px rgba(0,0,0,.5)}' +
    '.res li .tm{color:#5ac8fa}' +
    '#q{background:#2c2c2e;color:#f2f2f2;border-color:#48484a}' +
    '.empty{color:#8e8e93}' +
    '.bands{background:#2c2c2e;border-bottom-color:#3a3a3c}' +
    '.sw{border-color:#2c2c2e;box-shadow:0 0 0 1px #555}' +
    '.sw.on{border-color:#fff;box-shadow:0 0 0 2px #fff}' +
    '}' +
    '</style></head><body>' +
    '<header>Travel Time</header>' +
    '<p class="hint">Search for any city or timezone and tap to add it. Tap a name to rename it. Your watch shows the first ' + rows + ' cities in this list. A city in your current timezone is hidden on the watch and does not use a row, so you can add a spare city to fill the gap. A city that does not fit stays saved and appears when a row frees up, for example when you travel. This watch can hold up to ' + (rows + 1) + ' cities.</p>' +
    '<p id="credit" class="hint" style="font-size:11px;padding-top:0;display:none">Extended city list &copy; <a href="https://www.geonames.org" target="_blank" style="color:inherit">GeoNames.org</a>, CC BY 4.0</p>' +
    '<div class="sec">Showing on watch</div><ul id="sel" class="sel"></ul>' +
    '<div class="sec">Accent colour</div><div id="bands" class="bands"></div>' +
    '<input id="q" type="search" placeholder="Search cities (Tokyo, New York, Paris)" autocomplete="off">' +
    '<ul id="results" class="res"></ul>' +
    '<button id="save">Save</button>' +
    '<script>' +
    'var SEL=JSON.parse(\'' + selJson + '\');' +
    'var FB=JSON.parse(\'' + fbZonesJson + '\');' +
    // The limit is per watch: one more than the rows it shows, so a city hidden
    // for being in the local timezone can be backfilled. MAX_CITIES in main.c
    // is the largest of these (4).
    'var ROWS=' + rows + ';var MAX=ROWS+1;' +
    // Same test the watch uses: an offset within a minute of local is a duplicate.
    'var HOME=-new Date().getTimezoneOffset()*60;' +
    'function isHome(tz){return Math.abs(offFor(tz)-HOME)<60;}' +
    'function disp(tz){return tz.split("/").pop().replace(/_/g," ");}' +
    'function allZones(){var list;try{if(Intl.supportedValuesOf){list=Intl.supportedValuesOf("timeZone").map(function(z){return {tz:z,name:disp(z)};});}}catch(e){}if(!list)list=FB.slice();' +
    'FB.forEach(function(c){if(!list.some(function(z){return z.name===c.name&&z.tz===c.tz;}))list.push(c);});return list;}' +
    'var ZL=allZones();' +
    // Baseline ZL above (curated cities + phone's IANA timezone list) always works
    // offline. On top of that, best-effort fetch a much larger worldwide city
    // list (tens of thousands of cities, each with its real timezone) from a
    // CDN mirror of this repo, so cities that aren't a timezone's "representative
    // city" (e.g. Wellington, which shares Pacific/Auckland with Auckland) are
    // still searchable. Silently keeps the baseline if offline or blocked.
    'var CITIES_URL="https://cdn.jsdelivr.net/gh/AdamBearWA/PebbleTravelTime@main/data/cities.json";' +
    'function fetchBigList(){try{var ctrl=new AbortController();var timer=setTimeout(function(){ctrl.abort();},8000);' +
    'fetch(CITIES_URL,{signal:ctrl.signal}).then(function(r){clearTimeout(timer);return r.json();}).then(function(arr){' +
    'var seen={};ZL.forEach(function(z){seen[z.name.toLowerCase()+"|"+z.tz]=true;});var added=[];' +
    'for(var i=0;i<arr.length;i++){var nm=arr[i][0],cc=arr[i][1],tz=arr[i][2];var key=nm.toLowerCase()+"|"+tz;if(seen[key])continue;seen[key]=true;' +
    'added.push({tz:tz,name:nm+", "+cc});}' +
    'ZL=ZL.concat(added);document.getElementById("credit").style.display="";renderRes();' +
    '}).catch(function(){});}catch(e){}}' +
    'fetchBigList();' +
    'function offFor(tz){try{var n=new Date();var f=new Intl.DateTimeFormat("en-US",{timeZone:tz,hour12:false,year:"numeric",month:"numeric",day:"numeric",hour:"numeric",minute:"numeric",second:"numeric"});var p={};f.formatToParts(n).forEach(function(x){p[x.type]=x.value;});var h=parseInt(p.hour,10)%24;var u=Date.UTC(p.year,p.month-1,p.day,h,p.minute,p.second);return Math.round((u-n.getTime())/60000)*60;}catch(e){return 0;}}' +
    'function nowIn(tz){try{return new Intl.DateTimeFormat([],{timeZone:tz,hour:"2-digit",minute:"2-digit"}).format(new Date());}catch(e){return "";}}' +
    'var selEl=document.getElementById("sel"),resEl=document.getElementById("results"),qEl=document.getElementById("q");' +
    'var dragInfo=null;' +
    'function ptFromEvt(e){return e.touches?e.touches[0]:e;}' +
    'function startDrag(e,i,li){e.preventDefault();var pt=ptFromEvt(e);var items=Array.prototype.slice.call(selEl.children);' +
    'dragInfo={index:i,startY:pt.clientY,height:li.offsetHeight,items:items,target:i};li.classList.add("dragging");' +
    'document.addEventListener("mousemove",onDragMove);document.addEventListener("mouseup",onDragEnd);' +
    'document.addEventListener("touchmove",onDragMove,{passive:false});document.addEventListener("touchend",onDragEnd);}' +
    'function onDragMove(e){if(!dragInfo)return;e.preventDefault();var pt=ptFromEvt(e);var dy=pt.clientY-dragInfo.startY;' +
    'var dragLi=dragInfo.items[dragInfo.index];dragLi.style.transform="translateY("+dy+"px)";' +
    'var raw=dragInfo.index+Math.round(dy/dragInfo.height);var target=Math.max(0,Math.min(dragInfo.items.length-1,raw));' +
    'if(target!==dragInfo.target){dragInfo.target=target;dragInfo.items.forEach(function(li2,j){if(j===dragInfo.index)return;' +
    'var shift=0;if(dragInfo.index<target&&j>dragInfo.index&&j<=target)shift=-1;' +
    'else if(dragInfo.index>target&&j>=target&&j<dragInfo.index)shift=1;' +
    'li2.style.transform=shift?"translateY("+(shift*dragInfo.height)+"px)":"";});}}' +
    'function onDragEnd(){if(!dragInfo)return;var moved=SEL.splice(dragInfo.index,1)[0];SEL.splice(dragInfo.target,0,moved);' +
    'document.removeEventListener("mousemove",onDragMove);document.removeEventListener("mouseup",onDragEnd);' +
    'document.removeEventListener("touchmove",onDragMove);document.removeEventListener("touchend",onDragEnd);' +
    'dragInfo=null;renderSel();}' +
    'var ACC=JSON.parse(\'' + accJson + '\');' +
    // Three options: Blue (default, GColorVividCerulean), Red, and Grey -- the
    // last matching the BPM / city-name text colour (GColorLightGray, #AAAAAA).
    'var BANDS=[{n:"Blue",h:"#00AAFF"},{n:"Red",h:"#FF0000"},{n:"Grey",h:"#AAAAAA"}];' +
    'var bandsEl=document.getElementById("bands");' +
    'function renderBands(){bandsEl.innerHTML="";BANDS.forEach(function(bd){var s=document.createElement("div");s.className="sw"+(bd.h.toLowerCase()===ACC.toLowerCase()?" on":"");s.style.background=bd.h;s.title=bd.n;s.addEventListener("click",function(){ACC=bd.h;renderBands();});bandsEl.appendChild(s);});}' +
    'function renderSel(){selEl.innerHTML="";if(!SEL.length){var d=document.createElement("div");d.className="empty";d.textContent="No cities yet. Search below to add some.";selEl.appendChild(d);}' +
    'var shown=0;SEL.forEach(function(c,i){var li=document.createElement("li");' +
    'var why="";if(isHome(c.tz)){why="Your timezone, hidden";}else if(shown>=ROWS){why="No room, not shown";}else{shown++;}' +
    'var dh=document.createElement("button");dh.className="dh";dh.textContent="\\u283f";' +
    'dh.addEventListener("mousedown",function(e){startDrag(e,i,li);});' +
    'dh.addEventListener("touchstart",function(e){startDrag(e,i,li);},{passive:false});' +
    'var nm=document.createElement("input");nm.className="nm";nm.value=c.name;nm.maxLength=20;' +
    'nm.addEventListener("input",function(){SEL[i].name=nm.value;});' +
    'var tz=document.createElement("span");tz.className="tz";tz.textContent=disp(c.tz);' +
    'if(why){li.className="off";tz.className="tz why";tz.textContent=why;}' +
    'var rm=document.createElement("button");rm.className="rm";rm.textContent="\\u00d7";' +
    'rm.addEventListener("click",function(){SEL.splice(i,1);renderSel();renderRes();});' +
    'li.appendChild(dh);li.appendChild(nm);li.appendChild(tz);li.appendChild(rm);selEl.appendChild(li);});}' +
    'function has(tz){return SEL.some(function(s){return s.tz===tz;});}' +
    'function renderRes(){var q=qEl.value.trim().toLowerCase();resEl.innerHTML="";if(!q){return;}' +
    'var hits=[];for(var i=0;i<ZL.length&&hits.length<40;i++){var z=ZL[i];if(has(z.tz))continue;' +
    'if((z.name+" "+z.tz).toLowerCase().indexOf(q)>=0)hits.push(z);}' +
    'if(!hits.length){var d=document.createElement("div");d.className="empty";d.textContent="No matches. Try a major city or region.";resEl.appendChild(d);return;}' +
    'hits.forEach(function(z){var li=document.createElement("li");' +
    'var nm=document.createElement("span");nm.className="nm";nm.textContent=z.name;' +
    'var tm=document.createElement("span");tm.className="tm";tm.textContent=nowIn(z.tz);' +
    'li.appendChild(nm);li.appendChild(tm);' +
    'li.addEventListener("click",function(){if(SEL.length>=MAX){alert("This watch shows "+ROWS+" cities, plus 1 spare for when a city is in your timezone. Remove a city to add another.");return;}' +
    'SEL.push({name:z.name,tz:z.tz,off:offFor(z.tz)});qEl.value="";renderSel();renderRes();qEl.focus();});' +
    'resEl.appendChild(li);});}' +
    'qEl.addEventListener("input",renderRes);' +
    'function getReturnTo(){var m=/[?&]return_to=([^&#]+)/.exec(location.href);return m?decodeURIComponent(m[1]):"pebblejs://close#";}' +
    'document.getElementById("save").addEventListener("click",function(){' +
    'var out=SEL.map(function(c){return {name:(c.name||disp(c.tz)).slice(0,20),tz:c.tz,off:offFor(c.tz)};});' +
    'location.href=getReturnTo()+encodeURIComponent(JSON.stringify({cities:out,accent:ACC}));});' +
    'renderSel();renderBands();' +
    '</script></body></html>';

  return 'data:text/html,' + encodeURIComponent(html);
}

// --- event wiring -----------------------------------------------------------

Pebble.addEventListener('ready', function () {
  console.log('Travel Time: PebbleKit JS ready');
  sendConfig();
});

Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL(buildConfigPage(loadSelection(), loadAccent()));
});

Pebble.addEventListener('webviewclosed', function (e) {
  if (!e || !e.response) { return; }            // user cancelled
  try {
    var parsed = JSON.parse(decodeURIComponent(e.response));
    var chosen, accent;
    if (Array.isArray(parsed)) {
      chosen = parsed;                          // old cities-only payload
    } else if (parsed && typeof parsed === 'object') {
      chosen = parsed.cities;
      accent = parsed.accent;
    }
    if (Array.isArray(chosen)) { saveSelection(chosen); }
    if (accent) { saveAccent(accent); }
    sendConfig();
  } catch (err) {
    console.log('Travel Time: bad config response - ' + err);
  }
});
