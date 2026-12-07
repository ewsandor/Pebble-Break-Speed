/* Node tests for the phone-side SETTINGS conversion (DESIGN.md §9.2). Run: node test/pkjs/settings.test.js */
'use strict';

var assert = require('assert');
var settings = require('../../src/pkjs/settings');

function raw(values) {
  var out = {};
  Object.keys(values).forEach(function(k) { out[k] = {value: values[k]}; });
  return out;
}

assert.deepStrictEqual(settings.toMessage(raw({})), {
  UNITS: 0, GOAL_EXC: 0, GOAL_FAIR: 0, GOAL_POOR: 0, FLICK: 1, REVIEW_S: 15
}, 'defaults');

assert.deepStrictEqual(settings.toMessage(raw({
  UNITS: '1', GOAL_EXC: '40', GOAL_FAIR: '29', GOAL_POOR: '19', FLICK: false, REVIEW_S: '0'
})), {UNITS: 1, GOAL_EXC: 40, GOAL_FAIR: 29, GOAL_POOR: 19, FLICK: 0, REVIEW_S: 0}, 'all set');

var blank = settings.toMessage(raw({GOAL_EXC: '', GOAL_FAIR: '0', GOAL_POOR: '61'}));
assert.strictEqual(blank.GOAL_EXC, 0, 'blank goal is not set');
assert.strictEqual(blank.GOAL_FAIR, 0, 'zero goal is not set');
assert.strictEqual(blank.GOAL_POOR, 0, 'out-of-range goal is not set');

assert.strictEqual(settings.toMessage(raw({REVIEW_S: '7'})).REVIEW_S, 15, 'unknown timeout');
assert.strictEqual(settings.toMessage(raw({FLICK: true})).FLICK, 1, 'flick on');
assert.strictEqual(settings.toMessage(raw({UNITS: '5'})).UNITS, 0, 'unknown unit');

console.log('pkjs settings: all checks passed');
