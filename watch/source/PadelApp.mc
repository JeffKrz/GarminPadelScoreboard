import Toybox.Application;
import Toybox.Lang;
import Toybox.System;
import Toybox.WatchUi;

class PadelApp extends Application.AppBase {
    private var _link as ScoreLink;

    function initialize() {
        AppBase.initialize();
        _link = new ScoreLink();
    }

    function onStart(state as Dictionary?) as Void {
        System.println("Padel Score started");
        _link.start();
    }

    function onStop(state as Dictionary?) as Void {
        _link.stop();
    }

    function getInitialView() as [WatchUi.Views] or [WatchUi.Views, WatchUi.InputDelegates] {
        return [new ScoreView(_link), new ScoreDelegate(_link)];
    }
}
