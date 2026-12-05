#include <pebble.h>

// ---------------------------------------------------------------------------
// Travel Time
//
//   * A large clock always shows the device's CURRENT LOCATION time. On modern
//     PebbleOS (Pebble Time 2 / emery) the device timezone tracks the phone, so
//     localtime() is always the true local time.
//
//   * Additional cities are configured from the phone (PebbleKit JS computes
//     each city's current UTC offset, DST included, via Intl) and are drawn
//     smaller in a list beneath the main clock.
//
//   * If an added city is in the same UTC offset as the device's current
//     location, it is a duplicate of the big clock and is hidden.
// ---------------------------------------------------------------------------

// Storage cap: one more than the most rows any platform shows (3). A city in
// the device's own timezone is hidden, so the spare backfills its row. The
// settings page (index.js) enforces the per-watch limit of rows + 1.
#define MAX_CITIES 4
#define NAME_LEN   24

// Persist storage keys
#define PK_HOME_CITY   2
#define PK_CITY_COUNT  3
#define PK_NAMES       4
#define PK_OFFSETS     5
#define PK_ACCENT      6

static Window *s_window;
static Layer  *s_canvas;

// "01b · Quiet in colour": the brand-blue accent (matched to the owner's blue
// watch band), now user-selectable from the phone on the 64-colour models. The
// default snaps to GColorVividCerulean; the 1-bit models (aplite/diorite) ignore
// the choice and stay white-on-black.
#define DEFAULT_ACCENT_HEX 0x00AAFF                 // GColorVividCerulean
#define ACCENT_COLOR PBL_IF_COLOR_ELSE(GColorVividCerulean, GColorWhite)
#define GREY_COLOR   PBL_IF_COLOR_ELSE(GColorLightGray, GColorWhite)

// Custom Archivo fonts (bundled on the colour models only -- see package.json).
// On aplite/diorite these hold system-font fallbacks instead. The heart-rate
// font is an array, one per scaling tier (see s_hr[] below).
static GFont s_font_clock;   // clock
static GFont s_font_time;    // city time, accent
static GFont s_font_name;    // city name, grey, UPPERCASE

// --- Per-platform type sizes, layout metrics, heart size, HR scaling -------
// emery (200x228) is the design reference; basalt/aplite/diorite (144x168) and
// round chalk (180x180) get scaled-down fonts and compressed spacing. On emery
// and chalk the heart-rate line ALSO grows when fewer cities are shown (more
// free space): three tiers, picked at draw time, with the divider floating up
// to the shortened, bottom-anchored list. Positions combine with
// layer_get_bounds() at draw time.
//
// On the round watches (chalk, gabbro -- HR_TOP) the heart-rate line sits ABOVE
// the clock instead, in the otherwise empty cap of the circle: the heart-rate
// line and clock are stacked and centred between the top of the screen and
// the divider, and the tier is also limited by the circle's width up there.
//
//   *_RID       : bundled Archivo resource per role (colour models)
//   HR_RID_M/L  : medium / large heart-rate fonts for the scaling tiers
//   HEART_*_M/L : medium / large heart lobe radius & triangle-tip depth
//   LAY_LIST_BOTTOM : y the city list bottom-anchors to (screen bottom, or
//                     higher on round so rows clear the narrow corners)
//   HR_SCALE platforms use LAY_CLK_BOT (clock-zone bottom) + LAY_HR_MIN
//   (smallest HR-zone height); the others use fixed LAY_HR_TOP/LAY_DIV_Y/CAP.
#if defined(PBL_PLATFORM_EMERY)
  #define HR_SCALE 1
  #define HR_CAPABLE 1
  #define CLK_RID   RESOURCE_ID_FONT_ARCHIVO_BOLD_68
  #define TIME_RID  RESOURCE_ID_FONT_ARCHIVO_BOLD_28
  #define NAME_RID  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_16
  #define HR_RID_XS RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_20
  #define HR_RID    RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_28
  #define HR_RID_M  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_36
  #define HR_RID_L  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_44
  #define HEART_R_XS  6
  #define HEART_R     9
  #define HEART_R_M   12
  #define HEART_R_L   15
  #define LAY_CLK_TOP 8
  #define LAY_CLK_BOT 76
  #define LAY_HR_MIN  30
  #define LAY_ROW     34
  #define LAY_SIDE    8
  #define LAY_NAME_DY 11
  #define LAY_LIST_BOTTOM 220
