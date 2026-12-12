/* Clay settings page (DESIGN.md §9.1). Short and self-explanatory (PH-1). */
'use strict';

var app = require('../../package.json');

var REPOSITORY = 'https://github.com/ewsandor/Pebble-Break-Speed';

function option(value, label) {
  return {label: label, value: String(value)};
}

function goal(key, label, color) {
  return {
    type: 'input', messageKey: key, label: label + ' (MPH)', description: color,
    attributes: {type: 'number', placeholder: 'Not set', min: 1, max: 60, step: 1}
  };
}

module.exports = [
  {type: 'heading', defaultValue: app.pebble.displayName},
  {type: 'text', defaultValue: 'Settings are saved on your watch. Measuring needs no phone connection.'},
  {type: 'section', items: [
    {type: 'heading', defaultValue: 'Measurement'},
    {type: 'radiogroup', messageKey: 'UNITS', label: 'Units', defaultValue: '0',
     options: [option(0, 'Miles per hour (MPH)'), option(1, 'Kilometers per hour (km/h)')]}
  ]},
  {type: 'section', items: [
    {type: 'heading', defaultValue: 'Goals'},
    {type: 'text', defaultValue: 'Optional. Leave a goal blank to skip it.'},
    goal('GOAL_EXC', 'Excellent at or above', 'Green'),
    goal('GOAL_FAIR', 'Fair below', 'Yellow'),
    goal('GOAL_POOR', 'Poor below', 'Maroon'),
    {type: 'text', id: 'goal-warning', defaultValue: ''}
  ]},
  {type: 'section', items: [
    {type: 'heading', defaultValue: 'Controls'},
    {type: 'toggle', messageKey: 'FLICK', label: 'Flick wrist to start and stop listening',
     description: 'Pressing Select always works.', defaultValue: true},
    {type: 'toggle', messageKey: 'VIBRATE', label: 'Vibrate',
     description: 'Buzz when listening starts or stops and when a break is detected.',
     defaultValue: true},
    {type: 'select', messageKey: 'REVIEW_S', label: 'Keep a result automatically after',
     defaultValue: '15',
     options: [option(0, 'Never'), option(1, '1 second'), option(5, '5 seconds'),
               option(10, '10 seconds'), option(15, '15 seconds'), option(30, '30 seconds'),
               option(60, '1 minute')]}
  ]},
  {type: 'section', items: [
    {type: 'heading', defaultValue: 'About'},
    {type: 'text', defaultValue:
      'Version ' + app.version + ' · MIT License · © Edward Sandor<br>' +
      '<a href="' + REPOSITORY + '">' + REPOSITORY.replace('https://', '') + '</a><br><br>' +
      'Audio is analyzed on the watch as it is heard and is never recorded, stored or sent.<br><br>' +
      'Break Speed is a training aid, not a measuring instrument. Wear the watch yourself ' +
      'while breaking; a watch worn by an observer reads high.'}
  ]},
  {type: 'section', items: [
    {type: 'heading', defaultValue: 'Credits'},
    {type: 'text', defaultValue:
      '<strong>Clay</strong> settings framework, © 2016 Pebble Technology, MIT License.<br><br>' +
      '<strong>Table dimensions</strong>: Billiard Congress of America equipment specifications.<br><br>' +
      'Full notices: CREDITS.md in the repository.'}
  ]},
  {type: 'submit', defaultValue: 'Save'}
];
