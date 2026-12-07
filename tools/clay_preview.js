#!/usr/bin/env node
/* Renders the Clay settings page offline (DESIGN.md §9.1) for review and screenshots.
 *
 *   node tools/clay_preview.js [--selftest] [--out build/clay-preview/settings.html]
 *
 * Loads the bundled Clay from node_modules/@rebble/clay/dist.zip with mocked Pebble,
 * localStorage and message_keys, and writes the generated page as an HTML file. Open it in a
 * browser, or screenshot it headless:
 *
 *   chromium-browser --headless=new --hide-scrollbars --window-size=420,1900 \
 *     --screenshot=build/clay-preview/settings.png build/clay-preview/settings.html
 *
 * --selftest appends a script that switches the units, enters goals out of order and records
 * the labels, values and Save state in the page title; check it with --dump-dom (see the
 * clay-settings skill). */
'use strict';

var childProcess = require('child_process');
var fs = require('fs');
var Module = require('module');
var path = require('path');

var root = path.resolve(__dirname, '..');
var args = process.argv.slice(2);
var selftest = args.indexOf('--selftest') !== -1;
var outIndex = args.indexOf('--out');
var out = path.resolve(root, outIndex !== -1 ? args[outIndex + 1] : 'build/clay-preview/settings.html');

var pkg = require(path.join(root, 'package.json'));
var keys = {};
pkg.pebble.messageKeys.forEach(function(key, i) { keys[key] = 10000 + i; });

var bundle = path.join(path.dirname(out), 'clay-bundle.js');
fs.mkdirSync(path.dirname(out), {recursive: true});
fs.writeFileSync(bundle, childProcess.execFileSync('unzip', ['-p',
  path.join(root, 'node_modules/@rebble/clay/dist.zip'), 'js/index.js']));

var resolve = Module._resolveFilename;
Module._resolveFilename = function(request) {
  if (request === 'message_keys') return 'message_keys';
  return resolve.apply(this, arguments);
};
require.cache.message_keys = {id: 'message_keys', filename: 'message_keys', loaded: true, exports: keys};

var storage = {};
global.localStorage = {
  getItem: function(k) { return Object.prototype.hasOwnProperty.call(storage, k) ? storage[k] : null; },
  setItem: function(k, v) { storage[k] = String(v); },
  removeItem: function(k) { delete storage[k]; }
};
global.Pebble = {
  addEventListener: function() {}, openURL: function() {},
  getActiveWatchInfo: function() { return {platform: 'emery', model: 'pebble_time_2'}; },
  getAccountToken: function() { return ''; }, getWatchToken: function() { return ''; }
};

var Clay = require(bundle);
var clay = new Clay(require(path.join(root, 'src/pkjs/config')),
                    require(path.join(root, 'src/pkjs/custom-clay')), {autoHandleEvents: false});
var url = clay.generateUrl();
var html = decodeURIComponent(url.replace(/^data:text\/html;charset=utf-8,/, ''));

if (selftest) {
  html = html.replace('</body>', '<script>(' + function() {
    setTimeout(function() {
      var ORDER = {GOAL_EXC: 0, GOAL_FAIR: 1, GOAL_POOR: 2};
      function item(key) { return document.querySelectorAll('.component-input input')[ORDER[key]]; }
      function label(key) {
        return document.querySelectorAll('.component-input .label')[ORDER[key]].textContent;
      }
      function set(input, value) {
        input.value = value;
        input.dispatchEvent(new Event('change', {bubbles: true}));
      }
      var result = {};
      set(item('GOAL_EXC'), '25');
      set(item('GOAL_FAIR'), '18');
      set(item('GOAL_POOR'), '12');
      var kmh = document.querySelector('input[value="1"][type="radio"]');
      kmh.checked = true;
      kmh.dispatchEvent(new Event('change', {bubbles: true}));
      result.exc = item('GOAL_EXC').value;
      result.fair = item('GOAL_FAIR').value;
      result.poor = item('GOAL_POOR').value;
      result.label = label('GOAL_EXC');
      var submit = document.querySelector('button[type="submit"]');
      result.saveEnabled = !submit.disabled;
      set(item('GOAL_POOR'), '50');
      result.saveEnabledWhenUnordered = !submit.disabled;
      document.title = 'SELFTEST ' + JSON.stringify(result);
    }, 300);
  }.toString() + ')();</script></body>');
}

fs.writeFileSync(out, html);
console.log(out);
