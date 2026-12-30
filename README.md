# Ultra

An analog watchface for Pebble with eight complications you choose yourself. Four gauges curve around the corners, four subdials sit inside the dial, and every one is yours to swap.

Runs on the Pebble Time 2 and Time Round 2 with all eight, and on the Pebble Time, Time Round, Pebble 2 and Pebble 2 Duo with the four subdials, the dial filling the screen.

- **Eight slots, your pick.** Steps, distance and calories (each as a bar, a gauge or text), active minutes, sleep, heart rate, battery, the date in eight formats, the week, year, month, week and day progress, days until or since a date, temperature (with today's range, alone, or feels like), rain (today or by the hour), today's snowfall (as an amount, a bar or a gauge), humidity, wind, air quality and UV index (as sections or a gauge), pressure, elevation, location, sunrise and sunset, moon phase, digital time, other time zones, .beat time, current weather, your own text, a value from any JSON API, or a reading from any plugin in the Pebble app (the next calendar event, the phone's battery and more).
- **Joined corners.** Let one corner's bar run on into its neighbor: one long gauge across the top or bottom, or, on the Round 2, up a side or all the way round.
- **Five color schemes.** Black, White, two monochromes, or Accent: any background and accent from the watch's 64 colors.
- **Twelve rings.** Standard, Classic, Minimal, Sport, Chronograph, Roman, Tachymeter, Compass, Dive, Railroad, 24-hour or Markers, the banded ones in a color you pick.
- **Seven hands.** Line, Bar, Outline, Pencil, Pointer, Sword or Dauphine hands, one style for both or one each, each in its own color. Or none, with the time in a complication.
- **Six languages.** English, French, German, Dutch, Italian or Spanish, on the face and the settings page. Accented letters too: "Zürich", "São Paulo".
- **Live preview.** The settings page draws your watch's face as you change it.
- **Saved faces.** Keep up to 8 and switch between them in the settings, or by a schedule: by day, by time, when it rains, in Quiet Time.
- **No account, no API key.** Weather and air quality come from [Open-Meteo](https://open-meteo.com), refreshed every 30 minutes, or as often as you set. The Location complication names your city with [BigDataCloud](https://www.bigdatacloud.com), asked only while it is on the face.

## Screenshots
### Pebble Time 2
![Emery](assets/emery_looks.gif)
![Emery 1](assets/emery_1.png)
![Emery 2](assets/emery_2.png)
![Emery 3](assets/emery_3.png)
![Emery 4](assets/emery_4.png)
![Emery 5](assets/emery_5.png)
![Emery 6](assets/emery_6.png)

### Pebble Time Round 2
![Gabbro](assets/gabbro_looks.gif)
![Gabbro 1](assets/gabbro_1.png)
![Gabbro 2](assets/gabbro_2.png)
![Gabbro 3](assets/gabbro_3.png)
![Gabbro 4](assets/gabbro_4.png)
![Gabbro 5](assets/gabbro_5.png)
![Gabbro 6](assets/gabbro_6.png)

### Pebble Time
![Basalt 1](assets/basalt_1.png)
![Basalt 2](assets/basalt_2.png)
![Basalt 3](assets/basalt_3.png)
![Basalt 4](assets/basalt_4.png)
![Basalt 5](assets/basalt_5.png)

### Pebble Time Round
![Chalk 1](assets/chalk_1.png)
![Chalk 2](assets/chalk_2.png)
![Chalk 3](assets/chalk_3.png)
![Chalk 4](assets/chalk_4.png)
![Chalk 5](assets/chalk_5.png)

### Pebble 2
![Diorite 1](assets/diorite_1.png)
![Diorite 2](assets/diorite_2.png)
![Diorite 3](assets/diorite_3.png)
![Diorite 4](assets/diorite_4.png)
![Diorite 5](assets/diorite_5.png)

### Pebble 2 Duo
![Flint 1](assets/flint_1.png)
![Flint 2](assets/flint_2.png)
![Flint 3](assets/flint_3.png)
![Flint 4](assets/flint_4.png)
![Flint 5](assets/flint_5.png)

## Store
[Rebble App Store](https://apps.rebble.io/en_US/application/6abf59c037b3780009304810)

[Pebble App Store](https://apps.repebble.com/6abf59c037b3780009304810)

### Settings
| Setting | What it does |
| --- | --- |
| Saved faces | Up to 8 faces, each with a preview and a name. **Add current face** keeps the one you have now; tap a face to load it, then **Save** to send it to the watch. Added, renamed and deleted faces are kept once you Save too. A face keeps its complications, colors, ring, hands and seconds hand options; units, language, week start, weather, step goal, battery saver, and the custom and plugin complications themselves are shared by all of them. They stay on the phone. |
| Schedule | Under Saved faces, off by default. Changes the face by itself. Pick a **standard face** first, shown when no rule applies, then add up to 10 rules: a saved face, the days, all day or a time range (22:00 to 06:00 runs past midnight), and optionally only while it's raining, snowing, daylight, after dark, Quiet Time is on, the watch is on the charger, or its battery is low (20% or less). The first rule that applies wins, from the top. A face you load yourself stays until the schedule next changes faces. Deleting a saved face deletes its rules. The phone makes the change, so it needs the watch in reach and the Pebble app running, else it comes late; rain and snow are as old as the last weather refresh. |
| Corners | The four arc gauges outside the dial: top left, top right, bottom left, bottom right. Time 2 and Round 2 only. |
| Join corners | One complication across two corners, its bar running on through the gap. Time 2: the top pair and the bottom pair. Round 2: any neighbors, up to all four as one closed ring, its labels at 6 o'clock. The run shows the complication picked in its left corner (the bottom one for a side). |
| Center | The four subdials inside the dial: top, left, right, bottom. |
| Time zone | Pick **Time zone** in any slot, then its zone under it. Every slot showing one has its own. |
| Hours, minutes, seconds | Subdials only: pick **Hours**, **Minutes** or **Seconds**, then with or without the leading zero under it. Seconds are in the accent color and show "--" while the seconds hand is off. |
| AM/PM | Subdials only: AM or PM, in either clock style. |
| Date | Pick **Date** in any slot, then its format under it: Calendar (yesterday, today and tomorrow in a corner, five days from yesterday along the ring (three on the Pebble 2 and 2 Duo, weekday and all centered), a tear-off page in a subdial), Weekday and day (TUE 6), Month and day (OCT 6), Full date (TUE over 6 OCTOBER in a corner, TUE 6 OCT in a subdial), Numeric (6/10/2026; month first with °F and miles), Week number (ISO from Monday; from Sunday or Saturday, week 1 is the one 1 January is in), Day of year or Year. Every slot showing one has its own. |
| Days until / since | Pick **Days until / since** in any slot, then its date and a name under it: "64 DAYS LEFT" before the date, "3 DAYS AGO" after. The name (up to 12 characters in a corner, 4 in a subdial) goes beside the arc or above the count. |
| Text | Pick **Text** in any slot to show your own label: up to 12 characters in a corner, 40 along the ring (a longer one ends in "..."), 4 in a subdial. Accented letters count twice; one the watch font lacks loses its accent ("Ł" is "L"). |
| Custom complications | Show a value from any JSON API. Create up to 8, then pick them in any corner or subdial. See below. |
| Plugins | Show a reading from a plugin installed in the Pebble app 2.0 or later. Create up to 8, then pick them in any corner, subdial or the ring. See below. |
| Color scheme | Black, White, White on black, Black on white, or Accent. Accent adds a background and an accent color picker. On the Pebble 2 and 2 Duo: White on black or Black on white. |
| Ring | Standard (12, 3, 6 and 9, a short line at every hour), Classic (all 12 numerals between two circles, the default before 3.5), Minimal (ticks only, no numerals), Sport (a white band of minute numerals over an accent ring), Chronograph (the white band alone, black on white, hours 1 to 12), Roman (Classic with its hours in Roman numerals, turned along the dial), Tachymeter (seconds ticks around a colored band of 10 to 60, a dot between each), Compass (a compass bezel: N, E, S, W and the degrees between, 30 to 330, on a band; it is fixed and does not turn to north), Dive (a diving bezel: a triangle at 12, a tick a minute up to 15, then 10 to 50 on a colored band), Railroad (a minute track between two lines, the hours 1 to 12 inside it in one size), 24-hour (2 to 24 around a band, the night half on top and the day half in color below; a small triangle cut into its inner edge marks the time on that scale, moving every 10 minutes) or Markers (no numerals: dots, bars at 3, 6 and 9 and a triangle at 12). Standard, Minimal, Sport, Chronograph, Tachymeter, Compass, Dive, 24-hour and Markers leave a larger center: the subdials grow to fill it and the hands run longer. Railroad's grow too, up to its numerals. Sport, Chronograph, Tachymeter, Compass, Dive and 24-hour take a band color, 24-hour one for its day half and one for its night half; ticks and numerals turn black or white to stay readable on it. Tachymeter's, Dive's and 24-hour's day half follow the seconds color until they have their own. Picking a color scheme resets it. On the Pebble Time, Pebble 2 and 2 Duo, **Rectangular** makes the ring follow the screen's edge, its numerals upright; the subdials stay round. |
| Ring complication | A complication along the top of the ring, centered on 12, from the same list as the corners. Text takes only the room it needs, up to half the ring, cut short with "..." past that; a bar or gauge takes a third, its icon and value leading it on one curved line. The ring under it steps aside: Standard, Classic, Roman and Railroad leave out the numerals there, Minimal its ticks, Markers its markers; on Sport, Chronograph, Tachymeter, Compass, Dive and 24-hour the band keeps its color and loses its ticks and numerals, and the complication's text and icons turn black or white to read on it. With **Rectangular** it runs flat along the top edge. Time 2, Round 2, Pebble 2 and 2 Duo. |
| Hands | Line, Bar, Outline, Pencil (a wide line, only its border: the dial shows through it), Pointer, Sword or Dauphine for the hour and minute hands, or None to hide them (the seconds hand has its own switch). Turn on **Different minute hand** to pick a style for each. A color each for the hour, minute and seconds hands. The seconds color is also Classic's and Roman's 12, 3, 6 and 9 notches'. Picking a color scheme resets the colors; picking an accent resets the seconds color. |
| Weather | **Refresh every** 15 or 30 minutes, 1, 2 or 3 hours. **Location**: the phone's, or search a city and pick it; weather, air quality, sun times and the Location complication are then that city's, and the phone's position is not asked. |
| Language | Auto (the watch's language), English, French, German, Dutch, Italian or Spanish: the face's words (weekdays, months, conditions, captions, compass points) and the settings page. The city search answers in it too. |
| Units | °C, km, km/h and hPa, or °F, miles, mph and inHg. |
| Week starts on | Monday, Sunday or Saturday. The Week complication's first section, Week progress and the week number follow it. |
| Daily step goal | 1,000 to 30,000 steps. The bars and gauges of steps, distance and calories all go by it. |
| Seconds hand | Off by default. Uses more battery. It rests during Quiet Time and at 20% battery or less. |
| Sweeping seconds | With the seconds hand on: it glides instead of ticking, 8 steps a second. Drains the battery much faster. Not on the Pebble 2 and Pebble 2 Duo, nor on the Pebble Time Round with a Seconds subdial. |
| Shake to hide hands | Experimental. Off by default. Shake the watch twice to hide the hands for 5 seconds, so the center complications show whole. |
| Battery saver | Experimental. Off by default. After an hour with no steps and no pulse, the face sleeps: the seconds hand stops, and weather and custom complications refresh once an hour, until a step, a pulse or a shake wakes it. The time stays right. Never on the charger. |

Pick **None** to leave a slot empty. **Shake to hide hands** and **Battery saver** are marked **Experimental**: they work, but may change.

### Custom complications
Each one reads a JSON API of your choice and shows a value from it.

| Field | What it does |
| --- | --- |
| URL | The endpoint. A plain `GET` that answers with JSON; an API key has to go in the URL. |
| Title | Its name in Settings and the slot pickers. |
| Header | Shown on the face with the value. Fixed text or a `{{path}}`; up to 4 characters once filled in. |
| Type | **Text** shows the value, like heart rate. **Bar** fills from min to max, like chance of rain. **Gauge** marks the value between min and max, like temperature. **Sections** lights six steps up to the value, like the AQI. |
| Text | What to show. `{{path}}` is replaced with that value from the response, for example `{{results.data.points[1].value}} kW`. Up to 40 characters once filled in, a longer one cut short with "..."; in a corner a long one shrinks to fit. |
| Min, Max | Bar, gauge and sections only. A number, or a `{{path}}` to one. The first `{{path}}` in Text is placed between them. |
| Refresh | Minutes between requests: 10 by default, 1 at least. |
| Color | The bar, gauge, sections and header: any of the watch's 64 colors, the same in every scheme, or Accent (the default), which follows the color scheme. |

The phone makes the requests, so the watch needs a connection to it. A value that can't be read shows as `--`.

Limits:
- Up to 8 custom complications.
- No request headers: the API has to work with a plain `GET`, any key in the URL.
- Numbers are rounded to 2 decimals. Text keeps only letters (accented ones too), digits, spaces and `% , - . / :`, so no `°`.
- A bar's value shrinks to leave half the corner to the bar.
- A gauge in a subdial hides its min and max when either is longer than 3 characters.
- When a refresh fails the last value stays; `--` only shows if the first request fails.
- Two complications on the same URL make two requests.

### Plugin complications
Each one shows a reading from a plugin in the Pebble app 2.0 or later: the built-in Calendar's next event, the phone's battery, the music playing (Android), or any plugin you installed. The settings page lists what your phone has. A reading that keeps changing is sent to the watch once a minute at most.

| Field | What it does |
| --- | --- |
| Source | The plugin, then what it offers (`calendar / event`, `phone / phone_state`). |
| Which one | For a source with a list, like calendar events: 1 is the first (the next event), 2 the one after. |
| Title | The name in the pickers. Not shown on the watch. |
| Header | Up to 5 characters. Fixed text, or a `{{reading}}` tag. Empty in a subdial centers the value. |
| Type | Text, Bar, Gauge or Sections, the same as custom complications. Bar, gauge and sections need a number reading. |
| Text | Text only. Fixed text and `{{reading}}` tags, up to 40 characters once filled in. Drag a tag from the list under the fields, or tap it. A reading that is a moment also has `{{reading:date}}` ("TUE 10") and `{{reading:time}}` ("10:00"): `{{starts_at:time}} {{name}}` is "10:00 Standup". |
| Reading, Min, Max | Bar, gauge and sections: the number reading, and its range. Leave Min and Max empty for the plugin's own, or type a number or a `{{reading}}`. |
| Color | As for custom complications. |

The Pebble app sends a reading when it changes; nothing is polled. Without plugins (an older Pebble app), or before the first reading, it shows `--`.

### Good to know
- When you install Ultra, the new Pebble app asks for the weather and city search services, your location and health. The rest is optional, and you can allow it then or when Ultra first uses it: the air quality and place-name services, and your calendar. The settings page's font is optional too, but is only asked about then; without it the page uses the phone's own font. A custom complication's site is asked about the first time it is fetched; until you allow it, it shows `--`.
- Weather, rain, snowfall, humidity, wind, air quality, UV, pressure, elevation, location and sunrise/sunset need location access for the Pebble app and a connection to your phone.
- **Steps**, **Distance** and **Calories** come in three kinds. **Bar** fills toward the daily step goal; **Gauge** marks how far along it you are with a dot; **Text** is the icon and the value alone. Distance and calories have no goal of their own.
- Calories come as a total (active and resting, so it grows even with no steps) or active only.
- A subdial shortens steps from 1,000 on: "6.2k", and "12k" from 10,000. It rounds down. Corners and the ring show the whole count.
- **Week** shows the week as seven sections from the day it starts on, lit up to today, with the weekday and the day. **Progress** is a bar of how much of the year, month, week (from the day it starts on) or day is gone.
- **Snowfall today** is the forecast for the whole day, midnight to midnight, in cm or inches: what has fallen and what is still to come. **Bar** shows that total and fills with how much of it has fallen so far; **Gauge** runs from 0 to that total and marks and shows what has fallen. Both go by the forecast, as of the last weather refresh, and are empty on a day with no snow.
- **Pressure** is at sea level. A subdial shows it on a barometer's scale from 970 to 1050 hPa (28.6 to 31.0 inHg).
- Each Time zone complication has its own zone, picked by abbreviation (PST, CET, IST). An abbreviation is a fixed offset: switch PST to PDT yourself when daylight saving starts or ends.
- The moon is drawn as seen from the northern hemisphere, from the mean lunar cycle: up to half a day off.
- Steps, distance, calories, active minutes, sleep and heart rate come from Pebble Health, so it has to be turned on. Heart rate needs a watch with a sensor.

## Development
```sh
npm install
npm run emulator   # build and install on the emulator
npm run phone      # build and install on your watch
npm run config     # open the settings page in the emulator
npm test
```
The settings page is [src/pkjs/config.html](src/pkjs/config.html). `npm run build` inlines it into `src/pkjs/page.js`, so edit the HTML, not the generated file. It also writes `src/c/keys.h` (from the message keys in `package.json`) and `resources/words.bin` (the face's words, from `src/pkjs/face.js`).


## Changelog
See [CHANGELOG.md](CHANGELOG.md).

## Support
For issues, questions, or suggestions, please open an issue on GitHub.

## License
MIT License - feel free to modify and share!