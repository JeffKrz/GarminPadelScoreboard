// BLE protocol shared with the scoreboard: mirror of firmware/src/protocol.hpp.
import Toybox.BluetoothLowEnergy;
import Toybox.Lang;

module Protocol {
    const SERVICE_UUID = "cef10001-7c11-4556-82d9-c57138290446";
    const COMMAND_UUID = "cef10002-7c11-4556-82d9-c57138290446";
    const STATE_UUID = "cef10003-7c11-4556-82d9-c57138290446";

    const VERSION = 1;
    const STATE_SIZE = 11;
    const MAX_SETS = 3;

    enum Command {
        CMD_POINT_A = 0x01,
        CMD_POINT_B = 0x02,
        CMD_UNDO = 0x03,
        CMD_NEW_MATCH = 0x04
    }

    const FLAG_TIEBREAK = 0x01;
    const FLAG_FINISHED = 0x02;
    const FLAG_SERVER_B = 0x04;
    const FLAG_WINNER_B = 0x08;
    const FLAG_GOLDEN_POINT = 0x10;

    function serviceUuid() as BluetoothLowEnergy.Uuid {
        return BluetoothLowEnergy.stringToUuid(SERVICE_UUID);
    }

    function commandUuid() as BluetoothLowEnergy.Uuid {
        return BluetoothLowEnergy.stringToUuid(COMMAND_UUID);
    }

    function stateUuid() as BluetoothLowEnergy.Uuid {
        return BluetoothLowEnergy.stringToUuid(STATE_UUID);
    }

    class Score {
        var gamesA as Array<Number> = [0, 0, 0];
        var gamesB as Array<Number> = [0, 0, 0];
        var currentSet as Number = 0;
        var pointsA as String = "0";
        var pointsB as String = "0";
        var tiebreak as Boolean = false;
        var finished as Boolean = false;
        var serverB as Boolean = false;
        var winnerB as Boolean = false;

        function initialize() {
        }
    }

    function pointsText(points as Number, tiebreak as Boolean) as String {
        if (tiebreak) {
            return points.toString();
        }
        var regular = ["0", "15", "30", "40", "AD"];
        return points < regular.size() ? regular[points] : "?";
    }

    // Returns null if the packet is too short or from another protocol version.
    function decode(bytes as ByteArray) as Score? {
        if (bytes.size() < STATE_SIZE || bytes[0] != VERSION) {
            return null;
        }
        var score = new Score();
        var flags = bytes[1];
        score.tiebreak = (flags & FLAG_TIEBREAK) != 0;
        score.finished = (flags & FLAG_FINISHED) != 0;
        score.serverB = (flags & FLAG_SERVER_B) != 0;
        score.winnerB = (flags & FLAG_WINNER_B) != 0;
        score.currentSet = bytes[2];
        for (var set = 0; set < MAX_SETS; set++) {
            score.gamesA[set] = bytes[3 + set];
            score.gamesB[set] = bytes[6 + set];
        }
        if (score.finished) {
            score.pointsA = "";
            score.pointsB = "";
        } else {
            score.pointsA = pointsText(bytes[9], score.tiebreak);
            score.pointsB = pointsText(bytes[10], score.tiebreak);
        }
        return score;
    }
}
