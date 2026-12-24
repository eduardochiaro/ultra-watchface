// The settings page travels inside the app: pkjs hands the phone the whole page
// as a data: URL rather than a link to one. This inlines src/pkjs/config.js, face.js
// and i18n.js into src/pkjs/config.html and turns the result into src/pkjs/page.js, the
// module index.js requires. Run by every build script. The icons in
// resources/icons ride along as ICONS { name: path } for the preview.
// It writes two files for the watch too: src/c/keys.h and resources/words.bin.
import { readFileSync, readdirSync, writeFileSync } from "node:fs";
import { createRequire } from "node:module";

const read = (name) => readFileSync(new URL(`../src/pkjs/${name}`, import.meta.url), "utf8");
const html = read("config.html");

const iconDir = new URL("../resources/icons/", import.meta.url);
const icons = Object.fromEntries(readdirSync(iconDir).filter((f) => f.endsWith(".svg")).map((f) =>
	[f.slice(0, -4), readFileSync(new URL(f, iconDir), "utf8").match(/ d="([^"]+)"/)[1]]));

// The page is sent as a data: URL, where a space or a line break is 3 bytes, and
// the phone app holds it all: comment lines, indents and empty lines stay out.
const trim = (text) => text.replace(/^\s*(\/\/.*|\/\*.*\*\/|<!--.*-->)$/gm, "").replace(/^\s+/gm, "");
let page = html;
for (const name of ["config.js", "face.js", "i18n.js"]) {
	const tag = `<script src="${name}"></script>`, before = name === "config.js" ? `var ICONS = ${JSON.stringify(icons)};\n` : "";
	if (!page.includes(tag)) {
		throw new Error(`config.html lost its ${tag}`);
	}
	// Through a function: the files may hold "$" sequences a string replacement would read
	page = page.replace(tag, () => `<script>\n${before}${read(name)}</script>`);
}
writeFileSync(new URL("../src/pkjs/page.js", import.meta.url),
	`// Generated from config.html + config.js + face.js + i18n.js by scripts/inline-config.mjs. Do not edit.\nmodule.exports = ${JSON.stringify(trim(page))};\n`);

// The message keys as constants. The SDK's are variables: each costs the watch 8
// bytes of memory, and code to load it. It numbers them from 10000 in this order
// (npm test checks), but for array keys ("KEY[2]"), which go first.
const { messageKeys } = createRequire(import.meta.url)("../package.json").pebble;
if (messageKeys.some((k) => k.includes("["))) {
	throw new Error("keys.h: array message keys are numbered differently");
}
writeFileSync(new URL("../src/c/keys.h", import.meta.url),
	`// Generated from package.json's messageKeys by scripts/inline-config.mjs. Do not edit.\n#pragma once\n${
		messageKeys.map((k, i) => `#define MESSAGE_KEY_${k} ${10000 + i}\n`).join("")}`);

// The face's words: a block per language, each word with its 0, in lang.h's W_* order.
const { FACE, LANG_CODES } = createRequire(import.meta.url)("../src/pkjs/face.js");
const blocks = LANG_CODES.map((c) => {
	const w = FACE[c];
	return Buffer.from([...w.days, ...w.months, ...w.mons, w.week, w.day, ...w.weather, w.active, w.sleep, ...w.points,
		w.left, w.ago, w.alarm, w.on, w.off].map((t) => t + "\0").join(""));
});
const size = Math.max(...blocks.map((b) => b.length));
writeFileSync(new URL("../resources/words.bin", import.meta.url), Buffer.concat(blocks.map((b) => Buffer.concat([b], size))));
