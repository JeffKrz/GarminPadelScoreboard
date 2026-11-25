import Toybox.Attention;
import Toybox.Graphics;
import Toybox.Lang;
import Toybox.WatchUi;

// Same layout idea as the panel: team A left (blue), team B right (orange),
// big points, games per set below, yellow dot for the serving team.
class ScoreView extends WatchUi.View {
    private const COLOR_A = 0x00AAFF;
    private const COLOR_B = 0xFF6E00;
    private const COLOR_SERVE = 0xFFDC00;

    private var _link as ScoreLink;

    function initialize(link as ScoreLink) {
        View.initialize();
        _link = link;
    }

    function onUpdate(dc as Graphics.Dc) as Void {
        var w = dc.getWidth();
        var h = dc.getHeight();
        dc.setColor(Graphics.COLOR_BLACK, Graphics.COLOR_BLACK);
        dc.clear();

        var score = _link.score;
        if (!_link.isConnected() || score == null) {
            dc.setColor(Graphics.COLOR_WHITE, Graphics.COLOR_TRANSPARENT);
            dc.drawText(w / 2, h / 2, Graphics.FONT_MEDIUM, _link.status,
                        Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
            return;
        }

        dc.setColor(0x333333, Graphics.COLOR_TRANSPARENT);
        dc.fillRectangle(w / 2 - 1, h / 5, 2, h * 3 / 5);

        if (score.finished) {
            dc.setColor(score.winnerB ? COLOR_B : COLOR_A, Graphics.COLOR_TRANSPARENT);
            dc.drawText(w / 2, h / 5, Graphics.FONT_MEDIUM, score.winnerB ? "B wins" : "A wins",
                        Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);
        }

        drawTeam(dc, w / 4, score.pointsA, score.gamesA, score, COLOR_A, !score.serverB);
        drawTeam(dc, w * 3 / 4, score.pointsB, score.gamesB, score, COLOR_B, score.serverB);
    }

    private function drawTeam(dc as Graphics.Dc, cx as Number, points as String, games as Array<Number>,
                              score as Protocol.Score, color as Number, serving as Boolean) as Void {
        var h = dc.getHeight();
        // Number fonts only have digits; "AD" uses the large text font.
        var font = points.equals("AD") ? Graphics.FONT_LARGE : Graphics.FONT_NUMBER_HOT;
        dc.setColor(color, Graphics.COLOR_TRANSPARENT);
        dc.drawText(cx, h * 2 / 5, font, points, Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);

        var gamesText = "";
        for (var set = 0; set <= score.currentSet && set < games.size(); set++) {
            gamesText += (set > 0 ? " " : "") + games[set].toString();
        }
        dc.setColor(Graphics.COLOR_WHITE, Graphics.COLOR_TRANSPARENT);
        dc.drawText(cx, h * 2 / 3, Graphics.FONT_SMALL, gamesText, Graphics.TEXT_JUSTIFY_CENTER | Graphics.TEXT_JUSTIFY_VCENTER);

        if (serving) {
            dc.setColor(COLOR_SERVE, Graphics.COLOR_TRANSPARENT);
            dc.fillCircle(cx, h * 4 / 5, 6);
        }
    }
}

// UP: point team A, DOWN: point team B, START: undo, hold UP (menu): new
// match, tap left/right half: point for that team, BACK: exit.
class ScoreDelegate extends WatchUi.BehaviorDelegate {
    private var _link as ScoreLink;

    function initialize(link as ScoreLink) {
        BehaviorDelegate.initialize();
        _link = link;
    }

    function onKey(event as WatchUi.KeyEvent) as Boolean {
        var key = event.getKey();
        if (key == WatchUi.KEY_UP) {
            return send(Protocol.CMD_POINT_A);
        } else if (key == WatchUi.KEY_DOWN) {
            return send(Protocol.CMD_POINT_B);
        } else if (key == WatchUi.KEY_ENTER) {
            return send(Protocol.CMD_UNDO);
        }
        return false;
    }

    function onTap(event as WatchUi.ClickEvent) as Boolean {
        var x = event.getCoordinates()[0];
        return send(x < System.getDeviceSettings().screenWidth / 2 ? Protocol.CMD_POINT_A : Protocol.CMD_POINT_B);
    }

    function onMenu() as Boolean {
        WatchUi.pushView(new WatchUi.Confirmation("New match?"), new NewMatchDelegate(_link), WatchUi.SLIDE_UP);
        return true;
    }

    private function send(command as Protocol.Command) as Boolean {
        if (_link.send(command) && Attention has :vibrate) {
            Attention.vibrate([new Attention.VibeProfile(50, 60)]);
        }
        return true;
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