#elif defined(PBL_PLATFORM_CHALK)
  #define HR_SCALE 1
  #define HR_CAPABLE 1
  #define CLK_RID   RESOURCE_ID_FONT_ARCHIVO_BOLD_54
  #define TIME_RID  RESOURCE_ID_FONT_ARCHIVO_BOLD_24
  #define NAME_RID  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_14
  #define HR_RID_XS RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_20
  #define HR_RID    RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_28
  #define HR_RID_M  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_36
  #define HR_RID_L  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_44
  #define HEART_R_XS  5
  #define HEART_R     8
  #define HEART_R_M   11
  #define HEART_R_L   14
  #define LAY_CLK_TOP 8
  #define LAY_CLK_BOT 64
  #define LAY_HR_MIN  18
  #define LAY_ROW     28
  #define LAY_SIDE    22      // round: keep rows inside the circle
  #define LAY_NAME_DY 8
  #define LAY_LIST_BOTTOM 146 // round: anchor above the narrow bottom corners
  #define HR_TOP 1            // round: heart-rate line sits above the clock
  #define LAY_TOP_SAFE    8   // highest y the heart-rate line may start at
  #define LAY_CLK_INK_DY  17  // clock text box top -> top of the digits' ink
  #define LAY_CLK_INK_H   38  // height of the clock digits' ink
  #define LAY_HR_CLK_GAP  5   // heart-rate line bottom -> clock ink top
  #define LAY_CLK_DIV_GAP 8   // clock ink bottom -> divider
#elif defined(PBL_PLATFORM_GABBRO)   /* 260x260 round, colour, health */
  #define HR_SCALE 1
  #define HR_CAPABLE 1
  #define CLK_RID   RESOURCE_ID_FONT_ARCHIVO_BOLD_68
  #define TIME_RID  RESOURCE_ID_FONT_ARCHIVO_BOLD_28
  #define NAME_RID  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_16
  #define HR_RID_XS RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_20
  #define HR_RID    RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_28
  #define HR_RID_M  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_36
  #define HR_RID_L  RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_44
  #define HEART_R_XS  6
  #define HEART_R     9
  #define HEART_R_M   12
  #define HEART_R_L   15
  #define LAY_CLK_TOP 40
  #define LAY_CLK_BOT 112
  #define LAY_HR_MIN  24
  #define LAY_ROW     36
  #define LAY_SIDE    40      // round: keep rows inside the circle
  #define LAY_NAME_DY 12
  #define LAY_LIST_BOTTOM 222 // round: anchor above the narrow bottom corners
  #define HR_TOP 1            // round: heart-rate line sits above the clock
  #define LAY_TOP_SAFE    12  // highest y the heart-rate line may start at
  #define LAY_CLK_INK_DY  20  // clock text box top -> top of the digits' ink
  #define LAY_CLK_INK_H   49  // height of the clock digits' ink
  #define LAY_HR_CLK_GAP  7   // heart-rate line bottom -> clock ink top
  #define LAY_CLK_DIV_GAP 10  // clock ink bottom -> divider
#elif defined(PBL_PLATFORM_BASALT)   /* Pebble Time -- HealthService, but no HR sensor */
  #define HR_SCALE 0
  #define HR_CAPABLE 0
  #define CLK_RID  RESOURCE_ID_FONT_ARCHIVO_BOLD_44
  #define TIME_RID RESOURCE_ID_FONT_ARCHIVO_BOLD_22
  #define NAME_RID RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_14
  #define HR_RID   RESOURCE_ID_FONT_ARCHIVO_SEMIBOLD_15
  #define HEART_R     5
  #define LAY_CLK_TOP 6
  #define LAY_HR_TOP  54
  #define LAY_HR_CAP  9
  #define LAY_DIV_Y   80
  #define LAY_ROW     26
  #define LAY_SIDE    7
  #define LAY_NAME_DY 8
  #define LAY_LIST_BOTTOM 162
#elif defined(PBL_PLATFORM_DIORITE)   /* Pebble 2 -- 1-bit, 144x168, HR sensor */
  #define HR_SCALE 0
  #define HR_CAPABLE 1
  #define HEART_R     5
  #define LAY_CLK_TOP 6
  #define LAY_HR_TOP  54
  #define LAY_HR_CAP  11
  #define LAY_DIV_Y   80
  #define LAY_ROW     26
  #define LAY_SIDE    7
  #define LAY_NAME_DY 5
  #define LAY_LIST_BOTTOM 162
#else   /* aplite -- 1-bit, 144x168, no HealthService at all */
  #define HR_SCALE 0
  #define HR_CAPABLE 0
  #define HEART_R     5
  #define LAY_CLK_TOP 6
  #define LAY_HR_TOP  54
  #define LAY_HR_CAP  11
  #define LAY_DIV_Y   80
  #define LAY_ROW     26
  #define LAY_SIDE    7
  #define LAY_NAME_DY 5
  #define LAY_LIST_BOTTOM 162
