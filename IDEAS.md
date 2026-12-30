# Ideas

Customizations to consider. Tick one off when it ships, and add it to [CHANGELOG.md](CHANGELOG.md).

## Dial and rings

- [X] Numeral style on the Default ring: all 12, only 12/3/6/9, or none
- [x] Roman numerals (1.6.0)
- [x] Band color for the Sport and Chronograph rings (1.6.0)
- [x] Tachymeter ring (1.6.0)
- [x] Compass-bezel ring (1.6.0)

## Hands

- [x] Sweeping seconds hand (1.6.0)
- [ ] Seconds hand only for a few seconds after a tap or wrist raise

## Subdials and corners

- [x] Calories bar, filled by the step goal like distance (1.6.0)
- [x] Steps subdial (3.6.0)
- [x] Steps, distance and calories as a bar, a gauge or text (3.6.0)
- [ ] Joined corners show more: a complication run across two or more corners uses the extra room for more info

## New complications

- [x] Digital time (1.6.0)
- [x] Hours, minutes, seconds and AM/PM subdials (2.3.0)
- [x] Second time zone (1.6.0)
- [x] Sleep last night (1.6.0)
- [x] Active minutes (1.6.0)
- [x] Moon phase (1.6.0)
- [x] Location (1.6.0)
- [x] Date formats: weekday, month, full, numeric, week number, day of year, year (1.6.0)
- [x] Week and year progress (1.6.0)
- [x] Countdown to a date, days since (2.0.0)
- [x] Month and day progress bars (2.0.0)
- [ ] Bluetooth status
- [x] Temperature: feels like, and the temperature alone (2.2.0)
- [ ] Weather: tomorrow's forecast
- [ ] Last notification's app icon (asked for by a user; after 3.5.0). From the Pebble app's built-in Notifications plugin: `notifications/notification`, newest first, `app` (the name) and `app_icon` (an image, only with `iconPixelSize`). Read in the code of mobileapp 2.2.0, not tried on a phone.
  - Android only: on an iPhone notifications go straight to the watch, past the Pebble app.
  - The newest one still in the phone's shade, not the last received: dismissed, the next one shows, or none. Ones muted for the watch count too.
  - Needs the `Notifications` permission, which is always asked about: optional, for when the complication is picked. Send the watch the icon only, never the text.
  - Plugin images are new to Ultra: a message, storage and drawing for a 4-bit bitmap. The message has to fit the inbox (536 bytes on the Time and Time Round, 640 on the others).
  - Pebble 2 and 2 Duo: the app's name instead, color icons may not read in black and white.
  - The name alone is a smaller first step: Plugins complications already show text, so it should only need the permission.
- [x] Pressure (2.0.0)
- [x] Snowfall today (3.5.0)

## Color and themes

- [ ] Light or dark by sunrise and sunset
- [ ] Separate accents for the corners and the dial
- [x] Seconds off on a low battery (1.6.0)
- [ ] Low-battery theme: dimmer
- [ ] No color when not illumanted, then color.

## Behavior

- [ ] Vibrate when Bluetooth disconnects
- [x] Seconds off during Quiet Time (1.6.0)
- [ ] Quiet hours: dim colors at night
- [x] Weather refresh interval (1.6.0)
- [x] Manual location for weather (1.6.0)
- [x] Battery saver: the face sleeps when health goes quiet (1.6.0)

## Settings page

- [x] Main setting for the week start day, used by week number and week progress (2.0.0)
- [ ] Redo the layout: the page is one long scroll of 8 sections. Three sketches in Ultra Settings v2, likely a mix of them: tabs (Face, Style, Data, Options) under a docked preview, tap a corner or subdial on the watch to pick its complication, and an index of rows showing each current value. Shelved, to be redone later.
