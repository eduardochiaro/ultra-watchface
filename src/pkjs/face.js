// The face's languages and words: for the watch (scripts/inline-config.mjs makes
// resources/words.bin of them), the plugins and the settings page, which that script
// inlines this file into: keep it plain ES5 with no requires. The LANG setting is
// an index into LANG_CODES + 1; 0 follows the watch's language.

var LANG_CODES = ['en', 'fr', 'de', 'nl', 'it', 'es'];

// The language code for setting `lang`, `locale` ("fr_FR") for Auto; English for one not here.
function langCode(lang, locale) {
  return LANG_CODES[lang - 1] || LANG_CODES[LANG_CODES.indexOf(String(locale || '').slice(0, 2).toLowerCase())] || 'en';
}

// In the font's glyphs only (npm test checks). Another language, or word: src/c/lang.[ch] too.
var FACE = {
  en: {
    days: ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'],
    months: ['JANUARY', 'FEBRUARY', 'MARCH', 'APRIL', 'MAY', 'JUNE', 'JULY', 'AUGUST', 'SEPTEMBER', 'OCTOBER', 'NOVEMBER', 'DECEMBER'],
    mons: ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'],
    week: 'WEEK', day: 'DAY',
    weather: ['SUNNY', 'CLEAR', 'PT CLOUDY', 'PT CLOUDY', 'CLOUDY', 'FOGGY', 'RAINY', 'SNOWY', 'STORMY'],
    active: 'ACTIVE', sleep: 'SLEEP',
    points: ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW'],
    left: 'DAYS LEFT', ago: 'DAYS AGO',
    alarm: 'ALARM',
    on: 'ON', off: 'OFF'
  },
  fr: {
    days: ['DIM', 'LUN', 'MAR', 'MER', 'JEU', 'VEN', 'SAM'],
    months: ['JANVIER', 'FÉVRIER', 'MARS', 'AVRIL', 'MAI', 'JUIN', 'JUILLET', 'AOÛT', 'SEPTEMBRE', 'OCTOBRE', 'NOVEMBRE', 'DÉCEMBRE'],
    mons: ['JAN', 'FÉV', 'MAR', 'AVR', 'MAI', 'JUIN', 'JUIL', 'AOÛ', 'SEP', 'OCT', 'NOV', 'DÉC'],
    week: 'SEM', day: 'JOUR',
    weather: ['SOLEIL', 'DÉGAGÉ', 'PEU NUAGEUX', 'PEU NUAGEUX', 'NUAGEUX', 'BROUILLARD', 'PLUIE', 'NEIGE', 'ORAGE'],
    active: 'ACTIF', sleep: 'SOMMEIL',
    points: ['N', 'NE', 'E', 'SE', 'S', 'SO', 'O', 'NO'],
    left: 'JOURS RESTANTS', ago: 'JOURS PASSÉS',
    alarm: 'RÉVEIL',
    on: 'ON', off: 'OFF'
  },
  de: {
    days: ['SO', 'MO', 'DI', 'MI', 'DO', 'FR', 'SA'],
    months: ['JANUAR', 'FEBRUAR', 'MÄRZ', 'APRIL', 'MAI', 'JUNI', 'JULI', 'AUGUST', 'SEPTEMBER', 'OKTOBER', 'NOVEMBER', 'DEZEMBER'],
    mons: ['JAN', 'FEB', 'MÄR', 'APR', 'MAI', 'JUN', 'JUL', 'AUG', 'SEP', 'OKT', 'NOV', 'DEZ'],
    week: 'KW', day: 'TAG',
    weather: ['SONNIG', 'KLAR', 'HEITER', 'HEITER', 'BEWÖLKT', 'NEBEL', 'REGEN', 'SCHNEE', 'GEWITTER'],
    active: 'AKTIV', sleep: 'SCHLAF',
    points: ['N', 'NO', 'O', 'SO', 'S', 'SW', 'W', 'NW'],
    left: 'TAGE ÜBRIG', ago: 'TAGE HER',
    alarm: 'WECKER',
    on: 'AN', off: 'AUS'
  },
  nl: {
    days: ['ZO', 'MA', 'DI', 'WO', 'DO', 'VR', 'ZA'],
    months: ['JANUARI', 'FEBRUARI', 'MAART', 'APRIL', 'MEI', 'JUNI', 'JULI', 'AUGUSTUS', 'SEPTEMBER', 'OKTOBER', 'NOVEMBER', 'DECEMBER'],
    mons: ['JAN', 'FEB', 'MRT', 'APR', 'MEI', 'JUN', 'JUL', 'AUG', 'SEP', 'OKT', 'NOV', 'DEC'],
    week: 'WEEK', day: 'DAG',
    weather: ['ZONNIG', 'HELDER', 'HALF BEWOLKT', 'HALF BEWOLKT', 'BEWOLKT', 'MIST', 'REGEN', 'SNEEUW', 'ONWEER'],
    active: 'ACTIEF', sleep: 'SLAAP',
    points: ['N', 'NO', 'O', 'ZO', 'Z', 'ZW', 'W', 'NW'],
    left: 'DAGEN TE GAAN', ago: 'DAGEN GELEDEN',
    alarm: 'WEKKER',
    on: 'AAN', off: 'UIT'
  },
  it: {
    days: ['DOM', 'LUN', 'MAR', 'MER', 'GIO', 'VEN', 'SAB'],
    months: ['GENNAIO', 'FEBBRAIO', 'MARZO', 'APRILE', 'MAGGIO', 'GIUGNO', 'LUGLIO', 'AGOSTO', 'SETTEMBRE', 'OTTOBRE', 'NOVEMBRE', 'DICEMBRE'],
    mons: ['GEN', 'FEB', 'MAR', 'APR', 'MAG', 'GIU', 'LUG', 'AGO', 'SET', 'OTT', 'NOV', 'DIC'],
    week: 'SETT', day: 'GIORNO',
    weather: ['SOLE', 'SERENO', 'POCO NUVOLOSO', 'POCO NUVOLOSO', 'NUVOLOSO', 'NEBBIA', 'PIOGGIA', 'NEVE', 'TEMPORALE'],
    active: 'ATTIVO', sleep: 'SONNO',
    points: ['N', 'NE', 'E', 'SE', 'S', 'SO', 'O', 'NO'],
    left: 'GIORNI MANCANTI', ago: 'GIORNI FA',
    alarm: 'SVEGLIA',
    on: 'ON', off: 'OFF'
  },
  es: {
    days: ['DOM', 'LUN', 'MAR', 'MIÉ', 'JUE', 'VIE', 'SÁB'],
    months: ['ENERO', 'FEBRERO', 'MARZO', 'ABRIL', 'MAYO', 'JUNIO', 'JULIO', 'AGOSTO', 'SEPTIEMBRE', 'OCTUBRE', 'NOVIEMBRE', 'DICIEMBRE'],
    mons: ['ENE', 'FEB', 'MAR', 'ABR', 'MAY', 'JUN', 'JUL', 'AGO', 'SEP', 'OCT', 'NOV', 'DIC'],
    week: 'SEM', day: 'DÍA',
    weather: ['SOLEADO', 'DESPEJADO', 'POCO NUBOSO', 'POCO NUBOSO', 'NUBLADO', 'NIEBLA', 'LLUVIA', 'NIEVE', 'TORMENTA'],
    active: 'ACTIVO', sleep: 'SUEÑO',
    points: ['N', 'NE', 'E', 'SE', 'S', 'SO', 'O', 'NO'],
    left: 'DÍAS RESTANTES', ago: 'DÍAS ATRÁS',
    alarm: 'ALARMA',
    on: 'ON', off: 'OFF'
  }
};

if (typeof module === 'object') {
  module.exports = { LANG_CODES: LANG_CODES, langCode: langCode, FACE: FACE };
}
