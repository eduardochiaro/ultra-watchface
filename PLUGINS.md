# Plugins

Exploring Pebble plugins ([guide](https://developer.repebble.com/guides/plugins/preview/)) as the
source of Ultra's phone-side data, in place of the fetches in `src/pkjs/`. Shipped in Ultra 3.0
(branch `v.3.0`).

## What plugins are, for Ultra

- A plugin is JS on the phone, inside the Pebble app. It offers **sources** (data, by
  `category/item`) and **actions**. The face asks for a category, not a plugin: whichever plugin
  the user picked for `weather/location` answers.
- The face reads them in PKJS: `Pebble.subscribeToSource({ category, item, properties, onData, onError })`.
  Each update is `{ instances: [{ instanceId, properties: { <prop>: { <shape>: payload } } }] }`.
  Any property can be missing.
- Shapes: `shortText` (~7 chars), `longText`, `numericValue` (`value, unit, min, max`),
  `timestamp` (epoch s), `boolean`, `icon`/`image` (4-bpp, only with `iconPixelSize`), and series
  (`values[]` with `start`, `stepSec`).
- There is no watch-side API yet ("planned"). The data still goes PKJS → AppMessage → C, so the C
  side, `send.js` and the message keys stay as they are. Only where the JS gets its data changes.

### Constraints

- Pebble app 2.0 (stable, late Nov 2026): plugins are on, no setting. Checked against
  coredevices/mobileapp `9a1c137` (Dec 1 2026): `Pebble.subscribeToSource` (`category`, `item`,
  `properties`, `plugin`, `limit` up to 200, `onData`, `onError`, returns `{ unsubscribe }`),
  `Pebble.enumeratePlugins()` (already parsed: `[{ uuid, name, sources: [{ category, items,
  properties: { name: [shapes] }, supportsMultiple }], actions }]`), the page's
  `Pebble.sendMessage('pkjs', msg)` and PKJS's `configmessage` `{ data, respond }` all match
  `plugin.js` and `index.js`.
- The face needs `manifestVersion: 2`, set by SDK 4.44+ and pebble-tool 5.1.0+ (installed: 5.1.2,
  SDK 4.44). A legacy app gets `[]` from `enumeratePlugins()` and every request fails with
  `PERMISSION_DENIED`.
- Permissions go in `package.json` → `pebble.usesPermissions`: `Location`, `Calendar`,
  `ReadMusic`, `Internet` (with its domains). Internet ones need the user's approval.
- `music/track` and `notifications/notification` are Android only.
- So every plugin path needs the current code as its fallback: iOS, plugins off, or
  `PLUGIN_UNAVAILABLE`.

## What could be replaced

| Ultra today | Plugin | Covers | Missing |
|---|---|---|---|
| `weather.js`: Open-Meteo forecast | `weather/location` (built-in) | `TEMP` temperature, `FEELS` feels_like, `TEMP_MIN/MAX` low/high, `HUMIDITY`, `UV` uv_index, `WIND` wind_speed, `WIND_DIR` wind_direction, `SUNRISE/SUNSET` (timestamps, utc_offset for local minutes), `CONDITION` condition_code, `RAIN` precipitation or daily_precipitation[0] | `AQI`, `PRESSURE`, `ELEVATION`, `RAIN_HOURS` (no hourly precipitation series). Codes have no fog, storm or night: night from sunrise/sunset, fog and storm lost. |
| `weather.js`: BigDataCloud place name | `weather/location` `name` | `LOCATION` (`place()` still makes `LOCATION_CODE`) | Manual place (`WEATHER_PLACE`): subscriptions take no location yet ("planned"). The user sets it in the Pebble app (`preferences/weather_location`). |
| `weather.js`: the phone's position | the weather plugin's own | No `navigator.geolocation` in the face | |
| `UNITS` setting | `preferences/units` | temperature, distance, wind speed, pressure, clock | Keep the setting as an override |
| `WEATHER_FREQ` timer | `suggestedRefreshIntervalSec` of the plugin | The plugin pushes; no timer | Battery saver's slower rate: unsubscribe while asleep |
| `api.js`: custom API complications | — | | See "Ultra as a plugin" |

Health, battery, moon, beat, countdown, zones, date: on the watch already, nothing to do.

`weather/location` gets the face most of the weather with no fetch of its own. Option: ask the
plugin first, then Open-Meteo for only what it lacks (AQI, pressure, elevation, hourly rain) when
those complications are shown. `shown()` in `weather.js` already gates per complication.

## New complications from plugins

All of them fit the existing **API complication** message (`API_TYPE`, `API_NAME`, `API_TEXT`,
`API_PCT`, `API_MIN`, `API_MAX`; text, bar or gauge in `complications/api.c`). So a plugin reading
needs JS only: `buildMessage()` in `api.js` with the plugin's payload in place of a fetch.

| Complication | Source | Properties | Draws |
|---|---|---|---|
| Next event (via Plugins) | `calendar/event` (built-in, `Calendar`) | instance 0 is the next one (ends after now, 7 days, 10 at most): `name`, `starts_at` (shortText "09:30" + timestamp), `ends_at`, `location`, `all_day`, `calendar` | Corner: "09:30 Standup". Subdial: "25m" countdown from the timestamp, name under it. Bar: time to start, or progress through it while it runs. |
| Now playing | `music/track` (built-in, Android, `ReadMusic`) | instance `track`: `title`, `artist`, `album`, `playing` (boolean), `artwork` (image) | Title, artist under it; a play/pause icon from `playing`. Actions `set_playing`, `next_track`, `previous_track` (`ControlMusic`) need input a face doesn't have; skip. |
| Phone battery | `phone/phone_state` (built-in) | `battery_level` (numericValue, 5% steps on iOS), `cell`, `wifi`, `mobile_data` | Same gauge as the watch battery. Wi-Fi/cell as text. |
| Tomorrow's weather (IDEAS.md) | `weather/location` | `daily_high`, `daily_low`, `daily_condition_code` series, index 1 | Range gauge like temp, the icon. |
| Notifications | `notifications/notification` (Android, approval always) | instances per notification | Unread count. |
| Stocks, lights, tasks | demo plugins: `finance/stock`, `home/*`, `reminders/list` (Todoist, TickTick) | | Text or gauge. |
| Any plugin | `Pebble.enumeratePlugins()` lists every installed source, its properties and shapes | | A "Plugin" complication, picked in Settings like an API one: `numericValue` with min/max → gauge, `shortText` → text. |

The last one covers the rest, calendar included: Settings lists what the phone has (like
`plugin-test`), the user picks `category/item/property`, and the API complication draws it.

`preferences/complications` (the user's preferred readings, ordered) could fill an "Auto" slot, as
`complication-face` does.

## Ultra as a plugin

What Ultra fetches itself could be offered to other faces:

- **Open-Meteo weather**: `weather.js` as a `weather/location` plugin, with the standard property
  names plus `aqi`, `pressure`, `elevation`, `hourly_precipitation`. Ultra reads its own with
  `plugin: "<uuid>"` for those extras. `met-weather` is the model.
- **Custom API**: `api.js` as a plugin whose settings take URL + template and serve each as an
  instance. Its `Internet` permission must list domains, so arbitrary user URLs are an open question.

## Plugin complications (built)

- `usesPermissions` in `package.json` lists what the phone JS uses (Internet domains, Location,
  Health, Calendar); the pbw comes out with `manifestVersion: 2`. `GlobalInternet` is legacy-only:
  a custom API complication's domain is asked about the first time it is fetched.
- Settings → Plugins: up to 8, each a reading from `Pebble.enumeratePlugins()` (plugin, then
  `category / item`, then property), which instance ("Which one", 1 = the first), Text / Bar /
  Gauge / Sections, a title, and Header (5 characters) and Text, fixed or with `{{property}}` patterns filled
  from that instance: `{{starts_at}}` over `{{name}}` is the next calendar event. Min and max
  override the reading's own range. Complications 59-66 (`COMP_PLUGIN`).
- `src/pkjs/plugin.js` subscribes to each shown one and sends the same message as an API
  complication, `API_INDEX` past the API ones; `complications/api.c` keeps and draws both.
  Readings as text: shortText, else number + unit, ON/OFF, a timestamp as "9:30" today or
  "TUE 9:30" (time alone in a header), else longText. Bitmaps and series are left out.
  A reading with a timestamp also gives `{{name:date}}` ("TUE 10") and `{{name:time}}` ("9:30"),
  read from the timestamp even where a shortText comes with it (the calendar's `starts_at` is "09:30" + timestamp).
- The Next event complication (55) is retired: it was this, for `calendar/event`, with a ring and
  its own all-day and ended-event rules. Saved faces showing it go to None.

Still to try: the 2.0 Pebble app on a phone (the emulator's built-in plugins work), permission
prompts, an iOS phone.

Then weather: plugin first, Open-Meteo for the rest.

## Answered

- The face's own `XMLHttpRequest` is gated (`NetworkGate.kt`): under manifestVersion 2 each URL
  needs `Internet` for its domain. Declared domains are asked about with the install; any other (a
  custom API complication's) when first fetched, and fails until allowed. Legacy apps are checked
  against `GlobalInternet` instead. Read on Android (`startup.js` intercepts XHR there); iOS not
  checked.

## Open questions

- What does `weather/location` send `temperature` in: the face's `UNITS` or the phone's? Check
  `numericValue.unit`.
- `precipitation`: today's chance (Ultra's `RAIN`) or the amount now?
- Does a subscription keep PKJS awake, and what does that cost the phone's battery next to the
  current timers?