#endif

#ifndef HR_TOP
  #define HR_TOP 0
#endif

#if HR_SCALE
  // Tier 0 (XS) is a below-the-normal-range fallback: only reached when even
  // the smallest of the three "normal" tiers (1/S, 2/M, 3/L) doesn't fit the
  // HR zone -- e.g. chalk with a full city list, where the zone shrinks to
  // less room than tier 1 needs.
  #define NTIER 4
  static const int TIER_LOBE[NTIER] = { HEART_R_XS, HEART_R, HEART_R_M, HEART_R_L };
#else
  #define NTIER 1
  static const int TIER_LOBE[NTIER] = { HEART_R };
#endif

// A proper heart outline (parametric heart curve, sampled to 20 points),
// normalized to a half-width of HEART_UNIT_R units. Scaled by
// TIER_LOBE[t]/HEART_PX_SCALE per tier at init() time -- see s_heart_pts
// below. Replaces an earlier two-circles-plus-triangle approximation that
// left a visible gap/notch problem at larger sizes.
#define HEART_UNIT_R 16
static const GPoint HEART_UNIT_PTS[] = {
  {  0,  -5}, {  0,  -7}, {  3, -10}, {  8, -12}, { 14,  -9},
  { 16,  -4}, { 14,   2}, {  8,   7}, {  3,  12}, {  0,  16},
  {  0,  17}, {  0,  16}, { -3,  12}, { -8,   7}, {-14,   2},
  {-16,  -4}, {-14,  -9}, { -8, -12}, { -3, -10}, {  0,  -7},
};
#define HEART_NPTS (sizeof(HEART_UNIT_PTS) / sizeof(HEART_UNIT_PTS[0]))
// Heart's own vertical centre, in the same unit space as HEART_UNIT_PTS
// above (bbox top -12, bottom 17) -- used to align the heart's centre with
// the bpm text's ink centre in canvas_update().
#define HEART_UNIT_CY 3  // (-12 + 17) / 2, rounded
// Pixel scale divisor: unit coord * TIER_LOBE[t] / HEART_PX_SCALE. Half of
// HEART_UNIT_R (rather than HEART_UNIT_R itself) so the heart's outer reach
// is 2*lobe, matching the pre-existing TIER_LOBE tuning (which was sized for
// the old 4*lobe-wide circle design) instead of quietly halving in size.
#define HEART_PX_SCALE (HEART_UNIT_R / 2)

// Heart paths and heart-rate fonts -- one per HR tier -- built/loaded in init().
static GPath    *s_heart[NTIER];
static GPoint    s_heart_pts[NTIER][HEART_NPTS];
static GPathInfo s_heart_info[NTIER];
static GFont     s_hr[NTIER];

static char s_home_city[NAME_LEN] = "LOCAL";

static int  s_city_count = 0;
static char s_city_names[MAX_CITIES][NAME_LEN];
static int  s_city_offsets[MAX_CITIES];   // seconds east of UTC

// Runtime accent colour. User-selectable on the colour models; always white on
// the 1-bit models. Set from persist/AppMessage in terms of an 0xRRGGBB hex,
// snapped to the device palette via GColorFromHEX.
static GColor   s_accent_color;
static int32_t  s_accent_hex = DEFAULT_ACCENT_HEX;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Format an HH:MM (or h:MM + a/p when in 12h mode) string from a struct tm.
static void fmt_time(const struct tm *t, char *buf, size_t len, bool with_ampm) {
  if (clock_is_24h_style()) {
    strftime(buf, len, "%H:%M", t);
  } else {
    char tmp[12];
    strftime(tmp, sizeof(tmp), "%I:%M", t);
    char *p = tmp;
    if (*p == '0') {          // strip leading zero ("08:30" -> "8:30")
      p++;
    }
    if (with_ampm) {
      snprintf(buf, len, "%s%s", p, (t->tm_hour < 12) ? "a" : "p");
    } else {
      snprintf(buf, len, "%s", p);
    }
  }
}

// The device's own current UTC offset, in seconds (day-boundary aware so it is
// correct for offsets all the way out to +/-14h). This is the offset of the
// big clock, used to detect city rows that merely duplicate it.
static int device_utc_offset(time_t now) {
  struct tm lt = *localtime(&now);
  struct tm gt = *gmtime(&now);

  int day_delta;
  if (lt.tm_year != gt.tm_year) {
    day_delta = (lt.tm_year > gt.tm_year) ? 1 : -1;
  } else {
    day_delta = lt.tm_yday - gt.tm_yday;   // -1, 0 or +1
  }

  int minutes = day_delta * 1440
              + (lt.tm_hour * 60 + lt.tm_min)
              - (gt.tm_hour * 60 + gt.tm_min);
  return minutes * 60;
}

