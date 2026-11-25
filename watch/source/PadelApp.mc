import Toybox.Application;
import Toybox.Lang;
import Toybox.System;
import Toybox.WatchUi;

class PadelApp extends Application.AppBase {
    private var _link as ScoreLink;
    private var _recorder as MatchRecorder;

    function initialize() {
        AppBase.initialize();
        _recorder = new MatchRecorder();
        _link = new ScoreLink();
        _link.recorder = _recorder;
    }

    function onStart(state as Dictionary?) as Void {
        System.println("Padel Score started");
        _link.start();
    }

    function onStop(state as Dictionary?) as Void {
        // Never lose a recorded match: leaving the app saves the activity.
        if (_recorder.hasSession()) {
            _recorder.save();
        }
        _link.stop();
    }

    function getInitialView() as [WatchUi.Views] or [WatchUi.Views, WatchUi.InputDelegates] {
        return [new ScoreView(_link, _recorder), new ScoreDelegate(_link, _recorder)];
    }
}
