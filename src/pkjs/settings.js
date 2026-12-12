/* Converts the Clay page response into the SETTINGS message (DESIGN.md §9.2). Pure, so it is
 * testable with Node. */
'use strict';

var REVIEW = [0, 1, 5, 10, 15, 30, 60];

function int(value, fallback) {
  var v = parseInt(value, 10);
  return isFinite(v) ? v : fallback;
}

function goal(value) {
  var v = int(value, 0);
  return v >= 1 && v <= 60 ? v : 0;
}

/* raw: {KEY: {value: ...}} as returned by clay.getSettings(response, false). */
function toMessage(raw) {
  function value(key) { return raw[key] ? raw[key].value : undefined; }
  var review = int(value('REVIEW_S'), 15);
  return {
    UNITS: int(value('UNITS'), 0) === 1 ? 1 : 0,
    GOAL_EXC: goal(value('GOAL_EXC')),
    GOAL_FAIR: goal(value('GOAL_FAIR')),
    GOAL_POOR: goal(value('GOAL_POOR')),
    FLICK: value('FLICK') === false || value('FLICK') === 0 ? 0 : 1,
    REVIEW_S: REVIEW.indexOf(review) === -1 ? 15 : review,
    VIBRATE: value('VIBRATE') === false || value('VIBRATE') === 0 ? 0 : 1
  };
}

module.exports = {toMessage: toMessage};