// Snap a UTC offset (seconds) to the nearest whole minute. Real timezone
// offsets are always whole minutes; a stray sub-minute value (e.g. a phone
// rounding 28800 to 28799) would make a city's minute tick over a second or two
// out of step with the local clock, so the rows would briefly disagree with the
// big time before catching up on the next redraw.
static int snap_offset(int secs) {
  int r = secs % 60;
  if (r == 0) { return secs; }
  if (r < 0)  { r += 60; }            // normalise remainder to 0..59
  return (r < 30) ? (secs - r) : (secs - r + 60);
}

// Calendar-day difference of a city relative to home (-1, 0 or +1).
static int day_diff(const struct tm *city, const struct tm *home) {
  if (city->tm_year != home->tm_year) {
    return (city->tm_year > home->tm_year) ? 1 : -1;
  }
  if (city->tm_yday != home->tm_yday) {
    return (city->tm_yday > home->tm_yday) ? 1 : -1;
  }
  return 0;
}

#if HR_TOP
// Integer square root (floor), for the round watches' circle-width test.
static int isqrt(int n) {
  int r = 0;
  while ((r + 1) * (r + 1) <= n) { r++; }
  return r;
}
#endif

#if HR_CAPABLE
// Draw a heart (accent colour) using the pre-built, per-tier-scaled path,
// moved to `origin`.
static void draw_heart(GContext *ctx, GPoint origin, GPath *path) {
  graphics_context_set_fill_color(ctx, s_accent_color);
  gpath_move_to(path, origin);
  gpath_draw_filled(ctx, path);
}

// Most recent heart rate in BPM, or 0 if unavailable / no reading yet.
static int current_heart_rate(void) {
  HealthValue v = health_service_peek_current_value(HealthMetricHeartRateBPM);
  if (v > 0) {
    return (int) v;
  }
  return 0;
}
#endif

// ---------------------------------------------------------------------------
// Persistence (lets the face render correct names/offsets before JS connects)
// ---------------------------------------------------------------------------

static void save_state(void) {
  persist_write_string(PK_HOME_CITY, s_home_city);
  persist_write_int(PK_CITY_COUNT, s_city_count);
  persist_write_data(PK_NAMES, s_city_names, sizeof(s_city_names));
  persist_write_data(PK_OFFSETS, s_city_offsets, sizeof(s_city_offsets));
  persist_write_int(PK_ACCENT, s_accent_hex);
}

