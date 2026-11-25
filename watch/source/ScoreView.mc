import Toybox.Activity;
import Toybox.Attention;
import Toybox.Graphics;
import Toybox.Lang;
import Toybox.Timer;
import Toybox.WatchUi;

// Same layout idea as the panel: team A left (blue), team B right (orange),
// big points, games per set below. The serving player's number (yellow) sits
// above the serving team's points when serving from the right, below when
// serving from the left, on both sides when the receivers choose.
class ScoreView extends WatchUi.View {
    private const COLOR_A = 0x00AAFF;
    private const COLOR_B = 0xFF6E00;
    private const COLOR_SERVE = 0xFFDC00;
    private const COLOR_RECORDING = 0xFF2020;

    private var _link as ScoreLink;
    private var _recorder as MatchRecorder;
    private var _timer as Timer.Timer?;

    function initialize(link as ScoreLink, recorder as MatchRecorder) {
        View.initialize();
        _link = link;
        _recorder = recorder;
    }

    // Refresh once a second for the activity timer and heart rate.
    function onShow() as Void {
        var timer = new Timer.Timer();
        timer.start(method(:onTick), 1000, true);
        _timer = timer;
    }

    function onHide() as Void {
        var timer = _timer;
        if (timer != null) {
            timer.stop();
        }
        _timer = null;
    }

    function onTick() as Void {
        if (_recorder.hasSession()) {
            WatchUi.requestUpdate();
        }
    }

