// Records the match as a padel activity (heart rate, calories, time come
// from the watch) and writes the score into the FIT file:
//   record  points and games over time (charts)
//   lap     one lap per set with that set's games
//   session final score text, sets won, winner
// Field ids must match resources/fit/fitcontributions.xml.
import Toybox.Activity;
import Toybox.ActivityRecording;
import Toybox.FitContributor;
import Toybox.Lang;
import Toybox.System;

class MatchRecorder {
    private const FIELD_POINTS_A = 0;
    private const FIELD_POINTS_B = 1;
    private const FIELD_GAMES_A = 2;
    private const FIELD_GAMES_B = 3;
    private const FIELD_SET_GAMES_A = 4;
    private const FIELD_SET_GAMES_B = 5;
    private const FIELD_SCORE = 6;
    private const FIELD_SETS_A = 7;
    private const FIELD_SETS_B = 8;
    private const FIELD_WINNER = 9;
    private const SCORE_TEXT_LENGTH = 24;

    var error as String? = null;

    private var _session as ActivityRecording.Session?;
    private var _pointsA as FitContributor.Field?;
    private var _pointsB as FitContributor.Field?;
    private var _gamesA as FitContributor.Field?;
    private var _gamesB as FitContributor.Field?;
    private var _setGamesA as FitContributor.Field?;
    private var _setGamesB as FitContributor.Field?;
    private var _scoreText as FitContributor.Field?;
    private var _setsA as FitContributor.Field?;
    private var _setsB as FitContributor.Field?;
    private var _winner as FitContributor.Field?;
    private var _lastSet as Number = 0;
    private var _lastFinished as Boolean = false;

    function initialize() {
    }

    function isRecording() as Boolean {
        var session = _session;
        return session != null && session.isRecording();
    }

    function hasSession() as Boolean {
        return _session != null;
    }

    // Starts recording if it isn't already. Fails while another activity
    // (e.g. the built-in Padel profile) is recording.
    function start(score as Protocol.Score?) as Boolean {
        if (_session != null) {
            return true;
        }
        try {
            var session = ActivityRecording.createSession({
                :name => "Padel",
                :sport => Activity.SPORT_RACKET,
                :subSport => Activity.SUB_SPORT_PADEL
            });
            _session = session;
            createFields(session);
            session.start();
            error = null;
            _lastSet = score != null ? score.currentSet : 0;
            _lastFinished = false;
            if (score != null) {
                update(score);
            }
            System.println("recording started");
            return true;
        } catch (e) {
            _session = null;
            error = "Can't record";
            System.println("createSession failed: " + e.getErrorMessage());
            return false;
        }
    }

    // Writes the current score into the activity; adds a lap when a set ends.
    function update(score as Protocol.Score) as Void {
        var session = _session;
        if (session == null) {
            return;
        }
        setField(_pointsA, Protocol.pointsValue(score.rawPointsA, score.tiebreak));
        setField(_pointsB, Protocol.pointsValue(score.rawPointsB, score.tiebreak));
        var set = score.currentSet < Protocol.MAX_SETS ? score.currentSet : Protocol.MAX_SETS - 1;
        setField(_gamesA, score.gamesA[set]);
        setField(_gamesB, score.gamesB[set]);
        setField(_setsA, score.setsA);
        setField(_setsB, score.setsB);
        setField(_scoreText, Protocol.setScores(score));
        setField(_winner, score.finished ? (score.winnerB ? "B" : "A") : "-");

        // A set ended: either the match moved on to the next set, or it
        // finished in the current one. Close a lap with that set's games.
        if (score.currentSet > _lastSet) {
            for (var done = _lastSet; done < score.currentSet; done++) {
                addSetLap(session, score, done);
            }
        } else if (score.finished && !_lastFinished) {
            addSetLap(session, score, set);
        }
        _lastSet = score.currentSet;
        _lastFinished = score.finished;
    }

    function save() as Boolean {
        return finish(true);
    }

    function discard() as Boolean {
        return finish(false);
    }

    private function finish(keep as Boolean) as Boolean {
        var session = _session;
        if (session == null) {
            return false;
        }
        if (session.isRecording()) {
            session.stop();
        }
        var ok = keep ? session.save() : session.discard();
        System.println(keep ? "activity saved" : "activity discarded");
        _session = null;
        return ok;
    }

    private function addSetLap(session as ActivityRecording.Session, score as Protocol.Score, set as Number) as Void {
        setField(_setGamesA, score.gamesA[set]);
        setField(_setGamesB, score.gamesB[set]);
        session.addLap();
        System.println("lap for set " + (set + 1));
    }

    private function setField(field as FitContributor.Field?, value as Numeric or String) as Void {
        if (field != null) {
            field.setData(value);
        }
    }

    private function createFields(session as ActivityRecording.Session) as Void {
        var record = { :mesgType => FitContributor.MESG_TYPE_RECORD, :units => "pts" };
        _pointsA = session.createField("points_a", FIELD_POINTS_A, FitContributor.DATA_TYPE_UINT8, record);
        _pointsB = session.createField("points_b", FIELD_POINTS_B, FitContributor.DATA_TYPE_UINT8, record);
        var games = { :mesgType => FitContributor.MESG_TYPE_RECORD, :units => "games" };
        _gamesA = session.createField("games_a", FIELD_GAMES_A, FitContributor.DATA_TYPE_UINT8, games);
        _gamesB = session.createField("games_b", FIELD_GAMES_B, FitContributor.DATA_TYPE_UINT8, games);
        var lap = { :mesgType => FitContributor.MESG_TYPE_LAP, :units => "games" };
        _setGamesA = session.createField("set_games_a", FIELD_SET_GAMES_A, FitContributor.DATA_TYPE_UINT8, lap);
        _setGamesB = session.createField("set_games_b", FIELD_SET_GAMES_B, FitContributor.DATA_TYPE_UINT8, lap);
        _scoreText = session.createField("score", FIELD_SCORE, FitContributor.DATA_TYPE_STRING,
            { :mesgType => FitContributor.MESG_TYPE_SESSION, :count => SCORE_TEXT_LENGTH, :units => "" });
        var sets = { :mesgType => FitContributor.MESG_TYPE_SESSION, :units => "sets" };
        _setsA = session.createField("sets_a", FIELD_SETS_A, FitContributor.DATA_TYPE_UINT8, sets);
        _setsB = session.createField("sets_b", FIELD_SETS_B, FitContributor.DATA_TYPE_UINT8, sets);
        _winner = session.createField("winner", FIELD_WINNER, FitContributor.DATA_TYPE_STRING,
            { :mesgType => FitContributor.MESG_TYPE_SESSION, :count => 2, :units => "" });
    }
}
