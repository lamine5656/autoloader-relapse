// Execution only. No panels, no progress bar, no footer.
(function () {
  'use strict';
  var config = window.WKAL_PAGE || {};
  document.title = 'Relapse Autoloader' +
    (config.version ? ' v' + config.version : '') + ' by L92';
})();