static void load_state(void) {
  // Accent: default to the brand blue, then take the persisted choice. On the
  // 1-bit models ACCENT_COLOR is white and the user choice never applies.
  s_accent_color = ACCENT_COLOR;
#ifdef PBL_COLOR
  if (persist_exists(PK_ACCENT)) {
    s_accent_hex = persist_read_int(PK_ACCENT);
  }
  s_accent_color = GColorFromHEX(s_accent_hex);
#endif

  if (persist_exists(PK_HOME_CITY)) {
    persist_read_string(PK_HOME_CITY, s_home_city, NAME_LEN);
  }
  if (persist_exists(PK_CITY_COUNT)) {
    s_city_count = persist_read_int(PK_CITY_COUNT);
  }
  if (persist_exists(PK_NAMES)) {
    persist_read_data(PK_NAMES, s_city_names, sizeof(s_city_names));
  }
  if (persist_exists(PK_OFFSETS)) {
    persist_read_data(PK_OFFSETS, s_city_offsets, sizeof(s_city_offsets));
  }
  if (s_city_count < 0)            s_city_count = 0;
  if (s_city_count > MAX_CITIES)   s_city_count = MAX_CITIES;

  // Snap any persisted offsets that pre-date the whole-minute fix, so a stale
  // sub-minute value can't desync the rows from the big clock before the phone
  // re-sends config.
  for (int i = 0; i < s_city_count; i++) {
    s_city_offsets[i] = snap_offset(s_city_offsets[i]);
  }
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

static void canvas_update(Layer *layer, GContext *ctx) {
  const GRect b = layer_get_bounds(layer);
  const int   w = b.size.w;

  const time_t  now      = time(NULL);        // UTC on modern PebbleOS
  const struct tm local  = *localtime(&now);  // device / current-location time
  const int home_offset  = device_utc_offset(now);

  // Background
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, b, 0, GCornerNone);

  // --- Collect the visible cities first (the HR line + divider size to the
  //     space they leave) -------------------------------------------------
  const int row_pitch = LAY_ROW;
  const int left  = LAY_SIDE;
  const int right = w - LAY_SIDE;
  GFont mfont = fonts_get_system_font(FONT_KEY_GOTHIC_14);

  // Capacity: the list bottom-anchors to LAY_LIST_BOTTOM; list_top can rise no
  // higher than the floor (which reserves the clock zone + a minimum HR zone on
  // the scaling platforms, or sits just below the fixed divider otherwise).
#if HR_SCALE
  const int list_floor = LAY_CLK_BOT + LAY_HR_MIN + 4;
#else
  const int list_floor = LAY_DIV_Y + 4;
#endif
  const int max_rows = (LAY_LIST_BOTTOM - list_floor) / row_pitch;

  // Pass 1: skip cities whose offset duplicates the device's own time; cap to
  // capacity; note whether any visible row needs a +/-1 day marker.
  int visible[MAX_CITIES] = {0};
  int vis_n = 0;
  for (int i = 0; i < s_city_count && vis_n < max_rows; i++) {
    int delta = s_city_offsets[i] - home_offset;
    if (delta < 0) { delta = -delta; }
    if (delta < 60) { continue; }
    visible[vis_n++] = i;
  }

  // Bottom-anchor the (shortened) list; the empty state reserves ~2 rows of
  // space for its message. Clamp so it never rises into the clock/HR zone.
  int list_top = LAY_LIST_BOTTOM - (vis_n > 0 ? vis_n : 2) * row_pitch;
  if (list_top < list_floor) { list_top = list_floor; }

  // On the scaling platforms the divider floats up to the list; fixed otherwise.
#if HR_SCALE
  const int divider_y = list_top - 4;
#else
  const int divider_y = LAY_DIV_Y;
#endif

  // Top of the clock's text box. Fixed, except on the round watches where the
  // clock sits below the heart-rate line and moves with it (set below).
  int clk_top = LAY_CLK_TOP;

  // --- Heart-rate line: heart + bpm number as one centred group -----------
  // On emery/chalk the tier (font + heart size) grows with the free space, and
  // is stepped down if needed so the line always fits the HR-zone height.
  // Skipped entirely on platforms with no HR sensor (aplite, basalt) -- there
  // is nothing meaningful to show, so neither the heart nor a "--" placeholder
  // is drawn.
#if HR_CAPABLE
  char hr[8];
  int bpm = current_heart_rate();
  if (bpm > 0) { snprintf(hr, sizeof(hr), "%d", bpm); }
  else         { strncpy(hr, "--", sizeof(hr)); }

#if HR_TOP
  // Round: stack the heart-rate line over the clock and centre the pair
  // between the top of the screen and the divider. Start from the tier the
  // free rows allow and step down until the stack fits that height AND the
  // heart-rate line fits the circle's width at the height it lands on.
  const int radius    = w / 2;
  const int stack_bot = divider_y - LAY_CLK_DIV_GAP;      // clock ink bottom
  int free_rows = max_rows - vis_n;
  if (free_rows < 0) { free_rows = 0; }
  int tier = (free_rows >= 2) ? 3 : free_rows + 1;        // as on emery
  GSize hr_sz;
  int heart_h, y0;
  for (;;) {
    hr_sz = graphics_text_layout_get_content_size(
        hr, s_hr[tier], GRect(0, 0, w, 80), GTextOverflowModeFill, GTextAlignmentLeft);
    heart_h = (29 * TIER_LOBE[tier]) / HEART_PX_SCALE;    // heart bbox: -12..17 units
    const int stack_h = heart_h + LAY_HR_CLK_GAP + LAY_CLK_INK_H;
    const int room    = stack_bot - LAY_TOP_SAFE;
    y0 = LAY_TOP_SAFE + (room - stack_h) / 2;
    // Half-width of the circle a quarter of the way down the heart-rate line
    // (the heart's lobes and the digits' ink both start below its very top).
    const int dy   = radius - (y0 + heart_h / 4);
    const int half = isqrt(radius * radius - dy * dy);
    const int group_w = 5 * TIER_LOBE[tier] + hr_sz.w;
    // LAY_SIDE of total slack keeps the line clear of the bezel.
    if (tier == 0 || (stack_h <= room && group_w + LAY_SIDE <= 2 * half)) { break; }
    tier--;
  }
  if (y0 < LAY_TOP_SAFE) { y0 = LAY_TOP_SAFE; }
  const int heart_cy   = y0 + (12 * TIER_LOBE[tier]) / HEART_PX_SCALE;
  // Align the digits' ink centre (~5/8 down the measured box) with the heart's.
  const int ink_center = heart_cy + (HEART_UNIT_CY * TIER_LOBE[tier]) / HEART_PX_SCALE;
  const int text_y     = ink_center - (5 * hr_sz.h) / 8;
  clk_top = y0 + heart_h + LAY_HR_CLK_GAP - LAY_CLK_INK_DY;
#elif HR_SCALE
  const int hr_zone_top = LAY_CLK_BOT;
  const int hr_zone_h   = divider_y - LAY_CLK_BOT;
  // The group (heart + text) must also fit the screen width -- at the large
  // tier a 3-digit BPM reading can otherwise run off the edges and get
  // clipped, so the shrink loop below checks width as well as height.
  const int max_group_w = w - 2 * LAY_SIDE;
  int free_rows = max_rows - vis_n;
  if (free_rows < 0) { free_rows = 0; }
  int tier = (free_rows >= 2) ? 3 : free_rows + 1;   // 1=S, 2=M, 3=L; 0=XS is a shrink-only fallback
  GSize hr_sz = graphics_text_layout_get_content_size(
      hr, s_hr[tier], GRect(0, 0, w, 80), GTextOverflowModeFill, GTextAlignmentLeft);
  while (tier > 0 && (hr_sz.h > hr_zone_h ||
                       5 * TIER_LOBE[tier] + hr_sz.w > max_group_w)) {  // shrink until it fits
    tier--;
    hr_sz = graphics_text_layout_get_content_size(
        hr, s_hr[tier], GRect(0, 0, w, 80), GTextOverflowModeFill, GTextAlignmentLeft);
  }
  int text_y = hr_zone_top + (hr_zone_h - hr_sz.h) / 2;
  // The measured content box is taller than the digits' actual ink (most of
  // the slack sits above the ink, not below), so centring the heart on the
  // full box makes it look too high. Measured on-device: the ink's vertical
  // centre sits ~5/8 of the way down the box, not at the geometric 1/2.
  const int ink_center = text_y + (5 * hr_sz.h) / 8;
  int heart_cy = ink_center - (HEART_UNIT_CY * TIER_LOBE[tier]) / HEART_PX_SCALE;
  // With few cities shown, the (bottom-anchored) list -- and so the divider
  // above it -- floats up close to the clock, shrinking the HR zone below
  // what even the smallest tier needs. Rather than let the heart's lower lobe
  // poke through the divider line, slide the whole group up so its lowest
  // point (heart or text ink) clears the line by a small gap; the clock zone
  // above has enough descent slack to absorb this without crowding it.
  const int hr_divider_gap = 3;
  const int heart_bot = heart_cy + (17 * TIER_LOBE[tier]) / HEART_PX_SCALE;
  const int text_bot  = text_y + (3 * hr_sz.h) / 4;
  const int group_bot = (heart_bot > text_bot) ? heart_bot : text_bot;
  const int overflow  = group_bot - (divider_y - hr_divider_gap);
  if (overflow > 0) {
    text_y   -= overflow;
    heart_cy -= overflow;
  }
#else
  const int tier = 0;
  GSize hr_sz = graphics_text_layout_get_content_size(
      hr, s_hr[tier], GRect(0, 0, w, 80), GTextOverflowModeFill, GTextAlignmentLeft);
  const int text_y   = LAY_HR_TOP;
  const int heart_cy = LAY_HR_TOP + LAY_HR_CAP;
#endif
  const int lobe    = TIER_LOBE[tier];
  const int heart_w = 4 * lobe;
  const int hr_gap  = lobe;
  const int group_x = (w - (heart_w + hr_gap + hr_sz.w)) / 2;
  draw_heart(ctx, GPoint(group_x + heart_w / 2, heart_cy), s_heart[tier]);
  graphics_context_set_text_color(ctx, GREY_COLOR);
  graphics_draw_text(ctx, hr, s_hr[tier],
                     GRect(group_x + heart_w + hr_gap, text_y, hr_sz.w + 4, hr_sz.h + 6),
                     GTextOverflowModeFill, GTextAlignmentLeft, NULL);
#endif  // HR_CAPABLE

  // --- Big current-location clock (hero, white) --------------------------
  char big[16];
  fmt_time(&local, big, sizeof(big), false);
  graphics_context_set_text_color(ctx, GColorWhite);
#if HR_SCALE
  const int clk_h = LAY_CLK_BOT - LAY_CLK_TOP;
#else
  const int clk_h = LAY_HR_TOP - LAY_CLK_TOP;
#endif
  graphics_draw_text(ctx, big, s_font_clock,
                     GRect(0, clk_top, w, clk_h),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);

  // --- Hairline divider (thin accent) ------------------------------------
  graphics_context_set_stroke_color(ctx, s_accent_color);
  graphics_draw_line(ctx, GPoint(left, divider_y), GPoint(right, divider_y));

  if (vis_n == 0) {
    graphics_context_set_text_color(ctx, GREY_COLOR);
    graphics_draw_text(ctx, "Add cities from\nthe phone settings",
                       s_font_name,
                       GRect(left, divider_y + 6, right - left, 60),
                       GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    return;
  }

  // Reserve exactly the measured widest-time width on the right ("HH:MM", or
  // "HH:MMp" in 12h mode, where fmt_time appends an a/p suffix); each name
  // gets the remainder (minus that row's day marker, if any) and ellipsizes on
  // a single line. Keeps the time unclipped even at 144px, and only the row
  // with a marker gives up name width.
  const int time_w = graphics_text_layout_get_content_size(
      clock_is_24h_style() ? "00:00" : "00:00p", s_font_time, GRect(0, 0, w, 60),
      GTextOverflowModeFill, GTextAlignmentLeft).w;
  const int name_lh = graphics_text_layout_get_content_size(
      "Ag", s_font_name, GRect(0, 0, w, 60),
      GTextOverflowModeFill, GTextAlignmentLeft).h;

  // Pass 2: draw the rows from the (bottom-anchored) list top downward.
  int y = list_top;

  for (int k = 0; k < vis_n; k++) {
    const int i = visible[k];
    const time_t   city_epoch = now + s_city_offsets[i];
    const struct tm ct        = *gmtime(&city_epoch);

    // Time string + this row's +/-1 day-marker width (0 if same day).
    char tbuf[16];
    fmt_time(&ct, tbuf, sizeof(tbuf), true);
    const int dd = day_diff(&ct, &local);
    char mk[6] = "";
    int mw = 0;
    if (dd != 0) {
      snprintf(mk, sizeof(mk), "%+d", dd);            // "+1" / "-1"
      mw = graphics_text_layout_get_content_size(
               mk, mfont, GRect(0, 0, 40, 18),
               GTextOverflowModeFill, GTextAlignmentLeft).w + 3;
    }
    int name_end = right - time_w - 4 - mw;
    if (name_end < left + 24) { name_end = left + 24; }

    // City name (left) -- UPPERCASE, grey, single line, baseline-nudged.
    char nm[NAME_LEN];
    strncpy(nm, s_city_names[i], sizeof(nm) - 1);
    nm[sizeof(nm) - 1] = '\0';
    for (char *c = nm; *c; c++) {
      if (*c >= 'a' && *c <= 'z') { *c -= 32; }
    }
    graphics_context_set_text_color(ctx, GREY_COLOR);
    graphics_draw_text(ctx, nm, s_font_name,
                       GRect(left, y + LAY_NAME_DY, name_end - left, name_lh),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

    // Day marker (small grey) at the far right, then the time (blue) left of it.
    if (mk[0]) {
      graphics_context_set_text_color(ctx, GREY_COLOR);
      graphics_draw_text(ctx, mk, mfont,
                         GRect(right - (mw - 3), y + LAY_NAME_DY + 2, mw, 18),
                         GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    }
    graphics_context_set_text_color(ctx, s_accent_color);
    graphics_draw_text(ctx, tbuf, s_font_time,
                       GRect(name_end, y, (right - mw) - name_end, row_pitch),
                       GTextOverflowModeFill, GTextAlignmentRight, NULL);

    y += row_pitch;
  }
}

// ---------------------------------------------------------------------------
// AppMessage (city config arrives from PebbleKit JS)
// ---------------------------------------------------------------------------

static void inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *home = dict_find(iter, MESSAGE_KEY_HomeCity);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wzero-length-bounds"  // pebble.h's cstring[0] FAM idiom
  if (home && home->value->cstring[0] != '\0') {
#pragma GCC diagnostic pop
    strncpy(s_home_city, home->value->cstring, NAME_LEN - 1);
    s_home_city[NAME_LEN - 1] = '\0';
  }

  // Accent colour (0xRRGGBB). Handled independently of the city lists so a
  // colour-only update still applies. Ignored on the 1-bit models (stay white).
#ifdef PBL_COLOR
  Tuple *accent = dict_find(iter, MESSAGE_KEY_AccentColor);
  if (accent) {
    s_accent_hex = accent->value->int32;
    s_accent_color = GColorFromHEX(s_accent_hex);
    persist_write_int(PK_ACCENT, s_accent_hex);
    if (s_canvas) { layer_mark_dirty(s_canvas); }
  }
#endif

  Tuple *names   = dict_find(iter, MESSAGE_KEY_CityNames);
  Tuple *offsets = dict_find(iter, MESSAGE_KEY_CityOffsets);

  if (names && offsets) {
    // Parse the two '|'-delimited lists. We split by hand rather than with
    // strtok(): on this SDK strtok() does not preserve its cursor across calls
    // (the first strtok(NULL,...) returns NULL), so only the first field would
    // ever be read. Buffers are static, not stack locals -- ~0.5 KB would
    // overflow the small stack the AppMessage callback runs on.
    static char nbuf[MAX_CITIES * NAME_LEN];
    static char obuf[256];
    strncpy(nbuf, names->value->cstring, sizeof(nbuf) - 1);
    nbuf[sizeof(nbuf) - 1] = '\0';
    strncpy(obuf, offsets->value->cstring, sizeof(obuf) - 1);
    obuf[sizeof(obuf) - 1] = '\0';

    int n = 0;
    for (char *p = nbuf; n < MAX_CITIES && *p; ) {
      char *start = p;
      while (*p && *p != '|') { p++; }
      if (*p == '|') { *p++ = '\0'; }      // terminate this field, advance
      strncpy(s_city_names[n], start, NAME_LEN - 1);
      s_city_names[n][NAME_LEN - 1] = '\0';
      n++;
    }

    int m = 0;
    for (char *p = obuf; m < MAX_CITIES && *p; ) {
      char *start = p;
      while (*p && *p != '|') { p++; }
      if (*p == '|') { *p++ = '\0'; }
      s_city_offsets[m] = snap_offset(atoi(start));
      m++;
    }

    s_city_count = (n < m) ? n : m;
    save_state();
    if (s_canvas) {
      layer_mark_dirty(s_canvas);
    }
  }
}

// ---------------------------------------------------------------------------
// Window / app lifecycle
// ---------------------------------------------------------------------------

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}

#if HR_CAPABLE
static void health_handler(HealthEventType event, void *context) {
  if ((event == HealthEventHeartRateUpdate || event == HealthEventSignificantUpdate)
      && s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}
#endif

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
  s_canvas = NULL;
}

static void init(void) {
  load_state();

  // Bundled Archivo fonts on the colour models; system-font fallbacks on the
  // 1-bit models (where the resources aren't compiled in -- see package.json).
#ifdef PBL_COLOR
  s_font_clock = fonts_load_custom_font(resource_get_handle(CLK_RID));
  s_font_time  = fonts_load_custom_font(resource_get_handle(TIME_RID));
  s_font_name  = fonts_load_custom_font(resource_get_handle(NAME_RID));
#if HR_SCALE
  s_hr[0]      = fonts_load_custom_font(resource_get_handle(HR_RID_XS));
  s_hr[1]      = fonts_load_custom_font(resource_get_handle(HR_RID));
  s_hr[2]      = fonts_load_custom_font(resource_get_handle(HR_RID_M));
  s_hr[3]      = fonts_load_custom_font(resource_get_handle(HR_RID_L));
#else
  s_hr[0]      = fonts_load_custom_font(resource_get_handle(HR_RID));
#endif
#else
  s_font_clock = fonts_get_system_font(FONT_KEY_ROBOTO_BOLD_SUBSET_49);
  s_font_time  = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  s_font_name  = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  s_hr[0]      = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
#endif

  for (int t = 0; t < NTIER; t++) {
    for (unsigned p = 0; p < HEART_NPTS; p++) {
      s_heart_pts[t][p] = GPoint(HEART_UNIT_PTS[p].x * TIER_LOBE[t] / HEART_PX_SCALE,
                                  HEART_UNIT_PTS[p].y * TIER_LOBE[t] / HEART_PX_SCALE);
    }
    s_heart_info[t].num_points = HEART_NPTS;
    s_heart_info[t].points = s_heart_pts[t];
    s_heart[t] = gpath_create(&s_heart_info[t]);
  }

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  app_message_register_inbox_received(inbox_received);
  // Inbox must hold HomeCity + the two '|'-delimited city lists plus dict
  // overhead; 512 bytes is ample. We never send to the phone, so the outbox
  // can be tiny.
  app_message_open(512, 64);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

#if HR_CAPABLE
  health_service_events_subscribe(health_handler, NULL);
#endif
}

static void deinit(void) {
#if HR_CAPABLE
  health_service_events_unsubscribe();
#endif
  tick_timer_service_unsubscribe();
  app_message_deregister_callbacks();
  window_destroy(s_window);
  for (int t = 0; t < NTIER; t++) {
    gpath_destroy(s_heart[t]);
  }
#ifdef PBL_COLOR
  fonts_unload_custom_font(s_font_clock);
  fonts_unload_custom_font(s_font_time);
  fonts_unload_custom_font(s_font_name);
  for (int t = 0; t < NTIER; t++) {
    fonts_unload_custom_font(s_hr[t]);
  }
#endif
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
