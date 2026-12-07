/* PebbleKit JS: hosts the Clay settings page and sends SETTINGS once per save (DESIGN.md §9.3).
 * Nothing is sent at launch; the watch uses its persisted copy. */
'use strict';

var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var customClay = require('./custom-clay');
var settings = require('./settings');

var clay = new Clay(clayConfig, customClay, {autoHandleEvents: false});

Pebble.addEventListener('ready', function() {
  console.log('PKJS ready');
});

Pebble.addEventListener('showConfiguration', function() {
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) {
    return;
  }
  var message = settings.toMessage(clay.getSettings(e.response, false));
  Pebble.sendAppMessage(message, function() {
    console.log('Settings sent');
  }, function(error) {
    console.log('Settings not sent: ' + JSON.stringify(error));
  });
});