    function onUpdate(dc as Graphics.Dc) as Void {
        var w = dc.getWidth();
        var h = dc.getHeight();
        dc.setColor(Graphics.COLOR_BLACK, Graphics.COLOR_BLACK);
        dc.clear();

        drawActivity(dc);

        var score = _link.score;
        if (!_link.isConnected() || score == null) {
            dc.setColor(Graphics.COLOR_WHITE, Graphics.COLOR_TRANSPARENT);
            dc.drawText(w / 2, h / 2, Graphics.FONT_MEDIUM, _link.status,
                        Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
            return;
        }

        dc.setColor(0x333333, Graphics.COLOR_TRANSPARENT);
        dc.fillRectangle(w / 2 - 1, h * 22 / 100, 2, h * 56 / 100);

        if (score.finished) {
            dc.setColor(score.winnerB ? COLOR_B : COLOR_A, Graphics.COLOR_TRANSPARENT);
            dc.drawText(w / 2, h * 22 / 100, Graphics.FONT_MEDIUM, score.winnerB ? "B wins" : "A wins",
                        Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
        }

        drawTeam(dc, w / 4, score.pointsA, score.gamesA, score, COLOR_A, !score.serverB);
        drawTeam(dc, w * 3 / 4, score.pointsB, score.gamesB, score, COLOR_B, score.serverB);
    }

    // Recording dot, activity time and heart rate along the bottom.
    private function drawActivity(dc as Graphics.Dc) as Void {
        var w = dc.getWidth();
        var y = dc.getHeight() * 87 / 100;
        var error = _recorder.error;
        if (error != null) {
            dc.setColor(COLOR_RECORDING, Graphics.COLOR_TRANSPARENT);
            dc.drawText(w / 2, y, Graphics.FONT_XTINY, error, Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
            return;
        }
        if (!_recorder.hasSession()) {
            return;
        }
        var info = Activity.getActivityInfo();
        var text = "";
        if (info != null) {
            var timerTime = info.timerTime;
            var seconds = timerTime != null ? timerTime / 1000 : 0;
            text = (seconds / 3600).toString() + ":" + ((seconds / 60) % 60).format("%02d") + ":" + (seconds % 60).format("%02d");
            var heartRate = info.currentHeartRate;
            if (heartRate != null) {
                text += "  " + heartRate.toString() + " bpm";
            }
        }
        dc.setColor(_recorder.isRecording() ? COLOR_RECORDING : Graphics.COLOR_LT_GRAY, Graphics.COLOR_TRANSPARENT);
        dc.fillCircle(w / 2 - dc.getTextWidthInPixels(text, Graphics.FONT_XTINY) / 2 - 12, y, 5);
        dc.setColor(Graphics.COLOR_WHITE, Graphics.COLOR_TRANSPARENT);
        dc.drawText(w / 2, y, Graphics.FONT_XTINY, text, Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
    }

    private function drawTeam(dc as Graphics.Dc, cx as Number, points as String, games as Array<Number>,
                              score as Protocol.Score, color as Number, serving as Boolean) as Void {
        var h = dc.getHeight();
        // Number fonts only have digits; "AD" uses the large text font.
        var font = points.equals("AD") ? Graphics.FONT_LARGE : Graphics.FONT_NUMBER_HOT;
        dc.setColor(color, Graphics.COLOR_TRANSPARENT);
        dc.drawText(cx, h * 42 / 100, font, points, Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);

        if (serving && !score.finished) {
            var player = score.serverPlayer.toString();
            dc.setColor(COLOR_SERVE, Graphics.COLOR_TRANSPARENT);
            if (score.serveSide != Protocol.SIDE_LEFT) {
                dc.drawText(cx, h * 22 / 100, Graphics.FONT_SMALL, player,
                            Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
            }
            if (score.serveSide != Protocol.SIDE_RIGHT) {
                dc.drawText(cx, h * 61 / 100, Graphics.FONT_SMALL, player,
                            Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
            }
        }

        var gamesText = "";
        for (var set = 0; set <= score.currentSet && set < games.size(); set++) {
            gamesText += (set > 0 ? " " : "") + games[set].toString();
        }
        dc.setColor(Graphics.COLOR_WHITE, Graphics.COLOR_TRANSPARENT);
        dc.drawText(cx, h * 74 / 100, Graphics.FONT_SMALL, gamesText,
                    Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
    }
}

// UP: point team A, DOWN: point team B, START: undo, hold UP (menu): match
// menu, tap left/right half: point for that team, BACK: exit.
// The activity starts recording with the first point.
class ScoreDelegate extends WatchUi.BehaviorDelegate {
    private var _link as ScoreLink;
    private var _recorder as MatchRecorder;

    function initialize(link as ScoreLink, recorder as MatchRecorder) {
        BehaviorDelegate.initialize();
        _link = link;
        _recorder = recorder;
    }

    function onKey(event as WatchUi.KeyEvent) as Boolean {
        var key = event.getKey();
        if (key == WatchUi.KEY_UP) {
            return point(Protocol.CMD_POINT_A);
        } else if (key == WatchUi.KEY_DOWN) {
            return point(Protocol.CMD_POINT_B);
        } else if (key == WatchUi.KEY_ENTER) {
            return send(Protocol.CMD_UNDO);
        }
        return false;
    }

    function onTap(event as WatchUi.ClickEvent) as Boolean {
        var x = event.getCoordinates()[0];
        return point(x < System.getDeviceSettings().screenWidth / 2 ? Protocol.CMD_POINT_A : Protocol.CMD_POINT_B);
    }

    function onMenu() as Boolean {
        var menu = new WatchUi.Menu2({ :title => "Match" });
        menu.addItem(new WatchUi.MenuItem("Other player serves", null, :swapPlayer, null));
        menu.addItem(new WatchUi.MenuItem("Other team serves", null, :swapTeam, null));
        menu.addItem(new WatchUi.MenuItem("New match", null, :newMatch, null));
        if (_recorder.hasSession()) {
            menu.addItem(new WatchUi.MenuItem("Save activity", null, :save, null));
            menu.addItem(new WatchUi.MenuItem("Discard activity", null, :discard, null));
        } else {
            menu.addItem(new WatchUi.MenuItem("Start activity", null, :start, null));
        }
        WatchUi.pushView(menu, new MatchMenuDelegate(_link, _recorder), WatchUi.SLIDE_UP);
        return true;
    }

    private function point(command as Protocol.Command) as Boolean {
        if (_link.isConnected() && !_recorder.hasSession() && _recorder.error == null) {
            _recorder.start(_link.score);
        }
        return send(command);
    }

    private function send(command as Protocol.Command) as Boolean {
        if (_link.send(command) && Attention has :vibrate) {
            Attention.vibrate([new Attention.VibeProfile(50, 60)]);
        }
        return true;
    }
}

class MatchMenuDelegate extends WatchUi.Menu2InputDelegate {
    private var _link as ScoreLink;
    private var _recorder as MatchRecorder;

    function initialize(link as ScoreLink, recorder as MatchRecorder) {
        Menu2InputDelegate.initialize();
        _link = link;
        _recorder = recorder;
    }

    function onSelect(item as WatchUi.MenuItem) as Void {
        var id = item.getId();
        WatchUi.popView(WatchUi.SLIDE_DOWN);
        if (id == :swapPlayer) {
            _link.send(Protocol.CMD_SWAP_SERVER_PLAYER);
        } else if (id == :swapTeam) {
            _link.send(Protocol.CMD_SWAP_SERVING_TEAM);
        } else if (id == :newMatch) {
            WatchUi.pushView(new WatchUi.Confirmation("New match?"), new NewMatchDelegate(_link), WatchUi.SLIDE_UP);
        } else if (id == :save) {
            _recorder.save();
        } else if (id == :discard) {
            WatchUi.pushView(new WatchUi.Confirmation("Discard activity?"), new DiscardActivityDelegate(_recorder),
                             WatchUi.SLIDE_UP);
        } else if (id == :start) {
            _recorder.error = null;
            _recorder.start(_link.score);
        }
        WatchUi.requestUpdate();
    }
}

class NewMatchDelegate extends WatchUi.ConfirmationDelegate {
    private var _link as ScoreLink;

    function initialize(link as ScoreLink) {
        ConfirmationDelegate.initialize();
        _link = link;
    }

    function onResponse(response as WatchUi.Confirm) as Boolean {
        if (response == WatchUi.CONFIRM_YES) {
            _link.send(Protocol.CMD_NEW_MATCH);
        }
        return true;
    }
}

class SaveActivityDelegate extends WatchUi.ConfirmationDelegate {
    private var _recorder as MatchRecorder;

    function initialize(recorder as MatchRecorder) {
        ConfirmationDelegate.initialize();
        _recorder = recorder;
    }

    function onResponse(response as WatchUi.Confirm) as Boolean {
        if (response == WatchUi.CONFIRM_YES) {
            _recorder.save();
            WatchUi.requestUpdate();
        }
        return true;
    }
}

class DiscardActivityDelegate extends WatchUi.ConfirmationDelegate {
    private var _recorder as MatchRecorder;

    function initialize(recorder as MatchRecorder) {
        ConfirmationDelegate.initialize();
        _recorder = recorder;
    }

    function onResponse(response as WatchUi.Confirm) as Boolean {
        if (response == WatchUi.CONFIRM_YES) {
            _recorder.discard();
            WatchUi.requestUpdate();
        }
        return true;
    }
}
