/* Runs inside the Clay page (injected with toString, so it must be self-contained).
 * Shows the selected unit in the goal labels, converts goals when the unit changes, and
 * blocks saving unless Poor < Fair < Excellent among the goals that are set (DESIGN.md §9.1). */
module.exports = function() {
  var clayConfig = this;
  var KEYS = ['GOAL_EXC', 'GOAL_FAIR', 'GOAL_POOR'];
  var LABELS = {GOAL_EXC: 'Excellent at or above', GOAL_FAIR: 'Fair below', GOAL_POOR: 'Poor below'};
  var KMH_PER_MPH = 1.609344;

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var units = clayConfig.getItemByMessageKey('UNITS');
    var warning = clayConfig.getItemById('goal-warning');
    var submit = clayConfig.getItemsByType('submit')[0];
    var current = units.get();

    function goals() {
      var out = {};
      KEYS.forEach(function(key) {
        var v = parseInt(clayConfig.getItemByMessageKey(key).get(), 10);
        out[key] = v > 0 ? v : 0;
      });
      return out;
    }

    function relabel() {
      var unit = units.get() === '1' ? 'km/h' : 'MPH';
      KEYS.forEach(function(key) {
        clayConfig.getItemByMessageKey(key).$element.select('.label')
          .set('innerHTML', LABELS[key] + ' (' + unit + ')');
      });
    }

    function validate() {
      var g = goals();
      var set = [g.GOAL_POOR, g.GOAL_FAIR, g.GOAL_EXC].filter(function(v) { return v > 0; });
      var ok = set.every(function(v) { return v >= 1 && v <= 60; });
      for (var i = 1; i < set.length; i++) {
        ok = ok && set[i - 1] < set[i];
      }
      warning.set(ok ? '' : 'Goals must be whole numbers from 1 to 60, with Poor below Fair ' +
                            'and Fair below Excellent.');
      if (ok) warning.hide(); else warning.show();
      submit.$manipulatorTarget.set('disabled', !ok);
    }

    units.on('change', function() {
      var next = units.get();
      if (next === current) return;
      var factor = next === '1' ? KMH_PER_MPH : 1 / KMH_PER_MPH;
      KEYS.forEach(function(key) {
        var item = clayConfig.getItemByMessageKey(key);
        var v = parseInt(item.get(), 10);
        if (v > 0) item.set(String(Math.min(60, Math.max(1, Math.round(v * factor)))));
      });
      current = next;
      relabel();
      validate();
    });
    KEYS.forEach(function(key) {
      clayConfig.getItemByMessageKey(key).on('change', validate);
    });
    relabel();
    validate();
  });
};
